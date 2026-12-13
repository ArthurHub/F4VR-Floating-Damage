// THROWAWAY PROBE for the wayfinder ticket "How are damage-over-time ticks caught?"
// (docs/tickets/floating-damage/issues/04-damage-over-time.md). Not v1 code: delete once the ticket is resolved.

#include "DamageProbe.h"

#include <intrin.h>
#include <windows.h>

#include "core/devbench/DevBench.h"

namespace floating_damage::probe
{
    namespace
    {
        struct Entry
        {
            std::string kind;  // hit / hhd / drop
            std::uint64_t seq = 0;
            std::uint64_t frame = 0;
            std::uint32_t thread = 0;
            std::uint32_t target = 0;
            std::uint32_t source = 0;
            float amount = 0;
            float healthAfter = 0;
            std::uint32_t flags = 0;
            std::vector<std::uintptr_t> stack;  // VR image addresses (0x140000000 base)
        };

        std::mutex g_lock;
        std::deque<Entry> g_entries;
        std::uint64_t g_seq = 0;
        std::atomic<std::uint64_t> g_frame = 0;
        thread_local int t_inHhd = 0;

        // per Target: health at the last frame check, and HandleHealthDamage's damage summed since then
        struct Tracked
        {
            RE::ObjectRefHandle handle;
            float lastHealth = 0;
            float hhdSince = 0;
            std::uint64_t lastSeenFrame = 0;
        };

        std::unordered_map<std::uint32_t, Tracked> g_tracked;

        std::uintptr_t toImage(const std::uintptr_t a_addr)
        {
            const auto base = REL::Module::get().base();
            return a_addr - base + 0x140000000;
        }

        float healthOf(RE::Actor* a_actor)
        {
            const auto avs = RE::ActorValue::GetSingleton();
            return avs && avs->health ? a_actor->GetActorValue(*avs->health) : -1.0f;
        }

        void push(Entry&& a_entry)
        {
            std::scoped_lock lock(g_lock);
            a_entry.seq = ++g_seq;
            g_entries.push_back(std::move(a_entry));
            while (g_entries.size() > 2000) {
                g_entries.pop_front();
            }
        }

        void track(RE::Actor* a_actor, const float a_hhdDamage)
        {
            std::scoped_lock lock(g_lock);
            auto [it, inserted] = g_tracked.try_emplace(a_actor->formID);
            if (inserted) {
                it->second.handle = a_actor->GetHandle();
                it->second.lastHealth = healthOf(a_actor) + a_hhdDamage;  // the game calls it after Health dropped
            }
            it->second.hhdSince += a_hhdDamage;
            it->second.lastSeenFrame = g_frame.load();
        }

        using HhdFn = void(RE::Actor*, RE::Actor*, float);
        HhdFn* g_originalHhd = nullptr;

        /**
         * Actor::HandleHealthDamage, VR Actor vtable slot 0x112: records every call with its caller chain, then calls the
         * game's.
         */
        void hhdHook(RE::Actor* a_this, RE::Actor* a_attacker, const float a_damage)
        {
            void* frames[8]{};
            const auto n = RtlCaptureStackBackTrace(1, 8, frames, nullptr);
            Entry e{ .kind = "hhd",
                .frame = g_frame.load(),
                .thread = GetCurrentThreadId(),
                .target = a_this ? a_this->formID : 0,
                .source = a_attacker ? a_attacker->formID : 0,
                .amount = a_damage,
                .healthAfter = a_this ? healthOf(a_this) : -1.0f,
                .flags = static_cast<std::uint32_t>(t_inHhd) };
            e.stack.push_back(toImage(reinterpret_cast<std::uintptr_t>(_ReturnAddress())));
            for (USHORT i = 0; i < n; ++i) {
                e.stack.push_back(toImage(reinterpret_cast<std::uintptr_t>(frames[i])));
            }
            if (a_this && a_this != RE::PlayerCharacter::GetSingleton()) {
                track(a_this, std::abs(a_damage));
                push(std::move(e));
            }
            ++t_inHhd;
            g_originalHhd(a_this, a_attacker, a_damage);
            --t_inHhd;
        }

