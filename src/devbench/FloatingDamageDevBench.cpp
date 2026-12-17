#include "FloatingDamageDevBench.h"

#include "FloatingDamageVR.h"
#include "core/devbench/DevBench.h"
#include "core/game/BodyParts.h"
#include "core/game/DamageTypes.h"
#include "core/game/GameText.h"
#include "core/game/GameTime.h"
#include "game/BodyParts.h"
#include "game/Scope.h"
#include "numbers/BodyPartName.h"
#include "render/LineOfSight.h"
#include "render/SpawnPoint.h"
#include "vr/game/VRPlayerNodes.h"

// The mod's devbench tool: its description, the `spawn` action that places test numbers in front of the HMD, and the
// state (the config as read, the pool's live numbers, the recent spawns and their origin, the capture's counts, the clock
// and the layer drawn to).
namespace floating_damage
{
    namespace
    {
        // the keys of the fake Targets `spawn` spreads its numbers over, from 1 up; no real form ID is this high
        constexpr TargetKey FAKE_TARGET_BASE = 0xFFFF0000u;
        constexpr int MAX_SPAWN_COUNT = 200;
        constexpr int MAX_FAKE_TARGETS = 30;
        // live numbers listed one by one in the state, past which only the counts show
        constexpr std::size_t MAX_LISTED_NUMBERS = 100;

        /**
         * The config values the state shows, as the mod read them.
         */
        struct ConfigState
        {
            bool enabled = false;
            ShownSources sources = ShownSources::Player;
            NumberMode mode = NumberMode::Individual;
            NumberAnchor anchor = NumberAnchor::Hit;
            float sizeGrowth = 0.0f;
            bool hideBehindWorld = false;
            bool mergePellets = false;
            float maxDistance = 0.0f;
            bool lineOfSight = false;
            bool damageOverTime = false;
            float dotInterval = 0.0f;
            float dotIdle = 0.0f;
            float textScale = 0.0f;
            float scopeScale = 0.0f;
            TagSettings tags;
            bool blockedDamage = false;
            ColorSettings colors;
        };

        /**
         * One live number in the state's list: its serial, value, Target, age, alpha, whether it was evicted, and for a total,
         * the Hits it holds and the seconds since the last.
         */
        struct NumberRow
        {
            std::uint32_t serial = 0;
            int value = 0;
            TargetKey target = 0;
            float age = 0.0f;
            float alpha = 0.0f;
            bool evicted = false;
            bool total = false;
            int hits = 1;
            float shownFor = 0.0f;
            // what a total follows: its Target's position (hit) or head point (head); none for a fixed number
            const char* follows = nullptr;
            Vec3 origin;
        };

        /**
         * One recently spawned number in the state: the number as it spawned, how it looks and where it came from.
         */
        struct RecentRow
        {
            DamageNumber number;
            std::array<int, 4> color{};
            float size = 0.0f;
            // the Tag line the config shows for it now
            std::string tag;
            std::optional<NumberOrigin> origin;
        };

        /**
         * What the state shows, copied on the game thread each armed frame: plain values only.
         */
        struct ModState
        {
            ConfigState config;
            int live = 0;
            int evicting = 0;
            // live and evicting numbers of each Target
            std::map<TargetKey, std::pair<int, int>> perTarget;
            std::vector<NumberRow> numbers;
            std::vector<RecentRow> recent;
            CaptureStats capture;
            LossCounts losses;
            std::vector<TickStream> streams;
            float frameDelta = 0.0f;
            double gameTime = 0.0;
            bool paused = false;
            bool scoped = false;
            NumberLayer layer = NumberLayer::OnTop;
            int drawn = 0;
            std::vector<DrawnLabels> labels;
            std::optional<ScopeView> lens;
            int offLens = 0;
        };

        const char* toWord(const ShownSources sources)
        {
            switch (sources) {
            case ShownSources::Allies:
                return "allies";
            case ShownSources::Everyone:
                return "everyone";
            default:
                return "player";
            }
        }

        const char* toWord(const NumberMode mode)
        {
            return mode == NumberMode::Accumulated ? "accumulated" : "individual";
        }

        const char* toWord(const NumberAnchor anchor)
        {
            return anchor == NumberAnchor::Head ? "head" : "hit";
        }

        const char* toWord(const SourceClass source)
        {
            switch (source) {
            case SourceClass::Player:
                return "player";
            case SourceClass::Ally:
                return "ally";
            case SourceClass::Other:
                return "other";
            default:
                return "none";
            }
        }

        std::string targetName(const TargetKey target)
        {
            return std::format("{:#x}", target);
        }

