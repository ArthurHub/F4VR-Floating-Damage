#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <numbers>

#include "numbers/DamageType.h"
#include "numbers/NumberPool.h"

// The live Damage Numbers: src/numbers/NumberPool.cpp.

using namespace floating_damage;
using Catch::Matchers::WithinAbs;

namespace
{
    // a number 10 m (700 units) ahead of an HMD at the origin, looking along +Y
    SpawnRequest ahead(const TargetKey target, const int value = 25)
    {
        return { .content = { .value = value, .target = target }, .position = { 0.0f, 700.0f, 0.0f }, .hmd = {} };
    }
}

TEST_CASE("NumberPool: the size grows with the log of the damage, from 2 x fTextScale")
{
    const PoolSettings settings{ .textScale = 1.0f, .maxSize = 5.0f };

    CHECK_THAT(numberSize(1, false, settings), WithinAbs(2.0, 1e-4));
    CHECK_THAT(numberSize(10, false, settings), WithinAbs(2.3, 1e-4));
    CHECK_THAT(numberSize(100, false, settings), WithinAbs(2.6, 1e-4));
    // no damage, or a negative value, is sized as 1
    CHECK_THAT(numberSize(0, false, settings), WithinAbs(2.0, 1e-4));
    // a crit is fCritSizeBoost bigger
    CHECK_THAT(numberSize(10, true, settings), WithinAbs(2.3 * 1.15, 1e-4));
    // bSizeByDamage off: fSizeGrowth 0, so every number is the base size
    CHECK_THAT(numberSize(1000, false, PoolSettings{ .textScale = 1.0f, .sizeGrowth = 0.0f, .maxSize = 5.0f }), WithinAbs(2.0, 1e-4));
    // fTextScale scales the base
    CHECK_THAT(numberSize(1, false, PoolSettings{ .textScale = 1.5f, .maxSize = 5.0f }), WithinAbs(3.0, 1e-4));
}

TEST_CASE("NumberPool: the size is capped at fMaxSize x fTextScale, with no floor")
{
    const PoolSettings defaults;

    // with the defaults (fTextScale 0.6) the cap, 2.2 x 0.6, is reached at 5 damage, and a crit is always at it
    CHECK(numberSize(4, false, defaults) < 1.32f);
    CHECK_THAT(numberSize(5, false, defaults), WithinAbs(1.32, 1e-3));
    CHECK_THAT(numberSize(5000, false, defaults), WithinAbs(1.32, 1e-4));
    CHECK_THAT(numberSize(1, true, defaults), WithinAbs(1.32, 1e-4));

    // the cap scales with fTextScale
    CHECK_THAT(numberSize(5000, false, PoolSettings{ .textScale = 2.0f }), WithinAbs(4.4, 1e-4));

    // no billboard floor of 1: fTextScale 0.2 makes a 1-damage number 0.4, and the cap 2.2 x 0.2
    CHECK_THAT(numberSize(1, false, PoolSettings{ .textScale = 0.2f }), WithinAbs(0.4, 1e-4));
    CHECK_THAT(numberSize(5000, false, PoolSettings{ .textScale = 0.2f }), WithinAbs(0.44, 1e-4));
}

TEST_CASE("NumberPool: the drift eases out over 8.96 s")
{
    CHECK_THAT(driftEasing(0.0f), WithinAbs(0.0, 1e-6));
    CHECK_THAT(driftEasing(4.48f), WithinAbs(1.0 - std::pow(0.5, 2.5), 1e-5));
    CHECK_THAT(driftEasing(8.96f), WithinAbs(1.0, 1e-6));
    CHECK_THAT(driftEasing(20.0f), WithinAbs(1.0, 1e-6));
    // a number lives 1.6 s, so it covers about 39% of its drift
    CHECK_THAT(driftEasing(1.6f), WithinAbs(1.0 - std::pow(1.0 - 1.6 / 8.96, 2.5), 1e-5));
}

