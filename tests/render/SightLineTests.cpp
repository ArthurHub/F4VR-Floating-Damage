#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "render/SightLine.h"

// Walking a sight line through what its rays hit: src/render/SightLine.cpp. A fake world is a list of hits along a
// 1000-unit line; a cast from a start returns the first hit at or past it.

using namespace floating_damage;

namespace
{
    constexpr float LINE = 1000.0f;

    /**
     * A world of hits along the line, sorted by distance, and the starts it was cast from.
     */
    struct FakeWorld
    {
        std::vector<RayHit> hits;
        std::vector<float> starts;

        SightResult trace(const float length = LINE)
        {
            return traceSight(length, [this](const float start) -> std::optional<RayHit> {
                starts.push_back(start);
                for (const auto& hit : hits) {
                    if (hit.distance >= start) {
                        return hit;
                    }
                }
                return std::nullopt;
            });
        }
    };

    /**
     * Checks the starts a trace cast from, each within float rounding of the one expected.
     */
    void checkStarts(const std::vector<float>& starts, const std::vector<float>& expected)
    {
        REQUIRE(starts.size() == expected.size());
        for (std::size_t i = 0; i < starts.size(); ++i) {
            CHECK(starts[i] == Catch::Approx(expected[i]));
        }
    }
}

TEST_CASE("an empty line is clear in one cast")
{
    FakeWorld world;
    const auto result = world.trace();
    CHECK(result.clear);
    CHECK(result.casts == 1);
    checkStarts(world.starts, { 0.0f });
}

TEST_CASE("cover on the line hides its end")
{
    FakeWorld world{ .hits = { { 400.0f, SightHit::Cover } } };
    const auto result = world.trace();
    CHECK_FALSE(result.clear);
    CHECK(result.coverAt == Catch::Approx(400.0f));
    CHECK(result.casts == 1);
}

TEST_CASE("a hit at the end, or within the margin of it, is the end")
{
    FakeWorld atEnd{ .hits = { { LINE, SightHit::Cover } } };
    CHECK(atEnd.trace().clear);

    FakeWorld nearEnd{ .hits = { { LINE - SIGHT_END_MARGIN, SightHit::Cover } } };
    CHECK(nearEnd.trace().clear);

    FakeWorld beforeMargin{ .hits = { { LINE - SIGHT_END_MARGIN - 1.0f, SightHit::Cover } } };
    CHECK_FALSE(beforeMargin.trace().clear);
}

TEST_CASE("bodies and see-through layers are stepped over")
{
    // the player's own body at the start, glass, then a companion
    FakeWorld world{ .hits = { { 5.0f, SightHit::Body }, { 300.0f, SightHit::SeeThrough }, { 600.0f, SightHit::Body } } };
    const auto result = world.trace();
    CHECK(result.clear);
    CHECK(result.casts == 4);
    checkStarts(world.starts, { 0.0f, 5.0f + SIGHT_STEP, 300.0f + SIGHT_STEP, 600.0f + SIGHT_STEP });
}

TEST_CASE("cover behind a body still hides the end")
{
    FakeWorld world{ .hits = { { 5.0f, SightHit::Body }, { 500.0f, SightHit::Cover } } };
    const auto result = world.trace();
    CHECK_FALSE(result.clear);
    CHECK(result.coverAt == Catch::Approx(500.0f));
    CHECK(result.casts == 2);
}

TEST_CASE("a body at the end, the Target's own, leaves the line clear")
{
    FakeWorld world{ .hits = { { LINE - 40.0f, SightHit::Body } } };
    CHECK(world.trace().clear);
}

TEST_CASE("a line that runs out of casts is clear")
{
    FakeWorld world;
    for (int i = 0; i < MAX_SIGHT_CASTS; ++i) {
        world.hits.push_back({ 100.0f * static_cast<float>(i + 1), SightHit::SeeThrough });
    }
    world.hits.push_back({ 900.0f, SightHit::Cover });
    const auto result = world.trace();
    CHECK(result.clear);
    CHECK(result.casts == MAX_SIGHT_CASTS);
}

TEST_CASE("a line no longer than the margin needs no cast")
{
    FakeWorld world{ .hits = { { 1.0f, SightHit::Cover } } };
    const auto result = world.trace(SIGHT_END_MARGIN);
    CHECK(result.clear);
    CHECK(result.casts == 0);
}

TEST_CASE("a hit reported behind its start does not walk the line backward")
{
    // the second cast reports a hit at 30, behind its start
    FakeWorld world;
    const auto result = traceSight(LINE, [&world](const float start) -> std::optional<RayHit> {
        world.starts.push_back(start);
        switch (world.starts.size()) {
        case 1:
            return RayHit{ 50.0f, SightHit::Body };
        case 2:
            return RayHit{ 30.0f, SightHit::Body };
        default:
            return std::nullopt;
        }
    });
    CHECK(result.clear);
    CHECK(world.starts == std::vector{ 0.0f, 50.0f + SIGHT_STEP, 50.0f + 2.0f * SIGHT_STEP });
}
