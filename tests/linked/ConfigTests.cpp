#include <catch2/catch_test_macros.hpp>

#include <array>
#include <memory>
#include <string>
#include <string_view>

#include "Config.h"
#include "core/common/CommonUtils.h"
#include "core/common/TomlEditor.h"

// The mod's config as it ships: data/config/FloatingDamageVR.toml, embedded in this executable as in the mod's DLL, and
// its values as Config reads them.

using f4cf::common::fEqual;
using f4cf::render::Color;
using floating_damage::Config;
using floating_damage::NumberAnchor;
using floating_damage::NumberMode;
using floating_damage::ShownSources;

namespace
{
    /**
     * The mod's config, with its load of a TOML table open to the tests.
     */
    class TestConfig : public Config
    {
    public:
        using Config::loadConfigInternal;
    };

    /**
     * The shipped config as the executable embeds it.
     */
    toml::table shippedToml()
    {
        const auto text = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_CONFIG);
        REQUIRE(text.has_value());
        auto parsed = f4cf::common::parseToml(*text, "the shipped config");
        REQUIRE(parsed.has_value());
        return std::move(*parsed);
    }

    /**
     * A config of the given TOML text, read as a load reads the file.
     */
    std::unique_ptr<TestConfig> loadedFrom(const std::string_view text)
    {
        auto parsed = f4cf::common::parseToml(text, "the test's config");
        REQUIRE(parsed.has_value());
        auto config = std::make_unique<TestConfig>();
        config->loadConfigInternal(*parsed);
        return config;
    }

    /**
     * Every default of the spec's config table, checked on the values the config read.
     */
    void requireSpecDefaults(const Config& config)
    {
        CHECK(config.enabled);
        CHECK(config.sources == ShownSources::Allies);
        CHECK(config.mode == NumberMode::Individual);
        CHECK(config.damageOverTime);
        CHECK_FALSE(config.blockedDamage);
        CHECK(config.lineOfSight);
        CHECK_FALSE(config.hideBehindWorld);
        CHECK(fEqual(config.maxDistance, 60.0f));

        CHECK(fEqual(config.textScale, 0.6f));
        CHECK(config.sizeByDamage);
        CHECK(config.anchor == NumberAnchor::Hit);
        CHECK(config.tagCritSneak);
        CHECK_FALSE(config.tagBodyPart);
        CHECK(config.colorHitKind);
        CHECK_FALSE(config.colorByDamageType);
        CHECK_FALSE(config.mergePellets);

        CHECK(config.colorNormal.bytes() == std::array{ 255, 255, 255, 255 });
        CHECK(config.colorCrit.bytes() == std::array{ 190, 85, 75, 255 });
        CHECK(config.colorSneak.bytes() == std::array{ 225, 205, 150, 255 });
        CHECK(config.colorBlocked.bytes() == std::array{ 165, 165, 165, 255 });
        CHECK(config.colorDamageOverTime.bytes() == std::array{ 232, 163, 61, 255 });
        CHECK(config.colorPhysical.bytes() == std::array{ 245, 242, 232, 255 });
        CHECK(config.colorEnergy.bytes() == std::array{ 85, 231, 255, 255 });
        CHECK(config.colorFire.bytes() == std::array{ 255, 113, 61, 255 });
        CHECK(config.colorCryo.bytes() == std::array{ 143, 217, 255, 255 });
        CHECK(config.colorElectrical.bytes() == std::array{ 168, 121, 255, 255 });
        CHECK(config.colorRadiation.bytes() == std::array{ 201, 255, 67, 255 });
        CHECK(config.colorPoison.bytes() == std::array{ 99, 230, 107, 255 });

        CHECK(fEqual(config.lifetime, 1.6f));
        CHECK(fEqual(config.driftScale, 1.5f));
        CHECK(config.maxPerTarget == 15);
        CHECK(config.maxTotal == 50);
        CHECK(fEqual(config.dotInterval, 1.0f));
        CHECK(fEqual(config.dotIdle, 0.25f));
        CHECK(fEqual(config.evictionFade, 0.15f));
        CHECK(fEqual(config.liftCm, 11.0f));
        CHECK(fEqual(config.sizeGrowth, 0.15f));
        CHECK(fEqual(config.critSizeBoost, 1.15f));
        CHECK(fEqual(config.maxSize, 2.2f));
        CHECK(fEqual(config.scopeScale, 1.7f));
        CHECK(fEqual(config.accumulatedMoveCm, 180.0f));
        CHECK(fEqual(config.accumulatedMoveTime, 0.2f));
    }
}

TEST_CASE("Config: the shipped config loads")
{
    floating_damage::Config config;

    // the embedded default alone, with no file in the user's Documents read or written
    REQUIRE_NOTHROW(config.loadEmbeddedDefaultOnly());
}

