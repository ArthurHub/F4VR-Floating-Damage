#include "TickStreams.h"

#include <algorithm>
#include <cmath>

#include "numbers/HitAggregation.h"

namespace floating_damage
{
    namespace
    {
        TickNumber numberOf(const TickStream& stream, const int value, const bool fatal)
        {
            return { .value = value,
                .amount = stream.gathered,
                .target = stream.target,
                .targetHandle = stream.targetHandle,
                .source = stream.source,
                .sourceClass = stream.sourceClass,
                .ticks = stream.ticks,
                .fatal = fatal };
        }

        /**
         * A stream's last number when it ends: what it gathered since its last number, rounded to the nearest; none below 1.
         */
        void flushRest(const TickStream& stream, std::vector<TickNumber>& out, TickCounts& counts)
        {
            const auto value = static_cast<int>(std::lround(stream.gathered));
            if (value < 1) {
                ++counts.belowOne;
                return;
            }
            out.push_back(numberOf(stream, value, false));
            ++counts.shown;
        }
    }

    TickCounts& TickCounts::operator+=(const TickCounts& other)
    {
        records += other.records;
        shown += other.shown;
        belowOne += other.belowOne;
        disabled += other.disabled;
        sources += other.sources;
        deadBefore += other.deadBefore;
        return *this;
    }

    /**
     * One frame of the streams: ages the open streams by the frame's game time (seconds), which shows the numbers they owe
     * and ends the idle ones, then gathers the frame's Tick records into them. A record that is not a Tick is skipped.
     * bEnabled or bDamageOverTime off drops every stream and Tick; a stream whose Source class sSources stops showing is
     * dropped silently.
     */
    std::vector<TickNumber> TickStreams::update(const std::span<const DamageRecord> records, const float delta, const TickSettings& settings, TickCounts* counts)
    {
        TickCounts local;
        std::vector<TickNumber> numbers;
        if (!settings.enabled || !settings.damageOverTime) {
            _streams.clear();
            for (const auto& record : records) {
                if (record.kind == RecordKind::Tick) {
                    ++local.records;
                    ++local.disabled;
                }
            }
        } else {
            std::erase_if(_streams, [&](const TickStream& stream) {
                return !showsSource(settings.sources, stream.sourceClass);
            });
            advance(delta, settings, numbers, local);
            for (const auto& record : records) {
                if (record.kind == RecordKind::Tick) {
                    gather(record, settings, numbers, local);
                }
            }
        }
        if (counts) {
            *counts += local;
        }
        return numbers;
    }

    /**
     * Drops a Target's streams, and what they gathered, silently: the Target unloaded.
     */
    void TickStreams::dropTarget(const std::uint32_t target)
    {
        std::erase_if(_streams, [target](const TickStream& stream) {
            return stream.target == target;
        });
    }

    void TickStreams::clear()
    {
        _streams.clear();
    }

    /**
     * Ages each stream. One idle for fDotIdle ends with the rest of what it gathered; else one whose interval is up shows its
     * whole points and carries the fraction, or shows nothing below 1 and keeps gathering.
     */
    void TickStreams::advance(const float delta, const TickSettings& settings, std::vector<TickNumber>& out, TickCounts& counts)
    {
        std::erase_if(_streams, [&](TickStream& stream) {
            stream.untilNext -= delta;
            stream.idle += delta;
            if (stream.idle >= settings.idle) {
                flushRest(stream, out, counts);
                return true;
            }
            if (stream.untilNext <= 0.0f) {
                const auto whole = std::floor(stream.gathered);
                if (whole >= 1.0f) {
                    out.push_back(numberOf(stream, static_cast<int>(whole), false));
                    ++counts.shown;
                    ++stream.shown;
                    stream.gathered -= whole;
                    stream.ticks = 0;
                }
                // a frame longer than the interval starts the next one whole, rather than owing a number at once
                stream.untilNext += settings.interval;
                if (stream.untilNext <= 0.0f) {
                    stream.untilNext = settings.interval;
                }
            }
            return false;
        });
    }

    /**
     * Adds one Tick to its stream, opening one whose first number is an interval away. A Tick on a Target already dead
     * shows nothing; the Tick that kills it shows its stream's gathered amount at once, at least 1, and ends every stream
     * on that Target.
     */
    void TickStreams::gather(const DamageRecord& record, const TickSettings& settings, std::vector<TickNumber>& out, TickCounts& counts)
    {
        ++counts.records;
        if (!showsSource(settings.sources, record.sourceClass)) {
            ++counts.sources;
            return;
        }
        if (record.healthBefore <= 0.0f) {
            ++counts.deadBefore;
            return;
        }
        auto& stream = streamOf(record, settings);
        stream.gathered += record.amount;
        stream.total += record.amount;
        ++stream.ticks;
        stream.idle = 0.0f;
        if (record.healthBefore - record.amount <= 0.0f) {
            const auto killing = stream;
            flushTarget(killing, out, counts);
        }
    }

    /**
     * The record's stream, keyed by Target and Source, opened if there is none.
     */
    TickStream& TickStreams::streamOf(const DamageRecord& record, const TickSettings& settings)
    {
        const auto it = std::ranges::find_if(_streams, [&](const TickStream& stream) {
            return stream.target == record.target && stream.source == record.source;
        });
        if (it != _streams.end()) {
            return *it;
        }
        return _streams.emplace_back(
            TickStream{ .target = record.target, .targetHandle = record.targetHandle, .source = record.source, .sourceClass = record.sourceClass, .untilNext = settings.interval });
    }

    /**
     * The Target died of a Tick: its killing stream shows what it gathered, rounded and at least 1, and the Target's other
     * streams end with their rest at once, so nothing of its shows after the kill.
     */
    void TickStreams::flushTarget(const TickStream& killing, std::vector<TickNumber>& out, TickCounts& counts)
    {
        const auto target = killing.target;
        out.push_back(numberOf(killing, shownValue(killing.gathered), true));
        ++counts.shown;
        for (const auto& stream : _streams) {
            if (stream.target == target && stream.source != killing.source) {
                flushRest(stream, out, counts);
            }
        }
        dropTarget(target);
    }
}
