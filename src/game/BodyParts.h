#pragma once

namespace floating_damage
{
    std::string bodyPartTag(const RE::Actor& target, int limb);
    RE::NiAVObject* headPartBone(const RE::Actor& target, RE::NiAVObject& root);
}
