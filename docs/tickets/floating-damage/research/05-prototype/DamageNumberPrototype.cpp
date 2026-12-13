// THROWAWAY PROTOTYPE for the wayfinder ticket "Look and motion of a Damage Number"
// (docs/tickets/floating-damage/issues/05-look-and-motion.md). Not v1 code: no tests, minimal checks.
//
// Spawns Damage Numbers from the player's real Hits (TESHitEvent) and on demand through devbench, and draws them with
// PrimitiveDraw billboard text. Every look and motion value is a tunable set live with the devbench `tune` action.
// Readability variants (tunable `variant`): 0 plain, 1 outline (8 dark offset copies), 2 drop shadow, 3 dark backdrop.

#include "DamageNumberPrototype.h"

#include <numbers>
#include <random>

#include "core/devbench/DevBench.h"
#include "core/game/PlayerNodes.h"
#include "core/render/TextFont.h"
#include "vr/game/VRPlayerNodes.h"
#include "vr/render/PrimitiveDrawRenderer.h"

namespace floating_damage::prototype
{
    namespace
    {
        enum class Style
        {
            Normal,
            Crit,
            Sneak,
            Dot
        };

        // every look and motion value, by name, as `tune` reads and sets them
        std::map<std::string, float, std::less<>> g_tune = {
            { "variant", 2 }, // 0 plain, 1 outline, 2 shadow, 3 backdrop
            { "outlineWidth", 0.07f }, // outline / shadow offset, as a share of the capital height
            { "outlineAlpha", 0.85f },
            { "backdropAlpha", 0.5f },
            { "backdropPad", 0.35f }, // backdrop padding, as a share of the capital height
            { "driftDeg", 1.6f }, // how far a number travels, as an angle seen from the HMD at spawn
            { "travelTime", 8.96f }, // seconds to cover the drift
            { "easePower", 2.5f }, // ease-out: 1 linear, higher stops sooner
            { "lifetime", 1.6f }, // seconds alive
            { "fadeStart", 0.9f }, // seconds before the fade starts; fades to 0 at lifetime
            { "dirMin", 190 },  // drift direction range, degrees in the view plane: 0 right, 90 up, 180 left, 270 down
            { "dirMax", 350 }, //
            { "lift", 8.0f }, // units moved toward the HMD at spawn, to clear the Target's mesh
            { "occluded", 0 }, // 0 on top, 1 hidden behind the world
            { "baseSize", 2.0f }, // billboard size of a 1-damage number (1 = the framework's minimum)
            { "logK", 0.15f }, // size grows by logK per tenfold damage
            { "critBoost", 1.15f },
            { "maxSize", 2.6f }, // the largest a number gets, whatever its damage or crit
            { "dotScale", 0.8f },
            { "dotAlpha", 0.7f },
            { "tags", 1 }, // 1 shows text Tags (CRIT, SNEAK, body part) under the number
            { "tagScale", 0.55f }, // Tag size, as a share of the number's
            { "blocked", 1 }, // 1 shows Blocked Damage as a grey number beside it
            { "blockedScale", 0.6f }, // its size, as a share of the number's
            { "maxGlobal", 30 }, // live Damage Numbers before the oldest fades fast
            { "maxPerTarget", 10 }, //
            { "evictFade", 0.15f }, // seconds the evicted number takes to fade
            { "playerOnly", 1 }, // real Hits: 1 only the player's, 0 everyone's
            { "normal.r", 255 }, //
            { "normal.g", 255 }, //
            { "normal.b", 255 }, //
            { "crit.r", 255 }, //
            { "crit.g", 214 }, //
            { "crit.b", 64 }, //
            { "sneak.r", 196 }, //
            { "sneak.g", 128 }, //
            { "sneak.b", 255 }, //
            { "dot.r", 255 }, //
            { "dot.g", 150 }, //
            { "dot.b", 70 }, //
            { "blocked.v", 165 }, // Blocked Damage's grey
        };

        float t(const std::string_view a_name)
        {
            const auto it = g_tune.find(a_name);
            return it != g_tune.end() ? it->second : 0.0f;
        }

        render::Color color(const std::string_view a_prefix, const float a_alpha)
        {
            const auto c = [&](const char* a_channel) {
                return t(std::string(a_prefix) + a_channel) / 255.0f;
            };
            return render::Color{ c(".r"), c(".g"), c(".b"), a_alpha };
        }

