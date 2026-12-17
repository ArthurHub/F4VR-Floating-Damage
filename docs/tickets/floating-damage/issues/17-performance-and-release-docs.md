# Performance pass and release docs

Status: resolved
Blocked by: 12, 13, 14, 15, 16

Spec: [Spec checks](../spec.md#spec-checks), [Docs](../spec.md#docs)

## What to build

v1 is measured, checked in the headset, and documented for release.

- **Performance:**
  - `F4CF_PERF_SCOPE` on the sink, the vtable patch and the draw producer;
  - read them through devbench `perf` with 30 numbers live and a Molotov's Ticks;
  - the bar is under 0.1 ms a frame on the game thread: the drain, the aggregation, the pool and the draw;
  - the sink and the patch run on worker threads, outside that bar: record their cost per call and per frame beside it.
- **Headset checks, by the user:** the checklist below. It gathers every check tickets 10–16 left for the player's own weapons or the user's eyes, and the ones their agents could not stage.
- **Docs:**
  - CLAUDE.md: the one-paragraph description of the mod, and a component row each for Capture, Aggregation, Number pool and Renderer;
  - `spec.json`: the About text and the top `help` line.

### Headset checks, by the user

**Common setup.** devbench's FloatingDamageVR tool sets values for the session with `set` (`section`, `key`, `value`; `[General]` is the default section) and drops them with `clear all=true`. Before a spawn check, `set Look fLifetime 5.0` keeps the numbers up long enough to look at. For a world, `coc qasmoke` at the main menu and `tgm`. Actors come from Cheats-Tools: `run actors.spawn {npc: {plugin: Fallout4.esm, localId: <id>}, count: 1, as: foe}`, then `<ref>.setav health 5000` so the fight lasts (the raider is `0xD0E2B`; Cheats-Tools `npcs query=<name>` finds others' IDs). devbench `state`'s `recent` shows each number's value, color, Tag, Source class and spawn rule; read it beside what you see.

**Look and readability**

