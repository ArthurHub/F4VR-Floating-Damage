#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "numbers/TickStreams.h"

// From Tick records to Damage Numbers: src/numbers/TickStreams.cpp. Frames are 0.125 s and amounts multiples of 1/16, so
// the game time and the sums are exact in a float.

using namespace floating_damage;
using Catch::Matchers::WithinAbs;

namespace
{
    constexpr std::uint32_t RAIDER = 0xFF001234;
    constexpr std::uint32_t OTHER_RAIDER = 0xFF001235;
    constexpr std::uint32_t PLAYER = 0x14;
    constexpr std::uint32_t SETTLER = 0xFF000500;
    constexpr float FRAME = 0.125f;

    // the defaults: 1 s interval, 0.25 s idle, every Source shown
    const TickSettings EVERYONE{ .sources = ShownSources::Everyone };

    // a Tick of the player's on a healthy raider
    DamageRecord tick(const float amount, const float healthBefore = 100.0f, const std::uint32_t target = RAIDER, const std::uint32_t source = PLAYER,
        const SourceClass sourceClass = SourceClass::Player)
    {
        return { .kind = RecordKind::Tick, .target = target, .source = source, .sourceClass = sourceClass, .amount = amount, .healthBefore = healthBefore };
    }

    /**
     * Runs one frame of a Tick of amount on the raider (none when amount is 0) and returns its numbers' values.
     */
    std::vector<int> frame(TickStreams& streams, const float amount, const TickSettings& settings = EVERYONE, TickCounts* counts = nullptr)
    {
        std::vector<DamageRecord> records;
        if (amount > 0.0f) {
            records.push_back(tick(amount));
        }
        std::vector<int> values;
        for (const auto& number : streams.update(records, FRAME, settings, counts)) {
            values.push_back(number.value);
        }
        return values;
    }

    /**
     * Runs frames of a Tick of amount each and returns every value shown, in order.
     */
    std::vector<int> frames(TickStreams& streams, const int count, const float amount, const TickSettings& settings = EVERYONE, TickCounts* counts = nullptr)
    {
        std::vector<int> values;
        for (int i = 0; i < count; ++i) {
            const auto shown = frame(streams, amount, settings, counts);
            values.insert(values.end(), shown.begin(), shown.end());
        }
        return values;
    }
}

TEST_CASE("TickStreams: each interval shows the whole points and carries the fraction")
{
    TickStreams streams;
    TickCounts counts;
    // 5/16 a frame: 2.5 by the first number, 1 s after the first Tick, which shows 2 and carries 0.5
    CHECK(frames(streams, 8, 0.3125f, EVERYONE, &counts).empty());
    CHECK(frame(streams, 0.3125f, EVERYONE, &counts) == std::vector{ 2 });
    REQUIRE(streams.streams().size() == 1);
    CHECK_THAT(streams.streams()[0].gathered, WithinAbs(0.5f + 0.3125f, 1e-6));
    // the next interval: 0.5 carried and 8 more Ticks make 3.0
    CHECK(frames(streams, 7, 0.3125f, EVERYONE, &counts).empty());
    CHECK(frame(streams, 0.3125f, EVERYONE, &counts) == std::vector{ 3 });
    // the Ticks stop: 0.25 s later the stream ends, its 0.3125 below 1 dropped
    CHECK(frames(streams, 2, 0.0f, EVERYONE, &counts).empty());
    CHECK(streams.streams().empty());
    CHECK(counts.records == 17);
    CHECK(counts.shown == 2);
    CHECK(counts.belowOne == 1);
}

TEST_CASE("TickStreams: an interval that gathers less than 1 shows nothing and keeps gathering")
{
    TickStreams streams;
    // 1/16 a frame: 0.5 in the first interval, 1.0 by the end of the second
    CHECK(frames(streams, 9, 0.0625f).empty());
    REQUIRE(streams.streams().size() == 1);
    CHECK_THAT(streams.streams()[0].untilNext, WithinAbs(1.0f, 1e-6));
    CHECK(frames(streams, 7, 0.0625f).empty());
    CHECK(frame(streams, 0.0625f) == std::vector{ 1 });
}

