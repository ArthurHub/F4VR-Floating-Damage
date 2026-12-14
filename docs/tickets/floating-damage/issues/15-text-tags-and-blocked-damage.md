# Text Tags and Blocked Damage

Status: resolved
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

- [x] `spawn` with a Tag and Blocked Damage, rendered at `fTextScale` 1.0 and 0.5: the Tag stays 0.55× its number's size and Blocked Damage 0.6×, placed as in the prototype.
- [x] In the game, each limb an NPC's Hits land on shows its name without its side (`HEAD`, `ARM`), on a human, a creature and a robot.
- [x] An NPC shooting an armored raider shows Blocked Damage beside the number.
- [x] Spec check: a melee block, to see whether `percentBlocked` must be part of Blocked Damage ([03](03-hook-and-hit-data-on-vr.md)); record the result here.
- [x] The side-dropping rule is recorded here. A language it can't handle goes back to the user.

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a sneak attack shows `SNEAK` and a VATS crit shows `CRIT`; an aimed headshot shows `HEAD` and an arm shot `ARM`.

## Comments

Built by an agent, 2026-12-13.

**What was built.**
- `src/render/LabelLayout.*` (plain std, `tests/render/LabelLayoutTests.cpp`): the constants (`look::TAG_SCALE` 0.55, `TAG_DROP` 1.15, `BLOCKED_SCALE` 0.6, `BLOCKED_GAP` 0.3, `BLOCKED_DROP` 0.25, `BLOCKED_ALPHA` 0.9, `CAPITAL_HEIGHT_PER_DISTANCE` 0.0056), `capitalHeight(distance, size)`, `tagLayout(numberCapital)` and `blockedLayout(numberCapital, numberWidth)` (each gives addOrientedText's anchor, the top of the label's capitals, and its capital height), `shownBlocked(blocked)` (rounded, none below 1), and `tagText(TagSettings, crit, sneak, bodyPart)`: one line, `CRIT` or `SNEAK` (a crit wins), then the body part, a space between (`CRIT HEAD`).
- `src/numbers/BodyPartName.*` (plain std, `tests/numbers/BodyPartNameTests.cpp`): `sidePartner(limb)`, `footLeg(limb)`, `sidelessName(name, partner)` and `upperCase(text)`. `src/game/BodyParts.*`: `bodyPartName(actor, limb)` and `bodyPartTag(actor, limb)`.
- `SpawnRequest` and `DamageNumber` gain `blocked` (before rounding) and `bodyPart` (the Tag's text). `spawnHitNumbers()` fills both; an explosion gets no body part. Tick numbers leave both empty and have crit and sneak false, so they get no Tags. Whether a label shows is the config's call at draw time (`bTagCritSneak`, `bTagBodyPart`, `bBlockedDamage`), so a toggle applies to live numbers too.
- The renderer draws a Tag centered under its number, in its color, and Blocked Damage left-aligned right of it, in `cBlocked` at 90% of the number's alpha. Both are `addOrientedText` in the number's view plane (the billboard's basis), at `distance × 0.0056 × size × scale`, each with its own shadow (10% of its own capital height, black at 85%). Blocked Damage's left edge is half the number's `render::measureText` width right of its center, plus the gap.
- devbench: `spawn` takes `blocked` and `tag` (the body part text, upper-cased). `state` adds `recent[].blocked`, `bodyPart` and `tag` (the Tag line the config shows now), `render.labels` (each number drawn with a label last frame, its layout in the number's capital height), and `config.textScale`, `tagCritSneak`, `tagBodyPart`, `blockedDamage`. A new action, `bodyparts {ref}`, lists an actor's race, its `BGSBodyPartData` and each part: name, Tag, to-hit chance, flags, health percent, limb condition actor value, target and node names.

**Body part names.** `damageLimb` indexes `TESRace::bodyPartData->partArray[]` (the `BGSBodyPartData::PartType`). The entry's `partName` is a `BGSLocalizedString` that holds the text in the game's language, read at load. Two findings changed the plain "read the name" plan:
- **A race's parts include internal ones,** with editor-style names: `Headtracking` (human, Eye slot), `Weapon`, `Root`, `Camera`, `DeathclawRoot`, `DeathclawCOM`. **Rule: a part shows a Tag only if it has a limb condition actor value** (`EnduranceCondition`, `PerceptionCondition`, `Left/RightAttackCondition`, `Left/RightMobilityCondition`, `BrainCondition`, the Deathclaw tail's `AvailableCondition3`). Every internal part has none, and every limb does. To-hit chance doesn't separate them: the Protectron's `Root` has 100.
- **Feet carry inconsistent names** (`RaiderLeftFoot`, Deathclaw `LeftFoot`, Mole Rat `Left Foot`), and VATS has no foot target. A real raider Hit on limb 24 showed `RAIDERRIGHTFOOT` before the fix. **Rule: a foot (23, 24) is named as the first leg part of its side (10, 13)** when that leg has the same condition actor value, as every race checked does. A foot Hit now shows `LEG` (`LEGS` on a Mole Rat).

What the races give (devbench `bodyparts`; Tags after both rules):

| Race | Tags by limb |
|---|---|
| HumanRace (raider) | 0 `TORSO`, 1 `HEAD`, 6/8 `ARM`, 10/13 `LEG`, 23/24 `LEG`; none for 2, 17, 18, 21 |
| MoleratRace | 0 `TORSO`, 1 `HEAD`, 10/11/13/14 `LEGS` (Left Legs / Right Legs), 23/24 `LEGS`; none for 18 |
| DeathclawRace | 0 `BELLY`, 1 `HEAD`, 6/8 `ARM`, 10/13 `LEG`, 11 `TAIL`, 20 `BODY`, 23/24 `LEG`; none for 18, 19 |
| ProtectronRace | 0 `TORSO`, 1 `HEAD`, 6/8 `ARM`, 10/13 `LEG`, 16 `COMBAT INHIBITOR`, 23/24 `LEG`; none for 18 |
| AssaultronRace | as the Protectron (checked before the rules: same names and slots) |

**The side-dropping rule,** in `sidelessName()`. Compare the part's name with its partner's on the other side (`sidePartner`: 6↔8, 7↔9, 10↔13, 11↔14, 12↔15, 23↔24), both upper-cased. Keep what they share, word by word from the front and from the back, and drop the differing middle, wherever the side stands. `LEFT ARM` / `RIGHT ARM` gives `ARM`, `FRONT LEFT LEG` gives `FRONT LEG`, `BRAS GAUCHE` / `BRAS DROIT` gives `BRAS`, `LINKES BEIN` / `RECHTES BEIN` gives `BEIN`. Text with no spaces in a CJK script is compared character by character (`左腕` / `右腕` gives `腕`). The name stays whole when it has no partner (head, torso), when both names are the same, when they share nothing (`LEFT PINCER` / `RIGHT CLAW`), or when it is one word in a spaced script. It reads no list of side words, so it does not depend on the language. `upperCase()` covers ASCII, Latin-1, Latin Extended-A (Polish) and Cyrillic. CJK has no case. The framework's font loads CJK fonts on demand.

**Languages.** Only the English strings are installed here, so the rule ran in the game on English alone. The unit tests use typical renderings of a side in French, German, Italian, Spanish, Brazilian Portuguese, Polish, Russian, Japanese, Chinese and Korean, not names read from those languages' string files. **For the user:** check a non-English install's names with devbench `bodyparts`, Japanese and Chinese above all. Their names may not follow the side-character pattern the rule assumes. Where they don't, the full name shows, side and all. No language is known to fail.

**Spec check: the melee block** (staged: two raiders stripped and given a Super Sledge `000FF964`, one a teammate, `startcombat` both ways; FO4-Cheats-Tools' hit watch). The blocking raider's Hits read `flags` 0x40003 (blocked, with a weapon), `percentBlocked` 1.0, `totalDamage` 63 or 126, `healthDamage` 0, and both resisted fields 0. The block takes the whole Hit, and its share is in neither resisted field. The mod drops those Hits as zero (`capture.dropped.zero` counted them), so no number shows. **Decision: Blocked Damage stays `resistedPhysicalDamage + resistedTypedDamage`** (armor and resistances, as the glossary has it). A full block leaves no number to stand beside. A partial block (`percentBlocked` between 0 and 1) did not happen in these NPC fights. Whether the player's melee ever blocks part of a Hit, and whether that part should join Blocked Damage, is on ticket 17's list. The unblocked swings read `totalDamage` 33 = `healthDamage` 3.87 + `resistedPhysicalDamage` 29.13.

**Verified** (Testing - VR, qasmoke, god mode, `sSources` everyone, the three options on, `fLifetime` 5.0):
- **Layout, `spawn`** (from `state`'s `render.labels`). At `fTextScale` 1.0, 87 crit with blocked 12.4 and tag ARM gave the number size 2.2, capital 2.963 at 240.5 units (= 240.5 × 0.0056 × 2.2). `CRIT ARM` had scale 0.55, center 1.15 below. `12` had scale 0.6, gap 0.30, center 0.25 below. At 0.5, a 3 sneak gave the number size 1.07, Tag capital 0.767 (size 0.59, under the billboard's floor of 1). Blocked 0.7 was not shown, and a 40 with blocked 5 showed `5` at 0.6. Every real Hit's labels read the same ratios.
- **Body parts on real NPC Hits:**
  - human (raider shot by a Protectron, an Assaultron and a Mole Rat): `HEAD`, `TORSO`, `ARM` (limb 8), `LEG` (10, 13);
  - creature (Deathclaw shot by a Protectron): `ARM` (limb 8, "Right Arm");
  - robots (Assaultron: `HEAD`, `TORSO`; Protectron: `HEAD`, `TORSO`);
  - an explosion hitting five actors at once showed Blocked Damage and no Tag;
  - Tick numbers had none.
- **Blocked Damage on an armored raider** shot by a Protectron: 34 with `4` beside it (blocked 3.79), 17 with `4`. A Mole Rat's bite gave 18 with `2`.
- The unit tests pass: 62 in all (the layout, the Tag line, Blocked Damage's rounding, the partners, feet, the side rule in each language, upper case).

**Left for ticket 17** (added to its list): the look of the Tags and Blocked Damage in the headset at `fTextScale` 1.0 and 0.5, and the player's melee on a blocking NPC. The player's own sneak, VATS crit, headshot and arm shot were already on it.
