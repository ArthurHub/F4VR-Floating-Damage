#include "LineOfSight.h"

#include "core/perf/Perf.h"

// The line of sight from the HMD to a number's spawn point, on the game thread: rays through the physics world of the
// player's cell, walked by traceSight() over what does not hide a Target.
namespace floating_damage
{
    namespace
    {
        // actors' bodies: the player's own around the HMD, a companion in front, the Target's own at the end
        constexpr std::uint64_t BODY_LAYERS = RE::CollisionLayers::LayerMask({
            RE::COL_LAYER::kBiped,
            RE::COL_LAYER::kBipedNoCC,
            RE::COL_LAYER::kCharController,
            RE::COL_LAYER::kDeadBip,
        });

        // what sight passes through: glass, invisible gameplay volumes, water's surface, and the small moving things of a
        // fight (weapons, the one in the player's hand among them, projectiles, casings, small debris)
        constexpr std::uint64_t SEE_THROUGH_LAYERS = RE::CollisionLayers::LayerMask({
            RE::COL_LAYER::kTransparent,
            RE::COL_LAYER::kTransparentSmall,
            RE::COL_LAYER::kTransparentSmallAnim,
            RE::COL_LAYER::kTrigger,
            RE::COL_LAYER::kNonCollidable,
            RE::COL_LAYER::kCloudTrap,
            RE::COL_LAYER::kGasTrap,
            RE::COL_LAYER::kPortal,
            RE::COL_LAYER::kAcousticSpace,
            RE::COL_LAYER::kActorZone,
            RE::COL_LAYER::kProjectileZone,
            RE::COL_LAYER::kInvisibleWall,
            RE::COL_LAYER::kStairHelper,
            RE::COL_LAYER::kAvoidBox,
            RE::COL_LAYER::kCameraSphere,
            RE::COL_LAYER::kDoorDetection,
            RE::COL_LAYER::kWater,
            RE::COL_LAYER::kWeapon,
            RE::COL_LAYER::kProjectile,
            RE::COL_LAYER::kConeProjectile,
            RE::COL_LAYER::kSpell,
            RE::COL_LAYER::kSpellExplosion,
            RE::COL_LAYER::kShellCasing,
            RE::COL_LAYER::kDebrisSmall,
        });

        /**
         * What a hit's collision-filter word stands for on a sight line, by its layer: anything not a body or see-through
         * is cover.
         */
        SightHit classify(const std::uint32_t hitFilter)
        {
            if (RE::CollisionLayers::IsInMask(hitFilter, BODY_LAYERS)) {
                return SightHit::Body;
            }
            return RE::CollisionLayers::IsInMask(hitFilter, SEE_THROUGH_LAYERS) ? SightHit::SeeThrough : SightHit::Cover;
        }
    }

    /**
     * Whether the player can see a point from another (the HMD): no cover on the line between them. Each cast is a
     * bhkWorld::PickObject ray from where the last one stopped to the point, so bodies and see-through layers are stepped
     * over. With no physics world (a cell transition) the line is clear.
     */
    bool hasLineOfSight(const RE::NiPoint3& from, const RE::NiPoint3& to, SightProbe* probe, const std::uint32_t filter)
    {
        F4CF_PERF_SCOPE("lineOfSight");
        const auto player = RE::PlayerCharacter::GetSingleton();
        const auto cell = player ? player->parentCell : nullptr;
        const auto world = cell ? cell->GetbhkWorld() : nullptr;
        if (!world) {
            if (probe) {
                probe->noWorld = true;
            }
            return true;
        }

        const auto line = to - from;
        const float length = line.Length();
        const auto direction = length > 0.0f ? line / length : RE::NiPoint3{};
        const auto result = traceSight(length, [&](const float start) -> std::optional<RayHit> {
            RE::bhkPickData pick;
            pick.SetStartEnd(from + direction * start, to);
            pick.collisionFilter.filter = filter;
            if (!world->PickObject(pick) || !pick.HasHit()) {
                return std::nullopt;
            }
            const float distance = start + pick.GetHitFraction() * (length - start);
            const auto hitFilter = pick.result.hitBodyInfo.m_shapeCollisionFilterInfo.storage;
            const auto kind = classify(hitFilter);
            if (probe) {
                constexpr const char* KINDS[] = { "cover", "see-through", "body" };
                probe->hits.push_back(std::format("{} {} at {:.0f}", KINDS[static_cast<int>(kind)], RE::CollisionLayers::GetName(hitFilter), distance));
            }
            return RayHit{ distance, kind };
        });
        if (probe) {
            probe->result = result;
            probe->length = length;
        }
        return result.clear;
    }
}