        /**
         * A spawn point's bone name, null for a rule with no bone.
         */
        nlohmann::json boneJson(const std::string& bone)
        {
            return bone.empty() ? nlohmann::json(nullptr) : nlohmann::json(bone);
        }

        /**
         * Where a recent number came from, as JSON: null for a test number of spawn.
         */
        nlohmann::json originJson(const std::optional<NumberOrigin>& origin)
        {
            if (!origin) {
                return nullptr;
            }
            return { { "kind", origin->kind == RecordKind::Tick ? "tick" : "hit" },
                { "sourceClass", toWord(origin->sourceClass) },
                { "source", std::format("{:#x}", origin->source) },
                { "hits", origin->hits },
                { "amount", origin->amount },
                { "limb", origin->limb },
                { "fatal", origin->fatal },
                { "explosion", origin->explosion },
                { "point", origin->added ? nlohmann::json(nullptr) : nlohmann::json(pointRuleName(origin->rule)) },
                { "bone", boneJson(origin->bone) },
                { "addedToTotal", origin->added } };
        }

        /**
         * A spawn point as JSON: where it is, the rule that placed it, and the bone for a bone's rule.
         */
        nlohmann::json pointJson(const SpawnPoint& point)
        {
            return { { "at", { point.at.x, point.at.y, point.at.z } }, { "rule", pointRuleName(point.rule) }, { "bone", boneJson(point.bone) } };
        }

        /**
         * The reference a `ref` argument names (its form ID in hex), or an error.
         */
        RE::TESObjectREFR& refArgument(const nlohmann::json& args)
        {
            const auto formID = static_cast<std::uint32_t>(std::stoul(devbench::argString(args, "ref"), nullptr, 16));
            const auto form = RE::TESForm::GetFormByID(formID);
            const auto ref = form ? form->As<RE::TESObjectREFR>() : nullptr;
            if (!ref) {
                throw std::invalid_argument(std::format("no reference {:#x}", formID));
            }
            return *ref;
        }

        /**
         * The actor a `ref` argument names, or an error when the reference is not an actor.
         */
        RE::Actor& actorArgument(const nlohmann::json& args)
        {
            auto& ref = refArgument(args);
            const auto actor = ref.As<RE::Actor>();
            if (!actor) {
                throw std::invalid_argument(std::format("{:#x} is not an actor", ref.GetFormID()));
            }
            return *actor;
        }

        /**
         * A number argument, sent as a JSON number or as a numeric string, or the fallback when it is absent.
         */
        float argNumber(const nlohmann::json& args, const char* name, const float fallback)
        {
            const auto text = devbench::argString(args, name);
            return text.empty() ? fallback : std::stof(text);
        }

        /**
         * Fills the state from the mod, on the game thread.
         */
        void captureState(ModState& state)
        {
            const auto& mod = g_floatingDamage;
            const auto settings = poolSettings();
            state.config = { g_config.enabled,
                g_config.sources,
                g_config.mode,
                g_config.anchor,
                g_config.sizeGrowth,
                g_config.hideBehindWorld,
                g_config.mergePellets,
                g_config.maxDistance,
                g_config.lineOfSight,
                g_config.damageOverTime,
                g_config.dotInterval,
                g_config.dotIdle,
                g_config.textScale,
                g_config.scopeScale,
                { .critSneak = g_config.tagCritSneak, .bodyPart = g_config.tagBodyPart },
                g_config.blockedDamage,
                { .hitKind = g_config.colorHitKind, .byDamageType = g_config.colorByDamageType } };
            state.capture = mod.captureStats();
            state.losses = lossCounts();
            state.streams = mod.tickStreams().streams();

            const auto& numbers = mod.pool().numbers();
            state.live = 0;
            state.evicting = 0;
            state.perTarget.clear();
            state.numbers.clear();
            for (const auto& number : numbers) {
                auto& [targetLive, targetEvicting] = state.perTarget[number.content.target];
                (number.evicted() ? state.evicting : state.live)++;
                (number.evicted() ? targetEvicting : targetLive)++;
                if (state.numbers.size() >= MAX_LISTED_NUMBERS) {
                    continue;
                }
                state.numbers.push_back({ number.serial,
                    number.content.value,
                    number.content.target,
                    number.age,
                    numberAlpha(number, settings),
                    number.evicted(),
                    number.content.total,
                    number.hits,
                    number.shownFor(),
                    number.follow ? (number.follow->head ? "head" : "hit") : nullptr,
                    number.origin });
            }

            state.recent.clear();
            for (const auto& [number, color, origin] : mod.recentNumbers()) {
                const auto& content = number.content;
                state.recent.push_back({ number,
                    color.bytes(),
                    numberSize(content.value, content.crit, settings) * numberBump(number),
                    tagText(state.config.tags, content.crit, content.sneak, content.bodyPart),
                    origin });
            }

            state.frameDelta = mod.lastFrameDelta();
            state.gameTime = mod.gameTime();
            state.paused = game::isPlayerLoaded() && game::isGamePaused();
            state.scoped = game::isPlayerLoaded() && isScoped();
            state.layer = mod.renderer().layerShown();
            state.drawn = mod.renderer().drawnLastFrame();
            state.labels = mod.renderer().labelsLastFrame();
            state.lens = mod.renderer().lensLastFrame();
            state.offLens = mod.renderer().offLensLastFrame();
        }

