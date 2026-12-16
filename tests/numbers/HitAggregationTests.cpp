#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "numbers/HitAggregation.h"

// From Hit records to Damage Numbers: src/numbers/HitAggregation.cpp.

using namespace floating_damage;
using Catch::Matchers::WithinAbs;

namespace
{
    constexpr std::uint32_t RAIDER = 0xFF001234;
    constexpr std::uint32_t OTHER_RAIDER = 0xFF001235;
    constexpr std::uint32_t PLAYER = 0x14;
    constexpr std::uint32_t COMPANION = 0x1D162;

    // a Hit of the player's on a healthy raider, in frame 7
    DamageRecord hit(const float amount, const SourceClass sourceClass = SourceClass::Player, const std::uint32_t source = PLAYER)
    {
        return { .frame = 7,
            .target = RAIDER,
            .source = source,
            .sourceClass = sourceClass,
            .amount = amount,
            .hasImpact = true,
            .impact = { 1.0f, 2.0f, 3.0f },
            .limb = 0,
            .healthBefore = 100.0f };
    }

    std::size_t shownCount(const ShownSources shown, const SourceClass sourceClass)
    {
        const DamageRecord records[] = { hit(10.0f, sourceClass, sourceClass == SourceClass::None ? 0 : 0x500) };
        return aggregateHits(records, { .sources = shown }).size();
    }
}

TEST_CASE("HitAggregation: sSources shows each Source class it names")
{
    // player: the player's alone
    CHECK(shownCount(ShownSources::Player, SourceClass::Player) == 1);
    CHECK(shownCount(ShownSources::Player, SourceClass::Ally) == 0);
    CHECK(shownCount(ShownSources::Player, SourceClass::Other) == 0);
    CHECK(shownCount(ShownSources::Player, SourceClass::None) == 0);
    // allies: the player's and the allies'
    CHECK(shownCount(ShownSources::Allies, SourceClass::Player) == 1);
    CHECK(shownCount(ShownSources::Allies, SourceClass::Ally) == 1);
    CHECK(shownCount(ShownSources::Allies, SourceClass::Other) == 0);
    CHECK(shownCount(ShownSources::Allies, SourceClass::None) == 0);
    // everyone: all four, no Source included
    CHECK(shownCount(ShownSources::Everyone, SourceClass::Player) == 1);
    CHECK(shownCount(ShownSources::Everyone, SourceClass::Ally) == 1);
    CHECK(shownCount(ShownSources::Everyone, SourceClass::Other) == 1);
    CHECK(shownCount(ShownSources::Everyone, SourceClass::None) == 1);
}

TEST_CASE("HitAggregation: bEnabled off shows nothing, and counts each Hit")
{
    const DamageRecord records[] = { hit(10.0f), hit(20.0f) };
    HitCounts counts;
    CHECK(aggregateHits(records, { .enabled = false }, &counts).empty());
    CHECK(counts.records == 2);
    CHECK(counts.disabled == 2);
    CHECK(counts.shown == 0);
}

TEST_CASE("HitAggregation: a Target dead before the Hit shows nothing, the killing Hit shows with its overkill")
{
    auto killing = hit(10.0f);
    killing.healthBefore = 3.0f;
    killing.fatal = true;
    auto corpse = hit(1.1f, SourceClass::None, 0);
    corpse.healthBefore = -7.0f;
    corpse.frame = 12;
    auto exactlyDead = hit(5.0f);
    exactlyDead.healthBefore = 0.0f;
    exactlyDead.frame = 13;
    const DamageRecord records[] = { killing, corpse, exactlyDead };

    HitCounts counts;
    const auto numbers = aggregateHits(records, { .sources = ShownSources::Everyone }, &counts);
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].value == 10);
    CHECK(numbers[0].fatal);
    CHECK(counts.deadBefore == 2);
}

TEST_CASE("HitAggregation: a Hit of no damage shows nothing")
{
    const DamageRecord records[] = { hit(0.0f) };
    HitCounts counts;
    CHECK(aggregateHits(records, {}, &counts).empty());
    CHECK(counts.zero == 1);
}

TEST_CASE("HitAggregation: the value is rounded, and above 0 and below 1 shows 1")
{
    CHECK(shownValue(0.4f) == 1);
    CHECK(shownValue(0.01f) == 1);
    CHECK(shownValue(0.5f) == 1);
    CHECK(shownValue(1.49f) == 1);
    CHECK(shownValue(1.5f) == 2);
    CHECK(shownValue(4.18f) == 4);
    CHECK(shownValue(0.0f) == 0);
    CHECK(shownValue(-3.0f) == 0);

    const DamageRecord records[] = { hit(0.4f) };
    const auto numbers = aggregateHits(records, {});
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].value == 1);
    CHECK_THAT(numbers[0].amount, WithinAbs(0.4, 1e-6));
}

