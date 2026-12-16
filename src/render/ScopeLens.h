#pragma once

#include <optional>

#include "numbers/NumberPool.h"

// Where the scope's lens shows a world point: the vanilla scope renders the world from its own camera into a texture
// shown on a disc in front of the eye, so a Damage Number drawn at its real direction is tiny and off its magnified
// Target. Plain std, unit tested in tests/render/; game/Scope reads the camera and the lens each frame, and the renderer
// draws each scoped number where this maps it.
namespace floating_damage
{
    /**
     * The shape of the lens the scope shows its image on: a disc (most scopes) or a square (the Recon scopes).
     */
    enum class LensShape
    {
        Disc,
        Square
    };

    /**
     * The scope camera and its lens at one frame, in game units and world axes.
     * - The camera: its position and unit view axes, and its frustum as tangents of the half angles (left and bottom
     *   negative), as the image the lens shows was rendered with.
     * - The lens: its shape, center and radius (a square's half side), and its unit axes in the lens plane along which it
     *   shows the image's right and up; imageShare, the share of the image's half width and half height the radius shows
     *   (its UVs reach that far from the texture's center), 1 for a lens that shows the whole image.
     */
    struct ScopeView
    {
        Vec3 cameraPosition;
        Vec3 cameraForward;
        Vec3 cameraRight;
        Vec3 cameraUp;
        float left = -1.0f;
        float right = 1.0f;
        float top = 1.0f;
        float bottom = -1.0f;

        LensShape lensShape = LensShape::Disc;
        Vec3 lensCenter;
        Vec3 lensRight;
        Vec3 lensUp;
        float lensRadius = 0.0f;
        float imageShare = 1.0f;
    };

    /**
     * Where the lens shows a world point: the point on the lens, and its place on the lens from -1 to 1 across it (x right,
     * y up).
     */
    struct LensPoint
    {
        Vec3 at;
        float x = 0.0f;
        float y = 0.0f;
    };

    std::optional<LensPoint> mapToLens(const ScopeView& view, const Vec3& world);
    bool validScopeView(const ScopeView& view);
}
