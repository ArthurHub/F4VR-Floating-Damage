#include "FloatingDamageVR.h"

#include "core/game/GameUtils.h"
#include "core/game/PlayerNodes.h"
#include "core/perf/Perf.h"
#include "devbench/FloatingDamageDevBench.h"
#include "game/BodyParts.h"
#include "game/GameClock.h"
#include "game/Scope.h"
#include "render/LineOfSight.h"
#include "render/SpawnPoint.h"

// F4SE's entry points, which hand its calls to the mod: the framework sets up logging and the config, then calls onModLoaded
F4CF_PLUGIN_EXPORTS()

namespace floating_damage
{
    /**
     * The pool's settings as the config has them now.
     */
    PoolSettings poolSettings()
    {
        return { .lifetime = g_config.lifetime,
            .driftScale = g_config.driftScale,
            .evictionFade = g_config.evictionFade,
            .liftCm = g_config.liftCm,
            .textScale = g_config.textScale,
            .sizeGrowth = g_config.sizeGrowth,
            .critSizeBoost = g_config.critSizeBoost,
            .maxSize = g_config.maxSize,
            .maxPerTarget = g_config.maxPerTarget,
            .maxTotal = g_config.maxTotal };
    }

    /**
     * The scope view to draw the numbers onto: none unscoped. Scoped with a camera or lens that can't be read, none too,
     * so the numbers draw as unscoped rather than vanish, and the log says so.
     */
    std::optional<ScopeView> currentScopeView()
    {
        if (!isScoped()) {
            return std::nullopt;
        }
        auto view = scopeView();
        if (!view) {
            logger::sampleWarn(10000, "Scoped, but the scope camera or lens can't be read: numbers draw as unscoped");
        }
        return view;
    }

    /**
     * Starts a Damage Number in the pool, on the game thread, and keeps it in the recent numbers the devbench state shows,
     * with where it came from.
     */
    void FloatingDamageVR::spawnNumber(const SpawnRequest& request, const std::optional<NumberOrigin>& origin)
    {
        const auto number = _pool.spawn(request, poolSettings());
        _recent.push_front({ number, numberColor(number), origin });
        if (_recent.size() > RECENT_NUMBERS) {
            _recent.pop_back();
        }
    }

    /**
     * Takes the records the capture queued since the last frame, every frame. While no player is loaded they are dropped,
     * so the queue does not grow through a load; else those whose Target still resolves are kept, beside it, for this
     * frame's numbers.
     */
    void FloatingDamageVR::drainCapture(const bool playerLoaded)
    {
        F4CF_PERF_SCOPE("drainCapture");
        DamageQueue::get().drain(_drained);
        _records.clear();
        _targets.clear();

        auto& stats = _captureStats;
        ++stats.frame;
        stats.depth = static_cast<int>(_drained.size());
        if (_drained.empty()) {
            return;
        }
        stats.lastDepth = stats.depth;
        stats.lastDepthFrame = stats.frame;
        if (!playerLoaded) {
            stats.noPlayer += stats.depth;
            return;
        }
        for (const auto& [handle, record] : _drained) {
            const auto ref = handle.get();
            const auto target = ref ? ref->As<RE::Actor>() : nullptr;
            if (!target) {
                ++stats.unresolved;
                continue;
            }
            _records.push_back(record);
            _targets.emplace_back(target);
            if (record.kind == RecordKind::Tick) {
                _streamTargets.insert_or_assign(record.target, handle);
            }
        }
    }

