#pragma once

#include <optional>
#include <string>
#include <string_view>

// What a Damage Number's Tag and Blocked Damage say, and where they go beside it. Plain std, unit tested in tests/render/;
// the renderer (src/render/NumberRenderer) measures the number's text and draws each label where this puts it.
namespace floating_damage
{
    // the look constants the spec keeps in code ("Constants in code"); NumberPool.h holds the number's own
    namespace look
    {
        // a capital letter's world height per unit of distance and of size, as the framework sizes a billboard
        constexpr float CAPITAL_HEIGHT_PER_DISTANCE = 0.0056f;
        // a Tag's size as a share of its number's, and how far its center sits below the number's, in the number's capital
        // height
        constexpr float TAG_SCALE = 0.55f;
        constexpr float TAG_DROP = 1.15f;
        // Blocked Damage's size as a share of its number's; the gap from the number's right edge to its own left edge and how
        // far its center sits below the number's, in the number's capital height; and its share of the number's alpha
        constexpr float BLOCKED_SCALE = 0.6f;
        constexpr float BLOCKED_GAP = 0.3f;
        constexpr float BLOCKED_DROP = 0.25f;
        constexpr float BLOCKED_ALPHA = 0.9f;
    }

    /**
     * Which Tags the config shows: bTagCritSneak and bTagBodyPart.
     */
    struct TagSettings
    {
        bool critSneak = false;
        bool bodyPart = false;
    };

    /**
     * Where a label's text goes, in world units from its number's center along the plane facing the HMD: the anchor
     * addOrientedText takes (the top of the label's capitals, at its horizontal center for a centered label and at its
     * left edge for a left-aligned one), and the label's capital height.
     */
    struct LabelLayout
    {
        float right = 0.0f;
        float up = 0.0f;
        float capitalHeight = 0.0f;
    };

    float capitalHeight(float distance, float size);
    LabelLayout tagLayout(float numberCapital);
    LabelLayout blockedLayout(float numberCapital, float numberWidth);
    std::optional<int> shownBlocked(float blocked);
    std::string tagText(const TagSettings& settings, bool crit, bool sneak, std::string_view bodyPart);
}