TEST_CASE("NumberPool: a number fades from 56% of its lifetime to 0 at its end")
{
    CHECK_THAT(lifeAlpha(0.0f, 1.6f), WithinAbs(1.0, 1e-6));
    CHECK_THAT(lifeAlpha(0.896f, 1.6f), WithinAbs(1.0, 1e-5));
    CHECK_THAT(lifeAlpha(1.248f, 1.6f), WithinAbs(0.5, 1e-4));
    CHECK_THAT(lifeAlpha(1.6f, 1.6f), WithinAbs(0.0, 1e-5));
    CHECK_THAT(lifeAlpha(3.0f, 1.6f), WithinAbs(0.0, 1e-6));
}

TEST_CASE("NumberPool: a number ages on the time it is given, and goes at the end of its lifetime")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(ahead(1), settings);

    pool.advance(1.0f, settings);
    REQUIRE(pool.numbers().size() == 1);
    CHECK_THAT(pool.numbers()[0].age, WithinAbs(1.0, 1e-6));

    // a paused frame's time is 0: the number is frozen
    pool.advance(0.0f, settings);
    CHECK_THAT(pool.numbers()[0].age, WithinAbs(1.0, 1e-6));

    pool.advance(0.6f, settings);
    CHECK(pool.numbers().empty());
}

TEST_CASE("NumberPool: the spawn point is lifted toward the HMD, and the drift lies in the lower half of the plane facing it")
{
    NumberPool pool(7);
    const PoolSettings settings;
    for (int i = 0; i < 200; ++i) {
        const auto number = pool.spawn(ahead(static_cast<TargetKey>(i)), settings);

        // 11 cm is 7.7 units toward the HMD
        CHECK_THAT(number.origin.y, WithinAbs(700.0 - 7.7, 1e-3));
        // in the plane facing the HMD (no part along +Y), of unit length, and pointing down: 190 to 350 degrees
        CHECK_THAT(number.driftDirection.y, WithinAbs(0.0, 1e-5));
        CHECK_THAT(number.driftDirection.length(), WithinAbs(1.0, 1e-5));
        CHECK(number.driftDirection.z <= -std::sin(10.0f * std::numbers::pi_v<float> / 180.0f) + 1e-5f);
        // 1.6 degrees of view at the lifted spawn point's distance
        CHECK_THAT(number.driftDistance, WithinAbs((700.0 - 7.7) * std::tan(1.6 * std::numbers::pi / 180.0), 1e-3));
    }
}

TEST_CASE("NumberPool: a number moves along its drift by the eased distance, times fDriftScale")
{
    NumberPool pool(3);
    const PoolSettings settings;
    pool.spawn(ahead(1), settings);
    pool.advance(1.0f, settings);
    const auto& number = pool.numbers()[0];

    const auto moved = numberPosition(number, settings) - number.origin;
    CHECK_THAT(moved.length(), WithinAbs(number.driftDistance * settings.driftScale * driftEasing(1.0f), 1e-4));
    CHECK_THAT(moved.normalized().dot(number.driftDirection), WithinAbs(1.0, 1e-4));

    // fDriftScale 0 hovers
    const auto still = numberPosition(number, PoolSettings{ .driftScale = 0.0f }) - number.origin;
    CHECK_THAT(still.length(), WithinAbs(0.0, 1e-6));
}

TEST_CASE("NumberPool: past iMaxPerTarget, the Target's oldest number is evicted and stops counting")
{
    NumberPool pool(1);
    const PoolSettings settings;

    for (int i = 0; i < 20; ++i) {
        pool.spawn(ahead(42), settings);
        pool.advance(0.01f, settings);
    }

    CHECK(pool.liveCount() == 15);
    CHECK(pool.liveCount(42) == 15);
    // the 5 oldest fade out, the 15 newest stay
    const auto& numbers = pool.numbers();
    for (const auto& number : numbers) {
        CHECK(number.evicted() == (number.serial <= 5));
    }

    // another Target's numbers are not evicted by this one's limit
    pool.spawn(ahead(7), settings);
    CHECK(pool.liveCount(7) == 1);
    CHECK(pool.liveCount(42) == 15);
}

TEST_CASE("NumberPool: past iMaxTotal, the oldest number of any Target is evicted")
{
    NumberPool pool(1);
    const PoolSettings settings;

    // 60 over 4 Targets: 15 each is within iMaxPerTarget, but over iMaxTotal
    for (int i = 0; i < 60; ++i) {
        pool.spawn(ahead(static_cast<TargetKey>(i % 4)), settings);
    }

    CHECK(pool.liveCount() == 50);
    for (const auto& number : pool.numbers()) {
        CHECK(number.evicted() == (number.serial <= 10));
    }
}

