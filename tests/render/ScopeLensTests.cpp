#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "render/ScopeLens.h"

// Mapping a world point onto the scope's lens: src/render/ScopeLens.cpp. The fake scope camera sits at the origin looking
// along +y (up +z, right +x) with the Medium Scope's frustum; its lens is a disc of radius 8 centered 12 units ahead and 10
// up, facing back, image right along +x and up along +z.

using namespace floating_damage;
using Catch::Approx;

namespace
{
    constexpr float HALF_WIDTH = 0.122f;
    constexpr float HALF_HEIGHT = 0.13f;
    constexpr float RADIUS = 8.0f;

    ScopeView mediumScope()
    {
        return { .cameraPosition = { 0.0f, 0.0f, 0.0f },
            .cameraForward = { 0.0f, 1.0f, 0.0f },
            .cameraRight = { 1.0f, 0.0f, 0.0f },
            .cameraUp = { 0.0f, 0.0f, 1.0f },
            .left = -HALF_WIDTH,
            .right = HALF_WIDTH,
            .top = HALF_HEIGHT,
            .bottom = -HALF_HEIGHT,
            .lensCenter = { 0.0f, 12.0f, 10.0f },
            .lensRight = { 1.0f, 0.0f, 0.0f },
            .lensUp = { 0.0f, 0.0f, 1.0f },
            .lensRadius = RADIUS };
    }
}

TEST_CASE("a point on the scope's axis maps to the lens's center")
{
    const auto point = mapToLens(mediumScope(), { 0.0f, 500.0f, 0.0f });
    REQUIRE(point);
    CHECK(point->x == Approx(0.0f).margin(1e-6));
    CHECK(point->y == Approx(0.0f).margin(1e-6));
    CHECK(point->at.x == Approx(0.0f).margin(1e-5));
    CHECK(point->at.y == Approx(12.0f));
    CHECK(point->at.z == Approx(10.0f));
}

TEST_CASE("a point off the axis maps by its tangent over the frustum's, on each axis apart")
{
    // right at half the frustum's half width, down at a quarter of its half height, 1000 units out
    const auto point = mapToLens(mediumScope(), { 1000.0f * HALF_WIDTH * 0.5f, 1000.0f, -1000.0f * HALF_HEIGHT * 0.25f });
    REQUIRE(point);
    CHECK(point->x == Approx(0.5f));
    CHECK(point->y == Approx(-0.25f));
    CHECK(point->at.x == Approx(0.5f * RADIUS));
    CHECK(point->at.z == Approx(10.0f - 0.25f * RADIUS));
}

TEST_CASE("a point's place on the lens doesn't depend on its distance along its direction")
{
    const auto near = mapToLens(mediumScope(), { 10.0f, 200.0f, 5.0f });
    const auto far = mapToLens(mediumScope(), { 50.0f, 1000.0f, 25.0f });
    REQUIRE(near);
    REQUIRE(far);
    CHECK(near->x == Approx(far->x));
    CHECK(near->y == Approx(far->y));
}

TEST_CASE("an asymmetric frustum's center maps to the lens's center")
{
    auto view = mediumScope();
    view.left = -0.1f;
    view.right = 0.2f;
    const auto point = mapToLens(view, { 0.05f * 400.0f, 400.0f, 0.0f });
    REQUIRE(point);
    CHECK(point->x == Approx(0.0f).margin(1e-6));
}

TEST_CASE("the camera's own axes are used, not the world's")
{
    // turned to look along +x: right is -y, up stays +z
    auto view = mediumScope();
    view.cameraForward = { 1.0f, 0.0f, 0.0f };
    view.cameraRight = { 0.0f, -1.0f, 0.0f };
    const auto point = mapToLens(view, { 1000.0f, -1000.0f * HALF_WIDTH * 0.5f, 0.0f });
    REQUIRE(point);
    CHECK(point->x == Approx(0.5f));
    CHECK(point->y == Approx(0.0f).margin(1e-6));
}

