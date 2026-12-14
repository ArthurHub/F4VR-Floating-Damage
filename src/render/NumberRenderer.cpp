#include "NumberRenderer.h"

#include "Config.h"
#include "core/game/PlayerNodes.h"
#include "vr/game/VRPlayerNodes.h"
#include "vr/render/PrimitiveDrawRenderer.h"

namespace floating_damage
{
    namespace
    {
        // a capital letter's world height per unit of distance and of billboard size, as the framework sizes a billboard
        constexpr float CAPITAL_HEIGHT_PER_DISTANCE = 0.0056f;
        // the drop shadow: offset right and down by this share of the capital height, black at this share of the alpha
        constexpr float SHADOW_OFFSET = 0.1f;
        constexpr float SHADOW_ALPHA = 0.85f;

        /**
         * The layer numbers draw in: on top of the world, or hidden behind it. Statics, as the framework never removes a
         * layer's draw callback.
         */
        render::PrimitiveDrawRenderer& layer(const bool occluded)
        {
            static render::PrimitiveDrawRenderer onTop("FloatingDamageVR numbers", render::DRAW_ORDER_DEFAULT, false);
            static render::PrimitiveDrawRenderer hidden("FloatingDamageVR numbers occluded", render::DRAW_ORDER_DEFAULT, true);
            return occluded ? hidden : onTop;
        }

        render::Color withAlpha(render::Color color, const float alpha)
        {
            color.a *= alpha;
            return color;
        }

        /**
         * One number's text with its drop shadow drawn first, in the plane facing the viewer, which the billboard lies in.
         */
        void addNumber(render::PrimitiveDraw& frame, const std::string& text, const RE::NiPoint3& at, const RE::NiPoint3& viewer, const render::Color& color, const float size)
        {
            auto forward = at - viewer;
            const float distance = forward.Length();
            forward.Unitize();
            auto right = forward.Cross(RE::NiPoint3{ 0.0f, 0.0f, 1.0f });
            right.Unitize();
            const auto up = right.Cross(forward);

            const float shadowOffset = distance * CAPITAL_HEIGHT_PER_DISTANCE * size * SHADOW_OFFSET;
            const render::Color shadow{ 0.0f, 0.0f, 0.0f, SHADOW_ALPHA * color.a };
            frame.addBillboardText(text, at + right * shadowOffset - up * shadowOffset, shadow, size);
            frame.addBillboardText(text, at, color, size);
        }
    }

    /**
     * Where the player's eyes are: the HMD node, or the camera where there is none.
     */
    RE::NiPoint3 hmdPosition()
    {
        const auto nodes = game::getVRPlayerNodes();
        return nodes && nodes->hmdNode ? nodes->hmdNode->world.translate : game::getCameraPosition();
    }

    /**
     * A number's color at full opacity: with bColorCritSneak a crit is cCrit and a sneak attack cSneak, the crit winning;
     * otherwise cNormal.
     */
    render::Color numberColor(const DamageNumber& number)
    {
        if (g_config.colorCritSneak) {
            if (number.crit) {
                return g_config.colorCrit;
            }
            if (number.sneak) {
                return g_config.colorSneak;
            }
        }
        return g_config.colorNormal;
    }

    /**
     * Fills a frame with every visible number at its position, size and alpha now, and publishes it to the layer
     * bHideBehindWorld picks. A layer switched away from is emptied, and an empty frame is published once, not each frame.
     */
    void NumberRenderer::draw(const NumberPool& pool, const PoolSettings& settings)
    {
        render::PrimitiveDraw frame;
        frame.viewerPosition = hmdPosition();
        int drawn = 0;
        for (const auto& number : pool.numbers()) {
            const float alpha = numberAlpha(number, settings);
            if (alpha <= 0.0f) {
                continue;
            }
            const auto at = toNiPoint3(numberPosition(number, settings));
            addNumber(frame, std::to_string(number.value), at, frame.viewerPosition, withAlpha(numberColor(number), alpha), numberSize(number.value, number.crit, settings));
            ++drawn;
        }

        const bool occluded = g_config.hideBehindWorld;
        if (occluded != _occluded) {
            hide();
            _occluded = occluded;
        }
        if (frame.empty()) {
            hide();
            return;
        }
        auto& target = layer(occluded);
        target.ensureInstalled();
        target.publish(std::move(frame));
        _showing = true;
        _drawn = drawn;
    }

    /**
     * Empties the layer published to last, as at the main menu where no frame updates the numbers.
     */
    void NumberRenderer::hide()
    {
        if (_showing) {
            layer(_occluded).publish(render::PrimitiveDraw{});
            _showing = false;
        }
        _drawn = 0;
    }
}
