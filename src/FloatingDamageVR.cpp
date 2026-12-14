#include "FloatingDamageVR.h"

#include "core/devbench/DevBench.h"
#include "core/game/GameUtils.h"
#include "core/game/PlayerNodes.h"

// F4SE's entry points, which hand its calls to the mod: the framework sets up logging and the config, then calls onModLoaded
F4CF_PLUGIN_EXPORTS()

namespace
{
    using namespace floating_damage;

    /**
     * The config values the mod's devbench state shows, as the members hold them after the last load, so an agent sees
     * what the mod read, not only what the file says.
     */
    struct ConfigState
    {
        bool enabled = false;
        ShownSources sources = ShownSources::Player;
        NumberAnchor anchor = NumberAnchor::Hit;
        float sizeGrowth = 0.0f;
    };

    /**
     * The config's word for a choice, as the shipped file writes it.
     */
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

    const char* toWord(const NumberAnchor anchor)
    {
        return anchor == NumberAnchor::Head ? "head" : "hit";
    }
}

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
        // the config's main section is [General], not the mod's name, which devbench's config actions default to
        devbench::setDefaultConfigSection(Config::DEFAULT_SECTION);
        devbench::setStateProvider<ConfigState>(
            "config: enabled, sources and anchor (the words of sSources and sAnchor), sizeGrowth (effective, 0 with bSizeByDamage off), as the mod read them",
            [](ConfigState& state) {
                state = { g_config.enabled, g_config.sources, g_config.anchor, g_config.sizeGrowth };
            },
            [](const ConfigState& state) -> nlohmann::json {
                return { { "config",
                    { { "enabled", state.enabled }, { "sources", toWord(state.sources) }, { "anchor", toWord(state.anchor) }, { "sizeGrowth", state.sizeGrowth } } } };
            });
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
