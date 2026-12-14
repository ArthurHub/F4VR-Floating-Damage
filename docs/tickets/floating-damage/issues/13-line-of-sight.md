# Line of sight

Status: ready-for-agent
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

- [ ] In the game, a companion shooting a raider behind a wall, with `sSources` = `allies`, shows no number. With `bLineOfSight` off, it does.
- [ ] A Target in plain view still shows its numbers.
- [ ] The test's cost per call is recorded here. If it's too slow for one call per number, it goes back to the user.
