# Floating Damage VR v1: spec

The build spec for v1 of Floating Damage VR, a public release for Fallout 4 VR. It is the destination of the [planning map](map.md) and the input to `/to-issues`. Every rule here was settled in a map ticket; each section names its ticket, which holds the evidence and the alternatives that were turned down.

Terms are [GLOSSARY.md](../../../GLOSSARY.md)'s: **Hit**, **Tick**, **Damage Number**, **Tag**, **Target**, **Source**, **Blocked Damage**.

## What v1 does

When a Source damages a Target, a small number floats in the world at the Target: the health it lost. Numbers creep slowly and fade within 1.6 s. Crits and sneak attacks change the color. Damage over time (fire, poison, bleed) shows as a number per second. The player picks whose damage shows (the player, plus allies, or everyone) and tunes the look in Mods Config FO4 VR.

**Out of scope** ([map](map.md)): flat Fallout 4, health bars, damage taken by the player, icons, one number per damage type within a Hit.

## Architecture

Damage is caught on the game's worker threads and shown on the game thread:

1. **Capture**, on worker threads: a `TESHitEvent` sink for Hits and a patch of `Actor::HandleHealthDamage` for Ticks. Each reads what it needs on the spot, sorts the Source, and pushes a plain record into a queue under a mutex. Nothing on these threads touches config, the draw or the mod's other state.
2. **Aggregation**, on the game thread in `onFrameUpdate()`: the queue is drained; pellets merge, Ticks gather into streams, and the filters run. What passes becomes a Damage Number.
3. **Numbers and drawing**, on the game thread: a pool of live numbers ages, moves, fades and evicts, and each frame fills a `render::PrimitiveDraw` and publishes it.

Suggested components (one issue each, or split further):

