#include "FloatingDamageVR.h"

#include "core/devbench/DevBench.h"
#include "core/game/GameUtils.h"
#include "core/game/PlayerNodes.h"

// F4SE's entry points, which hand its calls to the mod: the framework sets up logging and the config, then calls onModLoaded
F4CF_PLUGIN_EXPORTS()

namespace floating_damage
{
    /**
     * F4SE load, before the game's data loads: register Papyrus functions and install hooks, and describe the mod to its
     * devbench tool.
     */
    void FloatingDamageVR::onModLoaded(const F4SE::LoadInterface*)
    {
        // an agent picks the mod's tool by this line, so name the features someone would ask about
        devbench::setToolDescription("FloatingDamageVR: TODO what the mod does");
    }

    /**
     * Once, when the game finishes loading: set up what lives for the whole run, such as the VR UI.
     */
    void FloatingDamageVR::onGameLoaded()
    {
        //noop
    }

    /**
     * On a new game and on every save load: reset the state of the session before.
     */
    void FloatingDamageVR::onGameSessionLoaded()
    {
        //noop
    }

    /**
     * Every frame, from the game's main loop.
     */
    void FloatingDamageVR::onFrameUpdate()
    {
        // every frame, at the main menu and while a game loads too, where there is no player to read
        if (!game::isPlayerLoaded()) {
            return;
        }

        // TODO: add logic
    }
}