    /**
     * Spawns this frame's Hit numbers: the drained records through the filters and pellet merging, each placed at its
     * impact (an explosion's at the Target's torso), or above the Target's head with sAnchor head, and dropped beyond
     * fMaxDistance from the HMD (not while scoped) or, with bLineOfSight, when cover hides its spawn point from the HMD.
     * Each carries its Blocked Damage, body part Tag (none for an explosion) and damage type, shown or not by the config at
     * draw time.
     */
    void FloatingDamageVR::spawnHitNumbers()
    {
        F4CF_PERF_SCOPE("spawnHitNumbers");
        if (_records.empty()) {
            return;
        }
        const HitSettings settings{ .enabled = g_config.enabled, .sources = g_config.sources, .mergePellets = g_config.mergePellets };
        std::vector<HitNumber> numbers;
        {
            F4CF_PERF_SCOPE("aggregateHits");
            numbers = aggregateHits(_records, settings, &_captureStats.hits);
        }
        if (numbers.empty()) {
            return;
        }

        const auto hmd = hmdPosition();
        const bool scoped = isScoped();

        // a Target's point this frame for the numbers that spawn above its head or at its torso, not at their impact, and
        // whether it is in sight: unmerged pellets share them, and each would search the skeleton and cast again
        struct TargetPoint
        {
            std::uint32_t target = 0;
            SpawnPoint point;
            std::optional<bool> inSight;
        };

        std::vector<TargetPoint> targetPoints;
        for (const auto& number : numbers) {
            // the Hit with the most damage gives the body part, the impact and the damage type
            const auto& biggest = _records[number.recordIndex];
            const auto& target = _targets[number.recordIndex];
            TargetPoint* shared = nullptr;
            if (g_config.anchor == NumberAnchor::Head || !biggest.hasImpact) {
                auto it = std::ranges::find(targetPoints, number.target, &TargetPoint::target);
                if (it == targetPoints.end()) {
                    it = targetPoints.insert(targetPoints.end(), { .target = number.target, .point = hitSpawnPoint(*target, biggest, g_config.anchor) });
                }
                shared = &*it;
            }
            const auto point = shared ? shared->point : hitSpawnPoint(*target, biggest, g_config.anchor);
            const auto& at = point.at;
            if (!scoped && !withinDistance(at, hmd, g_config.maxDistance)) {
                ++_captureStats.outOfRange;
                continue;
            }
            if (g_config.lineOfSight) {
                const bool inSight = shared && shared->inSight ? *shared->inSight : hasLineOfSight(hmd, at);
                if (shared) {
                    shared->inSight = inSight;
                }
                if (!inSight) {
                    ++_captureStats.outOfSight;
                    continue;
                }
            }
            spawnNumber({ .content = { .value = number.value,
                              .crit = number.crit,
                              .sneak = number.sneak,
                              .target = number.target,
                              .blocked = number.blocked,
                              .bodyPart = biggest.explosion ? std::string{} : bodyPartTag(*target, biggest.limb),
                              .damageType = biggest.damageType },
                            .position = toVec3(at),
                            .hmd = toVec3(hmd) },
                NumberOrigin{ .sourceClass = number.sourceClass,
                    .source = number.source,
                    .hits = number.hits,
                    .amount = number.amount,
                    .limb = biggest.limb,
                    .fatal = number.fatal,
                    .explosion = biggest.explosion,
                    .rule = point.rule,
                    .bone = point.bone });
        }
    }

    /**
     * Drops the streams of each Target that unloaded (its handle no longer resolves, or it has no 3D), silently, with what
     * they gathered.
     */
    void FloatingDamageVR::dropUnloadedStreams()
    {
        std::erase_if(_streamTargets, [this](const auto& entry) {
            const auto ref = entry.second.get();
            if (ref && ref->Get3D()) {
                return false;
            }
            const auto before = _ticks.streams().size();
            _ticks.dropTarget(entry.first);
            _captureStats.streamsUnloaded += static_cast<int>(before - _ticks.streams().size());
            return true;
        });
    }

