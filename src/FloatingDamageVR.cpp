#include "FloatingDamageVR.h"

#include "core/game/GameUtils.h"
#include "core/game/PlayerNodes.h"
#include "core/perf/Perf.h"
#include "devbench/FloatingDamageDevBench.h"
#include "game/GameClock.h"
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
            auto target = handle.get();
            if (!target) {
                ++stats.unresolved;
                continue;
            }
            _records.push_back(record);
            _targets.push_back(std::move(target));
        }
    }

    /**
     * Spawns this frame's Hit numbers: the drained records through the filters and pellet merging, each placed at its
     * impact (an explosion's at the Target's torso) and dropped beyond fMaxDistance from the HMD.
     */
    void FloatingDamageVR::spawnHitNumbers()
    {
        F4CF_PERF_SCOPE("spawnHitNumbers");
        if (_records.empty()) {
            return;
        }
        const HitSettings settings{ .enabled = g_config.enabled, .sources = g_config.sources, .mergePellets = g_config.mergePellets };
        const auto numbers = aggregateHits(_records, settings, &_captureStats.hits);
        if (numbers.empty()) {
            return;
        }

        const auto hmd = hmdPosition();
        for (const auto& number : numbers) {
            const auto& target = _targets[number.record];
            const auto at = hitSpawnPoint(*target, number);
            if (!withinDistance(at, hmd, g_config.maxDistance)) {
                ++_captureStats.outOfRange;
                continue;
            }
            spawnNumber({ .value = number.value, .position = toVec3(at), .hmd = toVec3(hmd), .crit = number.crit, .sneak = number.sneak, .target = number.target },
                NumberOrigin{ .sourceClass = number.sourceClass,
                    .source = number.source,
                    .hits = number.hits,
                    .amount = number.amount,
                    .blocked = number.blocked,
                    .limb = number.limb,
                    .fatal = number.fatal,
                    .explosion = _records[number.record].explosion });
        }
    }

    /**
     * F4SE load, before the game's data loads: register Papyrus functions and install hooks, and set up the mod's devbench
     * tool.
     */
    void FloatingDamageVR::onModLoaded(const F4SE::LoadInterface*)
    {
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
     * On a new game and on every save load: the numbers of the session before go, and the capture's counts start over.
     */
    void FloatingDamageVR::onGameSessionLoaded()
    {
        _pool.clear();
        _recent.clear();
        _captureStats = {};
    }

    /**
     * Every frame, from the game's main loop: drains the capture, ages the numbers by the frame's game time, spawns the
     * frame's Hit numbers and draws them.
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
        _pool.advance(_lastFrameDelta, settings);
        spawnHitNumbers();
        _renderer.draw(_pool, settings);
    }
}
