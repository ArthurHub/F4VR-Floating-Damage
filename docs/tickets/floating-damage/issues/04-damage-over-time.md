# How are damage-over-time ticks caught?

Type: task
Status: resolved
Blocked by: 03

## Question

How does v1 catch damage-over-time ticks (fire, poison, bleed, radiation) on Fallout 4 VR, together with their Source, without counting a direct Hit twice? Establish it in the running game through devbench (AFK), then pick the mechanism.

- Does `Actor::HandleHealthDamage` (VR vtable slot 0x112) fire for each tick? Which Source does it report: the actor who applied the effect, or none?
- Which calls does it receive for a direct Hit, which the Hit hook chosen in [03](03-hook-and-hit-data-on-vr.md) already shows? How are those told apart:
  - a reentrancy guard around the Hit hook, as kassent's mod does
  - an amount match
  - the call stack
- Are there ticks it misses that need another feed? Damage Widgets hooks a value-modifier damage function. FloatingDamageNG (Skyrim) also hooks `ModActorValue` and effect `ModifyActorValue`.
- How often does each kind tick, so the dimmer, unmerged style doesn't flood the per-Target limit?

Sources:
- `Modding-Reference\Fallout4\Analysis\gold\FloatingDamage_RE_REFERENCE.md` (the `DamageHealth` hook and its guard)
- `Modding-Reference\SkyrimVR\Analysis\gold\FloatingDamageNG_RE_REFERENCE.md`

## Answer

**v1 catches damage over time by patching `Actor::HandleHealthDamage` at VR Actor vtable slot 0x112.** It skips the calls a Hit makes, which the `TESHitEvent` sink from [03](03-hook-and-hit-data-on-vr.md) already shows, by matching them against the last Hit seen on the same thread. Damage over time ticks every frame, not in discrete ticks, so ticks have to be gathered into Damage Numbers. How is decided in [How are damage-over-time ticks gathered into Damage Numbers?](07-dot-tick-grouping.md).

### Probe

The probe was a throwaway build of the mod, run in the game through devbench on 2026-12-13. Its source is in [research/04-probe/](../research/04-probe/). It recorded every `HandleHealthDamage` call with its caller stack, every `TESHitEvent`, and any health drop on a tracked Target that no `HandleHealthDamage` call accounted for. The cases:

- the console's `damageav`
- the flamethrower fire spell cast by the player (`FlameThrowerFireHazardSpell` 0023C9C2)
- the bleed enchantment cast by the player (`EnchWeapModBleed` 0009733E)
- a settler shooting a raider to death
- a Molotov fire hazard placed from the console (`FireHazardMolotov` 0023C9E6)
- a Molotov thrown by the player, in the headset

The stacks were symbolized against the decrypted VR exe and the VR address library.

### Facts

1. **The slot.** VR slot 0x112 is `HandleHealthDamage(Actor* attacker, float damage)`, checked in `Fallout4VR-steamless.exe` and live.
   - Slots 0x110 and 0x111 are the power-attack stubs.
   - The function reads Health and calls Kill at ≤ 0.
   - The Actor vtable is REL::ID 1455516, VR 0x142D7C688. The game's function is 0x140E52500.
   - The game calls it **after** Health has dropped, with a **negative** amount. Every health loss goes through it: its caller is always `Actor::ModActorValue(..., Actor*)` (ID 1227917), whether that is reached from `Actor::DoDamage` (ID 1539010) or directly, as `damageav` does.
2. **Direct Hits.** Each Hit gives one `HandleHealthDamage` call, with amount = −`healthDamage` exactly (overkill included) and attacker = `hitData.aggressor`.
   - It runs on the same worker thread and in the same frame as the Hit's `TESHitEvent`, just after it.
   - Its stack: `DoDamage` ← ID 881215 (the `HitData` handler, VR 0x140E526D0) ← `TaskQueueInterface::TaskUnpackFunc` ← `QueueActorHitMe` ← `Actor::CombatHit`.
3. **Effects.** All effect damage runs `Actor::UpdateMagic` → `MagicTarget::UpdateTarget` → `ActiveEffect::UpdateEffect` → `ValueModifierEffect::ModifyActorValue` (ID 703726) → `DoDamage`. It never raises a `TESHitEvent`.
   - An instant effect (the flamethrower fire spell) gives one call, from `ValueModifierEffect::ModifyOnStart`.
   - An effect with a duration gives **one call every frame**, from `ValueModifierEffect::Update`:
     - Bleed: about −0.022 per call, 10 HP over 450 frames (5 s at 90 fps).
     - The Molotov's fire: two calls per frame on the same Target (two effects at once), 0.03–0.07 each.
4. **Source.** The attacker argument is the Source:
   - a spell: its caster;
   - a thrown Molotov's hazard: the thrower (the player, 0x14);
   - `damageav` and a hazard placed from the console: none (0).
5. **Threads.** `HandleHealthDamage` and the `TESHitEvent` sink both run on the game's worker threads (actor update jobs), several per frame, never the main thread. Both must queue to the game thread. This also settles the sink-thread check left open in 03.
6. **Coverage.** The drop check found no health loss that `HandleHealthDamage` did not account for. Regeneration and healing do not call it. A `ModActorValue` hook or effect hooks (as FloatingDamageNG uses) add nothing.

### Telling a Hit's call from a tick

The Hit sink records, per thread, the last Hit's Target and `healthDamage`. A `HandleHealthDamage` call on that thread with the same Target and amount −`healthDamage` belongs to that Hit and is dropped. The record is cleared by that match, or by the next call on the thread. Any other call is a tick.

This needs no second hook. Two alternatives were rejected:
- kassent's reentrancy guard needs a detour on 881215;
- reading the call stack is fragile.

### Left as spec checks

- Radiation: rads on NPCs were not probed, and may not reach Health at all.
- Ticks on a Target that died mid-effect (the drop rule from 01 applies).
- Whether an NPC-cast effect reports the NPC (a console `cast` from a settler did nothing).
