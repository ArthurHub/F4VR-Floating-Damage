#include "NumberRenderer.h"

#include "Config.h"
#include "core/game/PlayerNodes.h"
#include "core/perf/Perf.h"
#include "core/render/TextFont.h"
#include "vr/game/VRPlayerNodes.h"
#include "vr/render/PrimitiveDrawRenderer.h"

namespace floating_damage
{
    namespace
    {
        // the drop shadow: offset right and down by this share of the capital height, black at this share of the alpha
        constexpr float SHADOW_OFFSET = 0.1f;
        constexpr float SHADOW_ALPHA = 0.85f;

        /**
         * The plane facing the viewer at a number, the one its text lies in: right and up axes, and the distance.
         */
        struct ViewPlane
        {
            RE::NiPoint3 right;
            RE::NiPoint3 up;
            float distance = 0.0f;
        };

        /**
         * The layer numbers draw in: on top of the world, hidden behind it, or through a scope. Statics, as the framework
         * never removes a layer's draw callback.
         * The scoped layer draws at the debug draw order, the one the framework draws at Submit, over the game's menus: the
         * scope's lens is drawn as one of them, after the player-space pass the other layers draw in, and would cover them.
         */
        render::PrimitiveDrawRenderer& layer(const NumberLayer which)
        {
            static render::PrimitiveDrawRenderer onTop("FloatingDamageVR numbers", render::DRAW_ORDER_DEFAULT, false);
            static render::PrimitiveDrawRenderer hidden("FloatingDamageVR numbers occluded", render::DRAW_ORDER_DEFAULT, true);
            static render::PrimitiveDrawRenderer scoped("FloatingDamageVR numbers scoped", render::DRAW_ORDER_DEBUG, false);
            switch (which) {
            case NumberLayer::Occluded:
                return hidden;
            case NumberLayer::Scoped:
                return scoped;
            default:
                return onTop;
            }
        }

        render::Color withAlpha(render::Color color, const float alpha)
        {
            color.a *= alpha;
            return color;
        }

        /**
         * The plane facing the viewer at a point, with the basis the framework's billboard takes there, and its distance.
         */
        ViewPlane viewPlane(const RE::NiPoint3& at, const RE::NiPoint3& viewer)
        {
            Vec3 right;
            Vec3 up;
            viewBasis(toVec3(at), toVec3(viewer), right, up);
            return { .right = toNiPoint3(right), .up = toNiPoint3(up), .distance = (at - viewer).Length() };
        }

        /**
         * The plane a scoped number's text lies in: the lens disc's, upright in the scope's image, sized for its point's
         * distance from the viewer times fScopeScale. At 1 it has an unscoped number's size in the eye; text on the lens,
         * a small disc close to the eye, reads smaller than that, so fScopeScale enlarges it the same at any zoom.
         */
        ViewPlane lensPlane(const ScopeView& scope, const RE::NiPoint3& at, const RE::NiPoint3& viewer)
        {
            return { .right = toNiPoint3(scope.lensRight), .up = toNiPoint3(scope.lensUp), .distance = (at - viewer).Length() * g_config.scopeScale };
        }

        /**
         * The drop shadow's color for a text's color: black at 85% of its alpha.
         */
        render::Color shadowOf(const render::Color& color)
        {
            return { 0.0f, 0.0f, 0.0f, SHADOW_ALPHA * color.a };
        }

        /**
         * Oriented text in a view plane with its drop shadow drawn first, offset down-right by a share of its capital
         * height. The anchor is the top of the capitals, at the align's edge or center.
         */
        void addShadowedText(render::PrimitiveDraw& frame, const std::string& text, const RE::NiPoint3& anchor, const ViewPlane& plane, const float capital,
            const render::Color& color, const render::TextAlign align)
        {
            const float shadowOffset = capital * SHADOW_OFFSET;
            frame.addOrientedText(text, anchor + plane.right * shadowOffset - plane.up * shadowOffset, plane.right, plane.up, capital, shadowOf(color), align);
            frame.addOrientedText(text, anchor, plane.right, plane.up, capital, color, align);
        }

        /**
         * One number's text: oriented text in its view plane, centered on its point as the framework's billboard centers
         * it, at the capital height its size gives at its distance. Not the billboard, whose size floor of 1 would stop the
         * number shrinking below an fTextScale of about 0.5.
         */
        void addNumber(render::PrimitiveDraw& frame, const std::string& text, const RE::NiPoint3& at, const ViewPlane& plane, const render::Color& color, const float size)
        {
            const float capital = capitalHeight(plane.distance, size);
            // half a capital up centers the run vertically on its point
            addShadowedText(frame, text, at + plane.up * (capital * 0.5f), plane, capital, color, render::TextAlign::Center);
        }