        struct Number
        {
            float damage = 0;
            float blocked = 0;
            Style style = Style::Normal;
            bool sneak = false;
            std::string tag;
            std::uint32_t target = 0;
            RE::NiPoint3 spawn;
            RE::NiPoint3 dir; // unit drift direction, in the view plane at spawn
            float driftUnits = 0; // world distance the drift covers
            float age = 0;
            float evictAt = -1; // age at which a fast eviction fade started, -1 for none
        };

        struct PendingHit
        {
            RE::ObjectRefHandle target;
            float damage;
            float blocked;
            bool crit;
            bool sneak;
            int limb;
            RE::NiPoint3 at;
            bool hasAt;
        };

        std::mutex g_pendingLock;
        std::vector<PendingHit> g_pending;
        std::vector<Number> g_numbers;
        std::mt19937 g_rng{ std::random_device{}() };
        float g_demoInterval = 0;
        float g_demoClock = 0;
        int g_demoStep = 0;
        auto g_last = std::chrono::steady_clock::now();

        render::PrimitiveDrawRenderer& layer(const bool a_occluded)
        {
            static render::PrimitiveDrawRenderer onTop("FloatingDamageVR prototype", render::DRAW_ORDER_DEFAULT, false);
            static render::PrimitiveDrawRenderer hidden("FloatingDamageVR prototype occluded", render::DRAW_ORDER_DEFAULT + 1, true);
            return a_occluded ? hidden : onTop;
        }

        RE::NiPoint3 viewer()
        {
            const auto nodes = game::getVRPlayerNodes();
            return nodes && nodes->hmdNode ? nodes->hmdNode->world.translate : game::getCameraPosition();
        }

        RE::NiPoint3 unit(RE::NiPoint3 a_v)
        {
            a_v.Unitize();
            return a_v;
        }

        /**
         * The viewer-facing basis at a point: right and up span the plane a billboard there lies in.
         */
        void viewBasis(const RE::NiPoint3& a_at, const RE::NiPoint3& a_viewer, RE::NiPoint3& a_right, RE::NiPoint3& a_up)
        {
            const auto forward = unit(a_at - a_viewer);
            const RE::NiPoint3 worldUp{ 0, 0, 1 };
            a_right = unit(forward.Cross(worldUp));
            a_up = a_right.Cross(forward);
        }

        const char* limbName(const int a_limb)
        {
            switch (a_limb) {
            case 1:
                return "HEAD";
            case 0:
                return "TORSO";
            case 6:
            case 7:
                return "L ARM";
            case 8:
            case 9:
                return "R ARM";
            case 10:
            case 11:
                return "L LEG";
            case 12:
            case 13:
                return "R LEG";
            default:
                return "";
            }
        }

        /**
         * Starts a Damage Number at a world point: its drift direction is random in the plane facing the HMD now, and
         * stays world-fixed after. Evicts the oldest numbers past the limits with a fast fade.
         */
        void spawn(Number a_n, const RE::NiPoint3& a_at)
        {
            const auto view = viewer();
            RE::NiPoint3 right, up;
            viewBasis(a_at, view, right, up);
            std::uniform_real_distribution<float> angle(0.0f, 2.0f * std::numbers::pi_v<float>);
            (void)angle;
            const float lo = t("dirMin");
            const float hi = (std::max)(lo, t("dirMax"));
            const float a = std::uniform_real_distribution<float>(lo, hi)(g_rng) * std::numbers::pi_v<float> / 180.0f;
            a_n.dir = right * std::cos(a) + up * std::sin(a);
            a_n.spawn = a_at + unit(view - a_at) * t("lift");
            a_n.driftUnits = (view - a_at).Length() * std::tan(t("driftDeg") * std::numbers::pi_v<float> / 180.0f);

            const auto live = [](const Number& n) {
                return n.evictAt < 0;
            };
            int perTarget = 0;
            int global = 0;
            for (const auto& n : g_numbers) {
                if (live(n)) {
                    ++global;
                    perTarget += n.target == a_n.target ? 1 : 0;
                }
            }
            for (auto& n : g_numbers) { // oldest first
                if (!live(n)) {
                    continue;
                }
                const bool overTarget = a_n.target != 0 && n.target == a_n.target && perTarget >= static_cast<int>(t("maxPerTarget"));
                const bool overGlobal = global >= static_cast<int>(t("maxGlobal"));
                if (!overTarget && !overGlobal) {
                    continue;
                }
                n.evictAt = n.age;
                --global;
                perTarget -= n.target == a_n.target ? 1 : 0;
            }
            g_numbers.push_back(std::move(a_n));
        }

