#pragma once

#include "Config.h"
#include "numbers/HitAggregation.h"

namespace floating_damage
{
    /**
     * Which rule placed a spawn point, for the devbench state: the impact; the torso's COM bone or its world bound's center;
     * a head bone, the skeleton's highest bone or the top of the world bound; or the Target's position while it has no 3D.
     */
    enum class PointRule : std::uint8_t
    {
        Impact,
        ComBone,
        BoundCenter,
        HeadBone,
        TopBone,
        BoundTop,
        Position
    };

    /**
     * A spawn point before the pool's lift toward the HMD, with the rule that placed it and, for a bone, the bone's name
     * (copied: the node may be gone by the time the devbench state reads it).
     */
    struct SpawnPoint
    {
        RE::NiPoint3 at;
        PointRule rule = PointRule::Position;
        std::string bone;
    };

    SpawnPoint torsoPoint(const RE::Actor& target);
    SpawnPoint headPoint(const RE::Actor& target);
    SpawnPoint hitSpawnPoint(const RE::Actor& target, const HitNumber& number, NumberAnchor anchor);
    SpawnPoint streamSpawnPoint(const RE::Actor& target, NumberAnchor anchor);
    bool withinDistance(const RE::NiPoint3& point, const RE::NiPoint3& hmd, float maxMeters);
    const char* pointRuleName(PointRule rule);
}
