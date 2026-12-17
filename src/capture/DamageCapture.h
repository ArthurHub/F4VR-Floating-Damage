#pragma once

#include "numbers/DamageRecord.h"

namespace floating_damage
{
    /**
     * What the HandleHealthDamage patch did with its calls since the session loaded, for the devbench state.
     */
    struct PatchCounts
    {
        // calls queued as Ticks, and calls dropped as a Hit's own
        int ticks = 0;
        int hitCalls = 0;
        // of hitCalls, those matched by Target alone, their amount not the Hit's: a kill's overkill past the -30 a dead
        // actor's health stops at, a Hit on a corpse already there
        int looseHitCalls = 0;
        // Hits the sink remembered whose call never came: forgotten after a frame, or pushed out of a full list
        int unmatchedHits = 0;
    };

    /**
     * The records the capture pushes from the game's worker threads, drained once a frame on the game thread. The frame
     * number is the queue's own counter: the drain advances it inside the lock a push reads it under, so the records of one
     * frame number are always drained together and a blast's pellets are never split over two drains.
     */
    class DamageQueue
    {
    public:
        static DamageQueue& get()
        {
            static DamageQueue instance;
            return instance;
        }

        std::uint64_t push(const DamageRecord& record);
        void drain(std::vector<DamageRecord>& out);

        // the frame number records are queued in now, read without the lock
        std::uint64_t frame() const
        {
            return _frame.load(std::memory_order_relaxed);
        }

    private:
        DamageQueue() = default;

        std::mutex _lock;
        std::vector<DamageRecord> _records;
        // advanced only inside the lock; atomic so the patch can read it without
        std::atomic<std::uint64_t> _frame = 0;
    };

    SourceClass classifySource(const RE::Actor* source);
    void registerHitSink();
    void installTickPatch();
    PatchCounts patchCounts();
    void resetPatchCounts();
}