        float sizeOf(const Number& a_n)
        {
            auto size = t("baseSize") * (1.0f + t("logK") * std::log10((std::max)(1.0f, a_n.damage)));
            if (a_n.style == Style::Crit) {
                size *= t("critBoost");
            } else if (a_n.style == Style::Dot) {
                size *= t("dotScale");
            }
            return std::clamp(size, 1.0f, (std::max)(1.0f, t("maxSize")));
        }

        /**
         * One text run with the readability treatment of the current variant, drawn before the run itself.
         */
        void addText(render::PrimitiveDraw& a_frame, const std::string& a_text, const RE::NiPoint3& a_at, const render::Color& a_color, const float a_size,
            const RE::NiPoint3& a_viewer)
        {
            RE::NiPoint3 right, up;
            viewBasis(a_at, a_viewer, right, up);
            const float cap = (a_at - a_viewer).Length() * 0.0056f * (std::max)(1.0f, a_size);
            const auto variant = static_cast<int>(t("variant"));
            const render::Color dark{ 0, 0, 0, t("outlineAlpha") * a_color.a };
            if (variant == 1) {
                const float w = cap * t("outlineWidth");
                for (int i = 0; i < 8; ++i) {
                    const float a = i * std::numbers::pi_v<float> / 4;
                    a_frame.addBillboardText(a_text, a_at + right * (std::cos(a) * w) + up * (std::sin(a) * w), dark, a_size);
                }
            } else if (variant == 2) {
                const float w = cap * t("outlineWidth") * 1.4f;
                a_frame.addBillboardText(a_text, a_at + right * w - up * w, dark, a_size);
            } else if (variant == 3) {
                const float halfW = render::measureText(a_text, cap) / 2 + cap * t("backdropPad");
                const float halfH = cap / 2 + cap * t("backdropPad");
                const auto c = a_at - unit(a_at - a_viewer) * 0.5f; // a hair behind the text is not needed: fills paint under text
                const render::Color back{ 0, 0, 0, t("backdropAlpha") * a_color.a };
                a_frame.addQuad(c - right * halfW + up * halfH, c + right * halfW + up * halfH, c + right * halfW - up * halfH, c - right * halfW - up * halfH, back);
            }
            a_frame.addBillboardText(a_text, a_at, a_color, a_size);
        }

        void drawNumber(render::PrimitiveDraw& a_frame, const Number& a_n, const RE::NiPoint3& a_viewer)
        {
            const float x = std::clamp(a_n.age / (std::max)(0.01f, t("travelTime")), 0.0f, 1.0f);
            const float eased = 1.0f - std::pow(1.0f - x, (std::max)(0.1f, t("easePower")));
            const auto at = a_n.spawn + a_n.dir * (a_n.driftUnits * eased);

            float alpha = 1.0f;
            const float life = t("lifetime");
            const float fadeStart = (std::min)(t("fadeStart"), life);
            if (a_n.age > fadeStart) {
                alpha = 1.0f - (a_n.age - fadeStart) / (std::max)(0.01f, life - fadeStart);
            }
            if (a_n.evictAt >= 0) {
                alpha *= 1.0f - (std::min)(1.0f, (a_n.age - a_n.evictAt) / (std::max)(0.01f, t("evictFade")));
            }
            alpha = std::clamp(alpha, 0.0f, 1.0f);
            if (alpha <= 0.0f) {
                return;
            }

            render::Color c = color("normal", alpha);
            if (a_n.style == Style::Crit) {
                c = color("crit", alpha);
            } else if (a_n.style == Style::Sneak) {
                c = color("sneak", alpha);
            } else if (a_n.style == Style::Dot) {
                c = color("dot", alpha * t("dotAlpha"));
            }
            const float size = sizeOf(a_n);
            const auto text = std::format("{}", static_cast<int>(std::lround((std::max)(1.0f, a_n.damage))));
            addText(a_frame, text, at, c, size, a_viewer);

            RE::NiPoint3 right, up;
            viewBasis(at, a_viewer, right, up);
            const float cap = (at - a_viewer).Length() * 0.0056f * size;
            if (t("tags") > 0 && !a_n.tag.empty()) {
                const float tagSize = (std::max)(1.0f, size * t("tagScale"));
                addText(a_frame, a_n.tag, at - up * (cap * 1.15f), c, tagSize, a_viewer);
            }
            if (t("blocked") > 0 && a_n.blocked >= 1.0f) {
                const float bSize = (std::max)(1.0f, size * t("blockedScale"));
                const float g = t("blocked.v") / 255.0f;
                const float width = render::measureText(text, cap);
                const auto btext = std::format("{}", static_cast<int>(std::lround(a_n.blocked)));
                const float bCap = (at - a_viewer).Length() * 0.0056f * bSize;
                const float bWidth = render::measureText(btext, bCap);
                addText(a_frame, btext, at + right * (width / 2 + cap * 0.3f + bWidth / 2) - up * (cap * 0.25f), render::Color{ g, g, g, alpha * 0.9f }, bSize, a_viewer);
            }
        }

