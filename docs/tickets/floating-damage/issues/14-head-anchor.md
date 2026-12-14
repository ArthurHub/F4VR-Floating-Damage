# Head anchor

Status: resolved
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: [Spawn point](../spec.md#spawn-point)

## What to build

With `sAnchor` = `head`, every Damage Number (Hits and Tick streams alike) spawns above the Target's head instead of at the hit.

- Above the head is the Target's head node, else the top of its world bound, then lifted `fLiftCm` toward the HMD.
- Find a head position for humans, creatures and robots (a spec check). Find out which node name to look up, and when the bound is the fallback.

## Acceptance criteria

- [x] In the game, numbers sit above the head of a raider, a mole rat or a deathclaw, and a Protectron or Mister Handy, with `sAnchor` = `head`.
- [x] Switching `sAnchor` applies live.
- [x] The node rule per kind of Target is recorded here.

## Comments

Built by an agent, 2026-12-13.

**What was built.**
- `src/render/SpawnPoint.*`: `headPoint(actor)`, and the anchor-aware `hitSpawnPoint(actor, number, anchor)` and `streamSpawnPoint(actor, anchor)`. Each returns a `SpawnPoint {at, rule, bone}`: the point before the lift, the `PointRule` that placed it (`impact`, `comBone`, `boundCenter`, `headBone`, `topBone`, `boundTop`, `position`) and the bone's name. `torsoPoint()` returns one too.
- `spawnHitNumbers()` and `spawnTickNumbers()` pass `g_config.anchor`, read each frame, so a change to `sAnchor` applies to the next number. The order stays point, distance, line of sight, `spawnNumber`. Line of sight goes to the head point, since it takes the spawn point.
- devbench: `recent[].origin` adds `point` and `bone`. A new action, `anchor {ref}`, gives an actor's torso and head points with their rule and bone, beside its root's world bound and scale. `sight` now casts to the Tick spawn point under the current `sAnchor` (the torso, or above the head).

**The node rule per kind of Target** (devbench `nodes` and `anchor` on spawned actors in qasmoke):

| Target | Node | Bone z (feet at 0) | Spawn point z |
|---|---|---|---|
| Human (raider) | `Head` (`skeleton.nif/Root/COM/SPINE1/SPINE2/Chest/Neck/Head`) | 116–120 standing; the face's bound tops out at 128 | 135–140 |
| Mole Rat | `Head` (`Root/Pelvis/.../Neck/Head`; no `COM` bone) | 23–27 | 47–51 |
| Radroach | `Head` | 14 | 34 |
| Deathclaw | `Head` (`SkeletonExport/Root/COM/.../Neck01/Head`) | 138–175, by pose | 158 |
| Protectron | `HeadNod` (`.../Chest/P-Head/C-Head/Neck/HeadNod`, by the visor); no `Head` | 121–129 (scale 0.93); the head mesh's bound tops out at 143 | 141–148 |
| Sentry Bot | `HeadNod` | about 147 (scale 1.26) | 170–172 |
| Mister Handy | none: highest bone under `COM`, an eye stalk's `EyeArmPalm_Lens` / `_Iris` | about 118–124 hovering | 138–144; 159–196 for a foe flying in combat |
| Eyebot | none: highest bone, the antenna's `CAntenna_Top1` | about 117–127 (`COM` 87–104) | 137–147 |
| Assaultron (`0xDF64A` spawned with no head part) | none: highest bone, a shoulder (`RClavicleTwist`) | about 128 (scale 1.08) | 150 |

- `Head` covers humans and the creatures checked; `HeadNod` the Protectron and the Sentry Bot. The Protectron's `P-Head` / `C-Head` are attach points below the visor, so they don't count.
- A head bone gets 20 units (about 29 cm) straight up, times the bone's world scale. A human's crown is 10–14 units above its `Head` bone, and a Protectron's dome as much above `HeadNod`, so the number sits a little over the head.
- A Target with neither head bone takes the same 20 units over its highest bone under `COM`, as posed now, placed above the `COM` in x and y. That keeps it off to the side when the highest bone is an eye stalk or an arm. A hidden subtree (the Sentry Bot's hidden nested `Root/COM`) and geometry are skipped.
- The world bound's top is the last resort, for a Target with neither head bone nor `COM`. With no 3D, the point is 140 units above its position.

**Decisions.**
- **The bound is not the fallback** (a change to the ticket's "else the top of its world bound"). Bounds were wrong on every Target that needed the fallback:
  - The root's world bound includes effect nodes. Mister Handy's root bound reached 150–153, against its body's top of about 130–140. Its bound center sat at 27–41, pulled down by `HandyHoverPickFX` at the floor. An Eyebot's bound reached 169 (center 49, radius 120). Ticket 12 found a burning actor's fire particles swelling it to 210 units at the center.
  - Skinned meshes' bounds stay at their bind pose. The Eyebot's body mesh had radius 71, its center 33 units off the body. A first try took the highest top of the root's own geometry children. It put an Eyebot's top at 72, below its `COM` at 87–104, since the body mesh sits under a child node and the only direct geometry was the zapper. Bone positions are animated each frame, and particles don't touch them, so the highest bone is the fallback.
- **The clearance is a fixed 20 units at the bone's scale.** No offset per kind. The Sentry Bot's `HeadNod` sits lower in its tall body than a head bone does, so whether 172 clears its top is on ticket 17's headset list, as is the look of the height on the others.
- **An explosion takes the head point too** under `head`: the anchor replaces the impact and the torso fallback for every Hit.

**Verified** (Testing - VR, qasmoke, god mode, actors spawned with FO4-Cheats-Tools as allies, `fLifetime` 5.0 for reading):
- **Ticks, each kind:** with `sAnchor` = `head`, the player's bleed on a raider gave 2s at `headBone` `Head`, z 134–137 after the lift, following it as it walked. The instant flamethrower spell (`0023C9C2`) gave one number each:
  - Mole Rat: `Head`, z 51. It was dropped as out of sight at first, behind a wall, and shown once moved into view.
  - Deathclaw: `Head`, 158.
  - Protectron: `HeadNod`, 141.
  - Mister Handy: `topBone` `EyeArmPalm_Iris|1`, 144.
  - Eyebot: `topBone` `CAntenna_Top1`, 137.
- **Hits** (`sSources` = `everyone`, a foe raider and a foe Mister Handy fought by the allies):
  - The raider's Hits showed at `Head` (z 135–141), a torso Hit (limb 0) included.
  - The Handy's Hits showed at `topBone` (159, 196 while it flew).
  - A Source-less explosion's Hits showed above each one's head: a Protectron's `HeadNod` 144, an Eyebot's antenna 148, a Handy's eye 144 and a Deathclaw's `Head` 175. The dead raider's was at its `Head` on the floor, 34.
- **Live switch:** with a bleed running, `set sAnchor hit` turned the next Tick number to `comBone` (the stream's torso), and `head` turned it back, without a reload.
- **Perf** (devbench `perf`, about 110 s, with these fights): `spawnHitNumbers` max 0.039 ms and `spawnTickNumbers` max 0.028 ms a frame, the head lookups included.
- Unit tests: no new plain-std logic (the rules are node lookups). `ctest` 49/49.

**Findings.**
- A raider kneeling (bleedout) had its `COM` at z 6 and its `Head` at 57. Both points follow the pose, so its torso numbers sat near the floor.
- The Assaultron record `0xDF64A` spawned with no head part (no head bones or mesh). Robots are built from parts, so a headless one takes the highest-bone rule.

**Left open.**
- How high the numbers look above each kind of head in the headset, the Sentry Bot's above all, is on ticket 17's list.
