#include "BodyParts.h"

#include "core/game/GameText.h"
#include "numbers/BodyPartName.h"

namespace floating_damage
{
    namespace
    {
        /**
         * A Target's race entry for a part type when it is a limb VATS shows: named, and with a limb condition actor value
         * (EnduranceCondition, LeftAttackCondition, BrainCondition...). The race's internal entries (Headtracking, Weapon,
         * Root, Camera, a creature's COM) have none, whatever their name or to-hit chance. Null otherwise.
         */
        const RE::BGSBodyPart* limbPart(const RE::Actor& target, const int limb)
        {
            if (limb < 0 || limb >= static_cast<int>(std::extent_v<decltype(RE::BGSBodyPartData::partArray)>) || !target.race) {
                return nullptr;
            }
            const auto data = target.race->bodyPartData;
            const auto part = data ? data->partArray[limb] : nullptr;
            if (!part || part->partName.empty() || !part->data.actorValue) {
                return nullptr;
            }
            return part;
        }

        /**
         * The game's name for the body part a Hit's damageLimb names on a Target, as VATS shows it: its race's
         * BGSBodyPartData entry, localized at load, in UTF-8 (an English plugin has it in Windows-1252). A foot is named as
         * the leg on its side when that leg shares its limb condition. Empty for no limb (an explosion's -1), a part the race
         * lacks, or one that is no limb. Game thread.
         */
        std::string bodyPartName(const RE::Actor& target, const int limb)
        {
            const auto part = limbPart(target, limb);
            if (!part) {
                return {};
            }
            if (const auto leg = limbPart(target, footLeg(limb)); leg && leg->data.actorValue == part->data.actorValue) {
                return game::gameTextToUtf8(leg->partName);
            }
            return game::gameTextToUtf8(part->partName);
        }
    }

    /**
     * A body part Tag's text: the part's name in capitals, without its side (sidelessName against the name of the same
     * part on the other side). Empty where bodyPartName is.
     */
    std::string bodyPartTag(const RE::Actor& target, const int limb)
    {
        const auto name = bodyPartName(target, limb);
        if (name.empty()) {
            return {};
        }
        return sidelessName(upperCase(name), upperCase(bodyPartName(target, sidePartner(limb))));
    }

    /**
     * The bone its race's head entry (Head1, a limb VATS shows) targets in a Target's 3D: its targetName, as nodeName is the
     * dismember node (a human's Neck). Null with no such entry or bone. Mister Handy's entry is its middle eye, not a head.
     */
    RE::NiAVObject* headPartBone(const RE::Actor& target, RE::NiAVObject& root)
    {
        const auto part = limbPart(target, RE::BGSBodyPartData::Head1);
        return part && !part->targetName.empty() ? root.GetObjectByName(part->targetName) : nullptr;
    }
}
