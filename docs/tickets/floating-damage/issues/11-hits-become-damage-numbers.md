# Hits become Damage Numbers

Status: resolved
Blocked by: 10

Spec: the Hits, Source class and Filters sections, [The queue](../spec.md#the-queue), the Merging pellets section, the value section, the distance half of Line of sight and distance, [Spawn point](../spec.md#spawn-point)

## What to build

Shooting an NPC shows a Damage Number at the hit: the health it lost. A shotgun blast reads as one number, and `sSources` picks whose damage shows.

- **Capture**, `src/capture/`, on the game's worker threads:
  - a `BSTEventSink<RE::TESHitEvent>` registered in `onGameLoaded()`;
  - keep an event only when `usesHitData` is set and `hitData.target` is an actor that is not the player;
  - read `hitData` only: the event's own fields are not set yet;
  - read Source `hitData.aggressor`, value `healthDamage`, Blocked Damage, flags, `impactData.location`, `damageLimb`, and health before (the Target's Health actor value).
- **Source class**, decided in the sink:
  - `player`;
  - `ally`: `RE::IsPlayerTeammate`;
  - `other`: any other actor, turrets included;
  - `none`: no Source.
- **The queue:** plain records pushed under a mutex. Nothing on the worker threads touches config or the draw.
  - The frame number is a counter of the mod's own: the game thread advances it inside the drain's lock, and a record is stamped inside the push's lock, so a blast is never split over two drains.
  - The drain runs every frame, before `onFrameUpdate()`'s `game::isPlayerLoaded()` check. While no player is loaded its records are dropped.
- **Aggregation**, plain std in `src/numbers/`, unit tested:
  - drain once a frame;
  - drop records whose Target handle no longer resolves;
  - filters: `bEnabled`, `sSources`, dead before, zero;
  - with `bMergePellets`, merge Hits of the same Source and Target in the same frame (sum of values and Blocked Damage, crit/sneak if any, limb of the biggest);
  - round the value; a value above 0 and below 1 shows `1`.
- **Spawn point:**
  - at the impact;
  - an explosion's (0,0,0) falls back to the center of the Target's world bound;
  - lifted `fLiftCm` toward the HMD;
  - dropped beyond `fMaxDistance`.
- **devbench `state`:** add the queue's depth this frame, the config's Sources and enabled values, and the Source class of each recent number.

## Acceptance criteria

The in-game checks are staged by the agent with NPC Hits ([who checks what](../spec.md#spec-checks)) and read from `state`'s recent numbers. A fight's true values come from FO4-Cheats-Tools' hit watch (`debugviews watch=true`), as in [03](03-hook-and-hit-data-on-vr.md).

- [x] Unit tests cover the filters for each Sources value and class, merging, rounding (0.4 shows 1), and dead before.
- [x] In the game, with `sSources` = `everyone`, an NPC's shot on a raider shows its `healthDamage` at the impact. The killing shot shows, with its overkill. A later Hit on the corpse shows nothing.
- [x] An NPC's grenade shows its number at the torso.
- [x] Spec check: an NPC's shotgun blast shows one number.
- [x] With `sSources` = `allies`, a companion's shots show. With `player`, they don't.
- [ ] Spec check: a companion's thrown grenade or mine reports the companion, and a companion recruited through dialogue has the teammate flag ([08](08-ally-sources.md)).
- [x] The agent tries once to fire the player's weapon through devbench `input`, and records here whether it works.

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: the player's own shot, with the default `sSources` = `player`.

## Comments

Built by an agent, 2026-12-13.

**What was built.**
- `src/capture/DamageCapture.*`: the `TESHitEvent` sink (registered in `onGameLoaded()`), `classifySource()`, and `DamageQueue`, a singleton whose frame counter the drain advances inside the lock a push stamps under. `push()` returns the frame number it stamped, for ticket 12's thread-local list of this frame's Hits.
- `src/numbers/DamageRecord.h` (plain std): `DamageRecord` (kind, frame, Target and Source form IDs, Source class, amount, Blocked Damage, crit, sneak, fatal, explosion, impact and `hasImpact`, limb, health before), `SourceClass`, `RecordKind`, and `showsSource()`. `ShownSources` moved here from `Config.h`, so the aggregation stays plain std. Tickets 12–16 add fields to the record (damage type: 16).
- `src/numbers/HitAggregation.*` (plain std): `aggregateHits(records, HitSettings, HitCounts*)` runs the filters, merges pellets and rounds the value (`shownValue()`). It returns a `HitNumber` for each number, with `record`, the index of its biggest Hit, so the caller can look up that Hit's Target and position.
- `src/render/SpawnPoint.*`: `torsoPoint()` (the center of the world bound; a torso's height above the feet when the Target has no 3D), `hitSpawnPoint()` and `withinDistance()`. Ticket 14 adds the head anchor here.
- `FloatingDamageVR::onFrameUpdate()`: `drainCapture()` runs before the `isPlayerLoaded()` check, so records queued while no player is loaded are dropped. Then the pool advances, `spawnHitNumbers()` runs, and the renderer draws.
- devbench `state`:
  - each recent number has an `origin`: Source class, Source, Hits merged, the exact amount and Blocked Damage, limb, fatal, explosion; `null` for a test number from `spawn`;
  - a `capture` block: `depth` this frame, `lastDepth` and `lastDepthFramesAgo`, and since the session loaded the Hits seen, the numbers shown and the records dropped by reason (`noPlayer`, `unresolved`, `disabled`, `sources`, `deadBefore`, `zero`, `outOfRange`);
  - `config` adds `mergePellets` and `maxDistance`.
- `F4CF_PERF_SCOPE` on `hitSink`, `drainCapture` and `spawnHitNumbers`.

**Verified.**
- Unit tests: `tests/numbers/HitAggregationTests.cpp`, 10 cases: each Sources value against each class, `bEnabled` off, dead before (the kill shows with its overkill, a corpse and health exactly 0 don't), zero, rounding (0.4 and 0.01 show 1), a 5-pellet blast merged (sum, Blocked Damage, crit if any, limb and impact of the biggest), pellets that pass the kill (whole when merged, cut at the kill when not), the merge key (Source, Target, frame), `bMergePellets` off, and Tick records skipped. `ctest`: 30/30.
- In the game (Testing - VR, qasmoke, god mode, `fLifetime` 5 for the session), with Raiders spawned through FO4-Cheats-Tools as allies and foes, and its hit watch (`debugviews watch=true`) recording each fight's true values:
  - **A shotgun blast is one number** (`sSources` = `everyone`): 7 pellets of 3.965 in frame 2228 showed one number, 28 (`hits` 7, amount 27.756, Blocked Damage 1.776 = 7 × 0.2537). Its position was the first pellet's impact, lifted 7.7 units toward the HMD.
  - **Kills show, with overkill:** a melee kill on a Target at 2.24 health showed 9 (`healthDamage` 8.807, health after -6.56). A 5-pellet killing blast showed 21, and an 8-pellet one 33.
  - **Corpses show nothing:** a frag grenade (frame 14102) caught three corpses, at health -6.56, -3.41 and -2.23, for 94.9, 33.3 and 22.0 damage. All three were dropped as dead before. The same frame showed 77 at the torso of a live Target. The two follow-up explosion events (no aggressor, damage 0) counted two more dead before and one zero: `deadBefore` 5 and `zero` 1, as the watch's records predicted.
  - **An NPC's grenade shows at the torso:** explosion Hits (`limb` -1, impact (0,0,0)) spawned at the world bound's center: z 52–64 on standing Targets, z 14 on one lying down. A grenade's 0.10 and 0.27 damage showed 1.
  - **Automatic fire:** a laser shooting every 2–10 frames showed one number a shot, never merged. The per-Target and total limits evicted as in ticket 10. Body-part multipliers came through: a headshot was 2.49 against 1.25.
  - **Allies:** with two Raiders made teammates (`setplayerteammate 1`) and `sSources` = `allies`, their shots and a teammate's thrown frag grenade showed as `ally`, while foes' Hits on the teammates were dropped (`sources`). With `player`, the teammates' next Hits were all dropped by Sources and no number spawned. Before they were teammates, the same Raiders read `other` (spawned "as ally" puts them in the player's faction, not on the team).
  - **Perf** (devbench `perf`, 298 s, 26k frames): `drainCapture` and `spawnHitNumbers` p99 0.000 / 0.002 ms, max 0.044 ms. `hitSink` max 0.004 ms a call, 952 calls; every call ran on one worker thread.
- **Firing the player's weapon through devbench `input`:** tried once. A pose with the head aimed at a foe and the primary hand at pitch 44, then `press trigger` for 300 ms, with the Double-Barrel Shotgun drawn: the shell count stayed at 51 and no player Hit came. It does not work, as in [03](03-hook-and-hit-data-on-vr.md). The player's shot is on ticket 17's list.

**Decisions.**
- **Merged blast position:** the spec does not say which pellet's impact a merged blast spawns at. It takes the biggest Hit's, the same Hit that gives the body part. With equal pellets that is the first.
- **The zero rule** is judged on the merged number (its value rounded to 0), and dead before on its first Hit, as the spec says.
- The Source class is kept out of the pool (`SpawnRequest` and `DamageNumber` don't carry it). It travels as `NumberOrigin` beside the number in the recent list only, since nothing drawn depends on it.
- **No 3D:** a Target with no 3D bound falls back to its position plus 60 units, rather than dropping the number.
- The sink records every Hit on an actor that is not the player, whatever `bEnabled` and `sSources` say: the worker thread reads no config. A disabled Hit costs one queue push.

**Findings.**
- `kFatal` (0x20) is unreliable on explosion Hits. One frag grenade set it on all its Hits, including the one on a Target that lived (265 → 188 health) and those on corpses, while a later grenade did not. The mod does not use the flag: kills and dead before go by health before. `origin.fatal` in `state` is only information.
- A grenade sends one or two Hits per actor in the same frame, which merge.
- `setav health` on a corpse revives its Health value: the next explosion showed a number on it. That was a test artifact, not a bug.

**Left open.**
- A companion recruited through dialogue, and a companion's mine: not staged. The teammates here were made with the console, and qasmoke has no companion to recruit. The spec check's grenade half passed (a teammate's thrown grenade reports `ally`); the box stays open for the rest, which is on ticket 17's headset list with the player's own grenade and mine.