    /**
     * Gathers this frame's Ticks into their streams, aged by the frame's game time, and spawns the numbers they show, each
     * at its Target's torso, or above its head with sAnchor head, taken now; one beyond fMaxDistance from the HMD (not
     * while scoped), or hidden from it with bLineOfSight, is dropped with its amount.
     */
    void FloatingDamageVR::spawnTickNumbers()
    {
        F4CF_PERF_SCOPE("spawnTickNumbers");
        if (_records.empty() && _streamTargets.empty()) {
            return;
        }
        dropUnloadedStreams();
        const TickSettings settings{ .enabled = g_config.enabled,
            .damageOverTime = g_config.damageOverTime,
            .sources = g_config.sources,
            .interval = g_config.dotInterval,
            .idle = g_config.dotIdle };
        std::vector<TickNumber> numbers;
        {
            F4CF_PERF_SCOPE("updateStreams");
            numbers = _ticks.update(_records, _lastFrameDelta, settings, &_captureStats.ticks);
        }
        if (!numbers.empty()) {
            const auto hmd = hmdPosition();
            const bool scoped = isScoped();
            for (const auto& number : numbers) {
                const auto it = _streamTargets.find(number.target);
                const auto ref = it != _streamTargets.end() ? it->second.get() : nullptr;
                const auto target = ref ? ref->As<RE::Actor>() : nullptr;
                const auto point = target ? streamSpawnPoint(*target, g_config.anchor) : SpawnPoint{};
                const auto& at = point.at;
                if (!target || (!scoped && !withinDistance(at, hmd, g_config.maxDistance))) {
                    ++_captureStats.ticksOutOfRange;
                    continue;
                }
                if (g_config.lineOfSight && !hasLineOfSight(hmd, at)) {
                    ++_captureStats.ticksOutOfSight;
                    continue;
                }
                spawnNumber({ .content = { .value = number.value, .target = number.target, .tick = true }, .position = toVec3(at), .hmd = toVec3(hmd) },
                    NumberOrigin{ .kind = RecordKind::Tick,
                        .sourceClass = number.sourceClass,
                        .source = number.source,
                        .hits = number.ticks,
                        .amount = number.amount,
                        .fatal = number.fatal,
                        .rule = point.rule,
                        .bone = point.bone });
            }
        }
        // the Targets of streams that ended
        const auto& streams = _ticks.streams();
        std::erase_if(_streamTargets, [&streams](const auto& entry) {
            return std::ranges::none_of(streams, [&entry](const TickStream& stream) {
                return stream.target == entry.first;
            });
        });
    }

    /**
     * F4SE load, before the game's data loads: patches Actor::HandleHealthDamage for Ticks, and sets up the mod's devbench
     * tool.
     */
    void FloatingDamageVR::onModLoaded(const F4SE::LoadInterface*)
    {
        installTickPatch();
        installDevBench();
    }

    /**
     * Once, when the game finishes loading: registers the Hit sink, which lives for the whole run.
     */
    void FloatingDamageVR::onGameLoaded()
    {
        registerHitSink();
    }

    /**
     * On a new game and on every save load: the numbers and Tick streams of the session before go, and the capture's counts
     * start over.
     */
    void FloatingDamageVR::onGameSessionLoaded()
    {
        _pool.clear();
        _recent.clear();
        _ticks.clear();
        _streamTargets.clear();
        _captureStats = {};
        resetPatchCounts();
    }

    /**
     * Every frame, from the game's main loop: drains the capture, ages the numbers by the frame's game time, spawns the
     * frame's Hit numbers and its Tick streams' numbers, and draws them.
     */
    void FloatingDamageVR::onFrameUpdate()
    {
        // every frame, at the main menu and while a game loads too, where there is no player to read
        const bool playerLoaded = game::isPlayerLoaded();
        drainCapture(playerLoaded);
        if (!playerLoaded) {
            _renderer.hide();
            return;
        }

        const auto settings = poolSettings();
        _lastFrameDelta = gameFrameDelta();
        _gameTime += _lastFrameDelta;
        {
            F4CF_PERF_SCOPE("advancePool");
            _pool.advance(_lastFrameDelta, settings);
        }
        spawnHitNumbers();
        spawnTickNumbers();
        _renderer.draw(_pool, settings, currentScopeView());
    }
}
