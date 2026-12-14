#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "numbers/NumberPool.h"
#include "render/LabelLayout.h"

// What a Damage Number's Tag and Blocked Damage say and where they go: src/render/LabelLayout.cpp.

using namespace floating_damage;
using Catch::Matchers::WithinAbs;

namespace
{
    // a label's center below its number's, in the number's capital height: the anchor is the top of the label's capitals
    float centerUp(const LabelLayout& layout, const float numberCapital)
    {
        return (layout.up - layout.capitalHeight / 2.0f) / numberCapital;
    }
}

TEST_CASE("LabelLayout: a capital's height grows with the distance and the size")
{
    CHECK_THAT(capitalHeight(1000.0f, 1.0f), WithinAbs(5.6, 1e-4));
    CHECK_THAT(capitalHeight(1000.0f, 2.0f), WithinAbs(11.2, 1e-4));
    CHECK_THAT(capitalHeight(500.0f, 2.0f), WithinAbs(5.6, 1e-4));
}

TEST_CASE("LabelLayout: a Tag is 0.55x its number, centered 1.15 capitals below its center")
{
    const float numberCapital = 10.0f;
    const auto tag = tagLayout(numberCapital);

    CHECK_THAT(tag.capitalHeight, WithinAbs(5.5, 1e-4));
    CHECK_THAT(tag.right, WithinAbs(0.0, 1e-6));
    CHECK_THAT(centerUp(tag, numberCapital), WithinAbs(-1.15, 1e-5));
    // the top of its capitals, where the oriented text hangs from
    CHECK_THAT(tag.up, WithinAbs(-11.5 + 2.75, 1e-4));
}

TEST_CASE("LabelLayout: Blocked Damage is 0.6x its number, 0.3 capitals right of its right edge and 0.25 lower")
{
    const float numberCapital = 10.0f;
    const float numberWidth = 24.0f;
    const auto blocked = blockedLayout(numberCapital, numberWidth);

    CHECK_THAT(blocked.capitalHeight, WithinAbs(6.0, 1e-4));
    // its left edge: half the number's width, then the gap
    CHECK_THAT(blocked.right, WithinAbs(12.0 + 3.0, 1e-4));
    CHECK_THAT(centerUp(blocked, numberCapital), WithinAbs(-0.25, 1e-5));
}

TEST_CASE("LabelLayout: the labels keep their share of the number's size at any fTextScale, under a size of 1 too")
{
    const float distance = 700.0f;
    for (const float textScale : { 1.0f, 0.5f, 0.2f }) {
        const auto size = numberSize(25, false, PoolSettings{ .textScale = textScale });
        const float numberCapital = capitalHeight(distance, size);
        INFO("fTextScale " << textScale << ", number size " << size);

        CHECK_THAT(tagLayout(numberCapital).capitalHeight / capitalHeight(distance, 1.0f), WithinAbs(size * 0.55, 1e-4));
        CHECK_THAT(blockedLayout(numberCapital, 0.0f).capitalHeight / capitalHeight(distance, 1.0f), WithinAbs(size * 0.6, 1e-4));
    }
    // at 0.2 the number itself is well under a size of 1, where the framework's billboard would have stopped it
    CHECK(numberSize(25, false, PoolSettings{ .textScale = 0.2f }) < 1.0f);
}

TEST_CASE("LabelLayout: Blocked Damage shows rounded, and not below 1")
{
    CHECK_FALSE(shownBlocked(0.0f));
    CHECK_FALSE(shownBlocked(0.99f));
    CHECK_FALSE(shownBlocked(-3.0f));
    CHECK(shownBlocked(1.0f) == 1);
    CHECK(shownBlocked(1.776f) == 2);
    CHECK(shownBlocked(12.4f) == 12);
}

TEST_CASE("LabelLayout: the Tag line is CRIT or SNEAK, then the body part, as the config shows them")
{
    const TagSettings both{ .critSneak = true, .bodyPart = true };

    CHECK(tagText(both, true, false, "HEAD") == "CRIT HEAD");
    CHECK(tagText(both, false, true, "ARM") == "SNEAK ARM");
    // a crit wins over a sneak attack
    CHECK(tagText(both, true, true, "") == "CRIT");
    CHECK(tagText(both, false, false, "LEG") == "LEG");
    CHECK(tagText(both, false, false, "").empty());

    // each option alone
    CHECK(tagText({ .critSneak = true }, true, false, "HEAD") == "CRIT");
    CHECK(tagText({ .critSneak = false, .bodyPart = true }, true, false, "HEAD") == "HEAD");
    // by default CRIT and SNEAK show, the body part doesn't
    CHECK(tagText({}, true, true, "HEAD") == "CRIT");
    CHECK(tagText({}, false, false, "HEAD").empty());
}
