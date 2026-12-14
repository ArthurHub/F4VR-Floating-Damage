# Ticks become Damage Numbers

Status: resolved
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: the Ticks section, the Tick streams section

## What to build

Fire, poison and bleed show as one white number a second per Target and Source, with no Tags.

- **Capture:**
  - patch `Actor::HandleHealthDamage` at VR Actor vtable slot 0x112 with `write_vfunc` in `onModLoaded()`, and call the original;
  - call it through the pointer `write_vfunc` returns, never as `actor->HandleHealthDamage(...)`: CommonLib declares that virtual at the flat slot, 0x110, which on VR is a power-attack stub;
  - read `attacker` as the Source (classed as in [11](11-hits-become-damage-numbers.md)) and `|damage|` as the amount; health before is health after plus the amount;
  - drop a Hit's own call: the sink keeps a thread-local list of this frame's Hits (Target, `healthDamage`), and a call matching an entry (`common::fEqual`) is dropped and its entry removed;
  - every other call is a Tick record.
- **Tick streams**, plain std, unit tested:
  - keyed by Target and Source;
  - every `fDotInterval` of game time, show the whole points and carry the fraction;
  - after `fDotIdle` with no Tick, show the remainder rounded to nearest if it is ≥ 1;
  - a killing Tick shows what has gathered at once, at least 1;
  - streams drop when their Target unloads and clear on a load;
  - Ticks need `bDamageOverTime`; Source-less Ticks show only under `everyone`.
- **Spawn point:** the torso fallback (or above the head once [14](14-head-anchor.md) lands), taken fresh for each number, with distance checked per number and the amount discarded on failure.
- **devbench `state`:** add the open streams.

## Acceptance criteria

- [x] Unit tests cover streams: interval output and the fraction carry, an interval under 1, the idle flush, the killing flush, and a burn shorter than one interval.
- [x] In the game, a fire or bleed effect cast on a raider by the player from the console, as [04](04-damage-over-time.md)'s probe did, shows about one number a second, white, at the torso, with the default `sSources` = `player`.
- [x] In an NPC fight under `everyone`, no Hit is shown twice.
- [x] Spec check: an NPC's shotgun blast's pellet calls don't leak through as Ticks ([04](04-damage-over-time.md)).
- [x] Spec check: Ticks on a Target that died mid-effect show nothing after the kill.
- [x] Spec check: an NPC-cast effect reports the NPC as Source.
- [x] Spec check: whether radiation reaches NPC Health at all; record the result here. **It does:** an NPC loses 0.3 Health per Rad, through `HandleHealthDamage`, as Ticks with the caster as Source (see Comments).

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a Molotov thrown by the player.

## Comments

Built by an agent, 2026-12-13.

**What was built.**
- `src/capture/DamageCapture.*`: `installTickPatch()` (from `onModLoaded()`) patches VR Actor vtable slot 0x112 with `write_vfunc` and calls the original through the returned pointer. Before writing, it checks that the slot holds the game's function (VR 0x140E52500); on a mismatch, such as another mod's patch, it logs a warning and chains to whatever is there. In the game the check passed. The slot was cross-checked against the Modding-Reference library: Actor vtable REL::ID 1455516 → VR 0x142D7C688 in the VR address library, and flat slot 0x110 = `HandleHealthDamage` in the CommonLibF4 references (VR +2, ticket 04).
  - The Hit sink remembers each Hit it queued, with `healthDamage` > 0, in a thread-local list of plain data (32 entries, Target form ID, amount, frame). A call matching an entry (`common::fEqual`) is dropped and the entry removed; any other call on a non-player actor with a negative amount is queued as a Tick, with health before = health after + amount.
  - The queue now carries the Target's `ObjectRefHandle` (from `GetHandle()`, which the sink's `ActorHandle` converts to), and its frame counter is atomic so the patch can read it without the lock.
- `src/numbers/TickStreams.*` (plain std): `TickStreams::update(records, gameDelta, TickSettings, TickCounts*)` ages the open streams, then gathers the frame's Ticks. It returns `TickNumber`s. `dropTarget()` and `clear()` handle unloads and session loads.
- `FloatingDamageVR::spawnTickNumbers()` runs after `spawnHitNumbers()` and is timed with `gameFrameDelta()`. It keeps each open stream's Target handle, drops the streams of a Target whose handle no longer resolves or that has no 3D, and places each number at `torsoPoint()`, taken fresh, with `withinDistance()` checked per number.
- devbench `state`: `streams` (the open streams), `recent[].origin.kind` (`hit` or `tick`; for a tick, `hits` is the Ticks gathered), `capture.ticks` (records, shown, dropped: disabled, sources, deadBefore, belowOne, outOfRange, unloaded), `capture.patch` (ticks, hitCalls, unmatchedHits), and `config` adds damageOverTime, dotInterval, dotIdle. Perf sites `tickPatch` and `spawnTickNumbers`.

