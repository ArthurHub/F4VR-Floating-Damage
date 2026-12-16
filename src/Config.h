#pragma once

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "core/config/ConfigBase.h"
#include "core/render/Color.h"
#include "numbers/DamageRecord.h"

namespace floating_damage
{
    /**
     * Where a Damage Number spawns (sAnchor): at the impact (a Tick stream's at the torso), or above the Target's head.
     */
    enum class NumberAnchor : std::uint8_t
    {
        Hit,
        Head
    };

    /**
     * What a Target's Hits show (sMode): a number per Hit, or one running total that each Hit adds to while it shows.
     */
    enum class NumberMode : std::uint8_t
    {
        Individual,
        Accumulated
    };

    /**
     * The mod's config: data/config/FloatingDamageVR.toml, embedded as the default and reloaded live from the user's copy.
     * The members are read on the game thread, where the framework applies every load.
     */
    class Config : public ConfigBase
    {
    public:
        // the main section, not the mod's name; devbench's config actions default to it too
        static constexpr auto DEFAULT_SECTION = "General";

        Config()
            : ConfigBase(Version::PROJECT, IDR_CONFIG)
        {}

        // [General]
        bool enabled = true;
        ShownSources sources = ShownSources::Allies;
        NumberMode mode = NumberMode::Individual;
        bool damageOverTime = true;
        bool blockedDamage = false;
        bool lineOfSight = true;
        bool hideBehindWorld = false;
        // meters from the HMD, at 70 game units a meter
        float maxDistance = 60.0f;

        // [Look]
        float textScale = 0.6f;
        bool sizeByDamage = true;
        NumberAnchor anchor = NumberAnchor::Hit;
        bool tagCritSneak = true;
        bool tagBodyPart = false;
        // colors crits, sneak attacks and damage over time
        bool colorHitKind = true;
        bool colorByDamageType = false;
        bool mergePellets = false;

        // [Colors], written with no alpha, so it is 1: the fade sets the alpha as a number draws
        render::Color colorNormal = render::Color::rgba(255, 255, 255);
        render::Color colorCrit = render::Color::rgba(190, 85, 75);
        render::Color colorSneak = render::Color::rgba(225, 205, 150);
        render::Color colorBlocked = render::Color::rgba(165, 165, 165);
        render::Color colorDamageOverTime = render::Color::rgba(232, 163, 61);
        render::Color colorPhysical = render::Color::rgba(245, 242, 232);
        render::Color colorEnergy = render::Color::rgba(85, 231, 255);
        render::Color colorFire = render::Color::rgba(255, 113, 61);
        render::Color colorCryo = render::Color::rgba(143, 217, 255);
        render::Color colorElectrical = render::Color::rgba(168, 121, 255);
        render::Color colorRadiation = render::Color::rgba(201, 255, 67);
        render::Color colorPoison = render::Color::rgba(99, 230, 107);

        // [Advanced]
        // seconds
        float lifetime = 1.6f;
        // multiplies the drift distance; 0 hovers
        float driftScale = 1.5f;
        int maxPerTarget = 15;
        int maxTotal = 50;
        // seconds of game time between a Tick stream's numbers, and without a Tick before the stream ends
        float dotInterval = 1.0f;
        float dotIdle = 0.25f;
        // seconds
        float evictionFade = 0.15f;
        // cm toward the HMD at spawn
        float liftCm = 11.0f;
        // the effective size added per tenfold damage: 0 while sizeByDamage is off
        float sizeGrowth = 0.15f;
        float critSizeBoost = 1.15f;
        // the size cap, before textScale
        float maxSize = 2.2f;
        // a scoped number's size in the eye over an unscoped one's, at any zoom
        float scopeScale = 1.7f;
        // sMode accumulated, sAnchor hit: cm from where a total is beyond which a Hit moves it, and seconds the move takes
        // (0 jumps)
        float accumulatedMoveCm = 180.0f;
        float accumulatedMoveTime = 0.2f;

    protected:
        virtual void loadConfigInternal(const toml::table& config) override;
    };

    inline Config g_config;
}