TEST_CASE("Config: the shipped config has every key of the spec's table, under its section")
{
    const auto toml = shippedToml();

    // a key missing from the file would pass the defaults' test on the code's fallback alone
    const auto keys = std::to_array<std::pair<std::string_view, std::string_view>>({
        { "General", "bEnabled" },
        { "General", "sSources" },
        { "General", "sMode" },
        { "General", "bDamageOverTime" },
        { "General", "bBlockedDamage" },
        { "General", "bLineOfSight" },
        { "General", "bHideBehindWorld" },
        { "General", "fMaxDistance" },
        { "Look", "fTextScale" },
        { "Look", "bSizeByDamage" },
        { "Look", "sAnchor" },
        { "Look", "bTagCritSneak" },
        { "Look", "bTagBodyPart" },
        { "Look", "bColorHitKind" },
        { "Look", "bColorByDamageType" },
        { "Look", "bMergePellets" },
        { "Colors", "cNormal" },
        { "Colors", "cCrit" },
        { "Colors", "cSneak" },
        { "Colors", "cBlocked" },
        { "Colors", "cDamageOverTime" },
        { "Colors", "cPhysical" },
        { "Colors", "cEnergy" },
        { "Colors", "cFire" },
        { "Colors", "cCryo" },
        { "Colors", "cElectrical" },
        { "Colors", "cRadiation" },
        { "Colors", "cPoison" },
        { "Advanced", "fLifetime" },
        { "Advanced", "fDriftScale" },
        { "Advanced", "iMaxPerTarget" },
        { "Advanced", "iMaxTotal" },
        { "Advanced", "fDotInterval" },
        { "Advanced", "fDotIdle" },
        { "Advanced", "fEvictionFade" },
        { "Advanced", "fLiftCm" },
        { "Advanced", "fSizeGrowth" },
        { "Advanced", "fCritSizeBoost" },
        { "Advanced", "fMaxSize" },
        { "Advanced", "fScopeScale" },
        { "Advanced", "fAccumulatedMoveCm" },
        { "Advanced", "fAccumulatedMoveTime" },
    });
    for (const auto& [section, key] : keys) {
        INFO(section << "." << key);
        CHECK(static_cast<bool>(toml[section][key]));
    }

    // the keys moved to another section are gone from their old one
    CHECK_FALSE(static_cast<bool>(toml["Look"]["fLifetime"]));
    CHECK_FALSE(static_cast<bool>(toml["Look"]["fDriftScale"]));
    CHECK_FALSE(static_cast<bool>(toml["Advanced"]["bMergePellets"]));

    CHECK_FALSE(static_cast<bool>(toml["FloatingDamageVR"]));
    CHECK(toml["Debug"]["iVersion"].value_or(0) == 1);
    CHECK(toml["Debug"]["bDebugDrawEnabled"].value_or(true) == false);
}

TEST_CASE("Config: the shipped config gives every default of the spec's table")
{
    floating_damage::Config config;
    config.loadEmbeddedDefaultOnly();

    requireSpecDefaults(config);
}

TEST_CASE("Config: a file with none of the keys gives the same defaults")
{
    requireSpecDefaults(*loadedFrom(""));
}

TEST_CASE("Config: the string choices are read into their enums")
{
    const auto config = loadedFrom("[General]\nsSources = \"allies\"\n[Look]\nsAnchor = \"head\"\n");
    CHECK(config->sources == ShownSources::Allies);
    CHECK(config->anchor == NumberAnchor::Head);

    CHECK(loadedFrom("[General]\nsSources = \"player\"\n")->sources == ShownSources::Player);
    CHECK(loadedFrom("[General]\nsSources = \"everyone\"\n")->sources == ShownSources::Everyone);
    // read as the framework reads its words, in any case
    CHECK(loadedFrom("[General]\nsSources = \"Everyone\"\n")->sources == ShownSources::Everyone);
    CHECK(loadedFrom("[General]\nsMode = \"accumulated\"\n")->mode == NumberMode::Accumulated);
    CHECK(loadedFrom("[General]\nsMode = \"individual\"\n")->mode == NumberMode::Individual);
}

TEST_CASE("Config: an unknown word falls back to the choice's default")
{
    const auto config = loadedFrom("[General]\nsSources = \"enemies\"\n[Look]\nsAnchor = \"feet\"\n");
    CHECK(config->sources == ShownSources::Allies);
    CHECK(config->anchor == NumberAnchor::Hit);
    CHECK(loadedFrom("[General]\nsMode = \"total\"\n")->mode == NumberMode::Individual);

    // a value of another type is the default too
    CHECK(loadedFrom("[General]\nsSources = 2\n")->sources == ShownSources::Allies);
}

TEST_CASE("Config: bSizeByDamage off gives an effective fSizeGrowth of 0")
{
    CHECK(fEqual(loadedFrom("[Look]\nbSizeByDamage = false\n[Advanced]\nfSizeGrowth = 0.5\n")->sizeGrowth, 0.0f));
    CHECK(fEqual(loadedFrom("[Look]\nbSizeByDamage = true\n[Advanced]\nfSizeGrowth = 0.5\n")->sizeGrowth, 0.5f));
}

TEST_CASE("Config: a value outside its slider's range is kept to it")
{
    const auto config = loadedFrom("[Advanced]\nfLifetime = 0.0\niMaxTotal = 0\nfDotInterval = 10.0\n");
    CHECK(fEqual(config->lifetime, 0.5f));
    CHECK(config->maxTotal == 5);
    CHECK(fEqual(config->dotInterval, 3.0f));

    CHECK(fEqual(loadedFrom("[Look]\nfTextScale = 0.1\n")->textScale, 0.2f));
    CHECK(fEqual(loadedFrom("[Look]\nfTextScale = 2.0\n")->textScale, 1.5f));
}