TEST_CASE("NumberPool: an evicted number fades over fEvictionFade, then goes")
{
    NumberPool pool(1);
    const PoolSettings settings{ .maxPerTarget = 1 };

    pool.spawn(ahead(1), settings);
    pool.advance(0.1f, settings);
    pool.spawn(ahead(1), settings);
    const auto& evicted = pool.numbers()[0];
    REQUIRE(evicted.evicted());
    CHECK_THAT(numberAlpha(evicted, settings), WithinAbs(1.0, 1e-6));

    pool.advance(0.075f, settings);
    CHECK_THAT(numberAlpha(pool.numbers()[0], settings), WithinAbs(0.5, 1e-4));

    pool.advance(0.08f, settings);
    REQUIRE(pool.numbers().size() == 1);
    CHECK(!pool.numbers()[0].evicted());
}

TEST_CASE("NumberPool: with fEvictionFade 0 an evicted number is gone at the next frame")
{
    NumberPool pool(1);
    const PoolSettings settings{ .evictionFade = 0.0f, .maxPerTarget = 1 };

    pool.spawn(ahead(1), settings);
    pool.spawn(ahead(1), settings);
    CHECK_THAT(numberAlpha(pool.numbers()[0], settings), WithinAbs(0.0, 1e-6));

    pool.advance(0.0f, settings);
    CHECK(pool.numbers().size() == 1);
}

TEST_CASE("NumberPool: clear drops every number")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(ahead(1), settings);
    pool.spawn(ahead(2), settings);

    pool.clear();
    CHECK(pool.numbers().empty());
    CHECK(pool.liveCount() == 0);
}

namespace
{
    // a Hit of sMode accumulated on a Target, with its exact damage
    NumberContent totalHit(const TargetKey target, const float amount)
    {
        return { .value = static_cast<int>(std::lround(amount)), .amount = amount, .target = target, .total = true };
    }

    SpawnRequest totalAhead(const TargetKey target, const float amount)
    {
        return { .content = totalHit(target, amount), .position = { 0.0f, 700.0f, 0.0f }, .hmd = {} };
    }
}

TEST_CASE("NumberPool: a Hit adds to its Target's live total, which sums the exact damage and takes the latest Hit's look")
{
    NumberPool pool(1);
    const PoolSettings settings;
    auto first = totalAhead(1, 10.4f);
    first.content.blocked = 2.0f;
    first.content.crit = true;
    first.content.bodyPart = "HEAD";
    pool.spawn(first, settings);

    auto hit = totalHit(1, 10.4f);
    hit.blocked = 3.0f;
    hit.sneak = true;
    hit.bodyPart = "ARM";
    hit.damageType = DamageType::Fire;
    const auto total = pool.addToTotal(hit, settings);
    REQUIRE(total);
    REQUIRE(pool.numbers().size() == 1);
    const auto& number = pool.numbers()[0];
    // 10.4 + 10.4 rounds to 21, where the shown values would sum to 20
    CHECK(number.content.value == 21);
    CHECK_THAT(number.content.amount, WithinAbs(20.8, 1e-4));
    CHECK_THAT(number.content.blocked, WithinAbs(5.0, 1e-6));
    CHECK_FALSE(number.content.crit);
    CHECK(number.content.sneak);
    CHECK(number.content.bodyPart == "ARM");
    CHECK(number.content.damageType == DamageType::Fire);
    CHECK(number.hits == 2);
    CHECK(total->content.value == 21);
}

TEST_CASE("NumberPool: a Hit restarts its total's fade and lifetime, and leaves its drift where it was")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(totalAhead(1, 5.0f), settings);
    pool.advance(1.4f, settings);
    const auto driftBefore = numberPosition(pool.numbers()[0], settings);
    CHECK(numberAlpha(pool.numbers()[0], settings) < 0.5f);

    REQUIRE(pool.addToTotal(totalHit(1, 5.0f), settings));
    const auto& number = pool.numbers()[0];
    CHECK_THAT(numberAlpha(number, settings), WithinAbs(1.0, 1e-6));
    CHECK_THAT(number.age, WithinAbs(1.4, 1e-6));
    const auto driftAfter = numberPosition(number, settings);
    CHECK_THAT((driftAfter - driftBefore).length(), WithinAbs(0.0, 1e-5));

    // it lives a whole lifetime from the Hit, not from its spawn
    pool.advance(1.5f, settings);
    CHECK(pool.numbers().size() == 1);
    pool.advance(0.1f, settings);
    CHECK(pool.numbers().empty());
}

