# How are damage-over-time ticks caught?

Type: task
Status: open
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
