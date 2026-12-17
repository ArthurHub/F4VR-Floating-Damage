#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "core/game/DamageKinds.h"

// A Hit's damage type and the color a Damage Number takes: the type of the largest damageTypes entry against the physical
// share, and the precedence: damage over time > crit > sneak > damage type > cNormal.
// Plain std, unit tested in tests/numbers/; the capture reads the forms, the renderer maps a pick to a color.
namespace floating_damage
{
    // the damage types a number can be colored by, one per color key (cPhysical ... cPoison)
    using DamageType = f4cf::game::DamageKind;

    /**
     * One entry of a Hit's damageTypes: the type its form is, and its value (the pre-resistance base amount).
     */
    struct TypedDamage
    {
        DamageType type = DamageType::Physical;
        float value = 0.0f;
    };

    /**
     * The color a Damage Number takes, before the config's color values are looked up.
     */
    enum class NumberColor : std::uint8_t
    {
        Normal,
        Crit,
        Sneak,
        Physical,
        Energy,
        Fire,
        Cryo,
        Electrical,
        Radiation,
        Poison,
        DamageOverTime
    };

    /**
     * The color switches the precedence reads: bColorHitKind (damage over time, crit, sneak) and bColorByDamageType.
     */
    struct ColorSettings
    {
        bool hitKind = true;
        bool byDamageType = false;
    };

    DamageType dominantType(float physicalDamage, std::span<const TypedDamage> entries);
    NumberColor pickColor(const ColorSettings& settings, bool crit, bool sneak, std::optional<DamageType> type, bool tick = false);
}
