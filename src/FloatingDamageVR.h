#pragma once

#include "Config.h"
#include "capture/DamageCapture.h"
#include "core/ModBase.h"
#include "numbers/HitAggregation.h"
#include "numbers/NumberPool.h"
#include "numbers/TickStreams.h"
#include "render/NumberRenderer.h"
#include "render/SpawnPoint.h"

namespace floating_damage
{
    /**
     * Where a game-made number came from, kept for the devbench state so a fight's numbers can be checked against its Hits.
     */
    struct NumberOrigin
    {
        // a Hit's number, or a Tick stream's
        RecordKind kind = RecordKind::Hit;
        SourceClass sourceClass = SourceClass::None;
        std::uint32_t source = 0;
        // the Hits it merges (a stream's: the Ticks it gathered), and their exact health damage before rounding
        int hits = 1;
        float amount = 0.0f;
        int limb = NO_LIMB;
        bool fatal = false;
        bool explosion = false;
        // the rule that placed its spawn point, and the bone for a bone's rule
        PointRule rule = PointRule::Impact;
        std::string bone;
        // a Hit added to its Target's live total (sMode accumulated), which took no spawn point
        bool added = false;
    };

    /**
     * A number as it spawned, kept for the devbench state: the number, the color it took, and its origin (none for a test
     * number of devbench's spawn).
     */
    struct RecentNumber
    {
        DamageNumber number;
        render::Color color;
        std::optional<NumberOrigin> origin;
    };

    /**
     * What the capture's records came to since the session loaded, for the devbench state.
     */
    struct CaptureStats
    {
        // records drained this frame, and in the last frame that had any, and that frame's number
        int depth = 0;
        int lastDepth = 0;
        std::uint64_t lastDepthFrame = 0;
        std::uint64_t frame = 0;
        HitCounts hits;
        // records dropped before the aggregation: no player loaded, or a Target handle that no longer resolves
        int noPlayer = 0;
        int unresolved = 0;
        // numbers dropped at spawn: beyond fMaxDistance, or with no line of sight from the HMD
        int outOfRange = 0;
        int outOfSight = 0;
        TickCounts ticks;
        // Tick numbers dropped at spawn beyond fMaxDistance or with no line of sight, and streams dropped as their Target
        // unloaded
        int ticksOutOfRange = 0;
        int ticksOutOfSight = 0;
        int streamsUnloaded = 0;
    };

    class FloatingDamageVR : public ModBase
    {
    public:
        // 64 bytes of trampoline for the mod's own hooks, 14 each; the framework's hooks have theirs beside it
        FloatingDamageVR()
            : ModBase(Version::PROJECT, Version::NAME, &g_config, { .trampolineAllocationSize = 64, .setupMainGameLoop = true })
        {}

        void spawnNumber(const SpawnRequest& request, const std::optional<NumberOrigin>& origin = std::nullopt);
        bool addToTotal(const NumberContent& hit, const std::optional<Relocation>& landed = std::nullopt, const std::optional<NumberOrigin>& origin = std::nullopt);

        // game thread: what the devbench state reads
        const CaptureStats& captureStats() const
        {
            return _captureStats;
        }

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

        const TickStreams& tickStreams() const
        {
            return _ticks;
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
        void rememberNumber(const DamageNumber& number, const std::optional<NumberOrigin>& origin);
        void drainCapture(bool playerLoaded);
        void spawnHitNumbers();
        void followTargets();
        void dropUnloadedStreams();
        void spawnTickNumbers();

        // the numbers spawned last, newest first, at most this many
        static constexpr std::size_t RECENT_NUMBERS = 8;

        // game thread
        // this frame's drained records, and those whose Target resolved, beside that Target
        std::vector<DamageRecord> _drained;
        std::vector<DamageRecord> _records;
        std::vector<RE::NiPointer<RE::Actor>> _targets;
        CaptureStats _captureStats;
        TickStreams _ticks;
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