        /**
         * A Tag or Blocked Damage beside its number: oriented text in the number's view plane, at the world size its layout
         * gives.
         */
        void addLabel(render::PrimitiveDraw& frame, const std::string& text, const RE::NiPoint3& numberAt, const ViewPlane& plane, const LabelLayout& layout,
            const render::TextAlign align, const render::Color& color)
        {
            addShadowedText(frame, text, numberAt + plane.right * layout.right + plane.up * layout.up, plane, layout.capitalHeight, color, align);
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
     * A number's color at full opacity, read from the config at draw time: damage over time > crit > sneak > damage type >
     * cNormal, the first three with bColorHitKind, a Hit's damage type with bColorByDamageType.
     */
    render::Color numberColor(const DamageNumber& number)
    {
        const ColorSettings settings{ .hitKind = g_config.colorHitKind, .byDamageType = g_config.colorByDamageType };
        const auto& content = number.content;
        switch (pickColor(settings, content.crit, content.sneak, content.damageType, content.tick)) {
        case NumberColor::Crit:
            return g_config.colorCrit;
        case NumberColor::Sneak:
            return g_config.colorSneak;
        case NumberColor::Physical:
            return g_config.colorPhysical;
        case NumberColor::Energy:
            return g_config.colorEnergy;
        case NumberColor::Fire:
            return g_config.colorFire;
        case NumberColor::Cryo:
            return g_config.colorCryo;
        case NumberColor::Electrical:
            return g_config.colorElectrical;
        case NumberColor::Radiation:
            return g_config.colorRadiation;
        case NumberColor::Poison:
            return g_config.colorPoison;
        case NumberColor::DamageOverTime:
            return g_config.colorDamageOverTime;
        default:
            return g_config.colorNormal;
        }
    }

    /**
     * Fills a frame with every visible number at its position, size and alpha now, with its Tag and Blocked Damage as the
     * config shows them, and publishes it to the layer bHideBehindWorld picks; a layer switched away from is emptied once.
     * Through a scope, each number goes on the lens where the zoomed image shows its point, in the lens plane at its
     * unscoped size in the eye times fScopeScale, one off the lens hidden, all in the scoped layer: over the lens, with no
     * depth test, as no depth of the zoomed image can hide them.
     */
    void NumberRenderer::draw(const NumberPool& pool, const PoolSettings& settings, const std::optional<ScopeView>& scope)
    {
        F4CF_PERF_FUNCTION();
        render::PrimitiveDraw frame;
        // each number is its text and shadow, and as many again for each of its Tag and Blocked Damage
        frame.texts.reserve(pool.numbers().size() * (2 + (g_config.tagCritSneak || g_config.tagBodyPart ? 2 : 0) + (g_config.blockedDamage ? 2 : 0)));
        frame.viewerPosition = hmdPosition();
        const TagSettings tags{ .critSneak = g_config.tagCritSneak, .bodyPart = g_config.tagBodyPart };
        int drawn = 0;
        _offLens = 0;
        _labels.clear();
        for (const auto& number : pool.numbers()) {
            const float alpha = numberAlpha(number, settings);
            if (alpha <= 0.0f) {
                continue;
            }
            const auto world = numberPosition(number, settings);
            RE::NiPoint3 at;
            ViewPlane plane;
            if (scope) {
                const auto onLens = mapToLens(*scope, world);
                if (!onLens) {
                    ++_offLens;
                    continue;
                }
                at = toNiPoint3(onLens->at);
                plane = lensPlane(*scope, at, frame.viewerPosition);
            } else {
                at = toNiPoint3(world);
                plane = viewPlane(at, frame.viewerPosition);
            }
            const auto color = withAlpha(numberColor(number), alpha);
            const auto& content = number.content;
            const float size = numberSize(content.value, content.crit, settings) * numberBump(number);
            const auto text = std::to_string(content.value);
            addNumber(frame, text, at, plane, color, size);
            ++drawn;

            auto tag = tagText(tags, content.crit, content.sneak, content.bodyPart);
            const auto blocked = g_config.blockedDamage ? shownBlocked(content.blocked) : std::nullopt;
            if (tag.empty() && !blocked) {
                continue;
            }
            DrawnLabels labels{ .serial = number.serial, .distance = plane.distance, .numberCapital = capitalHeight(plane.distance, size) };
            if (!tag.empty()) {
                labels.tagLayout = tagLayout(labels.numberCapital);
                addLabel(frame, tag, at, plane, labels.tagLayout, render::TextAlign::Center, color);
                labels.tag = std::move(tag);
            }
            if (blocked) {
                labels.numberWidth = render::measureText(text, labels.numberCapital);
                labels.blockedLayout = blockedLayout(labels.numberCapital, labels.numberWidth);
                labels.blocked = std::to_string(*blocked);
                addLabel(frame, labels.blocked, at, plane, labels.blockedLayout, render::TextAlign::Left, withAlpha(g_config.colorBlocked, alpha * look::BLOCKED_ALPHA));
            }
            _labels.push_back(std::move(labels));
        }

        _lens = scope;
        _drawn = drawn;
        const auto which = scope ? NumberLayer::Scoped : g_config.hideBehindWorld ? NumberLayer::Occluded : NumberLayer::OnTop;
        if (which != _layer) {
            emptyLayer();
            _layer = which;
        }
        if (frame.empty()) {
            emptyLayer();
            return;
        }
        auto& target = layer(which);
        target.ensureInstalled();
        target.publish(std::move(frame));
        _showing = true;
    }

    /**
     * Empties the layer published to last, as at the main menu where no frame updates the numbers.
     */
    void NumberRenderer::hide()
    {
        emptyLayer();
        _drawn = 0;
        _offLens = 0;
        _lens.reset();
        _labels.clear();
    }

    /**
     * Publishes an empty frame to the layer published to last, once.
     */
    void NumberRenderer::emptyLayer()
    {
        if (_showing) {
            layer(_layer).publish(render::PrimitiveDraw{});
            _showing = false;
        }
    }
}