        /**
         * A drawn number's labels as JSON, each measured in the number's capital height as the spec states the layout: a
         * Tag's scale and its center's offset from the number's center; Blocked Damage's scale, the gap from the number's
         * right edge to its left edge, and its center's offset below the number's.
         */
        nlohmann::json labelsJson(const DrawnLabels& labels)
        {
            const float capital = labels.numberCapital > 0.0f ? labels.numberCapital : 1.0f;
            nlohmann::json out{ { "serial", labels.serial }, { "distance", labels.distance }, { "numberCapital", labels.numberCapital }, { "numberWidth", labels.numberWidth } };
            out["tag"] = labels.tag.empty() ? nlohmann::json(nullptr)
                                            : nlohmann::json{ { "text", labels.tag },
                                                  { "capital", labels.tagLayout.capitalHeight },
                                                  { "scale", labels.tagLayout.capitalHeight / capital },
                                                  { "centerRight", labels.tagLayout.right / capital },
                                                  { "centerUp", (labels.tagLayout.up - labels.tagLayout.capitalHeight / 2.0f) / capital } };
            out["blocked"] = labels.blocked.empty() ? nlohmann::json(nullptr)
                                                    : nlohmann::json{ { "text", labels.blocked },
                                                          { "capital", labels.blockedLayout.capitalHeight },
                                                          { "scale", labels.blockedLayout.capitalHeight / capital },
                                                          { "gap", (labels.blockedLayout.right - labels.numberWidth / 2.0f) / capital },
                                                          { "centerUp", (labels.blockedLayout.up - labels.blockedLayout.capitalHeight / 2.0f) / capital } };
            return out;
        }