- [x] **The look against the [prototype's](../research/05-prototype/) chosen one:** size, drift, fade and the drop shadow ([10](10-number-pool-and-draw.md)). Defaults, plus `fLifetime` 5.0 to watch the drift, then cleared to judge the real 1.6 s fade. devbench `spawn damage=25 count=8 targets=4`, then `spawn damage=120 crit=true`, and `spawn distance=1000 count=4` for far numbers (they keep their size on screen).
- [x] **The crit size, decided** ([10](10-number-pool-and-draw.md)): with the defaults every number from 5 damage up is at the 2.2 cap and a crit always is, so a crit is no bigger than another Hit. Kept as the spec has it (the boost before the cap); the other choice is to apply `fCritSizeBoost` after the cap. Compare `spawn damage=8` with `spawn damage=8 crit=true`, then `damage=50` with and without `crit`.
- [x] **Readability against snow, fog and a bright sky** ([05](05-look-and-motion.md)). Outdoors (any exterior; qasmoke is an interior): Cheats-Tools `run world.hour` 12 for a bright sky; `weathers` lists the weathers by kind, set one of kind `fog` with `run world.setWeather`; snow needs a snow weather from the load order (vanilla Fallout 4 has none) or a pale surface such as a white wall behind the numbers. devbench `spawn count=10 targets=5`, then at `distance` 1000, both with and without `crit` and with `bColorByDamageType` on.
- [x] **The damage-type palette** ([05](05-look-and-motion.md), [16](16-damage-type-colors.md)): `set Look bColorByDamageType true`, then one `spawn type=<t> damage=25` for each of physical, energy, fire, cryo, electrical, radiation and poison, plus `spawn crit=true` (`cCrit`) and `spawn sneak=true` (`cSneak`), against the backgrounds above. Sign off, or name the colors to change in the defaults.
- [x] **Tags and Blocked Damage beside a number** ([15](15-text-tags-and-blocked-damage.md)): `set General bBlockedDamage true`, `set Look bTagCritSneak true`, `set Look bTagBodyPart true`; `spawn crit=true blocked=12 tag=ARM` at `set Look fTextScale 1.0`, then at 0.5. The Tag reads one line under the number, Blocked Damage right of it and a little lower, both shrinking with `fTextScale` (oriented text in the plane facing the HMD, so no billboard floor), each with its shadow. The agent checked the layout only in numbers, as `state`'s `render.labels`.
- [x] **A running total** ([21](21-accumulated-total-mode.md)): `set General sMode accumulated`, then `spawn accumulated=true damage=12` a few times, under a second apart, and once more after it has faded. Each Hit bumps the number (×1.2, back over 0.15 s) and the fade restarts; the number grows in place and drifts on; after the fade a new total starts at 12. Then the player's own shots on a raider. Sign off on the bump, or name a size and time. With a moving Target, the total follows it (above the head with `sAnchor` head); with `sAnchor` hit, a Hit more than `fAccumulatedMoveCm` from the total moves it to the impact, at once or sliding over `fAccumulatedMoveTime`: tune both (Advanced, shown while the mode is accumulated).
- [x] **The Mods Config page** ([09](09-config-keys-and-mods-config-page.md)): nobody has seen it in the headset. Open Mods Config FO4 VR's Floating Damage VR page: the version line, the About text, General / Look / Colors open, Advanced and Developer folded; `cCrit` and `cSneak` hide with `bColorHitKind` off, the seven type colors show only with `bColorByDamageType` on, the two damage-over-time rows hide with `bDamageOverTime` off; a change applies at once (with `spawn` numbers up).

**The player's own Hits** (the default `sSources` = `player`; a raider foe in qasmoke, a Double-Barrel `player.additem 00092217 1` with shells `0001F673`)

- [x] **A shot shows its number at the impact** (`recent` origin `point` `impact`, `sourceClass` `player`); the killing shot shows, with its overkill; a shot at the corpse shows nothing ([11](11-hits-become-damage-numbers.md)). Without `setav health 5000`, so the raider dies.
- [x] **Tags from the player's attacks** ([15](15-text-tags-and-blocked-damage.md)): with `bTagCritSneak` and `bTagBodyPart` on, a sneak attack shows `SNEAK` (a raider that has not detected you: spawn it out of sight and crouch), a VATS crit `CRIT`, an aimed headshot `HEAD` and an arm shot `ARM`.
- [x] **The player's melee on a blocking NPC** ([15](15-text-tags-and-blocked-damage.md)): an NPC's block took the whole Hit (`percentBlocked` 1, no number). See whether the player's hit is ever blocked only in part, and whether that part should join Blocked Damage. A raider stripped and given a Super Sledge `000FF964`; the player with a melee weapon; Cheats-Tools `debugviews watch=true`, then `debugviews hits=true` shows each Hit's `percentBlocked`.
- [x] **The player's thrown grenade and a mine** show their number at the Target's torso, `sourceClass` `player` in `recent` ([11](11-hits-become-damage-numbers.md)). Frag grenade `player.additem 000EEBED 5`; a mine from Cheats-Tools `items query=mine`.
- [x] **A crit with a laser still shows `cCrit`** ([16](16-damage-type-colors.md)), with `bColorByDamageType` on: a Laser Rifle (Cheats-Tools `items query=laser`) and its fusion cells; a VATS crit.
- [x] **The Flamer shows `cFire` and Automatron's Tesla Rifle `cElectrical`** ([16](16-damage-type-colors.md)), with `bColorByDamageType` on. The game types both `dtEnergy`; a keyword of the weapon's record names the element. Cheats-Tools `items query=flamer` and `items query=tesla` (the Tesla Rifle needs Automatron), with their ammo; `recent` `damageType` reads `fire` / `electrical`.
- [x] **A Molotov thrown by the player shows about one number a second** ([12](12-ticks-become-damage-numbers.md)): Molotov `player.additem 0010C3C6 5`; `recent` origin `kind` `tick`.
- [x] **A burning Target's Tick numbers sit at its torso** (the `COM` bone), not above its head, and read well beside the fire's glow ([12](12-ticks-become-damage-numbers.md)): the same Molotov, `sAnchor` `hit`.

**Allies**

- [x] **A companion recruited through dialogue** (Dogmeat or a human companion, not the console's `setplayerteammate`) shows its shots with `set General sSources allies`, and its mine reports it as `ally` in `recent`; dismissed, its Hits stop showing ([11](11-hits-become-damage-numbers.md)). Needs a save with the companion; Cheats-Tools `companions` reads who is with you and `run actor.bring` brings one.

**Line of sight** (`bLineOfSight` on, the default; with real HMD heights, not the 111 units the agent's runs had with the headset off)

- [x] **Aiming down the sights** (the gun or a scope in front of the eye) still shows the player's numbers ([13](13-line-of-sight.md)).
- [x] **A Target half behind low cover** (a waist-high crate) shows a Hit on its visible part but not one on a hidden part ([13](13-line-of-sight.md)). A Tick number goes to the torso (`COM`, about 62 units up), so behind waist-high cover it may hide while the head shows: expected, see whether it reads as wrong. devbench `sight ref=<hex>` shows what the ray from the HMD hits.

**The head anchor** (`set Look sAnchor head`, `set General sSources everyone`)

- [x] **Numbers read as above the head**, neither in the face nor floating far off ([14](14-head-anchor.md)): 20 units (about 29 cm) over the head bone of a human (raider `0xD0E2B`), a Deathclaw (`0x1423A7`), a Mole Rat (`0x1832F7`) and a Protectron (`0x1E61E0`); over the highest bone (an eye stalk, an antenna) of a Mister Handy and an Eyebot (Cheats-Tools `npcs query=...`); and a Sentry Bot, whose `HeadNod` sits low in its tall body. Spawn one as a foe beside an ally, or give it a number on its own with `player.cast 0023C9C2 <ref> voice` (instant fire, a Tick number 1-3 s later). devbench `anchor ref=<hex>` gives the point, rule and bone.

**Languages**

- [ ] **Body part Tags on a non-English install** ([15](15-text-tags-and-blocked-damage.md)), Japanese and Chinese above all: devbench `bodyparts ref=<hex>` on a human, a creature and a robot. Where a language's names don't follow the side pattern the rule assumes, the full name shows, side and all. No language is known to fail; only English ran in the game.

## Acceptance criteria

- [x] The perf numbers are recorded here, the worker threads' beside the game thread's, and the game thread's are under the bar, or the overrun goes back to the user.
- [x] The user signs off on readability and the palette, or names colors to change in the defaults.
- [x] The user signs off on the checks left for the player's own weapons, or names what failed.
- [x] CLAUDE.md and `spec.json` describe the shipped mod. pre-commit passes.

## Comments

### 2026-12-13: performance pass and docs

**Perf sites.** `hitSink` and `tickPatch` (worker threads), `drainCapture`, `spawnHitNumbers` and `spawnTickNumbers` already existed. Added: `advancePool` (the pool's age, fade and eviction), `aggregateHits` under `spawnHitNumbers`, `updateStreams` under `spawnTickNumbers`, and `NumberRenderer::draw` (the draw producer). `lineOfSight` (ticket 13) nests under both spawn sites.

**Staging.** qasmoke, god mode, `sSources` = `everyone`, `fLifetime` 5.0. Three raider foes and two ally raiders (health 5000, each given 10 Molotovs) fought with their guns and Molotovs: two or three Tick streams open throughout, 45-180 Ticks gathered per number. devbench `spawn count=30 targets=10` filled the pool to 30 live numbers (`iMaxTotal`), the fight's numbers evicting older ones, with `perf reset` right after. Two windows: the defaults (no labels), and the worst case with every label and color on (`bTagCritSneak`, `bTagBodyPart`, `bBlockedDamage`, `bColorByDamageType`; spawned `crit blocked=12 tag=ARM`, so 30 numbers with a Tag and Blocked Damage each). Release build, 90 Hz, 90 fps held.

**Game thread, ms a frame** (every site runs once a frame, so avg = cost per frame):

| Site | Defaults, 5.2 s: avg / p99 | All labels, 4.9 s: avg / p95 / p99 |
|---|---|---|
| `drainCapture` | 0.001 / 0.001 | 0.0005 / 0.0006 / 0.0008 |
| `advancePool` | 0.000 / 0.000 | 0.0002 / 0.0003 / 0.0004 |
| `spawnHitNumbers` (with `aggregateHits` and `lineOfSight`) | 0.001 / 0.010 | 0.0009 / 0.0100 / 0.0110 |
| `spawnTickNumbers` (with `updateStreams`) | 0.001 / 0.011 | 0.0005 / 0.0005 / 0.0010 |
| `NumberRenderer::draw` | 0.009 / 0.015 | 0.0149 / 0.0179 / 0.0210 |
| **The bar's sum** | **~0.012** | **0.017 avg**; the p99s added: 0.034 |

`lineOfSight` costs 0.005-0.008 ms a call, 0.07-0.10 calls a frame; `aggregateHits` and `updateStreams` stay under 0.002 ms. **Passes: about a fifth of the 0.1 ms bar at worst, with every label on.**

Beside it, outside the bar but on the game thread:
- The framework's draw callback for the mod's layer (`render::drawToSubmittedTexture` / `FloatingDamageVR numbers`), which turns the published frame into glyphs after the mod's frame: 0.016 ms avg (p95 0.021) with the defaults, 0.048 ms avg (p95 0.058, p99 0.076) with every label on (each number then draws 3 texts with their shadows). Added to the bar's sum it is still under 0.1 ms on average (0.065 at worst); its p99 with the producer's p99 comes to ~0.11 in the all-labels case. Framework code, recorded only.
- devbench's `Tool::publishState` (the mod's state snapshot, only while the tool is armed): 0.006 ms.
- The GPU time of the layer: 0.001 ms.

**Worker threads:**

| Site | ms a call: avg / p95 / max | calls a frame | ms a frame |
|---|---|---|---|
| `hitSink` | 0.0014 / 0.0050 / 0.0059 | 0.14-0.20 | ~0.0003 |
| `tickPatch` (every `HandleHealthDamage` call, a Hit's own included) | 0.0003 / 0.0005 / 0.019 | 1.5-4.4 (two burning Targets) | ~0.0005-0.0013 |

**Docs.** CLAUDE.md: the description paragraph; the Spawn point row now has the head anchor, the FloatingDamageVR row the head anchor for Tick numbers, the devbench row its actions (`anchor`, `bodyparts`, `damagetypes`, spawn's Tag, Blocked Damage and type) and the perf sites; the TODO line is gone. Capture, Aggregation, Number pool and Renderer rows were checked against the code. `spec.json`: the top `help` line and the About text describe the shipped mod (the head anchor, the damage-type colors, the Tags and Blocked Damage, merged pellets). pre-commit passes; 70 unit tests pass.

**Headset list.** Tidied into one checklist by area, each with its setup. Added from earlier tickets' notes: the Mods Config page in the headset (09), a Tick number at the torso behind waist-high cover (13), and body part names on a non-English install (15).

**Open.** The headset checklist and acceptance criteria 2 and 3 are the user's; the Status stays `ready-for-human` until they sign off.

### 2026-12-17: signed off in the headset

The user played through the headset list and signed off: the look, the palette, the running total, the Mods Config page and the player's own weapons all look good, with nothing to change in the defaults. Left unchecked: body part Tags on a non-English install, which needs a Japanese or Chinese install of the game. The player's Hits on a difficulty other than Normal were found doubling as Ticks during these sessions and fixed (the player's Hits scaled by `fDiffMultHPByPC*`).
