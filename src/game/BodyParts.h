#pragma once

namespace floating_damage
{
    std::string_view bodyPartName(const RE::Actor& target, int limb);
    std::string bodyPartTag(const RE::Actor& target, int limb);
}
