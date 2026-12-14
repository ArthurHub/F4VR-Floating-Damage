#pragma once

#include <string>
#include <string_view>

// A body part Tag's text from the game's localized part names: the side dropped by comparing a part's name with its
// partner's on the other side, then upper-cased. Plain std, unit tested in tests/numbers/; src/game/BodyParts reads the
// names from the Target's race.
namespace floating_damage
{
    int sidePartner(int limb);
    int footLeg(int limb);
    std::string sidelessName(std::string_view name, std::string_view partnerName);
    std::string upperCase(std::string_view text);
}
