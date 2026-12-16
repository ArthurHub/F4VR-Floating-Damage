#include "Scope.h"

#include "vr/game/VRPlayerNodes.h"

// The vanilla scope view on Fallout 4 VR 1.2.72, checked in the game: bringing a scoped weapon's eyepiece to the HMD
// opens the ScopeMenu, blacks out the view and shows the scope camera's zoomed render on the lens widget; lowering it
// closes the menu. Scopes Framework keeps that menu (it reskins ScopeMenu.swf). A scope that never opens it, as True
// Scopes, which renders its own lens, reads as not scoped.
namespace floating_damage
{
    namespace
    {
        // the lens disc's radius in its own units, should its world bound not be set
        constexpr float LENS_DISC_RADIUS = 7.852f;
        // the share of the scope image's half width and height the disc's radius shows: render_circle:0's rim UVs are
        // 0.4577 from the texture's center (Meshes\VR\Scope\world_scope.nif), not 0.5, so it shows the image's middle
        constexpr float LENS_IMAGE_SHARE = 0.4577f / 0.5f;
        // the Recon scopes' square lens, render_square:0 in the same mesh: 8.289 from its center to its left and right
        // sides (8.34 and 8.49 to its bottom and top, read as 8.289), where its UVs run 0.0161 to 0.9814
        constexpr float SQUARE_HALF_SIDE = 8.289f;
        constexpr float SQUARE_IMAGE_SHARE = (0.9814f - 0.0161f) / 2.0f / 0.5f;

        /**
         * The world direction of a node's local axis (0 x, 1 y, 2 z): a row of its world rotation, as the engine stores
         * the image of each basis vector.
         */
        Vec3 worldAxis(const RE::NiAVObject& node, const int axis)
        {
            const auto& row = node.world.rotate.entry[axis];
            return Vec3{ row.x, row.y, row.z }.normalized();
        }

        Vec3 toVec(const RE::NiPoint3& point)
        {
            return { point.x, point.y, point.z };
        }
    }

    /**
     * Whether the player looks through a scope: the game's ScopeMenu is open. Game thread.
     */
    bool isScoped()
    {
        static const RE::BSFixedString scopeMenu{ "ScopeMenu" };
        const auto ui = RE::UI::GetSingleton();
        return ui && ui->GetMenuOpen(scopeMenu);
    }

    /**
     * The scope camera and the lens now, read on the game thread; none when either is missing or cannot map.
     * - The camera is VRPlayerNodes' PrimaryWeaponScopeCamera, under PrimaryWeaponOffsetNode. It looks along its local
     *   x, up its y, right its z (the Gamebryo camera's axes). VR's NiCamera points viewFrustum at its one view's frustum,
     *   in tangents: a Hunting Rifle's Medium Scope reads +-0.1220 wide and +-0.1297 high (the eye texture's aspect), near
     *   5, far 12000; a Long Recon Scope +-0.1383 by +-0.0778. The lens shows that frustum's square image, so x and y map
     *   apart.
     * - The lens is a shape of world_scope.nif under VRPlayerNodes' ScopeParent (on PrimaryUIAttachNode), about 12 units
     *   in front of the HMD, facing the eye along ScopeParent's -y and showing the image's right along its x and its up
     *   along its z. Most scopes show render_circle:0, a disc of radius 7.852 (its world bound radius) whose rim shows
     *   0.9154 of the image's half extent; the Recon scopes hide it and show render_square:0, a square whose sides show
     *   0.9653 of it. The image is the same size on both: 8.58 units from its center to its edge.
     */
    std::optional<ScopeView> scopeView()
    {
        const auto nodes = game::getVRPlayerNodes();
        const auto camera = nodes ? nodes->primaryWeaponScopeCamera : nullptr;
        const auto parent = nodes ? nodes->scopeParentNode : nullptr;
        if (!camera || !camera->viewFrustum || !parent) {
            return std::nullopt;
        }
        static const RE::BSFixedString discName{ "render_circle:0" };
        static const RE::BSFixedString squareName{ "render_square:0" };
        const auto disc = parent->GetObjectByName(discName);
        const auto square = parent->GetObjectByName(squareName);
        const bool squareShown = square && !square->GetAppCulled() && (!disc || disc->GetAppCulled());
        const auto& frustum = *camera->viewFrustum;
        ScopeView view{ .cameraPosition = toVec(camera->world.translate),
            .cameraForward = worldAxis(*camera, 0),
            .cameraRight = worldAxis(*camera, 2),
            .cameraUp = worldAxis(*camera, 1),
            .left = frustum.left,
            .right = frustum.right,
            .top = frustum.top,
            .bottom = frustum.bottom,
            .lensShape = squareShown ? LensShape::Square : LensShape::Disc,
            .lensCenter = toVec(squareShown ? square->world.translate
                                : disc      ? disc->world.translate
                                            : parent->world.translate),
            .lensRight = worldAxis(*parent, 0),
            .lensUp = worldAxis(*parent, 2),
            .lensRadius = squareShown                               ? SQUARE_HALF_SIDE * square->world.scale
                          : disc && disc->worldBound.fRadius > 0.0f ? disc->worldBound.fRadius
                                                                    : LENS_DISC_RADIUS * parent->world.scale,
            .imageShare = squareShown ? SQUARE_IMAGE_SHARE : LENS_IMAGE_SHARE };
        if (!validScopeView(view)) {
            return std::nullopt;
        }
        return view;
    }
}
