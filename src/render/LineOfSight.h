#pragma once

#include "render/SightLine.h"

namespace floating_damage
{
    // the ray's collision filter: the game's item-picker filter, which collides with world geometry and bodies, and not
    // with the invisible AI volumes a character controller's filter stops on
    inline constexpr std::uint32_t SIGHT_FILTER = 0x02420028;

    /**
     * What one sight test saw, for the devbench tool: its verdict and casts, the line's length, each cast's hit (its kind,
     * layer and distance), and whether there was no physics world to cast in (then the line is clear).
     */
    struct SightProbe
    {
        SightResult result;
        float length = 0.0f;
        std::vector<std::string> hits;
        bool noWorld = false;
    };

    bool hasLineOfSight(const RE::NiPoint3& from, const RE::NiPoint3& to, SightProbe* probe = nullptr, std::uint32_t filter = SIGHT_FILTER);
}
