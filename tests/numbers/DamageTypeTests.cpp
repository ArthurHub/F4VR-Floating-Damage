#include <catch2/catch_test_macros.hpp>

#include "numbers/DamageType.h"

// A Hit's damage type and a number's color: src/numbers/DamageType.cpp. The values are those the hit watch read (a laser's
// dtEnergy 20 with physicalDamage 0, a pipe pistol's empty damageTypes with physicalDamage 6.75).

using namespace floating_damage;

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

TEST_CASE("DamageType: precedence is crit > sneak > damage type > cNormal")
{
    const ColorSettings both{ .hitKind = true, .byDamageType = true };
    CHECK(pickColor(both, true, true, DamageType::Energy) == NumberColor::Crit);
    CHECK(pickColor(both, false, true, DamageType::Energy) == NumberColor::Sneak);
    CHECK(pickColor(both, false, false, DamageType::Energy) == NumberColor::Energy);
    CHECK(pickColor(both, false, false, DamageType::Physical) == NumberColor::Physical);
    CHECK(pickColor(both, false, false, DamageType::Poison) == NumberColor::Poison);
    // no type (a test number's): cNormal
    CHECK(pickColor(both, false, false, std::nullopt) == NumberColor::Normal);
}

TEST_CASE("DamageType: each type has its own color")
{
    const ColorSettings byType{ .hitKind = true, .byDamageType = true };
    CHECK(pickColor(byType, false, false, DamageType::Physical) == NumberColor::Physical);
    CHECK(pickColor(byType, false, false, DamageType::Energy) == NumberColor::Energy);
    CHECK(pickColor(byType, false, false, DamageType::Fire) == NumberColor::Fire);
    CHECK(pickColor(byType, false, false, DamageType::Cryo) == NumberColor::Cryo);
    CHECK(pickColor(byType, false, false, DamageType::Electrical) == NumberColor::Electrical);
    CHECK(pickColor(byType, false, false, DamageType::Radiation) == NumberColor::Radiation);
    CHECK(pickColor(byType, false, false, DamageType::Poison) == NumberColor::Poison);
}

TEST_CASE("DamageType: each switch off skips its colors")
{
    // bColorHitKind off: a crit takes its damage type
    const ColorSettings typeOnly{ .hitKind = false, .byDamageType = true };
    CHECK(pickColor(typeOnly, true, true, DamageType::Cryo) == NumberColor::Cryo);
    CHECK(pickColor(typeOnly, true, false, std::nullopt) == NumberColor::Normal);

    // bColorByDamageType off (the default): crit and sneak, else cNormal
    const ColorSettings hitKindOnly{ .hitKind = true, .byDamageType = false };
    CHECK(pickColor(hitKindOnly, true, false, DamageType::Fire) == NumberColor::Crit);
    CHECK(pickColor(hitKindOnly, false, false, DamageType::Fire) == NumberColor::Normal);

    const ColorSettings neither{ .hitKind = false, .byDamageType = false };
    CHECK(pickColor(neither, true, true, DamageType::Fire) == NumberColor::Normal);
}

TEST_CASE("DamageType: with bColorHitKind, a Tick's number is cDamageOverTime whatever bColorByDamageType says")
{
    for (const auto byDamageType : { true, false }) {
        const ColorSettings settings{ .hitKind = true, .byDamageType = byDamageType };
        INFO("bColorByDamageType " << byDamageType);
        CHECK(pickColor(settings, false, false, std::nullopt, true) == NumberColor::DamageOverTime);
        // over crit, sneak and a type, which a Tick has none of
        CHECK(pickColor(settings, true, true, DamageType::Fire, true) == NumberColor::DamageOverTime);
    }
    // a Hit's number with no type stays cNormal
    CHECK(pickColor({ .hitKind = true, .byDamageType = true }, false, false, std::nullopt, false) == NumberColor::Normal);
}

TEST_CASE("DamageType: with bColorHitKind off, a Tick's number is cNormal")
{
    // a Tick has no crit, sneak or type, so nothing else colors it
    CHECK(pickColor({ .hitKind = false, .byDamageType = true }, false, false, std::nullopt, true) == NumberColor::Normal);
}
