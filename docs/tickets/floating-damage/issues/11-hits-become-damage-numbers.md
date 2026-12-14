# Hits become Damage Numbers

Status: ready-for-agent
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

- [ ] Unit tests cover the filters for each Sources value and class, merging, rounding (0.4 shows 1), and dead before.
- [ ] In the game, with `sSources` = `everyone`, an NPC's shot on a raider shows its `healthDamage` at the impact. The killing shot shows, with its overkill. A later Hit on the corpse shows nothing.
- [ ] An NPC's grenade shows its number at the torso.
- [ ] Spec check: an NPC's shotgun blast shows one number.
- [ ] With `sSources` = `allies`, a companion's shots show. With `player`, they don't.
- [ ] Spec check: a companion's thrown grenade or mine reports the companion, and a companion recruited through dialogue has the teammate flag ([08](08-ally-sources.md)).
- [ ] The agent tries once to fire the player's weapon through devbench `input`, and records here whether it works.

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: the player's own shot, with the default `sSources` = `player`.