**Verified.**
- Unit tests: `tests/numbers/TickStreamsTests.cpp`, 10 cases: the interval output with the fraction carried (2 then 3 from 5/16 a frame), an interval under 1, the idle flush rounded to the nearest, a burn shorter than one interval (1.5 → 2, 0.375 → nothing), the killing flush (0.375 → 1, `fatal`, the Target's other stream flushed at once, later Ticks dead before), a big killing Tick, the key (Target and Source), dropTarget/clear, Sources (Source-less only under `everyone`), `bDamageOverTime`/`bEnabled` off, Hit records skipped, and a frame longer than the interval. `ctest`: 40/40.
- In the game (Testing - VR, qasmoke, god mode, Raiders spawned with FO4-Cheats-Tools):
  - **The player's bleed** (`player.cast 0009733E <raider> voice`, default `sSources` = `player`): 450 calls over 5 s became five white 2s, one a second, each at the torso taken fresh as the raider walked; the last 0.0 rest was dropped. The instant flamethrower spell (0023C9C2) made one call of 3.96, which showed 4 when the stream went idle.
  - **An NPC-cast effect reports the NPC:** `<raider A>.cast 0009733E <raider B> voice` gave Ticks with Source raider A, class `other`, under `everyone`. An NPC-thrown Molotov reported its thrower, at two calls a frame, about 8 HP a second, shown as one number a second.
  - **Died mid-effect:** a raider at 3 Health bled 2 at the first second, then the killing Tick showed 1 at once (1.02 gathered, `fatal`). The one call after the kill was dropped as dead before, and nothing else showed.
  - **No leak, no Hit shown twice** (`everyone`, two raiders with Double-Barrels): blasts merged (2–4 pellets a number), and every Hit's call was matched and dropped. Over the session: 183 Hits, 183 calls dropped as a Hit's own, 0 unmatched, and no Tick from the shotgun's shooter. Pellet events and their calls arrived in a way the list always matched.
  - **Radiation** (the rad storm spell 001C5E7B cast on a raider): Rads rose to 14.4, and Health fell 0.3 per Rad (300 → 295.68), which `restoreav` does not heal. It came through `HandleHealthDamage` as Ticks with the caster as Source, at two calls a frame, and showed 1 a second. The water and Nuka grenade rad spells did nothing to an NPC.
  - **Perf** (devbench `perf`, about 190 s with fights, burns and Molotovs): `tickPatch` avg 0.0003 ms a call, max 0.007 ms; `spawnTickNumbers` p99 0.0006 ms, max 0.005 ms.

**Decisions.**
- **The torso is the `COM` bone, then the world bound** (a change to ticket 11's `torsoPoint()`, which the spec defines as the world bound's center). A burning actor carries a "Magic Shader Particles" node (the fire's particle emitters) under its 3D root. That node swells the root's world bound: on one raider the center went from 65 to 210 units above its feet, radius 76 → 238. Tick numbers on burning Targets spawned at z 150–230, well above the head. On a raider the skeleton's `COM` bone sits at the height the unburned bound center gave (about 65 above the feet), so Hits' explosion fallback lands where it did. After the change, burning numbers sat at z 61–91. A creature without a `COM` bone falls back to the bound. Ticket 14's head anchor ("else the top of its world bound") will meet the same swelling.
- **One frame of slack in the Hit list:** entries are forgotten after the frame before the current one, not at the next frame. The game thread's drain may advance the frame number between a Hit's event and its call on a worker thread.
- **A killing Tick ends every stream on its Target:** the killing stream shows its gathered amount, at least 1, and the Target's other streams show their rest at once (rounded, ≥ 1). So no stream idles out after the kill.
- **Config toggles:** `bEnabled` or `bDamageOverTime` off drops every open stream with its amount, and a stream whose Source class `sSources` stops showing is dropped.
- **A Tick number spawns with no crit, sneak or Tags**, so it takes `cNormal` from the renderer. `SpawnRequest` carries no "tick" flag yet; ticket 16's damage-type color must keep Ticks `cNormal`, and ticket 15 must give them no Tags (`NumberOrigin.kind` tells them apart only in the recent list).

**Findings.**
- **Weapon enchantments are Ticks.** The Gamma Gun's Hit carries only its explosion's `healthDamage` (5–12). Its radiation enchantment (`dtRadiationEnchGammaGunSmall` 000550B1) then removes 78–88 Health in one call, with the shooter as attacker and no Hit carrying hitData. It shows as a separate white number, a one-call stream that flushes when idle, so a Gamma Gun shot reads as 12 and 88. That is true health lost, attributed to the shooter.
- qasmoke is full of loose weapons, and raiders pick them up (Gatling Laser, Gamma Gun) and throw their own Molotovs at once. To stage a pure shotgun fight, remove the Molotov and every other gun before equipping the Double-Barrel.

**Left open.**
- A Molotov thrown by the player, and how a burning Target's numbers look in the headset, are on ticket 17's list.
