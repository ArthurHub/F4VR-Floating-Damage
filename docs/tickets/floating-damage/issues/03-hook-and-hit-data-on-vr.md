# Which hook gives exact per-Hit data on VR?

Type: task
Status: resolved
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

## Answer

**v1 catches Hits with a `TESHitEvent` sink alone.** There is no detour, and the `HitData`-processing call hook is not needed. Damage over time is left to [04](04-damage-over-time.md).

The evidence is in the Comments below: NPC fights, plus a third session in which the user fired the player's weapons in the headset. All facts are from Fallout 4 VR. Values are from Cheats-Tools' raw watch, which reads the Target's health inside the sink and on the next frame.

**The rules the spec takes up**

- **Filter:**
  - Keep events with `usesHitData` and `hitData.target` resolving to an actor other than the player. The events without hit data duplicate real Hits, or land on objects.
  - Read the Source from `hitData.aggressor`. `event.cause` is set at that point for player Hits but not for NPC Hits.
- **Value:**
  - `healthDamage` (0x90) is the health removed, overkill included. It also includes the body-part multiplier: a knife headshot had `physicalDamage` 7.66 and `healthDamage` 15.32, and health dropped by 15.32.
  - `physicalDamage` / `totalDamage` don't carry that multiplier, so never show them.
- **Blocked Damage:** `resistedPhysicalDamage + resistedTypedDamage`.
  - Not `totalDamage - healthDamage`: that goes negative on a headshot (9.9 - 15.32).
  - `percentBlocked` read 0 on every Hit. No melee block happened in the tests, so its use stays a spec-time check.
- **Timing and death:**
  - The event fires before its own Hit's damage lands, so health at the event is health before the Hit.
  - The killing Hit carries `kFatal` (0x20).
  - Pellets of one blast keep arriving after the pellet that killed. So "dead before the Hit" is judged once per merged Damage Number: health at its first Hit, for the same Source, Target and frame.
  - Later Hits on a corpse are dropped. Those include explosion Hits on corpses of up to 99 damage, and ragdoll Hits with no aggressor.
- **Merging:**
  - The pellets of one shotgun blast all land in the same frame.
  - Separate shots are at least 2 frames apart: an NPC's automatic laser fired every 2–3 frames.
  - So the merge key is Source + Target + frame, which replaces the "~50 ms" window in [v1 behavior and options](01-v1-behavior-and-options.md).
