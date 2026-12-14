#pragma once

#include "Config.h"
#include "core/ModBase.h"
#include "numbers/NumberPool.h"
#include "render/NumberRenderer.h"

namespace floating_damage
{
    /**
     * A number as it spawned, kept for the devbench state: the number and the color it took.
     */
    struct RecentNumber
    {
        DamageNumber number;
        render::Color color;
    };

    class FloatingDamageVR : public ModBase
    {
    public:
        // 64 bytes of trampoline for the mod's own hooks, 14 each; the framework's hooks have theirs beside it
        FloatingDamageVR()
            : ModBase(Version::PROJECT, Version::NAME, &g_config, { .trampolineAllocationSize = 64, .setupMainGameLoop = true })
        {}

        void spawnNumber(const SpawnRequest& request);

        // game thread: what the devbench state reads
        const NumberPool& pool() const
        {
            return _pool;
        }

        const NumberRenderer& renderer() const
        {
            return _renderer;
        }

        const std::deque<RecentNumber>& recentNumbers() const
        {
            return _recent;
        }

        float lastFrameDelta() const
        {
            return _lastFrameDelta;
        }

        double gameTime() const
        {
            return _gameTime;
        }

    protected:
        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;

    private:
        // the numbers spawned last, newest first, at most this many
        static constexpr std::size_t RECENT_NUMBERS = 8;

        // game thread
        NumberPool _pool;
        NumberRenderer _renderer;
        std::deque<RecentNumber> _recent;
        float _lastFrameDelta = 0.0f;
        // seconds of game time the numbers aged since the game loaded
        double _gameTime = 0.0;
    };

    // The mod's one instance: constructing it makes it ModBase::get(), which the F4SE exports call
    inline FloatingDamageVR g_floatingDamage;

    PoolSettings poolSettings();
}
