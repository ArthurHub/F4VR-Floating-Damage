#include "DamageCapture.h"

#include "core/common/CommonUtils.h"
#include "core/perf/Perf.h"

// The capture, on the game's worker threads: the TESHitEvent sink reads each Hit on an actor into a plain record and
// queues it, and the Actor::HandleHealthDamage patch queues every other health loss as a Tick. Nothing here touches the
// config, the pool or the draw; the game thread drains the queue each frame.
namespace floating_damage
{
    namespace
    {
        // below this squared length an impact location is the (0,0,0) an explosion reports
        constexpr float NO_IMPACT_SQUARED = 1e-4f;

        // Actor::HandleHealthDamage(Actor* attacker, float damage) in the VR Actor vtable (REL::ID 1455516, VR 0x142D7C688),
        // and the game's function there (VR 0x140E52500), checked in Fallout4VR.exe and in the game. CommonLibF4
        // declares the virtual at the flat slot, 0x110, which on VR is a power-attack stub: never call it through Actor.
        constexpr std::size_t HANDLE_HEALTH_DAMAGE_SLOT = 0x112;
        constexpr std::uintptr_t HANDLE_HEALTH_DAMAGE_OFFSET = 0xE52500;

        /**
         * A Hit the sink saw, whose own HandleHealthDamage call is still to come on this thread.
         */
        struct PendingHit
        {
            std::uint32_t target = 0;
            float amount = 0.0f;
            std::uint64_t frame = 0;
        };

        // a shotgun blast's pellets all fit; plain data, so each thread's copy needs no dynamic initialization
        constexpr std::size_t MAX_PENDING_HITS = 32;
        thread_local std::array<PendingHit, MAX_PENDING_HITS> t_pendingHits{};
        thread_local std::size_t t_pendingCount = 0;

        std::atomic<int> g_ticks = 0;
        std::atomic<int> g_hitCalls = 0;
        std::atomic<int> g_unmatchedHits = 0;
        std::atomic<int> g_looseHitCalls = 0;

        // fDiffMultHPByPC<suffix>, the player's damage dealt, by DIFFICULTY_LEVEL: Very Easy through True Survival, the
        // two Survivals sharing TSV
        constexpr std::array<std::string_view, 7> PLAYER_DAMAGE_SETTINGS{ "fDiffMultHPByPCVE",
            "fDiffMultHPByPCE",
            "fDiffMultHPByPCN",
            "fDiffMultHPByPCH",
            "fDiffMultHPByPCVH",
            "fDiffMultHPByPCTSV",
            "fDiffMultHPByPCTSV" };

        /**
         * The difficulty's multiplier on the player's damage: TESHitEvent reports a Hit's healthDamage before it, and the
         * Target loses the scaled amount. 1 where the level or its game setting can't be read.
         */
        float playerDamageMultiplier()
        {
            const auto player = RE::PlayerCharacter::GetSingleton();
            const auto settings = RE::GameSettingCollection::GetSingleton();
            if (!player || !settings) {
                return 1.0f;
            }
            const auto level = static_cast<std::size_t>(player->GetDifficultyLevel());
            if (level >= PLAYER_DAMAGE_SETTINGS.size()) {
                return 1.0f;
            }
            const auto setting = settings->GetSetting(PLAYER_DAMAGE_SETTINGS[level]);
            return setting && setting->GetType() == RE::Setting::SETTING_TYPE::kFloat ? setting->GetFloat() : 1.0f;
        }

        using HandleHealthDamageFn = void(RE::Actor*, RE::Actor*, float);
        HandleHealthDamageFn* g_originalHandleHealthDamage = nullptr;

        /**
         * The Target's Health actor value now: inside the sink its health before the Hit (the event fires before its damage
         * lands); inside the patch its health after the call's damage (the game calls it after Health dropped).
         */
        float healthOf(RE::Actor& actor)
        {
            const auto values = RE::ActorValue::GetSingleton();
            return values && values->health ? actor.GetActorValue(*values->health) : 0.0f;
        }

        /**
         * Removes this thread's pending Hit at an index, keeping the rest in the order they came.
         */
        void removePendingHit(const std::size_t index)
        {
            std::copy(t_pendingHits.begin() + static_cast<std::ptrdiff_t>(index) + 1,
                t_pendingHits.begin() + static_cast<std::ptrdiff_t>(t_pendingCount),
                t_pendingHits.begin() + static_cast<std::ptrdiff_t>(index));
            --t_pendingCount;
        }

