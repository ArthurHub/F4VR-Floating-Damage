#pragma once

#include <cstdint>

#include "numbers/NumberPool.h"

// What the capture hands the game thread: one plain record per Hit and per Tick, and the Source classes
// sSources filters on. Plain std, so the aggregation that reads the records is unit tested in tests/numbers/.
namespace floating_damage
{
    /**
     * Whose damage shows (sSources): the player's alone, the player's and the allies', or every Source's, no Source included.
     */
    enum class ShownSources : std::uint8_t
    {
        Player,
        Allies,
        Everyone
    };

    /**
     * Who dealt a Hit or a Tick, decided at capture while the Source is live: the player, a teammate of the player, any other
     * actor (a workshop turret included), or no actor at all.
     */
    enum class SourceClass : std::uint8_t
    {
        Player,
        Ally,
        Other,
        None
    };

    /**
     * Whether sSources shows damage from a Source of this class: player shows the player's, allies adds the allies',
     * everyone shows all four, a Source-less hazard included.
     */
    constexpr bool showsSource(const ShownSources shown, const SourceClass source)
    {
        switch (shown) {
        case ShownSources::Player:
            return source == SourceClass::Player;
        case ShownSources::Allies:
            return source == SourceClass::Player || source == SourceClass::Ally;
        default:
            return true;
        }
    }

    /**
     * What a record reports: a Hit from the hit event, or a Tick from an effect over time.
     */
    enum class RecordKind : std::uint8_t
    {
        Hit,
        Tick
    };

    // the body part of a Hit that struck none, such as an explosion's
    constexpr int NO_LIMB = -1;

    /**
     * One Hit or Tick as the capture read it on the game's worker thread: plain values only. The Target's handle is kept
     * as its native value, turned back into a handle on the game thread, which drops a record whose Target no longer
     * resolves.
     */
    struct DamageRecord
    {
        RecordKind kind = RecordKind::Hit;
        // the Target's form ID, its key in the pool, and its handle's native value
        std::uint32_t target = 0;
        std::uint32_t targetHandle = 0;
        // the Source's form ID, 0 for none
        std::uint32_t source = 0;
        SourceClass sourceClass = SourceClass::None;
        // the health it removed (a Hit's healthDamage, the player's scaled by the difficulty; a Tick's HandleHealthDamage
        // amount made positive), overkill included
        float amount = 0.0f;
        // what armor, resistances and a block took, the player's scaled by the difficulty as amount is
        float blocked = 0.0f;
        bool crit = false;
        bool sneak = false;
        // the Hit that killed the Target
        bool fatal = false;
        bool explosion = false;
        // the impact; an explosion has none, and its number falls back to the Target's torso
        bool hasImpact = false;
        Vec3 impact;
        // the game's LIMB_ENUM (0 torso, 1 head, ...), NO_LIMB for none
        int limb = NO_LIMB;
        // the Target's health before this record's damage
        float healthBefore = 0.0f;
        // a Hit's damage type, picked in the sink; a Tick has none known and keeps physical, which its number never shows
        DamageType damageType = DamageType::Physical;
    };
}
