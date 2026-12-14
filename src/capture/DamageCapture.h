#pragma once

#include "numbers/DamageRecord.h"

namespace floating_damage
{
    /**
     * A record as queued: the plain record, and the Target's handle, which the game thread resolves when it drains.
     */
    struct CapturedRecord
    {
        RE::ActorHandle target;
        DamageRecord record;
    };

    /**
     * The records the capture pushes from the game's worker threads, drained once a frame on the game thread. The frame
     * number is the queue's own counter: the drain advances it inside the lock a push stamps under, so the records of one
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

        std::uint64_t push(const RE::ActorHandle& target, DamageRecord record);
        void drain(std::vector<CapturedRecord>& out);

    private:
        DamageQueue() = default;

        std::mutex _lock;
        std::vector<CapturedRecord> _records;
        std::uint64_t _frame = 0;
    };

    SourceClass classifySource(const RE::Actor* source);
    void registerHitSink();
}
