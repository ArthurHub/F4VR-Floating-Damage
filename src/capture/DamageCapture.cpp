#include "DamageCapture.h"

#include "core/perf/Perf.h"

// The capture, on the game's worker threads: the TESHitEvent sink reads each Hit on an actor into a plain record and
// queues it. Nothing here touches the config, the pool or the draw; the game thread drains the queue each frame.
namespace floating_damage
{
    namespace
    {
        // below this squared length an impact location is the (0,0,0) an explosion reports
        constexpr float NO_IMPACT_SQUARED = 1e-4f;

        /**
         * The Target's health now, which inside the sink is its health before the Hit: the event fires before its damage
         * lands (ticket 03).
         */
        float healthOf(RE::Actor& actor)
        {
            const auto values = RE::ActorValue::GetSingleton();
            return values && values->health ? actor.GetActorValue(*values->health) : 0.0f;
        }

        /**
         * The Hit sink. The game raises the event on its worker threads before it fills the event's own target and cause,
         * so only hitData is read: an event without it (a Hit on what is not an actor, or the copy an explosion raises for
         * an actor it already reported) and a Hit on the player are skipped.
         */
        class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& event, RE::BSTEventSource<RE::TESHitEvent>*) override
            {
                F4CF_PERF_SCOPE("hitSink");
                if (!event.usesHitData) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                const auto& data = event.hitData;
                const auto target = data.target.get();
                if (!target || target.get() == RE::PlayerCharacter::GetSingleton()) {
                    return RE::BSEventNotifyControl::kContinue;
                }

                const auto aggressor = data.aggressor.get();
                const auto& at = data.impactData.location;
                using Flag = RE::HitData::Flag;
                DamageRecord record{ .kind = RecordKind::Hit,
                    .target = target->formID,
                    .source = aggressor ? aggressor->formID : 0,
                    .sourceClass = classifySource(aggressor.get()),
                    .amount = data.healthDamage,
                    .blocked = data.resistedPhysicalDamage + data.resistedTypedDamage,
                    .crit = data.flags.all(Flag::kCritical),
                    .sneak = data.flags.all(Flag::kSneakAttack),
                    .fatal = data.flags.all(Flag::kFatal),
                    .explosion = data.flags.all(Flag::kExplosion),
                    .hasImpact = at.x * at.x + at.y * at.y + at.z * at.z > NO_IMPACT_SQUARED,
                    .impact = { at.x, at.y, at.z },
                    .limb = static_cast<int>(static_cast<std::int32_t>(data.damageLimb.underlying())),
                    .healthBefore = healthOf(*target) };
                DamageQueue::get().push(data.target, record);
                return RE::BSEventNotifyControl::kContinue;
            }
        };
    }

    /**
     * Queues a record, stamped with the current frame number inside the lock, and returns that frame number.
     */
    std::uint64_t DamageQueue::push(const RE::ActorHandle& target, DamageRecord record)
    {
        std::scoped_lock lock(_lock);
        record.frame = _frame;
        _records.push_back({ target, record });
        return _frame;
    }

    /**
     * Takes every queued record into out (cleared first; the two vectors swap, so neither reallocates once warm) and starts
     * the next frame number. Game thread, once a frame.
     */
    void DamageQueue::drain(std::vector<CapturedRecord>& out)
    {
        out.clear();
        std::scoped_lock lock(_lock);
        out.swap(_records);
        ++_frame;
    }

    /**
     * A Source's class, read at capture while its pointer is live: the player, a player's teammate (the flag the game's
     * SetPlayerTeammate sets, as it is this moment), any other actor (a workshop turret reports itself), or none.
     */
    SourceClass classifySource(const RE::Actor* source)
    {
        if (!source) {
            return SourceClass::None;
        }
        if (source == RE::PlayerCharacter::GetSingleton()) {
            return SourceClass::Player;
        }
        return RE::IsPlayerTeammate(*source) ? SourceClass::Ally : SourceClass::Other;
    }

    /**
     * Registers the Hit sink, once, when the game has loaded, on the game's own TESHitEvent source (CommonLibF4's
     * RelocationID(1411899, 2201886), VR-checked there). No detour.
     */
    void registerHitSink()
    {
        static HitSink sink;
        static bool registered = false;
        if (registered) {
            return;
        }
        RE::TESHitEvent::GetEventSource()->RegisterSink(&sink);
        registered = true;
        logger::info("Hit sink registered");
    }
}