        /**
         * The state as JSON, on devbench's thread.
         */
        nlohmann::json stateJson(const ModState& state)
        {
            auto perTarget = nlohmann::json::object();
            for (const auto& [target, counts] : state.perTarget) {
                perTarget[targetName(target)] = { { "live", counts.first }, { "evicting", counts.second } };
            }
            auto numbers = nlohmann::json::array();
            for (const auto& row : state.numbers) {
                numbers.push_back({ { "serial", row.serial },
                    { "value", row.value },
                    { "target", targetName(row.target) },
                    { "age", row.age },
                    { "alpha", row.alpha },
                    { "evicted", row.evicted },
                    { "total", row.total },
                    { "hits", row.hits },
                    { "shownFor", row.shownFor },
                    { "follows", row.follows ? nlohmann::json(row.follows) : nlohmann::json(nullptr) },
                    { "origin", { row.origin.x, row.origin.y, row.origin.z } } });
            }

            auto recent = nlohmann::json::array();
            for (const auto& row : state.recent) {
                const auto& content = row.number.content;
                const auto& position = row.number.origin;
                recent.push_back({ { "serial", row.number.serial },
                    { "value", content.value },
                    { "target", targetName(content.target) },
                    { "crit", content.crit },
                    { "sneak", content.sneak },
                    { "position", { position.x, position.y, position.z } },
                    { "color", std::format("#{:02X}{:02X}{:02X}", row.color[0], row.color[1], row.color[2]) },
                    { "size", row.size },
                    { "blocked", content.blocked },
                    { "bodyPart", content.bodyPart },
                    { "tag", row.tag },
                    { "damageType", content.damageType ? nlohmann::json(game::damageKindId(*content.damageType)) : nlohmann::json(nullptr) },
                    { "tick", content.tick },
                    { "total", content.total },
                    { "totalHits", row.number.hits },
                    { "origin", originJson(row.origin) } });
            }
            auto labels = nlohmann::json::array();
            for (const auto& row : state.labels) {
                labels.push_back(labelsJson(row));
            }

            nlohmann::json lens = nullptr;
            if (state.lens) {
                const auto& view = *state.lens;
                lens = { { "shape", view.lensShape == LensShape::Square ? "square" : "disc" },
                    { "center", { view.lensCenter.x, view.lensCenter.y, view.lensCenter.z } },
                    { "radius", view.lensRadius },
                    { "halfWidth", (view.right - view.left) / 2.0f },
                    { "halfHeight", (view.top - view.bottom) / 2.0f },
                    { "offLens", state.offLens } };
            }

            auto streams = nlohmann::json::array();
            for (const auto& stream : state.streams) {
                streams.push_back({ { "target", targetName(stream.target) },
                    { "source", std::format("{:#x}", stream.source) },
                    { "sourceClass", toWord(stream.sourceClass) },
                    { "gathered", stream.gathered },
                    { "ticks", stream.ticks },
                    { "untilNext", stream.untilNext },
                    { "idle", stream.idle },
                    { "total", stream.total },
                    { "shown", stream.shown } });
            }

            const auto& capture = state.capture;
            const auto& hits = capture.hits;
            const auto& ticks = capture.ticks;
            const nlohmann::json captureJson{ { "depth", capture.depth },
                { "lastDepth", capture.lastDepth },
                { "lastDepthFramesAgo", capture.lastDepthFrame == 0 ? -1 : static_cast<std::int64_t>(capture.frame - capture.lastDepthFrame) },
                { "hits", hits.records },
                { "shown", hits.shown },
                { "dropped",
                    { { "noPlayer", capture.noPlayer },
                        { "unresolved", capture.unresolved },
                        { "disabled", hits.disabled },
                        { "sources", hits.sources },
                        { "deadBefore", hits.deadBefore },
                        { "zero", hits.zero },
                        { "outOfRange", capture.outOfRange },
                        { "outOfSight", capture.outOfSight } } },
                { "ticks",
                    { { "records", ticks.records },
                        { "shown", ticks.shown },
                        { "dropped",
                            { { "disabled", ticks.disabled },
                                { "sources", ticks.sources },
                                { "deadBefore", ticks.deadBefore },
                                { "belowOne", ticks.belowOne },
                                { "outOfRange", capture.ticksOutOfRange },
                                { "outOfSight", capture.ticksOutOfSight },
                                { "unloaded", capture.streamsUnloaded } } } } },
                { "losses", { { "ticks", state.losses.ticks }, { "ofHits", state.losses.ofHits } } } };

            return { { "numbers", { { "live", state.live }, { "evicting", state.evicting }, { "listed", state.numbers.size() }, { "perTarget", perTarget }, { "list", numbers } } },
                { "recent", recent },
                { "streams", streams },
                { "capture", captureJson },
                { "clock", { { "frameDelta", state.frameDelta }, { "gameTime", state.gameTime }, { "paused", state.paused }, { "scoped", state.scoped } } },
                { "render",
                    { { "layer",
                          state.layer == NumberLayer::Scoped     ? "scoped"
                          : state.layer == NumberLayer::Occluded ? "occluded"
                                                                 : "onTop" },
                        { "drawn", state.drawn },
                        { "lens", lens },
                        { "labels", labels } } },
                { "config",
                    { { "enabled", state.config.enabled },
                        { "sources", toWord(state.config.sources) },
                        { "mode", toWord(state.config.mode) },
                        { "anchor", toWord(state.config.anchor) },
                        { "sizeGrowth", state.config.sizeGrowth },
                        { "hideBehindWorld", state.config.hideBehindWorld },
                        { "mergePellets", state.config.mergePellets },
                        { "maxDistance", state.config.maxDistance },
                        { "lineOfSight", state.config.lineOfSight },
                        { "damageOverTime", state.config.damageOverTime },
                        { "dotInterval", state.config.dotInterval },
                        { "dotIdle", state.config.dotIdle },
                        { "textScale", state.config.textScale },
                        { "scopeScale", state.config.scopeScale },
                        { "tagCritSneak", state.config.tags.critSneak },
                        { "tagBodyPart", state.config.tags.bodyPart },
                        { "blockedDamage", state.config.blockedDamage },
                        { "colorHitKind", state.config.colors.hitKind },
                        { "colorByDamageType", state.config.colors.byDamageType } } } };
        }

