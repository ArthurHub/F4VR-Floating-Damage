#include "FloatingDamageVR.h"

#include "core/game/GameUtils.h"
#include "core/game/PlayerNodes.h"
#include "devbench/FloatingDamageDevBench.h"
#include "game/GameClock.h"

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
     * Starts a Damage Number in the pool, on the game thread, and keeps it in the recent numbers the devbench state shows.
     */
    void FloatingDamageVR::spawnNumber(const SpawnRequest& request)
    {
        const auto number = _pool.spawn(request, poolSettings());
        _recent.push_front({ number, numberColor(number) });
        if (_recent.size() > RECENT_NUMBERS) {
            _recent.pop_back();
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
     * Once, when the game finishes loading: set up what lives for the whole run, such as the VR UI.
     */
    void FloatingDamageVR::onGameLoaded()
    {
        //noop
    }

    /**
     * On a new game and on every save load: the numbers of the session before go.
     */
    void FloatingDamageVR::onGameSessionLoaded()
    {
        _pool.clear();
        _recent.clear();
    }

    /**
     * Every frame, from the game's main loop: ages the numbers by the frame's game time and draws them.
     */
    void FloatingDamageVR::onFrameUpdate()
    {
        // every frame, at the main menu and while a game loads too, where there is no player to read
        if (!game::isPlayerLoaded()) {
            _renderer.hide();
            return;
        }

        const auto settings = poolSettings();
        _lastFrameDelta = gameFrameDelta();
        _gameTime += _lastFrameDelta;
        _pool.advance(_lastFrameDelta, settings);
        _renderer.draw(_pool, settings);
    }
}
