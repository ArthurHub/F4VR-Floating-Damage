#include "DamageCapture.h"

#include "core/game/Hits.h"
#include "core/perf/Perf.h"

// The capture, on the game thread: the framework hands over the game's hits and losses of health once a frame, right before
// the mod's onFrameUpdate. Each Hit on an actor becomes a record, and so does each loss of health no hit caused, a Tick.
namespace floating_damage
{
    namespace
    {
        constexpr auto SUBSCRIPTION = "FloatingDamageVR";

        std::vector<DamageRecord> g_records;
        LossCounts g_losses;

        /**
         * A Source's class: the player, a player's teammate (the flag the game's SetPlayerTeammate sets), any other actor (a
         * workshop turret reports itself, one gone since its damage counts too), or none.
         */
        SourceClass classifySource(const RE::ObjectRefHandle& attacker, const std::uint32_t attackerId, const bool byPlayer)
        {
            if (byPlayer) {
                return SourceClass::Player;
            }
            if (attackerId == 0) {
                return SourceClass::None;
            }
            const auto ref = attacker.get();
            const auto actor = ref ? ref->As<RE::Actor>() : nullptr;
            return actor && RE::IsPlayerTeammate(*actor) ? SourceClass::Ally : SourceClass::Other;
        }

        // a Hit's damageTypes entries read past this many are ignored; the game's weapons carry one
        constexpr std::size_t MAX_TYPED_ENTRIES = 8;

        /**
         * A Hit's damage type: the largest damageTypes entry against physicalDamage, each form told by its editor ID. An
         * energy pick takes the element a keyword of the weapon's record names, for the weapons the game types dtEnergy
         * though their damage is cryo, fire or electrical.
         */
        DamageType hitDamageType(const game::Hit& hit)
        {
            std::array<TypedDamage, MAX_TYPED_ENTRIES> entries{};
            std::size_t count = 0;
            for (const auto& [form, value] : hit.damageTypes) {
                if (count < entries.size()) {
                    entries[count++] = { damageTypeOf(form->GetFormEditorID()), value };
                }
            }
            const auto type = dominantType(hit.physicalDamage, std::span(entries.data(), count));
            const auto weapon = hit.weapon ? hit.weapon->As<RE::TESObjectWEAP>() : nullptr;
            if (type != DamageType::Energy || !weapon) {
                return type;
            }
            auto picked = type;
            weapon->ForEachKeyword([&picked](const RE::BGSKeyword* keyword) {
                if (const auto element = weaponElement(keyword->GetFormEditorID())) {
                    picked = *element;
                    return RE::BSContainer::ForEachResult::kStop;
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
            return picked;
        }

        /**
         * Queues each Hit on an actor that is not the player. One without hit data (a hit on what is no actor, or the copy an
         * explosion raises for an actor it already reported) is skipped.
         */
        void takeHits(const std::span<const game::Hit> hits)
        {
            F4CF_PERF_SCOPE("takeHits");
            using Flag = RE::HitData::Flag;
            for (const auto& hit : hits) {
                if (!hit.usesHitData || !hit.targetIsActor || hit.onPlayer) {
                    continue;
                }
                g_records.push_back({ .kind = RecordKind::Hit,
                    .target = hit.targetId,
                    .targetHandle = hit.target.native_handle(),
                    .source = hit.attackerId,
                    .sourceClass = classifySource(hit.attacker, hit.attackerId, hit.byPlayer),
                    .amount = hit.healthDamage * hit.difficultyMult,
                    .blocked = (hit.resistedPhysicalDamage + hit.resistedTypedDamage) * hit.difficultyMult,
                    .crit = hit.flags.all(Flag::kCritical),
                    .sneak = hit.flags.all(Flag::kSneakAttack),
                    .fatal = hit.flags.all(Flag::kFatal),
                    .explosion = hit.flags.all(Flag::kExplosion),
                    .hasImpact = hit.impact.has_value(),
                    .impact = hit.impact ? Vec3{ hit.impact->x, hit.impact->y, hit.impact->z } : Vec3{},
                    .limb = hit.damageLimb,
                    .healthBefore = hit.targetHealth.value_or(0.0f),
                    .damageType = hitDamageType(hit) });
            }
        }

        /**
         * Queues each loss of health no hit caused, on an actor that is not the player, as a Tick.
         */
        void takeLosses(const std::span<const game::HealthLoss> losses)
        {
            F4CF_PERF_SCOPE("takeLosses");
            for (const auto& loss : losses) {
                if (loss.onPlayer) {
                    continue;
                }
                if (loss.hitId != 0) {
                    ++g_losses.ofHits;
                    continue;
                }
                ++g_losses.ticks;
                g_records.push_back({ .kind = RecordKind::Tick,
                    .target = loss.targetId,
                    .targetHandle = loss.target.native_handle(),
                    .source = loss.attackerId,
                    .sourceClass = classifySource(loss.attacker, loss.attackerId, loss.byPlayer),
                    .amount = loss.amount,
                    .healthBefore = loss.healthAfter + loss.amount });
            }
        }
    }

    /**
     * Asks the framework for every hit and loss of health, whoever deals it: sSources is applied later, so a change of it
     * takes effect at once. Once, when the game has loaded. False where the game's hits can't be watched.
     */
    bool startCapture()
    {
        return game::subscribeToHits(SUBSCRIPTION, game::HitFilter::All, takeHits) && game::subscribeToHealthLoss(SUBSCRIPTION, game::HitFilter::All, takeLosses);
    }

    /**
     * Takes the records of this frame into out, cleared first. The two vectors swap, so neither reallocates once warm.
     */
    void takeRecords(std::vector<DamageRecord>& out)
    {
        out.clear();
        out.swap(g_records);
    }

    LossCounts lossCounts()
    {
        return g_losses;
    }

    void resetLossCounts()
    {
        g_losses = {};
    }
}
