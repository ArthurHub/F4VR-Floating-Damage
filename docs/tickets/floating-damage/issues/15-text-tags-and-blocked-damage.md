# Text Tags and Blocked Damage

Status: ready-for-agent
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: [Tags and Blocked Damage](../spec.md#tags-and-blocked-damage)

## What to build

Optional text under a Hit's number tells what kind of hit it was, and optional Blocked Damage shows what armor took. All three options are off by default.

- **Tags** go one line under the number, at 0.55× its size, in its color:
  - `bTagCritSneak`: `CRIT` or `SNEAK`;
  - `bTagBodyPart`: the body part without its side (`ARM`, not `LEFT ARM`). There is none for explosions (`damageLimb` −1) or Ticks.
- **Body part name:** `damageLimb` → the Target's race `BGSBodyPartData` entry → its VATS name, localized. Find how to drop the side in every language (a spec check).
- **Blocked Damage** (`bBlockedDamage`): the rounded value at 0.6× the number's size, right of it and slightly lower, in `cBlocked`. A value below 1 is not shown.
- **Offsets,** in the number's capital height, as the [prototype](../research/05-prototype/) drew them: a Tag is centered 1.15 below the number's center. Blocked Damage starts 0.3 right of the number's right edge and sits 0.25 lower, at 90% of the number's alpha.
- **Draw both with `addOrientedText`,** not the billboard, whose size has a floor of 1: below an `fTextScale` of about 0.9 a Tag would stop shrinking, and at 0.5 it would be as big as its number. Lay each in the plane facing the HMD, at a capital height of `distance × 0.0056 × its size`, with a shadow of its own.
- **devbench `spawn`:** add the Blocked Damage and Tag arguments.

## Acceptance criteria

The in-game checks are staged by the agent with NPC Hits under `sSources` = `everyone` ([who checks what](../spec.md#spec-checks)) and read from `state`'s recent numbers.

- [ ] `spawn` with a Tag and Blocked Damage, rendered at `fTextScale` 1.0 and 0.5: the Tag stays 0.55× its number's size and Blocked Damage 0.6×, placed as in the prototype.
- [ ] In the game, each limb an NPC's Hits land on shows its name without its side (`HEAD`, `ARM`), on a human, a creature and a robot.
- [ ] An NPC shooting an armored raider shows Blocked Damage beside the number.
- [ ] Spec check: a melee block, to see whether `percentBlocked` must be part of Blocked Damage ([03](03-hook-and-hit-data-on-vr.md)); record the result here.
- [ ] The side-dropping rule is recorded here. A language it can't handle goes back to the user.

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a sneak attack shows `SNEAK` and a VATS crit shows `CRIT`; an aimed headshot shows `HEAD` and an arm shot `ARM`.
