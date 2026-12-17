#pragma once

#include "core/game/RayCast.h"

namespace floating_damage
{
    game::RayResult castSight(const RE::NiPoint3& from, const RE::NiPoint3& to, std::vector<game::RayHit>* passed = nullptr,
        std::uint32_t filter = RE::CollisionLayers::ITEM_PICK_FILTER);
    bool hasLineOfSight(const RE::NiPoint3& from, const RE::NiPoint3& to);
}
