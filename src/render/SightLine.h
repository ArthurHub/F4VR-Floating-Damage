#pragma once

#include <functional>
#include <optional>

// Whether a sight line is clear, walked along one ray through the bodies it may cross: the line of sight's logic, apart
// from the game's raycast. Plain std, unit tested in tests/render/; render/LineOfSight casts the rays.
namespace floating_damage
{
    /**
     * What a ray stopped on: cover that hides what lies behind it, something sight passes through (glass, an invisible
     * volume, a dropped or held weapon), or an actor's body, which never hides a Target.
     */
    enum class SightHit
    {
        Cover,
        SeeThrough,
        Body,
    };

    /**
     * Where a cast stopped, in game units from the sight line's start, and on what.
     */
    struct RayHit
    {
        float distance = 0.0f;
        SightHit kind = SightHit::Cover;
    };

    /**
     * A sight line's verdict, and what it took: the casts made, and where cover stopped it (0 when clear).
     */
    struct SightResult
    {
        bool clear = true;
        int casts = 0;
        float coverAt = 0.0f;
    };

    // casts from this far along the sight line to its end; nothing when the rest of the ray is clear
    using SightCast = std::function<std::optional<RayHit>(float start)>;

    // a hit this close to the end of the line is the end itself: a point on a Target's surface
    inline constexpr float SIGHT_END_MARGIN = 15.0f;
    // how far past a hit the next cast starts, and the casts one line may take
    inline constexpr float SIGHT_STEP = 2.0f;
    inline constexpr int MAX_SIGHT_CASTS = 6;

    SightResult traceSight(float length, const SightCast& cast);
}