        /**
         * Forgets this thread's pending Hits from before the previous frame. One frame of slack covers a drain that
         * advances the frame number between a Hit's event and its call, which run on a worker thread beside the game thread.
         */
        void forgetStaleHits(const std::uint64_t frame)
        {
            std::size_t kept = 0;
            for (std::size_t i = 0; i < t_pendingCount; ++i) {
                if (t_pendingHits[i].frame + 1 >= frame) {
                    t_pendingHits[kept++] = t_pendingHits[i];
                }
            }
            g_unmatchedHits += static_cast<int>(t_pendingCount - kept);
            t_pendingCount = kept;
        }

        /**
         * Remembers a Hit the sink queued, so its own HandleHealthDamage call, which follows on this thread, is dropped. A
         * full list forgets its oldest entry.
         */
        void rememberHit(const std::uint32_t target, const float amount, const std::uint64_t frame)
        {
            forgetStaleHits(frame);
            if (t_pendingCount == MAX_PENDING_HITS) {
                removePendingHit(0);
                ++g_unmatchedHits;
            }
            t_pendingHits[t_pendingCount++] = { target, amount, frame };
        }

        /**
         * Whether a HandleHealthDamage call is a pending Hit's own: the same Target and the amount the Hit removed, else
         * the oldest pending Hit on that Target: the game stops a dead actor's health at -30, so a kill's call takes only
         * the health down to it and a call on a corpse 0.001, and a mod or a perk can change the amount after the event.
         * The matched entry is removed, so each Hit drops one call.
         */
        bool takeHit(const std::uint32_t target, const float amount, const std::uint64_t frame)
        {
            forgetStaleHits(frame);
            std::optional<std::size_t> sameTarget;
            for (std::size_t i = 0; i < t_pendingCount; ++i) {
                if (t_pendingHits[i].target != target) {
                    continue;
                }
                if (common::fEqual(t_pendingHits[i].amount, amount)) {
                    removePendingHit(i);
                    return true;
                }
                if (!sameTarget) {
                    sameTarget = i;
                }
            }
            if (sameTarget) {
                removePendingHit(*sameTarget);
                ++g_looseHitCalls;
                return true;
            }
            return false;
        }

        /**
         * Reads one HandleHealthDamage call: a Hit's own call is dropped, any other loss of health on an actor that is not
         * the player is queued as a Tick, with the attacker as its Source.
         */
        void captureTick(RE::Actor* target, RE::Actor* attacker, const float damage)
        {
            F4CF_PERF_SCOPE("tickPatch");
            // the game passes the health lost as a negative amount
            if (!target || !(damage < 0.0f) || target == RE::PlayerCharacter::GetSingleton()) {
                return;
            }
            const float amount = -damage;
            auto& queue = DamageQueue::get();
            if (takeHit(target->formID, amount, queue.frame())) {
                ++g_hitCalls;
                return;
            }
            const DamageRecord record{ .kind = RecordKind::Tick,
                .target = target->formID,
                .targetHandle = target->GetHandle().native_handle(),
                .source = attacker ? attacker->formID : 0,
                .sourceClass = classifySource(attacker),
                .amount = amount,
                .healthBefore = healthOf(*target) + amount };
            queue.push(record);
            ++g_ticks;
        }

        /**
         * The patched Actor::HandleHealthDamage: reads the call, then runs the game's own through the pointer the patch
         * replaced.
         */
        void handleHealthDamage(RE::Actor* self, RE::Actor* attacker, const float damage)
        {
            captureTick(self, attacker, damage);
            g_originalHandleHealthDamage(self, attacker, damage);
        }

        // a Hit's damageTypes entries read past this many are ignored; the game's weapons carry one
        constexpr std::size_t MAX_TYPED_ENTRIES = 8;

