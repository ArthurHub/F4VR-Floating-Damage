#include "LabelLayout.h"

#include <cmath>

namespace floating_damage
{
    /**
     * The world height of a capital letter at a distance from the HMD and a size: a constant angular size, as the framework
     * sizes a billboard.
     */
    float capitalHeight(const float distance, const float size)
    {
        return distance * look::CAPITAL_HEIGHT_PER_DISTANCE * size;
    }

    /**
     * A Tag: 0.55x its number's size, centered under it, its center 1.15 of the number's capital height below the number's.
     * The anchor is the top of the Tag's capitals, half the Tag's capital height above that center.
     */
    LabelLayout tagLayout(const float numberCapital)
    {
        const float capital = numberCapital * look::TAG_SCALE;
        return { .right = 0.0f, .up = -numberCapital * look::TAG_DROP + capital / 2.0f, .capitalHeight = capital };
    }

    /**
     * Blocked Damage: 0.6x its number's size, its left edge 0.3 of the number's capital height right of the number's right
     * edge (half the number's measured width from its center), its center 0.25 of that height below the number's.
     */
    LabelLayout blockedLayout(const float numberCapital, const float numberWidth)
    {
        const float capital = numberCapital * look::BLOCKED_SCALE;
        return { .right = numberWidth / 2.0f + numberCapital * look::BLOCKED_GAP, .up = -numberCapital * look::BLOCKED_DROP + capital / 2.0f, .capitalHeight = capital };
    }

    /**
     * The Blocked Damage shown for an amount: rounded, or none below 1.
     */
    std::optional<int> shownBlocked(const float blocked)
    {
        if (!(blocked >= 1.0f)) {
            return std::nullopt;
        }
        return static_cast<int>(std::lround(blocked));
    }

    /**
     * The Tag line under a number, one line: CRIT or SNEAK (a crit wins) with bTagCritSneak, then the body part with
     * bTagBodyPart, a space between; empty for none.
     */
    std::string tagText(const TagSettings& settings, const bool crit, const bool sneak, const std::string_view bodyPart)
    {
        std::string text;
        if (settings.critSneak && (crit || sneak)) {
            text = crit ? "CRIT" : "SNEAK";
        }
        if (settings.bodyPart && !bodyPart.empty()) {
            if (!text.empty()) {
                text += ' ';
            }
            text += bodyPart;
        }
        return text;
    }
}