        class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
            {
                const auto& data = a_event.hitData;
                const auto target = data.target.get();
                const auto aggressor = data.aggressor.get();
                const auto player = RE::PlayerCharacter::GetSingleton();
                if (!a_event.usesHitData || !target || target.get() == player || !target->As<RE::Actor>() || data.healthDamage <= 0.0f) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                if (t("playerOnly") > 0 && aggressor.get() != player) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                const auto& at = data.impactData.location;
                std::scoped_lock lock(g_pendingLock);
                g_pending.push_back({ .target = target->GetHandle(),
                    .damage = data.healthDamage,
                    .blocked = data.resistedPhysicalDamage + data.resistedTypedDamage,
                    .crit = data.flags.all(RE::HitData::Flag::kCritical),
                    .sneak = data.flags.all(RE::HitData::Flag::kSneakAttack),
                    .limb = static_cast<int>(static_cast<std::int32_t>(data.damageLimb.underlying())),
                    .at = at,
                    .hasAt = at.x != 0.0f || at.y != 0.0f || at.z != 0.0f });
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        HitSink g_sink;

        /**
         * A test number in front of the HMD at a distance, spread a little so a burst doesn't stack.
         */
        void spawnTest(const float a_damage, const Style a_style, const float a_blocked, const std::string& a_tag, const float a_distance, const int a_index)
        {
            const auto view = viewer();
            RE::NiPoint3 forward{ 0, 1, 0 };
            if (const auto nodes = game::getVRPlayerNodes(); nodes && nodes->hmdNode) {
                const auto& r = nodes->hmdNode->world.rotate;
                forward = RE::NiPoint3{ r.entry[0][1], r.entry[1][1], r.entry[2][1] }; // the node's Y axis in world space
            }
            forward.z = 0;
            forward = unit(forward);
            std::uniform_real_distribution<float> jitter(-0.05f, 0.05f);
            const auto at = view + forward * a_distance + RE::NiPoint3{ 0, 0, -10.0f } + RE::NiPoint3{ jitter(g_rng), jitter(g_rng), jitter(g_rng) } * a_distance;
            Number n{ .damage = a_damage, .blocked = a_blocked, .style = a_style, .tag = a_tag, .target = 0xFFFF0000u + static_cast<std::uint32_t>(a_index % 4) };
            spawn(std::move(n), at);
        }

        Style styleOf(const std::string& a_name)
        {
            if (a_name == "crit") {
                return Style::Crit;
            }
            if (a_name == "sneak") {
                return Style::Sneak;
            }
            if (a_name == "dot") {
                return Style::Dot;
            }
            return Style::Normal;
        }

        /**
         * The demo's next number: cycles damage size and every style, Tags and Blocked Damage included.
         */
        void demoStep()
        {
            static const std::array<std::tuple<float, Style, float, const char*>, 8> steps{ {
                { 12, Style::Normal, 0, "" },
                { 87, Style::Crit, 0, "CRIT" },
                { 34, Style::Normal, 9, "TORSO" },
                { 3, Style::Dot, 0, "" },
                { 260, Style::Sneak, 0, "SNEAK" },
                { 7, Style::Normal, 4, "L LEG" },
                { 1450, Style::Crit, 120, "CRIT HEAD" },
                { 55, Style::Normal, 0, "HEAD" },
            } };
            const auto& [damage, style, blocked, tag] = steps[g_demoStep++ % steps.size()];
            spawnTest(damage, style, blocked, tag, 250.0f, g_demoStep);
        }

        nlohmann::json tuneJson()
        {
            nlohmann::json out = nlohmann::json::object();
            for (const auto& [k, v] : g_tune) {
                out[k] = v;
            }
            return out;
        }
    }