TEST_CASE("TickStreams: a stream idle for fDotIdle shows its rest rounded to the nearest")
{
    TickStreams streams;
    // 4 x 0.75 + 4 x 0.0625 = 3.25 by the first number: 3 shown, 0.25 carried
    CHECK(frames(streams, 4, 0.75f).empty());
    CHECK(frames(streams, 4, 0.0625f).empty());
    CHECK(frame(streams, 0.75f) == std::vector{ 3 });
    // 0.25 + 0.75 + 0.75 = 1.75 gathered, then no Tick for 0.25 s: 2
    CHECK(frame(streams, 0.75f).empty());
    CHECK(frame(streams, 0.0f).empty());
    CHECK(frame(streams, 0.0f) == std::vector{ 2 });
    CHECK(streams.streams().empty());
}

TEST_CASE("TickStreams: a burn shorter than one interval shows its total when it ends")
{
    TickStreams streams;
    TickCounts counts;
    // 4 x 0.375 = 1.5 rounds to 2
    CHECK(frames(streams, 4, 0.375f, EVERYONE, &counts).empty());
    CHECK(frame(streams, 0.0f, EVERYONE, &counts).empty());
    CHECK(frame(streams, 0.0f, EVERYONE, &counts) == std::vector{ 2 });
    // 3 x 0.125 = 0.375 rounds to 0: nothing
    CHECK(frames(streams, 3, 0.125f, EVERYONE, &counts).empty());
    CHECK(frames(streams, 2, 0.0f, EVERYONE, &counts).empty());
    CHECK(streams.streams().empty());
    CHECK(counts.shown == 1);
    CHECK(counts.belowOne == 1);
}

TEST_CASE("TickStreams: the killing Tick shows what gathered at once, at least 1, and ends the Target's streams")
{
    TickStreams streams;
    TickCounts counts;
    // the player's stream gathers 0.25; a settler's on the same raider 1.5
    const std::vector<DamageRecord> first{ tick(0.25f), tick(1.5f, 100.0f, RAIDER, SETTLER, SourceClass::Other), tick(0.5f, 100.0f, OTHER_RAIDER) };
    CHECK(streams.update(first, FRAME, EVERYONE, &counts).empty());
    // the player's next Tick takes the last 0.125 of health; the other raider's stream ticks on
    const std::vector<DamageRecord> killing{ tick(0.125f, 0.125f), tick(0.5f, 100.0f, OTHER_RAIDER) };
    const auto numbers = streams.update(killing, FRAME, EVERYONE, &counts);
    REQUIRE(numbers.size() == 2);
    CHECK(numbers[0].value == 1);
    CHECK(numbers[0].fatal);
    CHECK(numbers[0].source == PLAYER);
    CHECK_THAT(numbers[0].amount, WithinAbs(0.375f, 1e-6));
    CHECK(numbers[0].ticks == 2);
    // the settler's 1.5 shows at once too, rounded
    CHECK(numbers[1].value == 2);
    CHECK_FALSE(numbers[1].fatal);
    CHECK(numbers[1].source == SETTLER);
    // only the other raider's stream is left, and later Ticks on the corpse show nothing
    REQUIRE(streams.streams().size() == 1);
    CHECK(streams.streams()[0].target == OTHER_RAIDER);
    const std::vector<DamageRecord> corpse{ tick(0.5f, -0.25f), tick(0.5f, 0.0f) };
    CHECK(streams.update(corpse, FRAME, EVERYONE, &counts).empty());
    CHECK(counts.deadBefore == 2);
    CHECK(streams.streams().size() == 1);
}

TEST_CASE("TickStreams: a big killing Tick shows its gathered amount rounded")
{
    TickStreams streams;
    const std::vector<DamageRecord> records{ tick(2.0f), tick(5.5f, 4.0f) };
    const auto numbers = streams.update(records, FRAME, EVERYONE);
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].value == 8);
    CHECK(numbers[0].fatal);
}