TEST_CASE("NumberPool: a total that faded out or was evicted takes no Hit, nor does an individual or a Tick's number")
{
    const PoolSettings settings;

    NumberPool faded(1);
    faded.spawn(totalAhead(1, 5.0f), settings);
    faded.advance(1.6f, settings);
    CHECK_FALSE(faded.addToTotal(totalHit(1, 5.0f), settings));

    NumberPool evicted(1);
    const PoolSettings onePerTarget{ .maxPerTarget = 1 };
    evicted.spawn(totalAhead(1, 5.0f), onePerTarget);
    evicted.spawn(ahead(1), onePerTarget);
    CHECK_FALSE(evicted.addToTotal(totalHit(1, 5.0f), onePerTarget));

    NumberPool others(1);
    others.spawn(ahead(1), settings);
    auto tick = ahead(1);
    tick.content.tick = true;
    others.spawn(tick, settings);
    CHECK_FALSE(others.addToTotal(totalHit(1, 5.0f), settings));

    // another Target's total
    others.spawn(totalAhead(2, 5.0f), settings);
    CHECK_FALSE(others.addToTotal(totalHit(1, 5.0f), settings));
    CHECK(others.addToTotal(totalHit(2, 5.0f), settings));
}

TEST_CASE("NumberPool: a total bumps its size as a Hit adds to it, back to 1 over the bump time")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(totalAhead(1, 5.0f), settings);
    CHECK_THAT(numberBump(pool.numbers()[0]), WithinAbs(1.0, 1e-6));

    pool.advance(0.5f, settings);
    pool.addToTotal(totalHit(1, 5.0f), settings);
    CHECK_THAT(numberBump(pool.numbers()[0]), WithinAbs(look::BUMP_SCALE, 1e-6));

    pool.advance(look::BUMP_TIME / 2.0f, settings);
    CHECK_THAT(numberBump(pool.numbers()[0]), WithinAbs(1.0f + (look::BUMP_SCALE - 1.0f) / 2.0f, 1e-5));

    pool.advance(look::BUMP_TIME, settings);
    CHECK_THAT(numberBump(pool.numbers()[0]), WithinAbs(1.0, 1e-6));
}

namespace
{
    // a total of Target 1 at (0, 700, 0) that follows the Target's position, (0, 700, -50) at spawn
    SpawnRequest following(const bool head = false)
    {
        auto request = totalAhead(1, 5.0f);
        request.follow = Follow{ .offset = head ? Vec3{} : Vec3{ 0.0f, 0.0f, 50.0f }, .handle = 7, .head = head };
        return request;
    }
}

TEST_CASE("NumberPool: a following total moves with the point it follows, lifted toward the HMD")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(following(), settings);
    pool.spawn(ahead(2), settings);
    const auto fixedBefore = pool.numbers()[1].origin;

    Follow seen;
    pool.follow(
        [&](const Follow& follow) -> std::optional<Vec3> {
            seen = follow;
            return Vec3{ 100.0f, 700.0f, -50.0f };
        },
        {},
        settings);
    CHECK(seen.handle == 7);
    const auto& total = pool.numbers()[0];
    const auto expected = liftedPoint({ 100.0f, 700.0f, 0.0f }, {}, settings);
    CHECK_THAT((total.origin - expected).length(), WithinAbs(0.0, 1e-4));
    // a number with no follow stays where it spawned
    CHECK_THAT((pool.numbers()[1].origin - fixedBefore).length(), WithinAbs(0.0, 1e-6));

    // a Target that can't be found leaves its total where it was
    pool.follow(
        [](const Follow&) {
            return std::optional<Vec3>{};
        },
        {},
        settings);
    CHECK_THAT((pool.numbers()[0].origin - expected).length(), WithinAbs(0.0, 1e-4));
}

