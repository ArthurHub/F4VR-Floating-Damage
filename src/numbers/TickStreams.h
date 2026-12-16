#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "numbers/DamageRecord.h"

// From Tick records to the Damage Numbers they show: Ticks gather into a stream per Target and Source, which shows its
// whole points every fDotInterval of game time and flushes the rest when it goes idle or its Tick kills the Target. Plain
// std, unit tested in tests/numbers/; the mod feeds it each frame's records and game time, and spawns what it returns.
namespace floating_damage
{
    /**
     * The config values the Tick streams read, copied from the config on the game thread each frame.
     */
    struct TickSettings
    {
        bool enabled = true;
        bool damageOverTime = true;
        ShownSources sources = ShownSources::Allies;
        // seconds of game time between a stream's numbers, and with no Tick before it ends
        float interval = 1.0f;
        float idle = 0.25f;
    };

    /**
     * A Damage Number to spawn for a stream's Ticks.
     */
    struct TickNumber
    {
        int value = 0;
        // the exact amount it shows, carried fraction included, before rounding
        float amount = 0.0f;
        // the Target's form ID and its handle's native value, which the game thread resolves to place the number
        std::uint32_t target = 0;
        std::uint32_t targetHandle = 0;
        std::uint32_t source = 0;
        SourceClass sourceClass = SourceClass::None;
        // the Ticks gathered since the stream's last number
        int ticks = 0;
        // its stream's Tick killed the Target
        bool fatal = false;
    };

    /**
     * An open stream: the Ticks of one Source on one Target, gathering toward its next number.
     */
    struct TickStream
    {
        std::uint32_t target = 0;
        // the Target's handle's native value, which the game thread resolves to place its numbers and drop it on unload
        std::uint32_t targetHandle = 0;
        std::uint32_t source = 0;
        SourceClass sourceClass = SourceClass::None;
        // the amount since its last number, the carried fraction included, and the Ticks in it
        float gathered = 0.0f;
        int ticks = 0;
        // seconds of game time until its next number, and since its last Tick
        float untilNext = 0.0f;
        float idle = 0.0f;
        // the whole stream's amount and numbers, for the devbench state
        float total = 0.0f;
        int shown = 0;
    };

    /**
     * What happened to the Tick records, counted for the devbench state.
     */
    struct TickCounts
    {
        int records = 0;
        // numbers shown, and the flushes that came to less than 1
        int shown = 0;
        int belowOne = 0;
        // records dropped: bEnabled or bDamageOverTime off, sSources, a Target already dead
        int disabled = 0;
        int sources = 0;
        int deadBefore = 0;

        TickCounts& operator+=(const TickCounts& other);
    };

    /**
     * The open Tick streams, on the game thread.
     */
    class TickStreams
    {
    public:
        std::vector<TickNumber> update(std::span<const DamageRecord> records, float delta, const TickSettings& settings, TickCounts* counts = nullptr);
        void dropTarget(std::uint32_t target);
        void clear();

        const std::vector<TickStream>& streams() const
        {
            return _streams;
        }

    private:
        void advance(float delta, const TickSettings& settings, std::vector<TickNumber>& out, TickCounts& counts);
        void gather(const DamageRecord& record, const TickSettings& settings, std::vector<TickNumber>& out, TickCounts& counts);
        TickStream& streamOf(const DamageRecord& record, const TickSettings& settings);
        void flushTarget(const TickStream& killing, std::vector<TickNumber>& out, TickCounts& counts);

        std::vector<TickStream> _streams;
    };
}