| Component | Files | Holds |
|---|---|---|
| Capture | `src/capture/` | The sink, the vtable patch, the Hit/Tick matching, the queue. Needs the game |
| Aggregation | `src/numbers/` | Pellet merging, Tick streams, rounding, filters on plain data. **Plain std**, unit tested in `tests/numbers/` |
| Number pool | `src/numbers/` | Spawn, limits and eviction, age, fade, size, drift math. **Plain std**, unit tested |
| Renderer | `src/render/` | Spawn points, line of sight, the draw: text, shadow, Tags, Blocked Damage |
| Config | `src/Config.*`, `data/config/`, `spec.json` | The keys of [Config](#config) and the Mods Config page |

The plain-std split follows the repo's CLAUDE.md: game-free logic in files of its own, tested in `tests/<area>/`.

## Capture

### Hits ([03](issues/03-hook-and-hit-data-on-vr.md))

A `BSTEventSink<RE::TESHitEvent>` registered in `onGameLoaded()` on `RE::TESHitEvent::GetEventSource()` (`RelocationID(1411899, 2201886)`, `// VR: checked`). No detour.

- **Filter:** keep an event only when `usesHitData` is set and `hitData.target` resolves to an actor that is not the player.
- **Read `hitData` only.** The event's own fields (`target`, `cause`, `sourceFormID`) are not filled in yet when the sink runs ([08](issues/08-ally-sources.md)).
- **Source:** `hitData.aggressor`.
- **Value:** `hitData.healthDamage`. It is the health removed, including overkill and the body-part multiplier, but before the difficulty's multiplier on the player's damage: a Hit whose Source is the player is scaled by `fDiffMultHPByPC<VE|E|N|H|VH|TSV>` at the player's `GetDifficultyLevel()` (both Survivals share TSV), and its Blocked Damage with it. On Very Hard (0.5) the Target loses half the event's `healthDamage`. Never `physicalDamage` or `totalDamage`.
- **Blocked Damage:** `resistedPhysicalDamage + resistedTypedDamage`.
- **Flags:** `kCritical` 0x8; `kSneakAttack` 0x800; `kFatal` 0x20 (the killing Hit); explosion 0x00100000; melee 0x00040000.
- **Position:** `impactData.location`; it is (0,0,0) for explosions, which fall back as in [Spawn point](#spawn-point).
- **Body part:** `damageLimb` (CommonLib's `LIMB_ENUM`: 0 torso, 1 head, 6 and 8 arms, 10 leg ...); -1 for explosions, which get no body-part Tag.
- **Damage type:** the `damageTypes` entry with the largest value, compared with `physicalDamage` for the physical share, which wins only when strictly larger (a tie goes to the typed entry). Empty `damageTypes` means physical. The typed values are pre-resistance base amounts and `physicalDamage` is after resistance, so they are compared only to pick the color. When the pick is energy, a keyword on the weapon names its element, as in [Color](#color) ([16](issues/16-damage-type-colors.md)).
- **Health before:** the Target's Health actor value read in the sink. The event fires before its own damage lands, so this is the health before the Hit.

### Ticks ([04](issues/04-damage-over-time.md))

Patch `Actor::HandleHealthDamage(Actor* attacker, float damage)` at **VR Actor vtable slot 0x112** (`RE::VTABLE::Actor[0]`, REL::ID 1455516, VR 0x142D7C688; the game's function is 0x140E52500) with `write_vfunc` in `onModLoaded()`, and call the original.

- **The original is called through the pointer `write_vfunc` returns,** never as `actor->HandleHealthDamage(...)`: CommonLib declares that virtual at the flat slot, 0x110, which on VR is a power-attack stub.
- The game calls it **after** Health has dropped, with a **negative** amount, for every health loss: each Hit's damage and every Tick.
- `attacker` is the Source: a spell's caster, a thrown Molotov's thrower, or null (a console hazard).
- A Tick is one call a frame per effect, at fractions of a point (bleed is about 0.022 a frame). A Molotov's fire is two effects, so two calls a frame.
- Health before the call is Health after plus `|damage|`.

**Dropping a Hit's own call.** Each Hit also makes one call, with amount = −the Hit's value (`healthDamage`, the player's scaled by the difficulty), on the same worker thread and in the same frame, just after its event. The sink keeps a small thread-local list of the Hits it saw this frame (Target, value). A call whose Target and amount match an entry (`common::fEqual`) belongs to that Hit: it is dropped and the entry removed. A call on a Target with an entry but another amount takes that Target's oldest entry the same way, so a Hit never also shows as a Tick; devbench counts these (`looseHitCalls`). The game holds a dead actor's health at −30, so a Hit whose overkill would take it lower brings a call of only the health down to −30, and a Hit on a corpse already there a call of 0.001 (read in the game: 39 such calls in a minute of fighting with explosives, every one fatal). A mod or a perk changing the damage after the event lands here too. Entries from before the previous frame are cleared: one frame of slack covers a drain that advances the frame number between a Hit's event and its call, at the cost of a real Tick of exactly a Hit's amount on its Target within that frame being taken for the Hit's call. A full list (32 entries) forgets its oldest. Any other call is a Tick. If another mod already patched the vtable slot, the patch calls through to it. (Ticket 04 settled a one-entry record cleared by the next call. A list also covers a shotgun blast whose pellet events might all come before their calls. See [Spec checks](#spec-checks).)

### Source class ([08](issues/08-ally-sources.md), [01](issues/01-v1-behavior-and-options.md))

Each record carries its Source's class, decided at capture while the Source pointer is live:

| Class | Test |
|---|---|
| `player` | the Source is `PlayerCharacter::GetSingleton()` |
| `ally` | `RE::IsPlayerTeammate(*actor)`: `niFlags` bit 26, the flag the game's `SetPlayerTeammate` sets |
| `other` | any other actor, a workshop turret included (it reports itself as the Source) |
| `none` | no Source |

The player's grenades and mines report the player; a teammate's explosive reports the teammate. The teammate flag is read as it is at that moment: the game sets and clears it as companions are recruited and dismissed. Nothing about the Source is resolved later.

### The queue

A record holds plain values only: kind (Hit or Tick), the Target's `ObjectRefHandle` as its native value and its form ID, Source class and form ID, amount, Blocked Damage, flags, position, limb, damage type, health before. It is pushed under a mutex and drained once a frame on the game thread. Records whose Target handle no longer resolves are dropped.

- **The frame number** is a counter of the mod's own. The game thread advances it inside the drain's lock, and a push reads it inside the same lock. So every record of one frame number is in the same drain, and a blast is never split over two: the records of one drain are one frame's, with no frame stamp of their own.
- **The drain runs every frame,** before `onFrameUpdate()`'s `game::isPlayerLoaded()` check. While no player is loaded its records are dropped, so the queue does not grow during a load.

## From records to Damage Numbers

All on the game thread, in this order.

### Filters ([01](issues/01-v1-behavior-and-options.md), [07](issues/07-dot-tick-grouping.md))

- `bEnabled` off: drop everything (numbers already shown finish).
- **Sources** (`sSources`): `player` shows class `player`; `allies` shows `player` and `ally`; `everyone` shows all four classes, `none` included.
- **Ticks** need `bDamageOverTime`.
- **The Target** is never the player. Friendly and neutral Targets show.
- **Dead before:** a Target whose health before was already ≤ 0 shows nothing. The Hit or Tick that kills it still shows.
- **Zero:** a Hit with `healthDamage` 0 shows nothing.

### Merging pellets ([01](issues/01-v1-behavior-and-options.md), [03](issues/03-hook-and-hit-data-on-vr.md))

With `bMergePellets` (off), Hits of the same Source on the same Target in the same frame form one Damage Number: a shotgun blast reads as one. Separate shots are at least 2 frames apart, so there is no time window.

- The value is the sum of `healthDamage`, and Blocked Damage the sum of the Blocked Damage.
- Crit and sneak apply if any of its Hits had them. The body part is that of the Hit with the most damage.
- "Dead before" is judged once, on the health before its first Hit.

### Tick streams ([07](issues/07-dot-tick-grouping.md))

Ticks gather into a **stream** keyed by Target and Source.

- A stream shows a Damage Number every `fDotInterval` (1.0 s) of game time, the first 1 s after its first Tick. Each shows the whole points gathered, rounded down; the fraction carries over. An interval that gathers less than 1 shows nothing and keeps gathering.
- A stream ends after `fDotIdle` (0.25 s) of game time with no Tick. What it gathered since its last number is rounded to the nearest whole number and shown if that is at least 1, else dropped. A burn shorter than one interval shows its total this way.
- When a Tick kills the Target (health after ≤ 0), the stream shows what it gathered at once, at least 1, and the Target's other streams end with their rest at once (as an idle stream does), so nothing of its shows after the kill.
- A stream whose Target unloads is dropped silently. A save load or a new game clears every stream.

### The value ([01](issues/01-v1-behavior-and-options.md))

A Hit's number is its value rounded to a whole number; a value above 0 and below 1 shows `1`. Overkill is kept. A stream's numbers follow the rules above.

### Accumulated mode ([21](issues/21-accumulated-total-mode.md))

With `sMode` = `accumulated` (default `individual`: a number per Hit), each Target shows one running total of its Hits, whatever their Source.

- A Hit whose Target has a total showing (not faded out, not evicted) adds to it: the exact damage sums and the value is the sum rounded as above; Blocked Damage sums; crit, sneak, the body part and the damage type are the latest Hit's. The total's fade and lifetime start over, from fully visible, even while it is fading.
- **It follows its Target**, each frame: above the head, at the head point taken now; with the anchor `hit`, at the Target's position plus the offset its spawn point had from it. Its drift carries on along its path from there. A Target that unloads leaves it where it was.
- **With the anchor `hit`, a Hit more than `fAccumulatedMoveCm` (180 cm) from where the total is now moves it** to that Hit's impact, and it follows from there: at once, or sliding over `fAccumulatedMoveTime` (0.2 s; 0 jumps), eased out. An explosion's Hit, with no impact, never moves it.
- Its size follows the total, and each Hit added bumps it ×1.2, back over 0.15 s.
- A Hit with no total to add to starts one, through the distance and sight checks below. A Hit that adds to a total skips them: no spawn point is taken.
- Merged pellets add as one Hit; unmerged, one by one, to the same total.
- Ticks keep their own numbers, as in `individual`.

### Line of sight and distance ([01](issues/01-v1-behavior-and-options.md))

Checked once, when a number spawns; a number that fails spawns nothing, and a stream's amount is discarded, not carried.

- **Distance:** the spawn point is within `fMaxDistance` meters of the HMD (70 game units a meter), unless the player is scoped (the game's `ScopeMenu` is open), when there is no distance limit.
- **Line of sight** (`bLineOfSight`, on): the player can see the Target. The test, a spec check answered in [13](issues/13-line-of-sight.md): no cover on a raycast from the HMD to the number's spawn point; bodies and see-through layers don't count as cover.

## Look and motion ([05](issues/05-look-and-motion.md))

### Spawn point

- **A Hit:** at `impactData.location` (the anchor `hit`). An explosion's location is (0,0,0), so it falls back to the Target's torso.
- **With `sAnchor` = `head`:** above the Target's head, for every Hit.
- **A stream's numbers:** at the torso fallback, or above the head with the anchor, taken fresh for each number ([07](issues/07-dot-tick-grouping.md)).
- **The torso:** the skeleton's `COM` bone, else the game's own torso point (`Actor::CalculateLOSLocation`: the bone its race names, as a dog's, a Mole Rat's or a Mirelurk's), else, with no 3D, 60 units above its position.
- **Above the head** (a spec check answered in [14](issues/14-head-anchor.md)): 20 units (times the bone's scale) straight up from the head bone, `Head` (humans, creatures) else `HeadNod` (Protectron, Sentry Bot). A Target with neither (Mister Handy, Eyebot, a robot built without a head) takes 20 units over its highest bone under `COM`, above the `COM`. A Target with no `COM` (a dog: `Dogmeat_COM`) takes 20 units over the bone its race's head entry targets (`Head1`'s `targetName`, a limb with a condition actor value; [19](issues/19-head-bone-from-race-data.md)). That entry comes after the named bones and the highest bone, as a Mister Handy's names its middle eye. The top of the world bound is the last resort (with no 3D, 140 units above its position): a burning actor's fire particles swell the bound, and skinned meshes' bounds stay at their bind pose.
- **Lift:** each spawn point moves `fLiftCm` (11 cm, 8 game units) toward the HMD, so a number at the hit does not clip into the Target.

### Motion

- At spawn, a direction is picked at random in the plane facing the HMD, between 190° and 350° (0° right, 90° up): **the lower half**. The number is fixed in the world from then on and never follows the Target; only an accumulated total does ([Accumulated mode](#accumulated-mode-21)).
- The drift would cover 1.6° of view seen from the HMD at spawn (`distance × tan(1.6°)` game units, times `fDriftScale`), eased out: `eased = 1 − (1 − t / 8.96 s)^2.5`. A number lives 1.6 s, so it covers about 0.6° at `fDriftScale` 1, 0.9° at the default 1.5, and nearly hovers.
- **Lifetime** `fLifetime` (1.6 s). The fade starts at 56% of it and reaches 0 at its end, through the color's alpha.
- **The clock is game time:** numbers freeze while the game is paused or a menu stops time, and slow with slowed time.
- No pop-in or scale animation, but a total's bump as a Hit adds to it ([Accumulated mode](#accumulated-mode-21)). Kills get no special style.

### Text and size

- Text with `render::PrimitiveDraw::addOrientedText`, the framework's font (Roboto Medium), laid each frame in the plane facing the HMD and centered on the number's point, as the framework's billboard would center it. A capital is `distance × 0.0056 × size` high, the distance taken each frame: a constant angular size, so numbers stay readable far away.
- **Not the billboard** (`addBillboardText`): its size has a floor of 1 (`PrimitiveDrawRenderer.cpp`, `max(1.0f, entry.size)`), so below an `fTextScale` of 0.5 a number would stop shrinking, and below about 0.45 every number would be the same size. Oriented text has no floor, so `fTextScale` keeps working down to 0.2.
- `size = 2 × fTextScale × (1 + fSizeGrowth × log10(max(1, value)))`, then `× fCritSizeBoost` (1.15) for a crit, capped at `fMaxSize × fTextScale` (2.2 × 0.6). No floor.
- `bSizeByDamage` off sets `fSizeGrowth` to 0.
- **Nearly flat with the defaults, as tuned ([05](issues/05-look-and-motion.md)):** the cap is reached at 5 damage, and a crit is always at it (2 × 1.15 is over 2.2). So above 5 damage `bSizeByDamage`, `fSizeGrowth` and `fCritSizeBoost` show only once `fMaxSize` is raised, and a crit is no bigger than another Hit. Whether a crit should stay bigger, its boost applied after the cap, is the user's call at ticket [10](issues/10-number-pool-and-draw.md)'s headset check.
- **Drop shadow:** each text is first drawn as a black copy at 85% opacity (times the text's own alpha), offset right and down by 10% of its capital height. It is done in the mod; the framework needs no change.

### Tags and Blocked Damage

- **Text Tags** go one line under the number, at 0.55× its size, in its color:
  - `bTagCritSneak`: `CRIT`, `SNEAK`;
  - `bTagBodyPart`: the body part, without its side (`ARM`, not `LEFT ARM`); none for explosions or Ticks.
- The body part's name is the game's own name for the part hit, as VATS shows it, from the Target's race, localized. How to get it and drop the side in every language is a spec check.
- **Blocked Damage** (`bBlockedDamage`, off): its rounded value at 0.6× the number's size, right of the number and slightly lower, in `cBlocked`. A value below 1 is not shown.
- **Offsets,** in the number's capital height, as the [prototype](research/05-prototype/) drew them: a Tag is centered 1.15 below the number's center. Blocked Damage starts 0.3 right of the number's right edge and sits 0.25 lower, at 90% of the number's alpha.
- **Drawn with `addOrientedText`,** as the number is: each is laid in the number's plane facing the HMD (the basis the shadow's offset uses), at a capital height of `distance × 0.0056 × its size`, with a shadow of its own.

### Color

Precedence: damage over time > crit > sneak > damage type > `cNormal`.

- With `bColorHitKind` (on), a Tick stream's number is `cDamageOverTime`, a crit `cCrit` and a sneak attack `cSneak`.
- With `bColorByDamageType` (off), a Hit takes its damage type's color. A damage type form is told by the resistance that stops it, with the framework's `getDamageKind()`, so a mod's own type that fire resistance stops is fire. Only Fallout4.esm defines damage types ([16](issues/16-damage-type-colors.md)):

  | Editor ID | Color |
  |---|---|
  | `dtPhysical` | `cPhysical` |
  | `dtEnergy` | `cEnergy` |
  | `dtFire` | `cFire` |
  | `dtCryo` | `cCryo` |
  | `dtElectrical` | `cElectrical` |
  | `dtRadiationExposure`, `dtRadiationIngestion` | `cRadiation` |
  | `dtPoison` | `cPoison` |
  | a mod's own type that none of their resistances stops | `cPhysical` |

- **Elemental weapons:** the game types the Cryolator, Flamer, Shishkebab and Tesla Rifle as `dtEnergy`. A Hit whose type comes out energy takes the element its weapon's keyword names: `WeaponTypeCryolater` (the game's spelling) is cryo, `WeaponTypeFlamer` and `WeaponTypeShishkebab` fire, `AnimsLightningGun` (the Tesla Rifle) electrical.
- Merged pellets take the type of their biggest Hit.
- Ticks have no crit, sneak, type or Tags, as the hook does not know them: with `bColorHitKind` a Tick's number is `cDamageOverTime` whatever `bColorByDamageType` says, and without it `cNormal`.

| Key | Default |
|---|---|
| `cNormal` | `#FFFFFF` |
| `cCrit` | `#BE554B`, a muted brick red |
| `cSneak` | `#E1CD96`, a muted pale gold |
| `cBlocked` | `#A5A5A5` |
| `cDamageOverTime` | `#E8A33D`, amber |
| `cPhysical` | `#F5F2E8` |
| `cEnergy` | `#55E7FF` |
| `cFire` | `#FF713D` |
| `cCryo` | `#8FD9FF` |
| `cElectrical` | `#A879FF` |
| `cRadiation` | `#C9FF43` |
| `cPoison` | `#63E66B` |

### Depth

Drawn on top of the world by default. With `bHideBehindWorld`, numbers draw in an occluded layer (`PrimitiveDrawRenderer(name, order, true)`) instead. Both layers are statics, as the framework requires; the config picks the one published to.

### Scoped

Through the vanilla scope (the game's `ScopeMenu` open), the view is black but the lens, a disc about 12 units in front of the HMD showing the scope camera's zoomed render. A number drawn at its own point would be tiny there and off its magnified Target, so each number is drawn where the lens shows its point:

- **Mapping:** the number's point, as it drifts, is taken in the scope camera's frame (`PrimaryWeaponScopeCamera`: looks along its local x, up its y, right its z), as tangents along its right and up, placed in its frustum from -1 to 1 on each axis apart, then on the lens disc at that share of its radius over 0.9154: the disc's rim UVs are 0.4577 from the texture's center, not 0.5 (`Meshes\VR\Scope\world_scope.nif` in `Fallout4_VR - Main.ba2`), so it shows the image's middle 91.5%, 1.092x bigger. The frustum is VR `NiCamera::viewFrustum`, in tangents (the Hunting Rifle's Medium Scope: ±0.122 wide, ±0.130 high). The disc is `world_scope.nif`'s `render_circle:0` under `ScopeParent`: radius 7.852 (its world bound), the image's right along `ScopeParent`'s x and its up along its z. The Recon scopes hide it and show the same mesh's `render_square:0` instead: a square of half side 8.289 whose sides show 0.9653 of the image (UVs 0.0161 to 0.9814), the image the same size as on the disc; its camera is wider than high (the Long Recon Scope ±0.138 by ±0.078), squeezed into the square image, so x and y still map apart.
- **Size:** laid in the lens plane, upright in the image, at the capital height its size gives at its point's distance from the HMD times `fScopeScale` (`[Advanced]`, 1.7, 1 to 3), the same at any zoom. At 1 a scoped number has an unscoped number's size in the eye, as big beside its magnified Target as an unscoped number beside a Target that close (measured in the game: both 11 px at the headset's resolution); text on the lens, a small disc about 17 cm from the eyes with black around it, reads smaller than that, and 1.7 was tuned in the headset through the Short, Medium and Long Scopes. Not magnified with the image: that size grows with the zoom (about 5x through the Medium Scope) and read too big. Tags and Blocked Damage follow in the same plane.
- **Hidden:** a number whose point the lens does not show (outside the disc's circle or the square's sides, or behind the scope camera) is not drawn: the rest of the view is black.
- **Over the lens:** scoped numbers draw in a third static layer at `DRAW_ORDER_DEBUG`, the order the framework draws at Submit, over the game's menus, whatever `bHideBehindWorld` says. The lens is drawn after the player-space pass the other layers draw in, and covers them (checked in the game); and the world's depth can't hide a point in the zoomed image.
- A camera or lens the mod can't read draws the numbers as unscoped (logged). A scope that never opens the `ScopeMenu` (True Scopes) reads as not scoped.

### Limits ([01](issues/01-v1-behavior-and-options.md), [05](issues/05-look-and-motion.md))

- At most `iMaxPerTarget` (15) live numbers per Target and `iMaxTotal` (50) in all. Tick numbers count like any other, and a total counts once.
- When a new number would pass a limit, the oldest live numbers over it start an eviction fade of `fEvictionFade` (0.15 s) instead of vanishing. Evicting numbers no longer count.
- The pool is cleared on a save load or a new game (`onGameSessionLoaded()`).

## Config ([06](issues/06-config-surface-and-defaults.md))

Every value is a live player option or a constant in code. Everything applies live: `loadConfigInternal()` reads the values, and nothing needs the game restarted.

**Constants in code:** the drift direction (190°–350°), the easing (power 2.5), the travel time (8.96 s), the fade start (56% of the lifetime), the shadow (offset 10%, black at 85%), a total's bump (×1.2, back over 0.15 s), the Tag and Blocked Damage scales and offsets.

**The main section is `[General]`**, not the mod's name: `Config.cpp`'s `DEFAULT_SECTION` becomes `"General"`, and the repo's CLAUDE.md line saying it must match `NAME` changes with it. `iVersion` stays 1 until v1 ships: a key moved or a default changed before then needs no migration. A string choice is a lowercase word.

| Section | Key | Default | Range | Meaning |
|---|---|---|---|---|
| General | `bEnabled` | `true` | | Off stops new numbers |
| | `sSources` | `"allies"` | `player`, `allies`, `everyone` | Whose damage shows |
| | `sMode` | `"individual"` | `individual`, `accumulated` | A number per Hit, or a running total per Target ([Accumulated mode](#accumulated-mode-21)) |
| | `bDamageOverTime` | `true` | | Ticks get numbers |
| | `bBlockedDamage` | `false` | | |
| | `bLineOfSight` | `true` | | Hide numbers on Targets the player can't see |
| | `bHideBehindWorld` | `false` | | The occluded layer |
| | `fMaxDistance` | `60.0` | 10–200 | Meters from the HMD |
| Look | `fTextScale` | `0.6` | 0.2–1.5 | Scales the base size and the cap |
| | `bSizeByDamage` | `true` | | The log curve |
| | `sAnchor` | `"hit"` | `hit`, `head` | |
| | `bTagCritSneak` | `true` | | |
| | `bTagBodyPart` | `false` | | |
| | `bColorHitKind` | `true` | | Colors crits, sneak attacks and damage over time |
| | `bColorByDamageType` | `false` | | |
| | `bMergePellets` | `false` | | |
| Colors | `cNormal`, `cCrit`, `cSneak`, `cBlocked`, `cDamageOverTime`, `cPhysical` ... `cPoison` | [Color](#color) | | `{ rgb = [r, g, b] }`, no alpha |
| Advanced | `fLifetime` | `1.6` | 0.5–5 | Seconds |
| | `fDriftScale` | `1.5` | 0–3 | 0 hovers |
| | `iMaxPerTarget` | `15` | 1–30 | |
| | `iMaxTotal` | `50` | 5–100 | |
| | `fDotInterval` | `1.0` | 0.25–3 | Seconds |
| | `fDotIdle` | `0.25` | 0.1–1.0 | Seconds |
| | `fEvictionFade` | `0.15` | 0–0.5 | Seconds |
| | `fLiftCm` | `11.0` | 0–50 | cm toward the HMD |
| | `fSizeGrowth` | `0.15` | 0–1 | Per tenfold damage |
| | `fCritSizeBoost` | `1.15` | 1–2 | |
| | `fMaxSize` | `2.2` | 1–5 | Before `fTextScale` |
| | `fScopeScale` | `1.7` | 1–3 | A scoped number's size in the eye over an unscoped one's |
| | `fAccumulatedMoveCm` | `180.0` | 10–300 | cm from an accumulated total beyond which a Hit moves it (anchor `hit`) |
| | `fAccumulatedMoveTime` | `0.2` | 0–1 | Seconds that move takes; 0 jumps |

The shipped file keeps the framework's `[Debug]` section as it is, with `bDebugDrawEnabled` off.

### Mods Config page

`data/mod/ModsConfigFO4/Config/FloatingDamageVR/spec.json`, `applies` `live`, one page (the front page):

1. The version line (`{clientState:modVersion}`).
2. **About:** what the mod does, in a few lines. The `help` at the top gets one line too.
3. **General**, **Look**: open sections, rows in the TOML's order.
4. **Colors**, **Advanced**: folded shut.
5. **Developer**: folded shut, as the template has it (log level, debug draw).

- Conditions: `cCrit` and `cSneak` show only while `bColorHitKind` is on, `cDamageOverTime` only while both `bColorHitKind` and `bDamageOverTime` are on, the seven type colors only while `bColorByDamageType` is on, `fDotInterval` and `fDotIdle` only while `bDamageOverTime` is on.
- `sSources`, `sMode` and `sAnchor` are steppers with a `help` for each option.
- Numbers are sliders with units (`m`, `s`, `cm`). Colors are `cf.color` rows with `"valueOptions": { "alpha": false }`.
- No Help section until there is a wiki URL.
- pre-commit's `config-spec-check` keeps the page and the TOML in step.

## devbench

Per the framework's devbench README, keep the mod's tool current:

- **The description** names what an agent would ask about: floating damage numbers, the capture, the pool.
- **`state`:** live numbers (count, per Target), the last few numbers spawned (value, Target, Source class, position, Tags, color), open streams, the queue's depth this frame, the config's Sources and enabled values. The recent numbers let an agent check a fight's numbers without the headset.
- A `spawn` action that places test numbers in front of the HMD (value, crit/sneak, Blocked Damage, Tag, damage type, a Tick's number, count), as the [prototype](research/05-prototype/) had, is recommended for checking the look without a fight. Its `targets` argument spreads the count over that many fake Targets, 4 by default, so both limits can be tested: 60 numbers over 4 meet the total limit, 20 on one the per-Target limit.

## Docs

- `CLAUDE.md`: the one-paragraph description of the mod, a row per component, the `[General]` main section.
- `spec.json`'s `help` and About text.

## Spec checks

Checks to run during the build, in the game through devbench or in the headset. None is expected to change the design; one that does goes back to the user.

**Who checks what.** The agent stages a check with what devbench can drive: NPC Hits under `sSources` = `everyone` or `allies`, effects cast from the console, and devbench `state`'s recent numbers. Firing the player's own weapon through devbench `input` was unreliable in [03](issues/03-hook-and-hit-data-on-vr.md): the agent tries it once. What needs the player's weapons, a sneak attack, a VATS crit or eyes on the look goes to the user's two headset sessions, after ticket [10](issues/10-number-pool-and-draw.md) and in ticket [17](issues/17-performance-and-release-docs.md). An agent does not wait on those.

**Capture**
- A shotgun blast: are pellet events and their `HandleHealthDamage` calls interleaved or batched on the thread? The thread-local list handles both; confirm none leaks through as a Tick ([04](issues/04-damage-over-time.md)).
- `percentBlocked` on a melee block: does Blocked Damage need it ([03](issues/03-hook-and-hit-data-on-vr.md))?
- Radiation on NPCs: does it reach Health at all ([04](issues/04-damage-over-time.md))?
- Ticks on a Target that died mid-effect: dropped by the dead-before rule ([04](issues/04-damage-over-time.md)).
- An NPC-cast effect reports the NPC as Source ([04](issues/04-damage-over-time.md)).
- A companion's thrown grenade or mine reports the companion; a companion recruited through dialogue has the teammate flag ([08](issues/08-ally-sources.md)).

**Look**
- **Line of sight:** which test, from the player or the HMD: the game's LOS check as kassent's `HasLOS`, or `CalculateLOSLocation` (a vfunc at flat 0x113, VR 0x115 by static check). Is it cheap enough once per number ([03](issues/03-hook-and-hit-data-on-vr.md))?
- **Body part names:** `damageLimb` → the race's `BGSBodyPartData` entry → its VATS name, for a human, a creature and a robot; how the side is dropped in every language ([03](issues/03-hook-and-hit-data-on-vr.md)).
- **The head anchor:** a head position for humans, creatures and robots ([03](issues/03-hook-and-hit-data-on-vr.md)).
- **Game time:** which frame delta follows pause, menus and slowed time. The framework has no helper for it. The candidate is CommonLib's `RE::BSTimer` (`delta` against `realTimeDelta`), whose `RelocationID`s carry no `// VR:` tag yet.
- **Readability** against snow, fog and a bright sky; the damage-type palette in the headset ([05](issues/05-look-and-motion.md)).

**Performance**
- `F4CF_PERF_SCOPE` on the sink, the vtable patch and the draw producer, read through devbench `perf` with 30 numbers live and a Molotov's Ticks. The bar: under 0.1 ms a frame on the game thread ([map](map.md)), for the drain, the aggregation, the pool and the draw. The sink and the patch run on worker threads, outside that bar: their cost per call and per frame is recorded beside it.