        class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
            {
                const auto& data = a_event.hitData;
                const auto target = data.target.get();
                const auto aggressor = data.aggressor.get();
                const auto actor = target ? target->As<RE::Actor>() : nullptr;
                Entry e{ .kind = "hit",
                    .frame = g_frame.load(),
                    .thread = GetCurrentThreadId(),
                    .target = target ? target->formID : 0,
                    .source = aggressor ? aggressor->formID : 0,
                    .amount = data.healthDamage,
                    .healthAfter = actor ? healthOf(actor) : -1.0f,
                    .flags = data.flags.underlying() };
                if (actor && actor != RE::PlayerCharacter::GetSingleton()) {
                    push(std::move(e));
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        HitSink g_sink;

        nlohmann::json toJson(const Entry& a_e)
        {
            nlohmann::json stack = nlohmann::json::array();
            for (const auto a : a_e.stack) {
                stack.push_back(std::format("{:X}", a));
            }
            return { { "k", a_e.kind }, { "seq", a_e.seq }, { "frame", a_e.frame }, { "thr", a_e.thread }, { "tgt", std::format("{:08X}", a_e.target) },
                { "src", std::format("{:08X}", a_e.source) }, { "amt", a_e.amount }, { "hp", a_e.healthAfter }, { "flags", std::format("{:X}", a_e.flags) },
                { "stack", stack } };
        }
    }

    /**
     * Installs the HandleHealthDamage vtable patch (VR slot 0x112, verified in Fallout4VR-steamless.exe: 0x110/0x111 are
     * the power-attack stubs, 0x112 reads Health and calls Kill at <= 0, 0x113 is QSpeakingDone), and the devbench action.
     * Actor vtable: REL::ID 1455516, VR 0x142D7C688 (Modding-Reference fallout_vr_address_library/fo4_database.csv).
     */
    void install()
    {
        REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE::Actor[0] };
        g_originalHhd = reinterpret_cast<HhdFn*>(vtbl.write_vfunc(0x112, &hhdHook));
        logger::info("probe: HandleHealthDamage hooked, vtable {:X} original {:X}", toImage(vtbl.address()), toImage(reinterpret_cast<std::uintptr_t>(g_originalHhd)));

        devbench::addAction({ .name = "probe",
            .description = "probe: damage-over-time probe entries (hit / hhd / drop) since the last read; read clears them",
            .arguments = nlohmann::json::object(),
            .handler = [](const nlohmann::json&) -> nlohmann::json {
                std::scoped_lock lock(g_lock);
                nlohmann::json out = nlohmann::json::array();
                for (const auto& e : g_entries) {
                    out.push_back(toJson(e));
                }
                g_entries.clear();
                return { { "frame", g_frame.load() }, { "entries", out } };
            } });
    }

    /**
     * Registers the hit sink once the game has loaded.
     */
    void onGameLoaded()
    {
        RE::TESHitEvent::GetEventSource()->RegisterSink(&g_sink);
    }

    /**
     * Each frame on the game thread: counts frames, and records a health drop on a tracked Target that
     * HandleHealthDamage did not account for since the last frame.
     */
    void onFrameUpdate()
    {
        const auto frame = ++g_frame;
        std::vector<Entry> drops;
        {
            std::scoped_lock lock(g_lock);
            for (auto it = g_tracked.begin(); it != g_tracked.end();) {
                auto& t = it->second;
                const auto ref = t.handle.get();
                const auto actor = ref ? ref->As<RE::Actor>() : nullptr;
                if (!actor || frame - t.lastSeenFrame > 90 * 60) {
                    it = g_tracked.erase(it);
                    continue;
                }
                const auto health = healthOf(actor);
                const auto drop = t.lastHealth - health;
                if (drop - t.hhdSince > 0.5f) {
                    drops.push_back({ .kind = "drop", .frame = frame, .thread = GetCurrentThreadId(), .target = actor->formID, .amount = drop - t.hhdSince, .healthAfter = health });
                }
                t.lastHealth = health;
                t.hhdSince = 0;
                ++it;
            }
        }
        for (auto& d : drops) {
            push(std::move(d));
        }
    }
}