TEST_CASE("HitAggregation: a blast's pellets merge into one number")
{
    // five pellets on a 30-health raider, as ticket 03 saw one land: each read the health the ones before left
    std::vector<DamageRecord> records;
    float health = 30.0f;
    for (int i = 0; i < 5; ++i) {
        auto pellet = hit(4.18f);
        pellet.healthBefore = health;
        pellet.blocked = 1.5f;
        pellet.limb = i == 2 ? 1 : 0;
        pellet.impact = { static_cast<float>(i), 0.0f, 0.0f };
        health -= pellet.amount;
        records.push_back(pellet);
    }
    // the middle one hit the head for more, and was a crit
    records[2].amount = 8.0f;
    records[2].crit = true;

    const auto numbers = aggregateHits(records, { .mergePellets = true });
    REQUIRE(numbers.size() == 1);
    const auto& number = numbers[0];
    CHECK(number.hits == 5);
    CHECK_THAT(number.amount, WithinAbs(4 * 4.18 + 8.0, 1e-4));
    CHECK(number.value == 25);
    CHECK_THAT(number.blocked, WithinAbs(7.5, 1e-4));
    CHECK(number.crit);
    CHECK_FALSE(number.sneak);
    // the body part and impact of the biggest
    CHECK(number.limb == 1);
    CHECK(number.recordIndex == 2);
    CHECK_THAT(number.impact.x, WithinAbs(2.0, 1e-6));
}

TEST_CASE("HitAggregation: pellets that kill and pass the kill still show whole, judged on the first's health before")
{
    std::vector<DamageRecord> records;
    float health = 10.0f;
    for (int i = 0; i < 4; ++i) {
        auto pellet = hit(5.0f);
        pellet.healthBefore = health;
        health -= pellet.amount;
        records.push_back(pellet);
    }
    // merged: one number of all four, overkill included
    auto numbers = aggregateHits(records, { .mergePellets = true });
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].value == 20);

    // not merged: the pellets after the kill land on a dead Target
    HitCounts counts;
    numbers = aggregateHits(records, { .mergePellets = false }, &counts);
    CHECK(numbers.size() == 2);
    CHECK(counts.deadBefore == 2);
}

TEST_CASE("HitAggregation: only the same Source on the same Target in the same frame merges")
{
    auto otherTarget = hit(3.0f);
    otherTarget.target = OTHER_RAIDER;
    auto nextFrame = hit(4.0f);
    nextFrame.frame = 8;
    const DamageRecord records[] = { hit(1.0f), hit(2.0f, SourceClass::Ally, COMPANION), otherTarget, nextFrame, hit(5.0f) };

    const auto numbers = aggregateHits(records, { .sources = ShownSources::Everyone, .mergePellets = true });
    REQUIRE(numbers.size() == 4);
    // the first number is the player's two Hits on the raider in frame 7, in the order the first Hits came
    CHECK(numbers[0].value == 6);
    CHECK(numbers[0].hits == 2);
    CHECK(numbers[1].sourceClass == SourceClass::Ally);
    CHECK(numbers[2].target == OTHER_RAIDER);
    CHECK(numbers[3].value == 4);
}

TEST_CASE("HitAggregation: merged pellets take the damage type of their biggest Hit")
{
    auto small = hit(3.0f);
    small.damageType = DamageType::Physical;
    auto big = hit(9.0f);
    big.damageType = DamageType::Fire;
    auto last = hit(2.0f);
    last.damageType = DamageType::Energy;
    const DamageRecord records[] = { small, big, last };
    const auto numbers = aggregateHits(records, { .mergePellets = true });
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].damageType == DamageType::Fire);

    // unmerged, each keeps its own
    const auto apart = aggregateHits(records, { .mergePellets = false });
    REQUIRE(apart.size() == 3);
    CHECK(apart[0].damageType == DamageType::Physical);
    CHECK(apart[2].damageType == DamageType::Energy);
}

TEST_CASE("HitAggregation: bMergePellets off, the default, shows every Hit")
{
    const DamageRecord records[] = { hit(1.0f), hit(2.0f), hit(3.0f) };
    HitCounts counts;
    const auto numbers = aggregateHits(records, {}, &counts);
    REQUIRE(numbers.size() == 3);
    CHECK(numbers[2].value == 3);
    CHECK(counts.shown == 3);
}

TEST_CASE("HitAggregation: a record that is not a Hit is left alone")
{
    auto tick = hit(1.0f);
    tick.kind = RecordKind::Tick;
    const DamageRecord records[] = { tick };
    HitCounts counts;
    CHECK(aggregateHits(records, {}, &counts).empty());
    CHECK(counts.records == 0);
}
