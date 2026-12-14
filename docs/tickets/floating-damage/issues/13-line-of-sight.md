# Line of sight

Status: resolved
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: the line-of-sight half of Line of sight and distance, the Look list of [Spec checks](../spec.md#spec-checks)

## What to build

With `bLineOfSight` on (the default), a Damage Number on a Target the player can't see doesn't spawn.

- **Pick the test** (a spec check):
  - the game's LOS check as kassent's `HasLOS`, or `CalculateLOSLocation` (flat vfunc 0x113, VR 0x115 by static check);
  - from the player or from the HMD.
  - Verify the VR address or slot against the Modding-Reference library before use, and tag it `// VR: tested` once it is proven in the game.
- Run it once, when a number spawns, on the game thread. A number that fails spawns nothing, and a stream's amount is discarded.
- Time it with `F4CF_PERF_SCOPE`.

## Acceptance criteria

- [x] In the game, a companion shooting a raider behind a wall, with `sSources` = `allies`, shows no number. With `bLineOfSight` off, it does.
- [x] A Target in plain view still shows its numbers.
- [x] The test's cost per call is recorded here. If it's too slow for one call per number, it goes back to the user.

## Comments

**The test picked (spec check): a raycast from the HMD to the number's spawn point.** `bhkWorld::PickObject` in the player's cell, walked by `traceSight()` (src/render/SightLine, plain std, unit tested): actors' bodies (`biped`, `bipedNoCC`, `charController`, `deadBip`) and see-through layers (glass, triggers and AI volumes, water, weapons, projectiles, casings, small debris) are stepped over, at most 6 casts; any other layer is cover; a hit within 15 units of the end is the end. No physics world (a cell change) counts as clear. Why this one:

- It is what the player sees. `PlayerCharacter::HasLOSToTarget` / kassent's `HasDetectionLOS` (flat ID 2233004; no VR address in FO4-CommonLib or the Modding-Reference library) is the AI's detection LOS from the player character's eye, which in VR is not the HMD (room scale), and it would need a VR address found by RE first. `CalculateLOSLocation` only gives the eye point; a ray is still needed.
- `PickObject` is VR-proven in the user's ImmersiveFlashlight (its NPC LOS, `NpcDetectionHandler::castRay`), with the same item-picker filter `0x02420028` and the same pass-through idea for invisible volumes.
- The target point is the raw spawn point (before the lift): a Hit's impact, else the torso (`COM`). So a number shows where the player can see the spot it appears at. The torso is low (`COM`, about 62 units up), so a Tick number on a raider behind waist-high cover is hidden while its head shows; a Hit on its visible head still shows. Recorded for the headset check in ticket 17.
- Bodies never hide a Target: the ray starts inside the player's own capsule and a companion standing in front would otherwise hide every number.
- The game's own LOS layer (filter `0x29`) was tried through devbench `sight`: it stopped on an unnamed layer 56 in open floor in qasmoke, so the item-picker filter stays.

**In the game** (qasmoke, god mode, headset off so the HMD sat 111 units up): a teammate raider (`setplayerteammate 1`) and a foe raider fought with Double-Barrels; a brick building static (`00019D92`, placed with `placeatme`, `setangle z 0`, set 40 units west of the player) stood between. devbench `sight` confirmed the fighters were behind it (`cover static at 50`).

- `sSources` = `allies`, `bLineOfSight` on: the ally's Hits went to `capture.dropped.outOfSight` (9 → 11 → 17 across bursts) and nothing spawned; the player's bleed (`player.cast 0009733E <raider> voice`) on the hidden raider: `ticks.shown` 6, `ticks.dropped.outOfSight` 6, no number.
- `bLineOfSight` off: the ally's Hits spawned behind the building (recent serials 7 and 8 at x ≈ -3000, the building's far side).
- Plain view (building disabled), `bLineOfSight` on: the ally's Hits (serials 13, 16) and the bleed's Tick numbers (11, 12, 14, 15) spawned, `outOfSight` unchanged; `sight` reported `body biped`, `body charController` and clear.
- The fighters walking out of the building's shadow showed their numbers again, which `sight` confirmed clear.

**Cost per call** (devbench `perf`, site `floating_damage::hasLineOfSight/lineOfSight`): 51 calls (spawn path and `sight` probes) avg 0.008 ms, p95 0.014 ms, max 0.027 ms (a 3-cast line through two bodies); the spawn path alone, 9 calls avg 0.005 ms, max 0.007 ms. Cheap enough for one call per number; it runs only for a number that passed every other filter.

**VR addresses:** `bhkWorld::PickObject` (ID 547249), `bhkPickData`'s constructor, `SetStartEnd`, `HasHit`, `GetHitFraction` and `TESObjectCELL::GetbhkWorld` are tagged `// VR: tested` in FO4-CommonLib's working tree (under the framework submodule, uncommitted, per the build's rule), to fold into the next framework commit with real content.

**devbench:** `sight` (`ref` hex form ID, optional `filter` hex) runs the test from the HMD to a reference's torso and lists each cast's hit (kind, layer, distance); `state` adds `capture.dropped.outOfSight`, `capture.ticks.dropped.outOfSight` and `config.lineOfSight`.
