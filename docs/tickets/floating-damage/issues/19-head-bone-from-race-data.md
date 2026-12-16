# Find the head bone from the race's body part data

Status: ready-for-agent
Type: task
Blocked by: 14

Spec: [Spawn point](../spec.md#spawn-point)

## What to build

`src/render/SpawnPoint.cpp`'s `headPoint()` looks for the bones in a hand-kept list, `HEAD_BONES{ "Head", "HeadNod" }`: `Head` for humans and creatures, `HeadNod` for the Protectron and the Sentry Bot. A modded or DLC race whose head bone has another name falls through to the highest bone under `COM`, so each new kind of robot needs a code change.

Read the head bone from the Target's race instead: its `BGSBodyPartData` head entry (`Head1`) names the node it targets (`nodeName`). `src/game/BodyParts.cpp` already reads that data for the body part Tags.

- **First, in the game:** devbench `bodyparts ref=<id>` (and a look at the body part data's head entry) for a human, a Protectron, a Sentry Bot, a Mister Handy, an Eyebot, a dog and a Deathclaw. Record each head entry's node name beside the bone `anchor ref=<id>` picks now.
- Use the head entry's node when it exists in the Target's 3D. Keep `HEAD_BONES` as a fallback only if the data falls short somewhere. Keep the highest-bone and bound fallbacks for races with no head entry (Mister Handy, Eyebot).
- `anchor`'s rule names stay as they are (`headBone` for this path).

## Acceptance criteria

- [ ] The table of races, head entry node and bone picked is recorded here under Comments.
- [ ] `anchor` on each race above gives the same point as before, or a better one, explained.
- [ ] `HEAD_BONES` is gone, or kept with a reason recorded here.

## Comments

Raised by the code-quality review of 2026-12-15 (altitude). Unverified: whether the Protectron's head entry names `HeadNod`.