TEST_CASE("TickStreams: streams are keyed by Target and Source")
{
    TickStreams streams;
    const std::vector<DamageRecord> records{ tick(0.5f),
        tick(0.5f),
        tick(0.5f, 100.0f, RAIDER, SETTLER, SourceClass::Other),
        tick(0.5f, 100.0f, OTHER_RAIDER),
        tick(0.5f, 100.0f, RAIDER, 0, SourceClass::None) };
    streams.update(records, FRAME, EVERYONE);
    REQUIRE(streams.streams().size() == 4);
    CHECK_THAT(streams.streams()[0].gathered, WithinAbs(1.0f, 1e-6));
    CHECK(streams.streams()[0].ticks == 2);
    // the raider unloads: its streams go, silently
    streams.dropTarget(RAIDER);
    REQUIRE(streams.streams().size() == 1);
    CHECK(streams.streams()[0].target == OTHER_RAIDER);
    streams.clear();
    CHECK(streams.streams().empty());
}

TEST_CASE("TickStreams: sSources filters Ticks, a Source-less one shows only under everyone")
{
    const auto shownStreams = [](const ShownSources shown, const SourceClass sourceClass) {
        TickStreams streams;
        const std::vector<DamageRecord> records{ tick(0.5f, 100.0f, RAIDER, sourceClass == SourceClass::None ? 0 : 0x500, sourceClass) };
        streams.update(records, FRAME, { .sources = shown });
        return streams.streams().size();
    };
    CHECK(shownStreams(ShownSources::Player, SourceClass::Player) == 1);
    CHECK(shownStreams(ShownSources::Player, SourceClass::Ally) == 0);
    CHECK(shownStreams(ShownSources::Allies, SourceClass::Ally) == 1);
    CHECK(shownStreams(ShownSources::Allies, SourceClass::Other) == 0);
    CHECK(shownStreams(ShownSources::Allies, SourceClass::None) == 0);
    CHECK(shownStreams(ShownSources::Everyone, SourceClass::Other) == 1);
    CHECK(shownStreams(ShownSources::Everyone, SourceClass::None) == 1);

    // a stream whose Source class stops showing is dropped
    TickStreams streams;
    const std::vector<DamageRecord> records{ tick(1.5f, 100.0f, RAIDER, SETTLER, SourceClass::Other) };
    streams.update(records, FRAME, EVERYONE);
    CHECK(streams.update({}, FRAME, { .sources = ShownSources::Player }).empty());
    CHECK(streams.streams().empty());
}

TEST_CASE("TickStreams: bDamageOverTime or bEnabled off drops every stream and Tick, Hits are skipped")
{
    TickStreams streams;
    TickCounts counts;
    std::vector<DamageRecord> records{ tick(1.5f) };
    streams.update(records, FRAME, EVERYONE, &counts);
    REQUIRE(streams.streams().size() == 1);
    CHECK(streams.update(records, FRAME, { .damageOverTime = false, .sources = ShownSources::Everyone }, &counts).empty());
    CHECK(streams.streams().empty());
    CHECK(streams.update(records, FRAME, { .enabled = false, .sources = ShownSources::Everyone }, &counts).empty());
    CHECK(counts.records == 3);
    CHECK(counts.disabled == 2);

    // a Hit record is not a Tick
    auto hit = tick(5.0f);
    hit.kind = RecordKind::Hit;
    records = { hit };
    streams.update(records, FRAME, EVERYONE, &counts);
    CHECK(streams.streams().empty());
    CHECK(counts.records == 3);
}

TEST_CASE("TickStreams: a frame longer than the interval shows once and starts the next interval whole")
{
    TickStreams streams;
    const std::vector<DamageRecord> records{ tick(4.5f) };
    streams.update(records, FRAME, EVERYONE);
    const auto numbers = streams.update(records, 3.0f, { .sources = ShownSources::Everyone, .idle = 5.0f });
    REQUIRE(numbers.size() == 1);
    CHECK(numbers[0].value == 4);
    REQUIRE(streams.streams().size() == 1);
    CHECK_THAT(streams.streams()[0].untilNext, WithinAbs(1.0f, 1e-6));
}
