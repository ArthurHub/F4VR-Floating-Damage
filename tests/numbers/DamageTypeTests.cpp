#include <catch2/catch_test_macros.hpp>

#include "numbers/DamageType.h"

// A Hit's damage type and a number's color: src/numbers/DamageType.cpp. The editor IDs are the game's, as devbench
// `damagetypes` lists them; the values are those the hit watch read (a laser's dtEnergy 20 with physicalDamage 0, a pipe
// pistol's empty damageTypes with physicalDamage 6.75).

using namespace floating_damage;

TEST_CASE("DamageType: each game damage type form maps to its color type, an unknown one to physical")
{
    CHECK(damageTypeOf("dtPhysical") == DamageType::Physical);
    CHECK(damageTypeOf("dtEnergy") == DamageType::Energy);
    CHECK(damageTypeOf("dtFire") == DamageType::Fire);
    CHECK(damageTypeOf("dtCryo") == DamageType::Cryo);
    CHECK(damageTypeOf("dtElectrical") == DamageType::Electrical);
    CHECK(damageTypeOf("dtPoison") == DamageType::Poison);
    // both radiation types
    CHECK(damageTypeOf("dtRadiationExposure") == DamageType::Radiation);
    CHECK(damageTypeOf("dtRadiationIngestion") == DamageType::Radiation);
    // a mod's type, a form with no editor ID kept, a near miss
    CHECK(damageTypeOf("MyModPlasmaDamage") == DamageType::Physical);
    CHECK(damageTypeOf("") == DamageType::Physical);
    CHECK(damageTypeOf("dtenergy") == DamageType::Physical);
}

TEST_CASE("DamageType: the largest entry wins against the physical share")
{
    // a laser: one energy entry, no physical share
    const TypedDamage laser[] = { { DamageType::Energy, 20.0f } };
    CHECK(dominantType(0.0f, laser) == DamageType::Energy);

    // several entries: the largest value, wherever it stands
    const TypedDamage mixed[] = { { DamageType::Energy, 5.0f }, { DamageType::Fire, 12.0f }, { DamageType::Poison, 7.0f } };
    CHECK(dominantType(0.0f, mixed) == DamageType::Fire);

    // a physical share larger than every entry
    CHECK(dominantType(30.0f, mixed) == DamageType::Physical);
    // a tie goes to the typed entry
    CHECK(dominantType(12.0f, mixed) == DamageType::Fire);
    // equal entries: the first
    const TypedDamage equal[] = { { DamageType::Cryo, 8.0f }, { DamageType::Energy, 8.0f } };
    CHECK(dominantType(0.0f, equal) == DamageType::Cryo);
}

TEST_CASE("DamageType: empty damageTypes means physical")
{
    CHECK(dominantType(6.75f, {}) == DamageType::Physical);
    CHECK(dominantType(0.0f, {}) == DamageType::Physical);
}

TEST_CASE("DamageType: a weapon keyword names the element of a weapon the game types energy")
{
    CHECK(weaponElement("WeaponTypeCryolater") == DamageType::Cryo);
    CHECK(weaponElement("WeaponTypeFlamer") == DamageType::Fire);
    CHECK(weaponElement("WeaponTypeShishkebab") == DamageType::Fire);
    CHECK(weaponElement("AnimsLightningGun") == DamageType::Electrical);
    CHECK_FALSE(weaponElement("WeaponTypeLaser"));
    CHECK_FALSE(weaponElement("WeaponTypeCryolator"));
    CHECK_FALSE(weaponElement(""));
}

TEST_CASE("DamageType: precedence is crit > sneak > damage type > cNormal")
{
    const ColorSettings both{ .critSneak = true, .byDamageType = true };
    CHECK(pickColor(both, true, true, DamageType::Energy) == NumberColor::Crit);
    CHECK(pickColor(both, false, true, DamageType::Energy) == NumberColor::Sneak);
    CHECK(pickColor(both, false, false, DamageType::Energy) == NumberColor::Energy);
    CHECK(pickColor(both, false, false, DamageType::Physical) == NumberColor::Physical);
    CHECK(pickColor(both, false, false, DamageType::Poison) == NumberColor::Poison);
    // no type (a Tick's number): cNormal
    CHECK(pickColor(both, false, false, std::nullopt) == NumberColor::Normal);
}

TEST_CASE("DamageType: each switch off skips its colors")
{
    // bColorCritSneak off: a crit takes its damage type
    const ColorSettings typeOnly{ .critSneak = false, .byDamageType = true };
    CHECK(pickColor(typeOnly, true, true, DamageType::Cryo) == NumberColor::Cryo);
    CHECK(pickColor(typeOnly, true, false, std::nullopt) == NumberColor::Normal);

    // bColorByDamageType off (the default): crit and sneak, else cNormal
    const ColorSettings critSneakOnly{ .critSneak = true, .byDamageType = false };
    CHECK(pickColor(critSneakOnly, true, false, DamageType::Fire) == NumberColor::Crit);
    CHECK(pickColor(critSneakOnly, false, false, DamageType::Fire) == NumberColor::Normal);

    const ColorSettings neither{ .critSneak = false, .byDamageType = false };
    CHECK(pickColor(neither, true, true, DamageType::Fire) == NumberColor::Normal);
}

TEST_CASE("DamageType: names go both ways")
{
    for (const auto type : { DamageType::Physical, DamageType::Energy, DamageType::Fire, DamageType::Cryo, DamageType::Electrical, DamageType::Radiation, DamageType::Poison }) {
        CHECK(damageTypeFromName(damageTypeName(type)) == type);
    }
    CHECK(damageTypeName(DamageType::Radiation) == "radiation");
    CHECK_FALSE(damageTypeFromName("Energy"));
    CHECK_FALSE(damageTypeFromName(""));
}
