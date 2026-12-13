# Which hook gives exact per-Hit data on VR?

Type: task
Status: open
Blocked by:

## Question

Which hook (or pair of hooks) does v1 catch Hits with on Fallout 4 VR? Establish the facts below in the running game. The agent drives it through devbench (AFK), using FO4-Cheats-Tools' devbench raw watch (`src/areas/developer/debugviews/DebugViewsQueries.cpp`) or a throwaway probe. Then pick the hook.

Facts to establish:

1. **Timing:** does each candidate fire before or after the Target's health changes, and on which thread? On the killing Hit, is the Target already dead when the hook sees it? v1 shows the killing Hit and skips only Targets that were dead before the Hit.
2. **Value:** which `HitData` float is the damage actually applied? Does `healthDamage` match the Target's actual health loss, across a plain hit, a crit, a sneak attack, a blocked melee hit, armor and resistances, and overkill?
   - The alternative is measuring the Health actor value before and after, as kassent's mod and Damage Widgets do. Does that keep overkill?
   - Does `physicalDamage` read 0 for laser and plasma Hits?
   - Read the hook's argument as the full `RE::HitData`, not the Modding-Reference design doc's `DamageFrame`, which stops at `0xA0`. Crit, sneak, `damageLimb` and the blocked fields lie past it ([research](../research/02-reference-design-doc.md)).
3. **Pellets versus automatic fire:**
   - Does each pellet of a shotgun blast arrive as its own Hit, and how far apart in time do they land?
   - How far apart are consecutive shots of the fastest automatic weapons (minigun, Gatling laser)?
   - These two set [v1 behavior and options](01-v1-behavior-and-options.md)'s merge window.
4. **Coverage:**
   - Does the hook see NPC-vs-NPC Hits, companions' Hits, explosions and the player's mines?
   - Is the Source right for a grenade, a mine and a workshop turret?
5. **Blocked Damage:** which fields add up to it: `totalDamage - healthDamage`, or `resistedPhysicalDamage`, `resistedTypedDamage` and `percentBlocked`?
6. **Damage types:** are per-type amounts readable, or only the type IDs?
7. **Position:**
   - How good is `impactData.location` across guns, melee, explosions and beams, and how often is it zero?
   - For the above-the-head anchor: is there a head position for humans, creatures and robots (head node, `middleHigh->headNode`, race body-part data), and what is the fallback?
8. **Body part name:** does `HitData.damageLimb` map to the race's body-part entry and its VATS display name, for a human, a creature and a robot?
9. **Line of sight:** how does v1 check whether the player can see the Target when a number spawns? Candidates: the game's LOS test, as kassent's `HasLOS`, or `CalculateLOSLocation`, a vfunc at flat 0x113 and VR 0x115 by static check. Is it cheap enough to run once per Hit, and reliable from the HMD's position?

## Candidates

The `HitData` layout is in `external/FO4-CommonFramework/external/FO4-CommonLib/CommonLibF4/include/RE/Bethesda/Events.h`.

- **`TESHitEvent` sink:** no detour. `GetEventSource()` is `RelocationID(1411899, 2201886) // VR: checked`. Cheats-Tools uses it. The game fills `hitData.target` / `hitData.aggressor` before `event.target` / `event.cause`.
- **`HitData`-processing call** (kassent's "ProcessDamageFrame", `void(Actor*, HitData*)`):
  - Address Library ID 881215: OG `0x140E01630` → VR `0x140E526D0`.
  - Call site at VR RVA `0xDB176D`, the only `E8` caller.
  - Byte-checked statically in `Fallout4VR-steamless.exe`, not yet run in the game.
  - Hook with `common::writeCallHook`. Skip `kPredictDamage` Hits.
- **`Actor::HandleHealthDamage(attacker, damage)`:** a vfunc at VR slot 0x112, statically verified. It gives the Source and amount only. It is the candidate for damage over time ([04](04-damage-over-time.md)).

Sources: `Modding-Reference\Fallout4\Analysis\gold\FloatingDamage_RE_REFERENCE.md`, `Modding-Reference\F4VR\Analysis\bronze\F4SE_F4TF_DamageTweaks_RE_REFERENCE.md`.
