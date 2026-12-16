#include "ScopeLens.h"

#include <cmath>

namespace floating_damage
{
    namespace
    {
        // a point this close to the camera's plane, or behind it, has no place in its image
        constexpr float MIN_FORWARD = 1.0f;
        // a frustum narrower than this tangent is not a camera's
        constexpr float MIN_SPAN = 1.0e-4f;
    }

    /**
     * Whether a scope view can map points: a lens of some size, a frustum of some width and height, and no NaN in either.
     */
    bool validScopeView(const ScopeView& view)
    {
        const auto finite = [](const Vec3& v) {
            return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
        };
        return finite(view.cameraPosition) && finite(view.cameraForward) && finite(view.cameraRight) && finite(view.cameraUp) && finite(view.lensCenter) &&
               finite(view.lensRight) && finite(view.lensUp) && std::isfinite(view.lensRadius) && view.lensRadius > 0.0f && std::isfinite(view.imageShare) &&
               view.imageShare > 0.0f && view.right - view.left > MIN_SPAN && view.top - view.bottom > MIN_SPAN;
    }

    /**
     * Where the lens shows a world point: its direction from the scope camera as tangents along the camera's right and up,
     * placed in the frustum from -1 to 1, over imageShare (the lens's radius shows that share of the image), then on the
     * lens at that share of its radius along the lens's axes. A point whose place is off the lens (beyond a disc's radius,
     * outside a square's sides), behind the camera, or in a view that cannot map, is nowhere on the lens.
     */
    std::optional<LensPoint> mapToLens(const ScopeView& view, const Vec3& world)
    {
        if (!validScopeView(view)) {
            return std::nullopt;
        }
        const auto offset = world - view.cameraPosition;
        const float forward = offset.dot(view.cameraForward);
        if (forward < MIN_FORWARD) {
            return std::nullopt;
        }
        const float tanRight = offset.dot(view.cameraRight) / forward;
        const float tanUp = offset.dot(view.cameraUp) / forward;
        const float x = (2.0f * tanRight - (view.right + view.left)) / (view.right - view.left) / view.imageShare;
        const float y = (2.0f * tanUp - (view.top + view.bottom)) / (view.top - view.bottom) / view.imageShare;
        const bool offLens = view.lensShape == LensShape::Square ? std::abs(x) > 1.0f || std::abs(y) > 1.0f : x * x + y * y > 1.0f;
        if (offLens) {
            return std::nullopt;
        }
        return LensPoint{ .at = view.lensCenter + view.lensRight * (x * view.lensRadius) + view.lensUp * (y * view.lensRadius), .x = x, .y = y };
    }
}
