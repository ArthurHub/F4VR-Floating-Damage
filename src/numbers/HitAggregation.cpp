#include "HitAggregation.h"

#include <algorithm>
#include <cmath>

namespace floating_damage
{
    namespace
    {
        /**
         * The Hits that form one Damage Number: their indexes in the records, in the order they came.
         */
        struct HitGroup
        {
            std::vector<std::size_t> records;
        };

        /**
         * Whether two Hits are pellets of one blast, merged with bMergePellets: the same Source on the same Target. The
         * records given are one frame's, as the capture drains them.
         */
        bool sameBlast(const DamageRecord& a, const DamageRecord& b)
        {
            return a.target == b.target && a.source == b.source && a.sourceClass == b.sourceClass;
        }

        /**
         * The Hits of the records that pass bEnabled and sSources, grouped: with bMergePellets, those of the same Source on
         * the same Target in the same frame form one group, else each Hit is its own.
         */
        std::vector<HitGroup> groupHits(const std::span<const DamageRecord> records, const HitSettings& settings, HitCounts& counts)
        {
            std::vector<HitGroup> groups;
            for (std::size_t i = 0; i < records.size(); ++i) {
                const auto& record = records[i];
                if (record.kind != RecordKind::Hit) {
                    continue;
                }
                ++counts.records;
                if (!settings.enabled) {
                    ++counts.disabled;
                    continue;
                }
                if (!showsSource(settings.sources, record.sourceClass)) {
                    ++counts.sources;
                    continue;
                }
                HitGroup* group = nullptr;
                if (settings.mergePellets) {
                    for (auto& candidate : groups) {
                        if (sameBlast(records[candidate.records.front()], record)) {
                            group = &candidate;
                            break;
                        }
                    }
                }
                if (!group) {
                    group = &groups.emplace_back();
                }
                group->records.push_back(i);
            }
            return groups;
        }

        /**
         * One group's Damage Number: the values and Blocked Damage summed, crit and sneak if any Hit had them, the body part,
         * impact and damage type of the Hit with the most damage.
         */
        HitNumber mergeGroup(const std::span<const DamageRecord> records, const HitGroup& group)
        {
            const auto& first = records[group.records.front()];
            HitNumber number{ .target = first.target, .source = first.source, .sourceClass = first.sourceClass, .hits = static_cast<int>(group.records.size()) };
            std::size_t biggest = group.records.front();
            for (const auto index : group.records) {
                const auto& record = records[index];
                number.amount += record.amount;
                number.blocked += record.blocked;
                number.crit = number.crit || record.crit;
                number.sneak = number.sneak || record.sneak;
                number.fatal = number.fatal || record.fatal;
                if (record.amount > records[biggest].amount) {
                    biggest = index;
                }
            }
            const auto& big = records[biggest];
            number.recordIndex = biggest;
            number.limb = big.limb;
            number.hasImpact = big.hasImpact;
            number.impact = big.impact;
            number.damageType = big.damageType;
            number.value = shownValue(number.amount);
            return number;
        }
    }

    HitCounts& HitCounts::operator+=(const HitCounts& other)
    {
        records += other.records;
        shown += other.shown;
        disabled += other.disabled;
        sources += other.sources;
        deadBefore += other.deadBefore;
        zero += other.zero;
        return *this;
    }

    /**
     * The whole number a Hit's value shows: rounded to the nearest, with a value above 0 and below 1 shown as 1, so a Hit
     * that took any health never reads 0. Overkill is kept.
     */
    int shownValue(const float amount)
    {
        if (amount <= 0.0f) {
            return 0;
        }
        return (std::max)(1, static_cast<int>(std::lround(amount)));
    }

    /**
     * The Damage Numbers a frame's records show, in the order their first Hits came. A record that is not a Hit is skipped.
     * Filters: bEnabled off drops all; sSources drops a Source class it does not show; a Target already dead before the
     * first Hit of a number (health before <= 0) and a number of no damage show nothing. The kill itself still shows.
     */
    std::vector<HitNumber> aggregateHits(const std::span<const DamageRecord> records, const HitSettings& settings, HitCounts* counts)
    {
        HitCounts local;
        std::vector<HitNumber> numbers;
        for (const auto& group : groupHits(records, settings, local)) {
            const auto size = static_cast<int>(group.records.size());
            if (records[group.records.front()].healthBefore <= 0.0f) {
                local.deadBefore += size;
                continue;
            }
            auto number = mergeGroup(records, group);
            if (number.value <= 0) {
                local.zero += size;
                continue;
            }
            numbers.push_back(number);
            ++local.shown;
        }
        if (counts) {
            *counts += local;
        }
        return numbers;
    }
}