        /**
         * Spawns test numbers in front of the HMD, at a distance in game units, spread over fake Targets placed side by
         * side, number i on Target i % targets, each a little off its Target's point so a burst doesn't stack. With scope,
         * along the scope camera's axis instead, the Targets spread along its right, and with ref at a reference's torso
         * point; both exactly, with no jitter, to check where a scoped number lands on the lens.
         */
        nlohmann::json spawnTestNumbers(const nlohmann::json& args)
        {
            static std::mt19937 random{ std::random_device{}() };

            const int value = static_cast<int>(std::lround(argNumber(args, "damage", 25.0f)));
            const int count = std::clamp(static_cast<int>(argNumber(args, "count", 1.0f)), 1, MAX_SPAWN_COUNT);
            const int targets = std::clamp(static_cast<int>(argNumber(args, "targets", 4.0f)), 1, MAX_FAKE_TARGETS);
            const float distance = std::clamp(argNumber(args, "distance", 250.0f), 30.0f, 5000.0f);

            const auto hmd = hmdPosition();
            RE::NiPoint3 origin = hmd;
            RE::NiPoint3 forward{ 0.0f, 1.0f, 0.0f };
            RE::NiPoint3 right;
            RE::NiPoint3 drop{ 0.0f, 0.0f, -10.0f };
            float spread = 0.05f;
            if (devbench::argBool(args, "scope")) {
                const auto view = scopeView();
                if (!view) {
                    throw std::runtime_error("no scope camera and lens to read");
                }
                origin = toNiPoint3(view->cameraPosition);
                forward = toNiPoint3(view->cameraForward);
                right = toNiPoint3(view->cameraRight);
                drop = {};
                spread = 0.0f;
            } else {
                if (const auto nodes = game::getVRPlayerNodes(); nodes && nodes->hmdNode) {
                    // the node's Y axis in the world: a row of its world rotation, as the framework reads the HMD's axes
                    const auto& rotation = nodes->hmdNode->world.rotate;
                    forward = { rotation.entry[1][0], rotation.entry[1][1], rotation.entry[1][2] };
                }
                forward.z = 0.0f;
                forward.Unitize();
                right = { forward.y, -forward.x, 0.0f };
            }
            std::optional<RE::NiPoint3> refPoint;
            if (!devbench::argString(args, "ref").empty()) {
                refPoint = torsoPoint(actorArgument(args)).at;
                spread = 0.0f;
            }

            const float blocked = argNumber(args, "blocked", 0.0f);
            const auto bodyPart = upperCase(devbench::argString(args, "tag"));
            const auto typeName = devbench::argString(args, "type");
            const auto damageType = game::damageKindFromId(typeName);
            if (!typeName.empty() && !damageType) {
                throw std::invalid_argument(std::format("'{}' is no damage type: physical, energy, fire, cryo, electrical, radiation or poison", typeName));
            }
            std::uniform_real_distribution<float> jitter(-spread, spread);
            const bool total = devbench::argBool(args, "accumulated");
            int added = 0;
            for (int i = 0; i < count; ++i) {
                const int target = i % targets;
                const float side = (static_cast<float>(target) - static_cast<float>(targets - 1) / 2.0f) * distance * 0.15f;
                const RE::NiPoint3 offset{ jitter(random), jitter(random), jitter(random) };
                const auto at = refPoint ? *refPoint + right * side : origin + forward * distance + right * side + drop + offset * distance;
                const NumberContent content{ .value = value,
                    .amount = static_cast<float>(value),
                    .crit = devbench::argBool(args, "crit"),
                    .sneak = devbench::argBool(args, "sneak"),
                    .target = FAKE_TARGET_BASE + static_cast<TargetKey>(target + 1),
                    .blocked = blocked,
                    .bodyPart = bodyPart,
                    .damageType = damageType,
                    .tick = devbench::argBool(args, "tick"),
                    .total = total };
                if (total && g_floatingDamage.addToTotal(content)) {
                    ++added;
                    continue;
                }
                g_floatingDamage.spawnNumber({ .content = content, .position = toVec3(at), .hmd = toVec3(hmd) });
            }
            return { { "spawned", count - added }, { "addedToTotals", added }, { "targets", targets }, { "live", g_floatingDamage.pool().liveCount() } };
        }

        /**
         * How a ray ended, as a word.
         */
        const char* rayEndName(const game::RayEnd end)
        {
            switch (end) {
            case game::RayEnd::Clear:
                return "clear";
            case game::RayEnd::Hit:
                return "hit";
            case game::RayEnd::CastLimit:
                return "castLimit";
            default:
                return "noWorld";
            }
        }

        /**
         * A thing a ray met, as JSON: its collision layer, how far along the ray, its node, and the reference it is of.
         */
        nlohmann::json rayHitJson(const game::RayHit& hit)
        {
            const auto ref = hit.object ? RE::TESObjectREFR::FindReferenceFor3D(hit.object.get()) : nullptr;
            return { { "layer", RE::CollisionLayers::GetName(hit.filter) },
                { "distance", hit.distance },
                { "node", hit.object ? nlohmann::json(hit.object->name.c_str()) : nlohmann::json(nullptr) },
                { "ref", ref ? nlohmann::json(std::format("{:#x}", ref->GetFormID())) : nlohmann::json(nullptr) } };
        }

