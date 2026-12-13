// THROWAWAY PROBE for the wayfinder ticket "How does v1 tell an ally Source?"
// (docs/tickets/floating-damage/issues/08-ally-sources.md). Not v1 code: delete once the ticket is resolved.

#include "AllyProbe.h"

#include <windows.h>

#include "core/devbench/DevBench.h"

namespace floating_damage::probe
{
    namespace
    {
        std::mutex g_lock;
        std::atomic<std::uint64_t> g_frame = 0;
        std::atomic<std::uint32_t> g_mainThread = 0;
        nlohmann::json g_hits = nlohmann::json::array();

        struct Tally
        {
            std::uint64_t count = 0;
            float sum = 0;
            std::uint64_t firstFrame = 0;
            std::uint64_t lastFrame = 0;
            bool onMain = false;
            bool onWorker = false;
            nlohmann::json source;
        };

        // HandleHealthDamage calls by Target and Source formID
        std::map<std::pair<std::uint32_t, std::uint32_t>, Tally> g_hhd;

        std::string hex(const std::uint32_t a_id)
        {
            return std::format("{:08X}", a_id);
        }

        std::string nameOf(const RE::TESForm* a_form)
        {
            if (!a_form) {
                return {};
            }
            return std::string(RE::TESFullName::GetFullName(*a_form));
        }

        /**
         * What a Source actor is, from plain reads that are safe on a worker thread: its ref and base, the
         * teammate bit (niFlags bit 26, f4sevr's actorFlags kFlag_Teammate), its race and whether it is dead.
         */
        nlohmann::json describe(const RE::TESObjectREFR* a_ref)
        {
            if (!a_ref) {
                return nullptr;
            }
            const auto base = a_ref->GetObjectReference();
            nlohmann::json j{ { "ref", hex(a_ref->formID) }, { "base", base ? hex(base->formID) : "" }, { "name", nameOf(base) },
                { "formType", static_cast<int>(a_ref->GetFormType()) } };
            if (const auto actor = a_ref->As<RE::Actor>()) {
                j["teammate"] = RE::IsPlayerTeammate(*actor);
                j["niFlags"] = std::format("{:08X}", actor->niFlags.flags);
                j["race"] = actor->race ? hex(actor->race->formID) : "";
                j["raceName"] = nameOf(actor->race);
                j["player"] = actor == RE::PlayerCharacter::GetSingleton();
            }
            return j;
        }

        bool onMainThread()
        {
            return GetCurrentThreadId() == g_mainThread.load();
        }

        using HhdFn = void(RE::Actor*, RE::Actor*, float);
        HhdFn* g_originalHhd = nullptr;

        /**
         * Actor::HandleHealthDamage, VR Actor vtable slot 0x112 (verified in ticket 04): tallies every call by Target and
         * Source, describing the Source from the worker thread the call runs on.
         */
        void hhdHook(RE::Actor* a_this, RE::Actor* a_attacker, const float a_damage)
        {
            if (a_this && a_this != RE::PlayerCharacter::GetSingleton()) {
                const auto frame = g_frame.load();
                const auto main = onMainThread();
                std::scoped_lock lock(g_lock);
                auto& t = g_hhd[{ a_this->formID, a_attacker ? a_attacker->formID : 0 }];
                if (t.count == 0) {
                    t.firstFrame = frame;
                    t.source = describe(a_attacker);
                }
                ++t.count;
                t.sum += a_damage;
                t.lastFrame = frame;
                (main ? t.onMain : t.onWorker) = true;
            }
            g_originalHhd(a_this, a_attacker, a_damage);
        }

        class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
        {
        public:
            RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
            {
                // only HitData's fields: the event's own fields after it read as null on VR
                const auto& data = a_event.hitData;
                const auto target = data.target.get();
                if (!target || target.get() == RE::PlayerCharacter::GetSingleton()) {
                    return RE::BSEventNotifyControl::kContinue;
                }
                const auto aggressor = data.aggressor.get();
                const auto sourceRef = data.sourceRef.get();
                const auto weapon = data.weapon.object;
                nlohmann::json j{ { "frame", g_frame.load() }, { "main", onMainThread() }, { "target", hex(target->formID) }, { "aggressor", describe(aggressor.get()) },
                    { "sourceRef", describe(sourceRef.get()) }, { "weapon", weapon ? hex(weapon->formID) : "" }, { "weaponName", nameOf(weapon) },
                    { "healthDamage", data.healthDamage }, { "flags", std::format("{:08X}", data.flags.underlying()) } };
                std::scoped_lock lock(g_lock);
                g_hits.push_back(std::move(j));
                if (g_hits.size() > 300) {
                    g_hits.erase(g_hits.begin());
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        HitSink g_sink;
    }

    /**
     * Installs the HandleHealthDamage vtable patch (VR slot 0x112; Actor vtable REL::ID 1455516, VR 0x142D7C688, from
     * ticket 04) and the devbench actions: "allies" reads and clears what was seen, "describe" describes one ref.
     */
    void install()
    {
        REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE::Actor[0] };
        g_originalHhd = reinterpret_cast<HhdFn*>(vtbl.write_vfunc(0x112, &hhdHook));
        logger::info("ally probe: HandleHealthDamage hooked");

        devbench::addAction({ .name = "allies",
            .description = "ally probe: Hits (with aggressor/cause/sourceRef described) and HandleHealthDamage tallies by Target and Source since the last read; "
                           "read clears them",
            .arguments = nlohmann::json::object(),
            .handler = [](const nlohmann::json&) -> nlohmann::json {
                std::scoped_lock lock(g_lock);
                nlohmann::json tallies = nlohmann::json::array();
                for (const auto& [key, t] : g_hhd) {
                    tallies.push_back({ { "target", hex(key.first) }, { "source", t.source }, { "count", t.count }, { "sum", t.sum }, { "firstFrame", t.firstFrame },
                        { "lastFrame", t.lastFrame }, { "onMain", t.onMain }, { "onWorker", t.onWorker } });
                }
                nlohmann::json out{ { "frame", g_frame.load() }, { "hits", g_hits }, { "hhd", tallies } };
                g_hits = nlohmann::json::array();
                g_hhd.clear();
                return out;
            } });

        devbench::addAction({ .name = "describe",
            .description = "ally probe: describe a ref by hex formID (teammate bit, base, race), on the game thread",
            .arguments = { { "formId", { { "type", "string" }, { "description", "hex formID, e.g. 0001D162" } } } },
            .handler = [](const nlohmann::json& a_args) -> nlohmann::json {
                const auto id = static_cast<std::uint32_t>(std::stoul(a_args.value("formId", std::string("0")), nullptr, 16));
                const auto form = RE::TESForm::GetFormByID(id);
                const auto ref = form ? form->As<RE::TESObjectREFR>() : nullptr;
                return ref ? describe(ref) : nlohmann::json{ { "error", "not a loaded ref" } };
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
     * Each frame on the game thread: counts frames and remembers the game thread's id.
     */
    void onFrameUpdate()
    {
        g_mainThread = GetCurrentThreadId();
        ++g_frame;
    }
}
