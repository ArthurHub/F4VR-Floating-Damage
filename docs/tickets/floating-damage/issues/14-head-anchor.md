# Head anchor

Status: ready-for-agent
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: [Spawn point](../spec.md#spawn-point)

## What to build

With `sAnchor` = `head`, every Damage Number (Hits and Tick streams alike) spawns above the Target's head instead of at the hit.

- Above the head is the Target's head node, else the top of its world bound, then lifted `fLiftCm` toward the HMD.
- Find a head position for humans, creatures and robots (a spec check). Find out which node name to look up, and when the bound is the fallback.

## Acceptance criteria

- [ ] In the game, numbers sit above the head of a raider, a mole rat or a deathclaw, and a Protectron or Mister Handy, with `sAnchor` = `head`.
- [ ] Switching `sAnchor` applies live.
- [ ] The node rule per kind of Target is recorded here.