        /**
         * Runs the line-of-sight test from the HMD to a reference's Tick number spawn point (an actor's torso, or above its
         * head with sAnchor head) and reports what its ray passed through and the cover that stopped it, optionally with
         * another collision filter than the mod's.
         */
        nlohmann::json testSight(const nlohmann::json& args)
        {
            auto& ref = refArgument(args);
            const auto filterArg = devbench::argString(args, "filter");
            const auto filter = filterArg.empty() ? RE::CollisionLayers::ITEM_PICK_FILTER : static_cast<std::uint32_t>(std::stoul(filterArg, nullptr, 16));

            const auto actor = ref.As<RE::Actor>();
            const auto to = actor ? streamSpawnPoint(*actor, g_config.anchor).at : ref.data.location;
            const auto from = hmdPosition();
            std::vector<game::RayHit> passed;
            const auto result = castSight(from, to, &passed, filter);
            auto passedJson = nlohmann::json::array();
            for (const auto& hit : passed) {
                passedJson.push_back(rayHitJson(hit));
            }
            return { { "clear", !result.hit },
                { "end", rayEndName(result.end) },
                { "cover", result.hit ? rayHitJson(*result.hit) : nlohmann::json(nullptr) },
                { "passed", passedJson },
                { "length", (to - from).Length() },
                { "filter", std::format("{:#010x}", filter) },
                { "from", { from.x, from.y, from.z } },
                { "to", { to.x, to.y, to.z } } };
        }

        /**
         * A reference's spawn points as the mod finds them now (its torso, above its head), beside its 3D root's world bound
         * and scale and its position, to check which rule a kind of Target takes.
         */
        nlohmann::json describeAnchor(const nlohmann::json& args)
        {
            const auto actor = &actorArgument(args);
            const auto& position = actor->data.location;
            nlohmann::json bound = nullptr;
            if (const auto root = actor->Get3D()) {
                const auto& worldBound = root->worldBound;
                bound = { { "center", { worldBound.center.x, worldBound.center.y, worldBound.center.z } }, { "radius", worldBound.fRadius }, { "scale", root->world.scale } };
            }
            return { { "torso", pointJson(torsoPoint(*actor)) },
                { "head", pointJson(headPoint(*actor)) },
                { "bound", bound },
                { "position", { position.x, position.y, position.z } } };
        }

        /**
         * An actor's body parts as its race has them, by part type (the damageLimb a Hit reports): the record's own name, the
         * name VATS shows, the limb it is of, and the body part Tag the mod makes of it.
         */
        nlohmann::json describeBodyParts(const nlohmann::json& args)
        {
            const auto actor = &actorArgument(args);
            const auto race = actor->race;
            const auto data = actor->GetBodyPartData();
            auto parts = nlohmann::json::array();
            for (int limb = 0; limb < static_cast<int>(std::extent_v<decltype(RE::BGSBodyPartData::partArray)>); ++limb) {
                const auto part = game::getBodyPart(*actor, limb);
                if (!part) {
                    continue;
                }
                const auto& partData = part->data;
                const auto av = partData.actorValue;
                const auto limbKind = game::getLimb(*actor, limb);
                parts.push_back({ { "limb", limb },
                    { "recordName", part->partName.empty() ? std::string() : game::gameTextToUtf8(part->partName) },
                    { "name", game::getBodyPartName(*actor, limb) },
                    { "limbKind", limbKind ? nlohmann::json(game::limbId(*limbKind)) : nlohmann::json(nullptr) },
                    { "tag", bodyPartTag(*actor, limb) },
                    { "toHitChance", partData.toHitChance },
                    { "flags", std::format("{:#04x}", partData.flags) },
                    { "healthPercent", partData.healthPercent },
                    { "actorValue", av ? av->GetFormEditorID() : "" },
                    { "targetName", part->targetName.c_str() },
                    { "nodeName", part->nodeName.c_str() } });
            }
            return { { "race", race ? std::format("{:#x}", race->GetFormID()) : "" },
                { "raceEditorID", race ? race->GetFormEditorID() : "" },
                { "bodyPartData", data ? std::format("{:#x}", data->GetFormID()) : "" },
                { "parts", parts } };
        }

