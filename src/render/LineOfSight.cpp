#include "LineOfSight.h"

#include "core/perf/Perf.h"

// The line of sight from the HMD to a number's spawn point, on the game thread: the framework's ray past what does not hide
// a Target.
namespace floating_damage
{
    namespace
    {
        // what sight passes through: actors' bodies (the player's own around the HMD, a companion in front, the Target's own
        // at the end), glass, invisible volumes, water's surface, and the small moving things of a fight (weapons, the one
        // in the player's hand among them, projectiles, casings, small debris)
        constexpr std::uint64_t SIGHT_LAYERS = RE::CollisionLayers::ACTOR_LAYERS | RE::CollisionLayers::INVISIBLE_LAYERS | RE::CollisionLayers::TRANSPARENT_LAYERS |
                                               RE::CollisionLayers::LayerMask({
                                                   RE::COL_LAYER::kWater,
                                                   RE::COL_LAYER::kWeapon,
                                                   RE::COL_LAYER::kProjectile,
                                                   RE::COL_LAYER::kConeProjectile,
                                                   RE::COL_LAYER::kSpell,
                                                   RE::COL_LAYER::kSpellExplosion,
                                                   RE::COL_LAYER::kShellCasing,
                                                   RE::COL_LAYER::kDebrisSmall,
                                               });

        // cover this close to the spawn point is what the Hit struck
        constexpr float SIGHT_END_MARGIN = 15.0f;
    }

    /**
     * The sight line's ray from a point (the HMD) to another: its hit is the cover that hides the second. What it passed
     * through goes to passed; the devbench tool may cast it with another collision filter.
     */
    game::RayResult castSight(const RE::NiPoint3& from, const RE::NiPoint3& to, std::vector<game::RayHit>* passed, const std::uint32_t filter)
    {
        F4CF_PERF_SCOPE("lineOfSight");
        return game::castRay(from, to, { .passThrough = SIGHT_LAYERS, .endMargin = SIGHT_END_MARGIN, .filter = filter }, passed);
    }

    /**
     * Whether the player can see a point from another (the HMD): no cover on the line between them. A line the ray can't
     * settle counts as clear: with no physics world (a cell transition), or through a stack of bodies and see-through things.
     */
    bool hasLineOfSight(const RE::NiPoint3& from, const RE::NiPoint3& to)
    {
        return !castSight(from, to).hit;
    }
}
