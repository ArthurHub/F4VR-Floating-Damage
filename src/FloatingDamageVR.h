#pragma once

#include "Config.h"
#include "core/ModBase.h"

namespace floating_damage
{
    class FloatingDamageVR : public ModBase
    {
    public:
        // 64 bytes of trampoline for the mod's own hooks, 14 each; the framework's hooks have theirs beside it
        FloatingDamageVR()
            : ModBase(Version::PROJECT, Version::NAME, &g_config, { .trampolineAllocationSize = 64, .setupMainGameLoop = true })
        {}

    protected:
        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;
    };

    // The mod's one instance: constructing it makes it ModBase::get(), which the F4SE exports call
    inline FloatingDamageVR g_floatingDamage;
}
