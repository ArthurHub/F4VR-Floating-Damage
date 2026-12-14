#include "DamageType.h"

#include <array>
#include <utility>

namespace floating_damage
{
    namespace
    {
        // the game's damage type forms by editor ID: every one of Fallout4.esm (0x60A80 to 0x60A87), and the DLCs add none
        constexpr std::array<std::pair<std::string_view, DamageType>, 8> DAMAGE_TYPES{ {
            { "dtPhysical", DamageType::Physical },
            { "dtEnergy", DamageType::Energy },
            { "dtFire", DamageType::Fire },
            { "dtCryo", DamageType::Cryo },
            { "dtElectrical", DamageType::Electrical },
            { "dtRadiationExposure", DamageType::Radiation },
            { "dtRadiationIngestion", DamageType::Radiation },
            { "dtPoison", DamageType::Poison },
        } };

        // weapons whose record types their damage dtEnergy though it is another element, by a keyword of the weapon record
        constexpr std::array<std::pair<std::string_view, DamageType>, 4> WEAPON_ELEMENTS{ {
            { "WeaponTypeCryolater", DamageType::Cryo }, // the game's own spelling
            { "WeaponTypeFlamer", DamageType::Fire },
            { "WeaponTypeShishkebab", DamageType::Fire },
            { "AnimsLightningGun", DamageType::Electrical }, // Automatron's Tesla Rifle
        } };

        constexpr std::array<std::string_view, 7> TYPE_NAMES{ "physical", "energy", "fire", "cryo", "electrical", "radiation", "poison" };
    }

    /**
     * The damage type a damage type form stands for, by its editor ID; an unknown form (a mod's own) is physical. Both
     * radiation forms, exposure and ingestion, are radiation.
     */
    DamageType damageTypeOf(const std::string_view editorId)
    {
        for (const auto& [id, type] : DAMAGE_TYPES) {
            if (editorId == id) {
                return type;
            }
        }
        return DamageType::Physical;
    }

    /**
     * The element a weapon keyword names for a weapon the game types dtEnergy (the Cryolator, the Flamer), none for any
     * other keyword. The capture applies it only to a Hit whose damage type came out energy.
     */
    std::optional<DamageType> weaponElement(const std::string_view keywordEditorId)
    {
        for (const auto& [id, type] : WEAPON_ELEMENTS) {
            if (keywordEditorId == id) {
                return type;
            }
        }
        return std::nullopt;
    }

    /**
     * A Hit's damage type: the type of its largest damageTypes entry, unless the physical share is larger still. Empty
     * entries mean physical. A tie goes to the typed entry, as does the first of equal entries. The values compared are
     * the game's (typed entries before resistance, physicalDamage after it) and only pick the color.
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
            return static_cast<NumberColor>(static_cast<int>(NumberColor::Physical) + static_cast<int>(*type));
        }
        return NumberColor::Normal;
    }

    /**
     * A damage type's lower-case name, as the devbench tool shows and takes it ("energy").
     */
    std::string_view damageTypeName(const DamageType type)
    {
        const auto index = static_cast<std::size_t>(type);
        return index < TYPE_NAMES.size() ? TYPE_NAMES[index] : "physical";
    }

    /**
     * The damage type a lower-case name stands for, none for a name that is no type.
     */
    std::optional<DamageType> damageTypeFromName(const std::string_view name)
    {
        for (std::size_t i = 0; i < TYPE_NAMES.size(); ++i) {
            if (name == TYPE_NAMES[i]) {
                return static_cast<DamageType>(i);
            }
        }
        return std::nullopt;
    }
}
