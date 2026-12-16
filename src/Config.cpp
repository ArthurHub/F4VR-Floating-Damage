#include "Config.h"

namespace floating_damage
{
    namespace
    {
        const char* SECTION_LOOK = "Look";
        const char* SECTION_COLORS = "Colors";
        const char* SECTION_ADVANCED = "Advanced";

        /**
         * sSources' word as its enum, read as the framework reads its words (any case, no spaces); an unknown word is the default.
         */
        ShownSources toShownSources(const std::string_view word)
        {
            const auto token = common::normalizeConfigToken(word);
            if (token == "player") {
                return ShownSources::Player;
            }
            if (token == "everyone") {
                return ShownSources::Everyone;
            }
            return ShownSources::Allies;
        }

        /**
         * sAnchor's word as its enum, as toShownSources reads it; an unknown word is the default, the impact.
         */
        NumberAnchor toNumberAnchor(const std::string_view word)
        {
            return common::normalizeConfigToken(word) == "head" ? NumberAnchor::Head : NumberAnchor::Hit;
        }

        /**
         * sMode's word as its enum, as toShownSources reads it; an unknown word is the default, a number per Hit.
         */
        NumberMode toNumberMode(const std::string_view word)
        {
            return common::normalizeConfigToken(word) == "accumulated" ? NumberMode::Accumulated : NumberMode::Individual;
        }

        /**
         * A number key, kept to the range of its Mods Config slider, so a hand-edited file can't reach a value the math
         * downstream is not made for (a lifetime or a Tick interval of 0).
         */
        template <typename T>
        T readClamped(const toml::table& config, const char* section, const char* key, const T defaultValue, const T min, const T max)
        {
            return std::clamp(config[section][key].value_or(defaultValue), min, max);
        }
    }

    /**
     * Reads every option of the shipped file's [General], [Look], [Colors] and [Advanced] sections, each with its default
     * for a key that is missing or of another type. Runs on the thread of the load, so it only reads values.
     */
    void Config::loadConfigInternal(const toml::table& config)
    {
        enabled = config[DEFAULT_SECTION]["bEnabled"].value_or(true);
        sources = toShownSources(config[DEFAULT_SECTION]["sSources"].value_or(std::string("allies")));
        mode = toNumberMode(config[DEFAULT_SECTION]["sMode"].value_or(std::string("individual")));
        damageOverTime = config[DEFAULT_SECTION]["bDamageOverTime"].value_or(true);
        blockedDamage = config[DEFAULT_SECTION]["bBlockedDamage"].value_or(false);
        lineOfSight = config[DEFAULT_SECTION]["bLineOfSight"].value_or(true);
        hideBehindWorld = config[DEFAULT_SECTION]["bHideBehindWorld"].value_or(false);
        maxDistance = readClamped(config, DEFAULT_SECTION, "fMaxDistance", 60.0f, 10.0f, 200.0f);

        textScale = readClamped(config, SECTION_LOOK, "fTextScale", 0.6f, 0.2f, 1.5f);
        sizeByDamage = config[SECTION_LOOK]["bSizeByDamage"].value_or(true);
        anchor = toNumberAnchor(config[SECTION_LOOK]["sAnchor"].value_or(std::string("hit")));
        tagCritSneak = config[SECTION_LOOK]["bTagCritSneak"].value_or(true);
        tagBodyPart = config[SECTION_LOOK]["bTagBodyPart"].value_or(false);
        colorHitKind = config[SECTION_LOOK]["bColorHitKind"].value_or(true);
        colorByDamageType = config[SECTION_LOOK]["bColorByDamageType"].value_or(false);
        mergePellets = config[SECTION_LOOK]["bMergePellets"].value_or(false);

        // no alpha in the file: a color's alpha stays the default's 255
        const auto color = [&config](const char* key, const render::Color& defaultValue) {
            return getColorValue(config, SECTION_COLORS, key, defaultValue);
        };
        colorNormal = color("cNormal", render::Color::rgba(255, 255, 255));
        colorCrit = color("cCrit", render::Color::rgba(190, 85, 75));
        colorSneak = color("cSneak", render::Color::rgba(225, 205, 150));
        colorBlocked = color("cBlocked", render::Color::rgba(165, 165, 165));
        colorDamageOverTime = color("cDamageOverTime", render::Color::rgba(232, 163, 61));
        colorPhysical = color("cPhysical", render::Color::rgba(245, 242, 232));
        colorEnergy = color("cEnergy", render::Color::rgba(85, 231, 255));
        colorFire = color("cFire", render::Color::rgba(255, 113, 61));
        colorCryo = color("cCryo", render::Color::rgba(143, 217, 255));
        colorElectrical = color("cElectrical", render::Color::rgba(168, 121, 255));
        colorRadiation = color("cRadiation", render::Color::rgba(201, 255, 67));
        colorPoison = color("cPoison", render::Color::rgba(99, 230, 107));

        lifetime = readClamped(config, SECTION_ADVANCED, "fLifetime", 1.6f, 0.5f, 5.0f);
        driftScale = readClamped(config, SECTION_ADVANCED, "fDriftScale", 1.5f, 0.0f, 3.0f);
        maxPerTarget = readClamped(config, SECTION_ADVANCED, "iMaxPerTarget", 15, 1, 30);
        maxTotal = readClamped(config, SECTION_ADVANCED, "iMaxTotal", 50, 5, 100);
        dotInterval = readClamped(config, SECTION_ADVANCED, "fDotInterval", 1.0f, 0.25f, 3.0f);
        dotIdle = readClamped(config, SECTION_ADVANCED, "fDotIdle", 0.25f, 0.1f, 1.0f);
        evictionFade = readClamped(config, SECTION_ADVANCED, "fEvictionFade", 0.15f, 0.0f, 0.5f);
        liftCm = readClamped(config, SECTION_ADVANCED, "fLiftCm", 11.0f, 0.0f, 50.0f);
        // bSizeByDamage off flattens the log curve
        sizeGrowth = sizeByDamage ? readClamped(config, SECTION_ADVANCED, "fSizeGrowth", 0.15f, 0.0f, 1.0f) : 0.0f;
        critSizeBoost = readClamped(config, SECTION_ADVANCED, "fCritSizeBoost", 1.15f, 1.0f, 2.0f);
        maxSize = readClamped(config, SECTION_ADVANCED, "fMaxSize", 2.2f, 1.0f, 5.0f);
        scopeScale = readClamped(config, SECTION_ADVANCED, "fScopeScale", 1.7f, 1.0f, 3.0f);
        accumulatedMoveCm = readClamped(config, SECTION_ADVANCED, "fAccumulatedMoveCm", 180.0f, 10.0f, 300.0f);
        accumulatedMoveTime = readClamped(config, SECTION_ADVANCED, "fAccumulatedMoveTime", 0.2f, 0.0f, 1.0f);
    }
}
