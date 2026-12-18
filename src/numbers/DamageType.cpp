#include "DamageType.h"

namespace floating_damage
{
    namespace
    {
        /**
         * The color of a damage type.
         */
        NumberColor typeColor(const DamageType type)
        {
            switch (type) {
            case DamageType::Energy:
                return NumberColor::Energy;
            case DamageType::Fire:
                return NumberColor::Fire;
            case DamageType::Cryo:
                return NumberColor::Cryo;
            case DamageType::Electrical:
                return NumberColor::Electrical;
            case DamageType::Radiation:
                return NumberColor::Radiation;
            case DamageType::Poison:
                return NumberColor::Poison;
            default:
                return NumberColor::Physical;
            }
        }
    }

    /**
     * A Hit's damage type: the type of its largest damageTypes entry, unless the physical share is larger still. Empty
     * entries mean physical. A tie goes to the typed entry, as does the first of equal entries. Both are before resistance,
     * as the game's typed entries are, so armor that stops the physical damage does not turn the color to the typed kind.
     */
    DamageType dominantType(const float physicalDamage, const std::span<const TypedDamage> entries)
    {
        const TypedDamage* largest = nullptr;
        for (const auto& entry : entries) {
            if (!largest || entry.value > largest->value) {
                largest = &entry;
            }
        }
        if (!largest || physicalDamage > largest->value) {
            return DamageType::Physical;
        }
        return largest->type;
    }

    /**
     * A number's color by the precedence damage over time > crit > sneak > damage type > cNormal: a Tick stream's number,
     * a crit and a sneak attack count with bColorHitKind, the type with bColorByDamageType. A number with no type (a
     * Tick's, a test number's) skips the type, so a Tick's is cNormal with bColorHitKind off.
     */
    NumberColor pickColor(const ColorSettings& settings, const bool crit, const bool sneak, const std::optional<DamageType> type, const bool tick)
    {
        if (settings.hitKind) {
            if (tick) {
                return NumberColor::DamageOverTime;
            }
            if (crit) {
                return NumberColor::Crit;
            }
            if (sneak) {
                return NumberColor::Sneak;
            }
        }
        if (settings.byDamageType && type) {
            return typeColor(*type);
        }
        return NumberColor::Normal;
    }
}
