#include "SightLine.h"

#include <algorithm>

namespace floating_damage
{
    /**
     * Walks a sight line of the given length: each cast goes from just past the last hit to the end, and the line is
     * clear once a cast reaches the end, or stops within SIGHT_END_MARGIN of it, with no cover on the way. Bodies and
     * see-through layers are stepped over. A line that runs out of casts threads a stack of such things, not cover, so
     * it is clear.
     */
    SightResult traceSight(const float length, const SightCast& cast)
    {
        SightResult result;
        float start = 0.0f;
        while (result.casts < MAX_SIGHT_CASTS && start < length - SIGHT_END_MARGIN) {
            ++result.casts;
            const auto hit = cast(start);
            if (!hit || hit->distance >= length - SIGHT_END_MARGIN) {
                return result;
            }
            if (hit->kind == SightHit::Cover) {
                result.clear = false;
                result.coverAt = hit->distance;
                return result;
            }
            // never backward, should a cast report a hit behind its start
            start = std::max(start, hit->distance) + SIGHT_STEP;
        }
        return result;
    }
}
