#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "numbers/DamageRecord.h"

// From a frame's Hit records to the Damage Numbers they show: the filters, pellet merging and the value's rounding. Plain
// std, unit tested in tests/numbers/; the mod feeds it the records it drains and spawns what it returns.
namespace floating_damage
{
    /**
     * The config values the Hit filters read, copied from the config on the game thread each frame.
     */
    struct HitSettings
    {
        bool enabled = true;
        ShownSources sources = ShownSources::Allies;
        bool mergePellets = false;
    };

    /**
     * A Damage Number to spawn for one Hit, or for the pellets of one blast merged: the Hit with the most damage gives the
     * body part, the impact and the damage type.
     */
    struct HitNumber
    {
        // the whole number shown
        int value = 0;
        // the exact sum of the Hits' health damage, before rounding
        float amount = 0.0f;
        float blocked = 0.0f;
        bool crit = false;
        bool sneak = false;
        bool fatal = false;
        std::uint32_t target = 0;
        std::uint32_t source = 0;
        SourceClass sourceClass = SourceClass::None;
        int limb = NO_LIMB;
        bool hasImpact = false;
        Vec3 impact;
        // the damage type of the Hit with the most damage
        DamageType damageType = DamageType::Physical;
        // how many Hits it merges
        int hits = 1;
        // the index, in the records given, of the Hit with the most damage
        std::size_t recordIndex = 0;
    };

    /**
     * What happened to a frame's Hit records, counted for the devbench state. A merged blast counts once in shown.
     */
    struct HitCounts
    {
        int records = 0;
        int shown = 0;
        int disabled = 0;
        int sources = 0;
        int deadBefore = 0;
        int zero = 0;

        HitCounts& operator+=(const HitCounts& other);
    };

    int shownValue(float amount);
    std::vector<HitNumber> aggregateHits(std::span<const DamageRecord> records, const HitSettings& settings, HitCounts* counts = nullptr);
}