        /**
         * Every damage type form of the load order, as the data handler holds them: its form ID, editor ID, resistance actor
         * value and the color type the mod takes it for.
         */
        nlohmann::json listDamageTypes(const nlohmann::json&)
        {
            const auto data = RE::TESDataHandler::GetSingleton();
            if (!data) {
                throw std::runtime_error("no data handler");
            }
            auto types = nlohmann::json::array();
            for (const auto form : data->GetFormArray<RE::BGSDamageType>()) {
                if (!form) {
                    continue;
                }
                const auto resistance = form->data.resistance;
                const std::string_view editorId = form->GetFormEditorID();
                types.push_back({ { "form", std::format("{:08X}", form->GetFormID()) },
                    { "editorId", editorId },
                    { "resistance", resistance ? resistance->GetFormEditorID() : "" },
                    { "colorType", game::damageKindId(game::getDamageKind(*form).value_or(DamageType::Physical)) } });
            }
            return { { "count", types.size() }, { "types", types } };
        }
    }

    /**
     * Describes the mod to its devbench tool, and adds its actions and state.
     */
    void installDevBench()
    {
        // an agent picks the mod's tool by this line, so name the features someone would ask about
        devbench::setToolDescription(
            "FloatingDamageVR: floating damage numbers over actors hit in VR - the capture of Hits (the framework's hits, Source class, sSources filter, "
            "pellet merging) and of damage over time (the framework's losses of health with no hit, Ticks of fire, poison and bleed gathered into streams), spawn points (impact, "
            "torso, "
            "above the head: head bones per kind of actor), the line-of-sight and distance checks at spawn (raycast from the HMD), the number pool (live numbers per Target, "
            "limits, eviction, the running total per Target of sMode accumulated), their draw with Tags (CRIT, SNEAK, body part names from the race) and Blocked Damage, mapped "
            "onto the "
            "vanilla scope's lens "
            "while scoped, their color (crit, sneak, the Hit's damage type "
            "from its damage type forms, damage over time's own color), and test numbers spawned in front of the HMD");
        // the config's main section is [General], not the mod's name, which devbench's config actions default to
        devbench::setDefaultConfigSection(Config::DEFAULT_SECTION);

        devbench::addAction({ .name = "spawn",
            .description = "spawn: test Damage Numbers in front of the HMD, spread over fake Targets side by side (number i on Target i % targets), so both "
                           "limits can be tried: 60 over 4 Targets meets iMaxTotal, 20 on 1 iMaxPerTarget. They age, drift, fade and evict as real ones. "
                           "scope puts them along the scope camera's axis and ref at an actor's torso, exactly, to check where scoped numbers land on the lens",
            .arguments = { { "damage", devbench::argument("number", "spawn: the value shown, 25 by default") },
                { "crit", devbench::argument("boolean", "spawn: a critical hit") },
                { "sneak", devbench::argument("boolean", "spawn: a sneak attack") },
                { "blocked", devbench::argument("number", "spawn: Blocked Damage, drawn beside the number with bBlockedDamage when 1 or more") },
                { "tag", devbench::argument("string", "spawn: a body part Tag's text (ARM), drawn under the number with bTagBodyPart") },
                { "type", devbench::argument("string", "spawn: a damage type (physical, energy, fire, cryo, electrical, radiation, poison), colored with bColorByDamageType") },
                { "tick",
                    devbench::argument("boolean", "spawn: a damage-over-time (Tick stream) number, colored cDamageOverTime with bColorHitKind whatever crit, sneak and type say") },
                { "accumulated",
                    devbench::argument("boolean",
                        "spawn: as sMode accumulated, whatever the config says: each number adds to its fake Target's live total, and starts one where there is none") },
                { "count", devbench::argument("integer", "spawn: how many numbers, 1 by default, at most 200") },
                { "targets", devbench::argument("integer", "spawn: how many fake Targets the count is spread over, 4 by default, at most 30") },
                { "distance", devbench::argument("number", "spawn: game units in front of the HMD, 250 by default (70 a meter)") },
                { "scope",
                    devbench::argument("boolean",
                        "spawn: along the scope camera's axis instead of the HMD's, while scoped, exactly (no jitter), the Targets spread along its right") },
                { "ref", devbench::argument("string", "spawn: at this actor's torso point (form ID in hex), exactly, instead of in front of the HMD") } },
            .handler = spawnTestNumbers });

        devbench::addAction({ .name = "sight",
            .description = "sight: the bLineOfSight test from the HMD to a reference's Tick spawn point (its torso, above its head with sAnchor head): clear, how "
                           "the ray ended (clear, hit, castLimit, noWorld), the cover that stopped it and the bodies and see-through things it passed through (each its "
                           "collision layer, distance in game units from the HMD, node and reference), and the line's length",
            .arguments = { { "ref", devbench::argument("string", "sight, anchor: the reference's form ID in hex") },
                { "filter", devbench::argument("string", "sight: a collision filter word in hex to cast with instead of the mod's 0x02420028") } },
            .handler = testSight });

        devbench::addAction({ .name = "anchor",
            .description =
                "anchor: an actor's spawn points now, each its point (at), rule (comBone, gameTorso: where the game has its torso, headBone, topBone: the highest bone under COM, "
                "boundTop, position: no 3D) and bone: torso (Tick numbers and explosions with sAnchor hit) and head (every number with sAnchor head); with its 3D "
                "root's world bound and scale, and its position",
            .arguments = { { "ref", devbench::argument("string", "sight, anchor: the reference's form ID in hex") } },
            .handler = describeAnchor });

        devbench::addAction({ .name = "bodyparts",
            .description = "bodyparts: an actor's race, its BGSBodyPartData and its body parts by part type (the limb a Hit reports): the record's own name, the "
                           "name VATS shows (empty for a part that is no limb, a foot's is its leg's), the limb it is of (limbKind), and the body part Tag made of it "
                           "(side dropped, in capitals)",
            .arguments = { { "ref", devbench::argument("string", "sight, anchor, bodyparts: the reference's form ID in hex") } },
            .handler = describeBodyParts });

        devbench::addAction({ .name = "damagetypes",
            .description = "damagetypes: every damage type form of the load order (form, editorId, resistance actor value) and the color type the mod maps it to "
                           "(colorType: physical, energy, fire, cryo, electrical, radiation, poison; one that no such resistance stops is physical)",
            .handler = listDamageTypes });

        devbench::setStateProvider<ModState>(
            "numbers: live (counting toward the limits) and evicting (fading out after a limit) counts, listed, perTarget counts (targets as hex keys; spawn's "
            "fake ones are 0xffff0001 up), and list (up to 100, oldest first: serial, value, target, age in game seconds, alpha, evicted, total: a running "
            "total of sMode accumulated, hits: the Hits it holds, shownFor: game seconds since its last Hit, which its fade counts from, follows: hit (the Target's position, with "
            "an offset) or "
            "head (its head point) for a total that moves with its Target, else null, origin: where it is now, before the drift); recent: the last 8 "
            "spawned or added to a total, newest first, a total as the Hit left it (value, target, crit, sneak, position after the lift, color, size, blocked before rounding, "
            "bodyPart (the Tag text made from "
            "the race), tag (the Tag line the config shows now), damageType (a Hit's, null for a Tick's), tick (a Tick stream's number, colored cDamageOverTime), total, "
            "totalHits, origin: null for "
            "a test number, else sourceClass (player, "
            "ally, other, none), source, hits merged, amount before rounding, limb, fatal, explosion, point: the rule that placed it, as anchor names "
            "them, plus impact, and bone, null with addedToTotal: a Hit added to a live total, which takes no spawn point and no distance or sight check); capture: records "
            "drained this frame (depth), "
            "the last frame with any (lastDepth, lastDepthFramesAgo), and since the session loaded the Hits seen, numbers shown and records dropped by "
            "reason (outOfRange: beyond fMaxDistance, never while scoped, outOfSight: cover between the HMD and the spawn point, with bLineOfSight); recent origin.kind is hit or "
            "tick (for a tick, "
            "hits is the Ticks gathered); streams: the open Tick streams (target, source, sourceClass, "
            "gathered since the last number, ticks in it, untilNext and idle in game seconds, total, shown); capture.ticks: Tick records, numbers shown, "
            "dropped by reason; capture.losses: losses of health taken as Ticks, and a Hit's own, left out (ofHits: as many as the Hits that did damage); clock: frameDelta and "
            "gameTime (game seconds the numbers aged, 0 a frame while paused), paused, scoped (the game's ScopeMenu is "
            "open); render: layer (onTop or "
            "occluded, by bHideBehindWorld; scoped while scoped: drawn at Submit, over the lens), drawn "
            "last frame, lens: null unless the numbers were mapped onto the scope's lens last frame, else the lens's shape (disc, or square for a Recon scope), center and radius "
            "(a square's half side, game units), the "
            "scope camera's halfWidth and halfHeight (tangents) and offLens (numbers "
            "hidden as the lens doesn't show their point), labels: each number drawn with a Tag or Blocked Damage last frame (serial, distance, numberCapital, numberWidth in game "
            "units; tag: text, "
            "capital, scale, centerRight and centerUp of its center from the number's; blocked: text, capital, scale, gap from the number's right edge, centerUp; "
            "all but capital in the number's capital height); config: enabled, sources, mode, anchor, "
            "sizeGrowth (effective), hideBehindWorld, mergePellets, maxDistance (m), lineOfSight, damageOverTime, dotInterval, dotIdle (s), textScale, scopeScale, tagCritSneak, "
            "tagBodyPart, blockedDamage, colorHitKind, colorByDamageType, as the mod read them",
            captureState,
            stateJson);
    }
}
