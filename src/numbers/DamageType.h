#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

// A Hit's damage type and the color a Damage Number takes: the game's damage type forms told by editor ID, the type of
// the largest damageTypes entry against the physical share, and the precedence: damage over time > crit > sneak > damage
// type > cNormal.
// Plain std, unit tested in tests/numbers/; the capture reads the forms in the sink, the renderer maps a pick to a color.
namespace floating_damage
{
    /**
     * The damage types a number can be colored by, one per color key (cPhysical ... cPoison).
     */
    enum class DamageType : std::uint8_t
    {
        Physical,
        Energy,
        Fire,
        Cryo,
        Electrical,
        Radiation,
        Poison
    };

    /**
     * One entry of a Hit's damageTypes: the type its form maps to, and its value (the pre-resistance base amount).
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

    DamageType damageTypeOf(std::string_view editorId);
    std::optional<DamageType> weaponElement(std::string_view keywordEditorId);
    DamageType dominantType(float physicalDamage, std::span<const TypedDamage> entries);
    NumberColor pickColor(const ColorSettings& settings, bool crit, bool sneak, std::optional<DamageType> type, bool tick = false);
    std::string_view damageTypeName(DamageType type);
    std::optional<DamageType> damageTypeFromName(std::string_view name);
}
