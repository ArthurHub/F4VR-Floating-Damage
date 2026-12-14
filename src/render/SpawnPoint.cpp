#include "SpawnPoint.h"

#include "render/NumberRenderer.h"

// Where a Damage Number spawns, on the game thread: the point before the pool's lift toward the HMD, and whether it is in
// range of the HMD.
namespace floating_damage
{
    namespace
    {
        // game units in a meter
        constexpr float UNITS_PER_METER = 70.0f;
        // a Target with no 3D bound: about the torso's height above its feet
        constexpr float TORSO_HEIGHT = 60.0f;
    }

    /**
     * The Target's torso: the center of its 3D world bound, or a torso's height above its position while it has no 3D.
     */
    RE::NiPoint3 torsoPoint(const RE::Actor& target)
    {
        if (const auto root = target.Get3D(); root && root->worldBound.fRadius > 0.0f) {
            return root->worldBound.center;
        }
        return target.data.location + RE::NiPoint3{ 0.0f, 0.0f, TORSO_HEIGHT };
    }

    /**
     * A Hit's spawn point: its impact, or for an explosion, which reports none, the Target's torso.
     */
    RE::NiPoint3 hitSpawnPoint(const RE::Actor& target, const HitNumber& number)
    {
        return number.hasImpact ? toNiPoint3(number.impact) : torsoPoint(target);
    }

    /**
     * Whether a spawn point is within fMaxDistance meters of the HMD.
     */
    bool withinDistance(const RE::NiPoint3& point, const RE::NiPoint3& hmd, const float maxMeters)
    {
        const float maxUnits = maxMeters * UNITS_PER_METER;
        return (point - hmd).SqrLength() <= maxUnits * maxUnits;
    }
}