    /**
     * Adds the prototype's devbench actions: tune, spawn and demo.
     */
    void install()
    {
        devbench::addAction({ .name = "tune",
            .description = "tune: read every look and motion value, or set some with `values` ({\"driftDeg\": 6, \"variant\": 2}); applies to live numbers at once",
            .arguments = { { "values", { { "type", "object" }, { "description", "tune: name -> number to set" } } } },
            .handler = [](const nlohmann::json& a_args) -> nlohmann::json {
                nlohmann::json unknown = nlohmann::json::array();
                if (a_args.contains("values")) {
                    for (const auto& [k, v] : a_args["values"].items()) {
                        if (!g_tune.contains(k) || !v.is_number()) {
                            unknown.push_back(k);
                            continue;
                        }
                        g_tune[k] = v.get<float>();
                    }
                }
                return { { "values", tuneJson() }, { "unknown", unknown } };
            } });
        devbench::addAction({ .name = "spawn",
            .description = "spawn: test Damage Numbers in front of the HMD: damage, style (normal/crit/sneak/dot), blocked, tag, count, distance (units, 250)",
            .arguments = { { "damage", { { "type", "number" }, { "description", "spawn: damage value, 25 by default" } } },
                { "style", { { "type", "string" }, { "description", "spawn: normal, crit, sneak or dot" } } },
                { "blocked", { { "type", "number" }, { "description", "spawn: Blocked Damage, 0 for none" } } },
                { "tag", { { "type", "string" }, { "description", "spawn: Tag text under the number" } } },
                { "count", { { "type", "integer" }, { "description", "spawn: how many, 1 by default" } } },
                { "distance", { { "type", "number" }, { "description", "spawn: units in front of the HMD, 250 by default" } } } },
            .handler = [](const nlohmann::json& a_args) -> nlohmann::json {
                const int count = a_args.value("count", 1);
                for (int i = 0; i < count; ++i) {
                    spawnTest(a_args.value("damage", 25.0f),
                        styleOf(a_args.value("style", std::string("normal"))),
                        a_args.value("blocked", 0.0f),
                        a_args.value("tag", std::string()),
                        a_args.value("distance", 250.0f),
                        i);
                }
                return { { "live", g_numbers.size() } };
            } });
        devbench::addAction({ .name = "demo",
            .description = "demo: spawn a cycling stream of test numbers in front of the HMD every `interval` seconds; 0 stops",
            .arguments = { { "interval", { { "type", "number" }, { "description", "demo: seconds between numbers, 0 stops" } } } },
            .handler = [](const nlohmann::json& a_args) -> nlohmann::json {
                g_demoInterval = a_args.value("interval", 0.0f);
                g_demoClock = 0;
                return { { "interval", g_demoInterval } };
            } });
    }

    /**
     * Registers the hit sink once the game has loaded.
     */
    void onGameLoaded()
    {
        RE::TESHitEvent::GetEventSource()->RegisterSink(&g_sink);
    }

    /**
     * Each frame: turns pending Hits into Damage Numbers, ages and draws them, and publishes to the layer the
     * `occluded` tunable picks.
     */
    void onFrameUpdate()
    {
        const auto now = std::chrono::steady_clock::now();
        const float dt = (std::min)(0.1f, std::chrono::duration<float>(now - g_last).count());
        g_last = now;

        std::vector<PendingHit> hits;
        {
            std::scoped_lock lock(g_pendingLock);
            hits.swap(g_pending);
        }
        for (const auto& h : hits) {
            const auto ref = h.target.get();
            if (!ref) {
                continue;
            }
            std::string tag;
            if (h.crit) {
                tag = "CRIT";
            } else if (h.sneak) {
                tag = "SNEAK";
            }
            const std::string limb = limbName(h.limb);
            if (!limb.empty()) {
                tag += tag.empty() ? limb : " " + limb;
            }
            const auto at = h.hasAt ? h.at : ref->data.location + RE::NiPoint3{ 0, 0, 90.0f };
            Number n{ .damage = h.damage, .blocked = h.blocked, .style = h.crit ? Style::Crit : (h.sneak ? Style::Sneak : Style::Normal), .tag = tag, .target = ref->formID };
            spawn(std::move(n), at);
        }

        if (g_demoInterval > 0) {
            g_demoClock += dt;
            if (g_demoClock >= g_demoInterval) {
                g_demoClock = 0;
                demoStep();
            }
        }

        for (auto& n : g_numbers) {
            n.age += dt;
        }
        std::erase_if(g_numbers, [](const Number& n) {
            return n.age >= t("lifetime") || (n.evictAt >= 0 && n.age - n.evictAt >= t("evictFade"));
        });

        const bool occluded = t("occluded") > 0;
        render::PrimitiveDraw frame;
        frame.viewerPosition = viewer();
        for (const auto& n : g_numbers) {
            drawNumber(frame, n, frame.viewerPosition);
        }
        layer(occluded).ensureInstalled();
        layer(occluded).publish(std::move(frame));
        layer(!occluded).publish(render::PrimitiveDraw{});
    }
}
