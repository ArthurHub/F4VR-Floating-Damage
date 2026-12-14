#pragma once

#include "numbers/HitAggregation.h"

namespace floating_damage
{
    RE::NiPoint3 torsoPoint(const RE::Actor& target);
    RE::NiPoint3 hitSpawnPoint(const RE::Actor& target, const HitNumber& number);
    bool withinDistance(const RE::NiPoint3& point, const RE::NiPoint3& hmd, float maxMeters);
}