        /**
         * A Hit's damage type: the largest damageTypes entry against physicalDamage, each form told by its editor ID. An
         * energy pick takes the element a keyword of the weapon's record names, for the weapons the game types dtEnergy
         * though their damage is cryo, fire or electrical.
         */
        DamageType hitDamageType(const RE::HitData& data)
        {
            std::array<TypedDamage, MAX_TYPED_ENTRIES> entries{};
            std::size_t count = 0;
            if (data.damageTypes) {
                for (const auto& [form, value] : *data.damageTypes) {
                    if (form && count < entries.size()) {
                        entries[count++] = { damageTypeOf(form->GetFormEditorID()), value.f };
                    }
                }
            }
            const auto type = dominantType(data.physicalDamage, std::span(entries.data(), count));
            const auto weapon = data.weapon.object ? data.weapon.object->As<RE::TESObjectWEAP>() : nullptr;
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
                const auto sourceClass = classifySource(aggressor.get());
                const float scale = sourceClass == SourceClass::Player ? playerDamageMultiplier() : 1.0f;
                const float amount = data.healthDamage * scale;
                const auto& at = data.impactData.location;
                using Flag = RE::HitData::Flag;
                DamageRecord record{ .kind = RecordKind::Hit,
                    .target = target->formID,
                    .targetHandle = data.target.native_handle(),
                    .source = aggressor ? aggressor->formID : 0,
                    .sourceClass = sourceClass,
                    .amount = amount,
                    .blocked = (data.resistedPhysicalDamage + data.resistedTypedDamage) * scale,
                    .crit = data.flags.all(Flag::kCritical),
                    .sneak = data.flags.all(Flag::kSneakAttack),
                    .fatal = data.flags.all(Flag::kFatal),
                    .explosion = data.flags.all(Flag::kExplosion),
                    .hasImpact = at.SqrLength() > NO_IMPACT_SQUARED,
                    .impact = { at.x, at.y, at.z },
                    .limb = static_cast<int>(static_cast<std::int32_t>(data.damageLimb.underlying())),
                    .healthBefore = healthOf(*target),
                    .damageType = hitDamageType(data) };
                const auto frame = DamageQueue::get().push(record);
                // its damage reaches HandleHealthDamage next, on this thread, as -amount
                if (amount > 0.0f) {
                    rememberHit(target->formID, amount, frame);
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };
    }

    /**
     * Queues a record and returns the frame number it was queued in, read inside the lock: the drain that takes it is the
     * one that ends that frame number.
     */
    std::uint64_t DamageQueue::push(const DamageRecord& record)
    {
        std::scoped_lock lock(_lock);
        _records.push_back(record);
        return _frame.load(std::memory_order_relaxed);
    }

    /**
     * Takes every queued record into out (cleared first; the two vectors swap, so neither reallocates once warm) and starts
     * the next frame number. Game thread, once a frame.
     */
    void DamageQueue::drain(std::vector<DamageRecord>& out)
    {
        out.clear();
        std::scoped_lock lock(_lock);
        out.swap(_records);
        _frame.fetch_add(1, std::memory_order_relaxed);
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

    /**
     * Patches Actor::HandleHealthDamage in the VR Actor vtable, at F4SE load. The player has a vtable of its own and is not
     * patched. A slot that holds something other than the game's function (another mod's patch) is warned about and
     * chained: the original is whatever the slot held.
     */
    void installTickPatch()
    {
        REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE::Actor[0] };
        const auto held = reinterpret_cast<const std::uintptr_t*>(vtable.address())[HANDLE_HEALTH_DAMAGE_SLOT];
        const auto expected = REL::Module::get().base() + HANDLE_HEALTH_DAMAGE_OFFSET;
        if (held != expected) {
            logger::warn("Actor vtable slot {:#x} holds {:#x}, not the game's HandleHealthDamage {:#x}: chaining to it", HANDLE_HEALTH_DAMAGE_SLOT, held, expected);
        }
        g_originalHandleHealthDamage = reinterpret_cast<HandleHealthDamageFn*>(vtable.write_vfunc(HANDLE_HEALTH_DAMAGE_SLOT, &handleHealthDamage));
        logger::info("HandleHealthDamage patched at Actor vtable slot {:#x}", HANDLE_HEALTH_DAMAGE_SLOT);
    }

    PatchCounts patchCounts()
    {
        return { .ticks = g_ticks.load(), .hitCalls = g_hitCalls.load(), .looseHitCalls = g_looseHitCalls.load(), .unmatchedHits = g_unmatchedHits.load() };
    }

    void resetPatchCounts()
    {
        g_ticks = 0;
        g_hitCalls = 0;
        g_looseHitCalls = 0;
        g_unmatchedHits = 0;
    }
}
