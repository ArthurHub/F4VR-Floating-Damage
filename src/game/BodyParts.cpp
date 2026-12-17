#include "BodyParts.h"

#include "core/game/BodyParts.h"
#include "numbers/BodyPartName.h"

namespace floating_damage
{
    /**
     * A body part Tag's text: the name of the part a Hit's damageLimb names on a Target, as VATS shows it, in capitals and
     * without its side (sidelessName against the name of the same part on the other side). Empty for no limb (an
     * explosion's -1), a part the Target lacks, or one that is no limb. Game thread.
     */
    std::string bodyPartTag(const RE::Actor& target, const int limb)
    {
        const auto name = game::getBodyPartName(target, limb);
        if (name.empty()) {
            return {};
        }
        return sidelessName(upperCase(name), upperCase(game::getBodyPartName(target, game::getOppositeBodyPart(target, limb))));
    }

    /**
     * The bone its race's head entry (Head1, where it is a limb) targets in a Target's 3D: its targetName, as nodeName is the
     * dismember node (a human's Neck). Null with no such entry or bone. Mister Handy's entry is its middle eye, not a head.
     */
    RE::NiAVObject* headPartBone(const RE::Actor& target, RE::NiAVObject& root)
    {
        if (!game::getLimb(target, RE::BGSBodyPartData::Head1)) {
            return nullptr;
        }
        const auto part = game::getBodyPart(target, RE::BGSBodyPartData::Head1);
        return part->targetName.empty() ? nullptr : root.GetObjectByName(part->targetName);
    }
}