- **Flags:**
  - `kCritical` 0x8 (with 0x10, and `criticalDamageMult` 2); grenades crit too.
  - `kSneakAttack` 0x800 (`sneakAttackBonus` 2). It is lost by the later pellets once the Target notices.
  - `kFatal` 0x20.
  - Explosion 0x00100000.
  - Melee 0x00040000 (0x00060000 for an NPC's bash).
- **Player as Source:** gunfire, a thrown grenade and a placed mine all carry the player as aggressor, with the weapon / explosive as `weapon`.
- **Position:**
  - `impactData.location` is filled for bullets, pellets, lasers and melee.
  - It is (0,0,0) for every explosion (grenade, mine, NPC grenade), which falls back to the Target.
- **Body part:**
  - `damageLimb` follows CommonLib's `LIMB_ENUM`: 0 torso, 1 head, 6 left arm, 8 right arm, 10 left leg. Headshots (knife) read 1.
  - -1 for explosions, so no body-part Tag.
- **Damage types:** `damageTypes` is empty for ballistic Hits. An energy Hit carries `dtEnergy` with its base amount as a float, enough to pick the dominant type's color.

**Left as checks for the spec**

None of these changes the hook:
- the race's `BGSBodyPartData` entry → VATS name for a `damageLimb`
- the line-of-sight test, and its cost per Hit
- `percentBlocked` on a melee block
- the sink's thread (v1 queues plain data to the game thread regardless)
- a companion's and a workshop turret's aggressor

## Comments

### 2026-12-13: first probe session (partial)

Probed in `qasmoke` on Fallout 4 VR through devbench, with FO4-Cheats-Tools' raw `TESHitEvent` watch (`debugviews watch=true`). The watch reads the Target's health inside the sink (`healthAtEvent`) and on the next frame (`healthAfter`). Hits were raider-vs-raider fights (allies against foes) and raiders hitting the player. The session ended when the game was quit from outside it, before any player-dealt Hit on an actor was recorded.

**Established**

- **Timing:** `TESHitEvent` fires *before* that Hit's damage lands. Example: a five-pellet double-barrel blast on a 30-health raider, all in frame 112655. The `healthAtEvent` values read 30, 25.82, 21.65, 17.47 and 13.29, dropping by exactly one pellet's `healthDamage` each, and `healthAfter` was 9.12.
- **Value:**
  - `healthDamage` (0x90) is the health actually removed, to the float.
  - `totalDamage` (0x94) = `healthDamage` + `resistedPhysicalDamage` (+ `resistedTypedDamage`).
  - No before/after measurement is needed.
- **Overkill and the killing Hit:**
  - The killing Hit had `healthAtEvent` 3, `healthDamage` 10.0 and `healthAfter` -7.0, so the value isn't capped.
  - The Target is alive when the sink sees it, and the Hit carries flag 0x20 (`kFatal`).
  - A later Hit on the corpse (5 frames on, no aggressor, no weapon, 1.1 damage, `healthAtEvent` -7.0) is dropped by "dead before the Hit".
- **Pellets:** every pellet is its own event, and all of a blast's pellets land in the same frame.
- **Automatic fire:** a raider's laser shots landed 2–3 frames apart (~25–35 ms). A 50 ms merge window would merge separate shots. Pellets of one blast share a frame and shots don't, so the merge key is the same Source, same Target and same frame.
- **Coverage:**
  - NPC-vs-NPC Hits arrive with `hitData.aggressor` set.
  - Explosions (a raider's grenade, flag 0x00100000) arrive once per actor caught, with the aggressor set.
  - Melee/bash Hits arrive (flags 0x00060000).
- **Duplicates and noise:**
  - Each projectile also raises events with `usesHitData == false`: on non-actor references (workbenches, power armor frames), and for explosions also on the actors already reported with hit data.
  - Keep only `usesHitData && hitData.target` resolving to an actor.
  - `event.cause` / `event.target` are not set yet when the sink runs; `hitData.aggressor` / `hitData.target` are.
- **Position:**
  - `impactData.location` is filled for bullets, pellets, lasers and melee.
  - It is (0,0,0) for explosion Hits (flag 0x00100000), which need the fallback (the Target's torso, or above the head).
- **Damage types:**
  - Ballistic Hits carry an empty `damageTypes`.
  - A laser Hit carries one entry, `dtEnergy` with value 14 read as a float, even under god mode, where every damage float is 0.
  - So per-type amounts are readable, but they are the pre-resistance base and not a share of `healthDamage`.
  - Under god mode, `healthDamage` / `totalDamage` are 0 while `physicalDamage` keeps its value.
- **Body part:**
  - `damageLimb` follows CommonLib's `LIMB_ENUM` order, checked against hit heights on a standing player: 0 torso at z 46–94, 1 head at z 98–104, 6 left arm, 8 right arm, 10 left leg at z 6–35.
  - -1 for explosions.

**Not yet established** (needs a player-dealt Hit on an actor)

- The player as Source (`hitData.aggressor` = the player's handle) for gunfire, a thrown grenade and a mine.
- The crit flag (0x8) and `criticalDamageMult` on the player's crits (Cheats-Tools' Always critical), and `kSneakAttack` with `sneakAttackBonus`.
- `percentBlocked` on a melee block.
- `damageLimb` → the race's `BGSBodyPartData` entry and its VATS name.
- The line-of-sight check (fact 9).
- The sink's thread. Cheats-Tools' comments say worker threads; v1 queues plain data to the game thread either way.
- A companion's Hits and a workshop turret's Source.

Tooling notes for the next session:
- Player shots are fired with `input pose` (primary hand `pitch` 44 levels the Combat Shotgun) plus `press trigger`. A frozen Target is placed along the `ProjectileNode`'s +Y axis (with its AI on, `setpos`, then `tai` on it).
- `prid` takes effect for the *next* console call, not later commands on the same line. A bare `tai` with nothing selected toggles all AI.
- The hit watch keeps a ring of about 40 entries, so read it soon after the Hit of interest.

### 2026-12-13: second probe session (player-dealt Hits, not reached)

- Another session quit and relaunched the game, and it came back with the global time multiplier at 5% (`sgtm 0.05`). `sgtm 1` restores it.
- Injected `press trigger` on the posed primary hand does not fire the Combat Shotgun:
  - The shell count stays at 128, with no-reload off, through presses of 150–1000 ms.
  - Input status shows devbench's hooks closest to the runtime.
  - One earlier shot did fire, in the first session.
- The first-person skeleton's `ProjectileNode` transform also read stale: about 40 units behind the posed hand. So aim along the HMD's forward axis instead.
- The player-dealt facts are still open.

### 2026-12-13: third session (the user in the headset)

The user fired the player's weapons while the hit watch recorded. Setup: `qasmoke`, god mode, no-reload, friendly Raider Veterans as Targets, then hostile Raider Psychos.

Hits, in order:
- two Combat Shotgun shots, the second with always-critical on
- a frag grenade
- two frag mines, one set off by a pellet
- a sneak shot with perfect stealth
- knife Hits on Psychos, including headshots

The Answer above is drawn from these and the two earlier sessions.