TEST_CASE("a point the lens's disc doesn't show is nowhere")
{
    const auto view = mediumScope();
    SECTION("beyond the radius on one axis")
    {
        CHECK_FALSE(mapToLens(view, { 1000.0f * HALF_WIDTH * 1.1f, 1000.0f, 0.0f }));
    }
    SECTION("in a corner of the image, inside the frustum but outside the disc")
    {
        CHECK_FALSE(mapToLens(view, { 1000.0f * HALF_WIDTH * 0.8f, 1000.0f, 1000.0f * HALF_HEIGHT * 0.8f }));
    }
    SECTION("just inside the edge")
    {
        CHECK(mapToLens(view, { 1000.0f * HALF_WIDTH * 0.99f, 1000.0f, 0.0f }));
    }
}

TEST_CASE("a point behind the scope camera, or at it, is nowhere")
{
    const auto view = mediumScope();
    CHECK_FALSE(mapToLens(view, { 0.0f, -500.0f, 0.0f }));
    CHECK_FALSE(mapToLens(view, { 0.0f, 0.0f, 0.0f }));
}

TEST_CASE("a view that cannot map maps nothing")
{
    auto view = mediumScope();
    SECTION("no lens")
    {
        view.lensRadius = 0.0f;
    }
    SECTION("a flat frustum")
    {
        view.top = view.bottom;
    }
    SECTION("NaN in a position")
    {
        view.cameraPosition.x = std::numeric_limits<float>::quiet_NaN();
    }
    SECTION("a disc that shows none of the image")
    {
        view.imageShare = 0.0f;
    }
    CHECK_FALSE(validScopeView(view));
    CHECK_FALSE(mapToLens(view, { 0.0f, 500.0f, 0.0f }));
}

TEST_CASE("a world size takes the share of the lens's radius its tangent takes of the frustum's half height")
{
    // a world height of 1 at 100 units spans 0.01 in tangent: 0.01 / HALF_HEIGHT of the lens's radius
    const auto view = mediumScope();
    const auto top = mapToLens(view, { 0.0f, 100.0f, 0.5f });
    const auto bottom = mapToLens(view, { 0.0f, 100.0f, -0.5f });
    REQUIRE(top);
    REQUIRE(bottom);
    const float onLens = top->at.z - bottom->at.z;
    CHECK(onLens == Approx(1.0f / 100.0f / HALF_HEIGHT * RADIUS));
}

TEST_CASE("a disc that shows part of the image places a point further out, and hides one past what it shows")
{
    // the vanilla disc shows 0.9154 of the image's half extent: a point at half of it sits at 0.5 / 0.9154 of the radius
    auto view = mediumScope();
    view.imageShare = 0.9154f;
    const auto point = mapToLens(view, { 1000.0f * HALF_WIDTH * 0.5f, 1000.0f, 0.0f });
    REQUIRE(point);
    CHECK(point->x == Approx(0.5f / 0.9154f));
    CHECK(point->at.x == Approx(0.5f / 0.9154f * RADIUS));
    CHECK_FALSE(mapToLens(view, { 1000.0f * HALF_WIDTH * 0.95f, 1000.0f, 0.0f }));
}

TEST_CASE("a square lens shows its corners, which a disc hides, and hides a point past its sides")
{
    // a point at 0.8 of the image's half width and height: beyond a disc's radius, within a square's sides
    auto view = mediumScope();
    const Vec3 corner{ 1000.0f * HALF_WIDTH * 0.8f, 1000.0f, 1000.0f * HALF_HEIGHT * 0.8f };
    CHECK_FALSE(mapToLens(view, corner));

    view.lensShape = LensShape::Square;
    view.imageShare = 0.9653f;
    const auto point = mapToLens(view, corner);
    REQUIRE(point);
    CHECK(point->x == Approx(0.8f / 0.9653f));
    CHECK(point->y == Approx(0.8f / 0.9653f));
    CHECK(point->at.x - view.lensCenter.x == Approx(0.8f / 0.9653f * RADIUS));
    CHECK(point->at.z - view.lensCenter.z == Approx(0.8f / 0.9653f * RADIUS));
    CHECK_FALSE(mapToLens(view, { 1000.0f * HALF_WIDTH * 0.98f, 1000.0f, 0.0f }));
    CHECK_FALSE(mapToLens(view, { 0.0f, 1000.0f, 1000.0f * HALF_HEIGHT * 0.98f }));
}
