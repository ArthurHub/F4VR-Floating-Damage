#include "SpawnPoint.h"

#include "game/BodyParts.h"
#include "render/NumberRenderer.h"

// Where a Damage Number spawns, on the game thread: the point before the pool's lift toward the HMD, and whether it is in
// range of the HMD.
namespace floating_damage
{
    namespace
    {
        constexpr float UNITS_PER_METER = look::UNITS_PER_CM * 100.0f;
        // a Target with no 3D bound: about the torso's height above its feet, and a little over a human's head
        constexpr float TORSO_HEIGHT = 60.0f;
        constexpr float HEAD_HEIGHT = 140.0f;
        // game units from a head bone, or the highest bone, up to the spawn point, at the bone's scale: a human's crown is
        // 10-14 above its Head bone, a Protectron's dome as much above its HeadNod
        constexpr float HEAD_CLEARANCE = 20.0f;
        // the head bones looked up, in order: Head (humans, creatures), HeadNod (the Protectron and the Sentry Bot). Kept
        // ahead of the race's head entry, which names a Mister Handy's middle eye, below its other eyes' lenses
        constexpr std::array HEAD_BONES{ "Head", "HeadNod" };

        /**
         * The highest node at or under a bone, skipping hidden subtrees and geometry: the top of a skeleton as it is posed
         * now. Node positions, unlike bounds, are neither swollen by effect particles nor left at a skinned mesh's bind pose.
         */
        RE::NiAVObject* highestNode(RE::NiAVObject& object)
        {
            if (object.GetAppCulled() || object.IsGeometry()) {
                return nullptr;
            }
            auto highest = &object;
            if (const auto node = object.IsNode()) {
                for (const auto& child : node->children) {
                    if (const auto childHighest = child ? highestNode(*child) : nullptr; childHighest && childHighest->world.translate.z > highest->world.translate.z) {
                        highest = childHighest;
                    }
                }
            }
            return highest;
        }

        /**
         * The skeleton's COM bone under a 3D root, if it has one (a Mole Rat's skeleton has none).
         */
        RE::NiAVObject* comBone(RE::NiAVObject& root)
        {
            // made on first use, on the game thread: the game's string pool does not exist when the DLL loads
            static const RE::BSFixedString COM_BONE("COM");
            return root.GetObjectByName(COM_BONE);
        }

        /**
         * A point HEAD_CLEARANCE straight up from a bone, at the bone's scale.
         */
        RE::NiPoint3 aboveBone(const RE::NiAVObject& bone)
        {
            return bone.world.translate + RE::NiPoint3{ 0.0f, 0.0f, HEAD_CLEARANCE * bone.world.scale };
        }
    }

    /**
     * The Target's torso: its skeleton's COM bone, else where the game has its torso (the bone its race names, else half its
     * height), as for a dog, a Mole Rat or a Mirelurk, else a torso's height above its position while it has no 3D. Never
     * its world bound: a burning actor's fire particles hang under its 3D root and swell that, so a burning raider's center
     * sits 210 units above its feet, not 65.
     */
    SpawnPoint torsoPoint(const RE::Actor& target)
    {
        if (const auto root = target.Get3D()) {
            if (const auto com = comBone(*root)) {
                return { com->world.translate, PointRule::ComBone, "COM" };
            }
            return { target.CalculateLOSLocation(RE::ACTOR_LOS_LOCATION::kTorso), PointRule::GameTorso };
        }
        return { target.data.location + RE::NiPoint3{ 0.0f, 0.0f, TORSO_HEIGHT }, PointRule::Position };
    }

    /**
     * Above the Target's head: HEAD_CLEARANCE up from its head bone (Head, else HeadNod), at the bone's scale; without one
     * above its highest bone under COM, over its COM (a Mister Handy, an Eyebot); with no COM (a dog) its race's head
     * entry's bone; else the top of its world bound, which fire particles swell and skinned meshes leave at their bind
     * pose; with no 3D a head's height above its position.
     */
    SpawnPoint headPoint(const RE::Actor& target)
    {
        const auto root = target.Get3D();
        if (!root) {
            return { target.data.location + RE::NiPoint3{ 0.0f, 0.0f, HEAD_HEIGHT }, PointRule::Position };
        }
        // made on first use, on the game thread: the game's string pool does not exist when the DLL loads
        static const auto HEAD_BONE_NAMES = [] {
            std::array<RE::BSFixedString, HEAD_BONES.size()> names;
            for (std::size_t i = 0; i < HEAD_BONES.size(); ++i) {
                names[i] = RE::BSFixedString(HEAD_BONES[i]);
            }
            return names;
        }();
        for (std::size_t i = 0; i < HEAD_BONES.size(); ++i) {
            if (const auto bone = root->GetObjectByName(HEAD_BONE_NAMES[i])) {
                return { aboveBone(*bone), PointRule::HeadBone, HEAD_BONES[i] };
            }
        }
        if (const auto com = comBone(*root)) {
            if (const auto top = highestNode(*com)) {
                // over the body's center: the highest bone may be an eye stalk or an arm, off to one side
                auto at = aboveBone(*top);
                at.x = com->world.translate.x;
                at.y = com->world.translate.y;
                return { at, PointRule::TopBone, top->name.c_str() };
            }
        }
        if (const auto bone = headPartBone(target, *root)) {
            return { aboveBone(*bone), PointRule::HeadBone, bone->name.c_str() };
        }
        if (root->worldBound.fRadius > 0.0f) {
            return { root->worldBound.center + RE::NiPoint3{ 0.0f, 0.0f, root->worldBound.fRadius }, PointRule::BoundTop };
        }
        return { target.data.location + RE::NiPoint3{ 0.0f, 0.0f, HEAD_HEIGHT }, PointRule::Position };
    }

    /**
     * A Hit's spawn point: above the Target's head with the head anchor; else its impact, or for an explosion, which reports
     * none, the Target's torso.
     */
    SpawnPoint hitSpawnPoint(const RE::Actor& target, const DamageRecord& hit, const NumberAnchor anchor)
    {
        if (anchor == NumberAnchor::Head) {
            return headPoint(target);
        }
        return hit.hasImpact ? SpawnPoint{ toNiPoint3(hit.impact), PointRule::Impact } : torsoPoint(target);
    }

    /**
     * A Tick stream's number's spawn point, taken fresh for each number: above the Target's head with the head anchor, else
     * its torso.
     */
    SpawnPoint streamSpawnPoint(const RE::Actor& target, const NumberAnchor anchor)
    {
        return anchor == NumberAnchor::Head ? headPoint(target) : torsoPoint(target);
    }

    /**
     * Whether a spawn point is within fMaxDistance meters of the HMD.
     */
    bool withinDistance(const RE::NiPoint3& point, const RE::NiPoint3& hmd, const float maxMeters)
    {
        const float maxUnits = maxMeters * UNITS_PER_METER;
        return (point - hmd).SqrLength() <= maxUnits * maxUnits;
    }

    /**
     * A rule's name in the devbench state.
     */
    const char* pointRuleName(const PointRule rule)
    {
        switch (rule) {
        case PointRule::Impact:
            return "impact";
        case PointRule::ComBone:
            return "comBone";
        case PointRule::GameTorso:
            return "gameTorso";
        case PointRule::HeadBone:
            return "headBone";
        case PointRule::TopBone:
            return "topBone";
        case PointRule::BoundTop:
            return "boundTop";
        default:
            return "position";
        }
    }
}
