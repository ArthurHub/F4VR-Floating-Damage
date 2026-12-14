#pragma once

#include "core/render/Color.h"
#include "numbers/NumberPool.h"
#include "render/LabelLayout.h"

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
     * Draws the pool's numbers each frame, on the game thread, into one of two static layers: on top of the world, or with
     * bHideBehindWorld the occluded one.
     */
    class NumberRenderer
    {
    public:
        void draw(const NumberPool& pool, const PoolSettings& settings);
        void hide();

        bool occluded() const
        {
            return _occluded;
        }

        int drawnLastFrame() const
        {
            return _drawn;
        }

        // the numbers drawn last frame with a Tag or Blocked Damage, oldest first
        const std::vector<DrawnLabels>& labelsLastFrame() const
        {
            return _labels;
        }

    private:
        // the layer published to last, and whether that was something to draw
        bool _occluded = false;
        bool _showing = false;
        int _drawn = 0;
        std::vector<DrawnLabels> _labels;
    };
}