TEST_CASE("NumberPool: a Hit far from its following total jumps the total to the impact, a near one leaves it")
{
    NumberPool pool(1);
    // fAccumulatedMoveTime 0: a jump
    const PoolSettings settings{ .moveTime = 0.0f };
    pool.spawn(following(), settings);
    const Vec3 reference{ 0.0f, 700.0f, -50.0f };
    const float jump = settings.moveDistanceCm * look::UNITS_PER_CM;

    // within the jump distance of where it is (0, 700, 0): it stays
    const auto before = pool.numbers()[0].origin;
    pool.addToTotal(totalHit(1, 5.0f), settings, Relocation{ .position = { jump - 1.0f, 700.0f, 0.0f }, .reference = reference, .hmd = {} });
    CHECK_THAT((pool.numbers()[0].origin - before).length(), WithinAbs(0.0, 1e-6));

    // beyond it: the total jumps to the impact and follows from there
    const Vec3 impact{ 0.0f, 700.0f, -50.0f - jump - 1.0f };
    pool.addToTotal(totalHit(1, 5.0f), settings, Relocation{ .position = impact, .reference = reference, .hmd = {} });
    const auto& total = pool.numbers()[0];
    CHECK_THAT((total.origin - liftedPoint(impact, {}, settings)).length(), WithinAbs(0.0, 1e-4));
    CHECK_THAT((total.follow->offset - (impact - reference)).length(), WithinAbs(0.0, 1e-4));
    CHECK(total.hits == 3);
}

TEST_CASE("NumberPool: a total following the head point never jumps on a Hit without a landing")
{
    NumberPool pool(1);
    const PoolSettings settings;
    pool.spawn(following(true), settings);
    const auto before = pool.numbers()[0].origin;
    pool.addToTotal(totalHit(1, 5.0f), settings);
    CHECK_THAT((pool.numbers()[0].origin - before).length(), WithinAbs(0.0, 1e-6));
}

TEST_CASE("NumberPool: with fAccumulatedMoveTime a far Hit slides the total to the impact from where it is, eased out")
{
    NumberPool pool(1);
    const PoolSettings settings{ .moveDistanceCm = 50.0f, .moveTime = 0.2f };
    pool.spawn(following(), settings);
    const Vec3 reference{ 0.0f, 700.0f, -50.0f };
    const Vec3 impact{ 0.0f, 700.0f, -150.0f };

    pool.addToTotal(totalHit(1, 5.0f), settings, Relocation{ .position = impact, .reference = reference, .hmd = {} });
    const auto at = [&] {
        return reference + followOffset(pool.numbers()[0], settings);
    };
    // it starts from where it was: (0, 700, 0)
    CHECK_THAT((at() - Vec3{ 0.0f, 700.0f, 0.0f }).length(), WithinAbs(0.0, 1e-4));

    // half the time: 1 - 0.5^2 = 75% of the way down the 150 units
    pool.advance(0.1f, settings);
    CHECK_THAT(at().z, WithinAbs(-112.5, 1e-3));

    pool.advance(0.1f, settings);
    CHECK_THAT((at() - impact).length(), WithinAbs(0.0, 1e-3));

    // follow() puts it there, lifted toward the HMD
    pool.follow(
        [&](const Follow&) {
            return std::optional<Vec3>{ reference };
        },
        {},
        settings);
    CHECK_THAT((pool.numbers()[0].origin - liftedPoint(impact, {}, settings)).length(), WithinAbs(0.0, 1e-3));
}

TEST_CASE("NumberPool: fAccumulatedMoveCm sets how far a Hit must land to move the total")
{
    NumberPool pool(1);
    const PoolSettings settings{ .moveDistanceCm = 200.0f };
    pool.spawn(following(), settings);
    const auto before = pool.numbers()[0].origin;
    // 100 units is under 200 cm (140 units): it stays
    pool.addToTotal(totalHit(1, 5.0f), settings, Relocation{ .position = { 0.0f, 700.0f, -100.0f }, .reference = { 0.0f, 700.0f, -50.0f }, .hmd = {} });
    CHECK_THAT((pool.numbers()[0].origin - before).length(), WithinAbs(0.0, 1e-6));
}
