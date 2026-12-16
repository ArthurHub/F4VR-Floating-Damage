# Find the head bone from the race's body part data

Status: resolved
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

- [x] The table of races, head entry node and bone picked is recorded here under Comments.
- [x] `anchor` on each race above gives the same point as before, or a better one, explained.
- [x] `HEAD_BONES` is gone, or kept with a reason recorded here.

## Comments

Raised by the code-quality review of 2026-12-15 (altitude).

**Resolved 2026-12-15.** In the game (`bodyparts`, `anchor`, `nodes`), the head entry (part type 1, `Head1`):

| Race | `targetName` | `nodeName` | Limb condition | Bone picked before | With the head entry first |
| --- | --- | --- | --- | --- | --- |
| Human (raider) | `Head` | `Neck` | Perception | `Head` | `Head`, the same |
| Protectron | `HeadNod` | `C-Head` | Perception | `HeadNod` | `HeadNod`, the same |
| Sentry Bot | `HeadNod` | `HeadNod` | Perception | `HeadNod` | `HeadNod`, the same |
| Deathclaw | `Head` | `Head` | Perception | `Head` | `Head`, the same |
| Dog (Attack Dog) | `Dogmeat_Head` | `Dogmeat_Head` | Perception | none: no `Head` and no `COM` (`Dogmeat_COM`), so `boundTop` (92 units over its feet) | `Dogmeat_Head`, 47 over its feet: better |
| Mister Handy | `EyeArm3\|0` (its "Mid Eye") | `P-ModSlotB\|0` | Perception | `topBone`, an eye's lens, about 145 | `EyeArm3\|0` + 20, about 128, on the eye: worse |
| Eyebot | `BODY` | `BODY` | none | `topBone`, the antenna, 137 | `BODY` + 20, 123, below the antenna top: worse |

- `targetName` is the head bone; `nodeName` is not (a human's is `Neck`).
- The head entry is not always a head: a Mister Handy's names its middle eye stalk, which has no child bones. Taking it first would lower the Handy's numbers onto its eye.
- So `HEAD_BONES` stays first, then the highest bone under `COM`, then the head entry (`headPartBone` in `BodyParts.cpp`, a limb with a condition actor value, as the Tags' rule), then the bound's top. The head entry serves a Target with no `COM` bone; the dog is the one found. It reports the `headBone` rule.
- After the change, `anchor` gave every race the same rule and bone as before, and the dog `Dogmeat_Head`.
- Not met: a modded robot with a `COM` but a head bone of another name still takes its highest bone, as before.
- Seen, not changed: the dog's torso is its bound's center, as its `COM` is `Dogmeat_COM`.
