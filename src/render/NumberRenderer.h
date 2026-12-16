#pragma once

#include "core/render/Color.h"
#include "numbers/NumberPool.h"
#include "render/LabelLayout.h"
#include "render/ScopeLens.h"

namespace floating_damage
{
    /**
     * How a drawn number's labels were laid out last frame, for the devbench state: its distance from the HMD, capital
     * height and measured width, and each label's text and layout (empty text for a label not drawn).
     */
    struct DrawnLabels
    {
        std::uint32_t serial = 0;
        float distance = 0.0f;
        float numberCapital = 0.0f;
        float numberWidth = 0.0f;
        std::string tag;
        LabelLayout tagLayout;
        std::string blocked;
        LabelLayout blockedLayout;
    };

    /**
     * The layer the numbers are published to: on top of the world, hidden behind it (bHideBehindWorld), or onto a scope's
     * lens.
     */
    enum class NumberLayer
    {
        OnTop,
        Occluded,
        Scoped,
    };

    inline Vec3 toVec3(const RE::NiPoint3& point)
    {
        return { point.x, point.y, point.z };
    }

    inline RE::NiPoint3 toNiPoint3(const Vec3& point)
    {
        return { point.x, point.y, point.z };
    }

    RE::NiPoint3 hmdPosition();
    render::Color numberColor(const DamageNumber& number);

    /**
     * Draws the pool's numbers each frame, on the game thread, into one of three static layers: on top of the world, with
     * bHideBehindWorld the occluded one, and through a scope the scoped one, onto its lens.
     */
    class NumberRenderer
    {
    public:
        void draw(const NumberPool& pool, const PoolSettings& settings, const std::optional<ScopeView>& scope);
        void hide();

        NumberLayer layerShown() const
        {
            return _layer;
        }

        int drawnLastFrame() const
        {
            return _drawn;
        }

        // the scope view the numbers were mapped onto last frame, none unscoped; and the numbers it hid, off its lens
        const std::optional<ScopeView>& lensLastFrame() const
        {
            return _lens;
        }

        int offLensLastFrame() const
        {
            return _offLens;
        }

        // the numbers drawn last frame with a Tag or Blocked Damage, oldest first
        const std::vector<DrawnLabels>& labelsLastFrame() const
        {
            return _labels;
        }

    private:
        void emptyLayer();

        // the layer published to last, and whether that was something to draw
        NumberLayer _layer = NumberLayer::OnTop;
        bool _showing = false;
        int _drawn = 0;
        int _offLens = 0;
        std::optional<ScopeView> _lens;
        std::vector<DrawnLabels> _labels;
    };
}
