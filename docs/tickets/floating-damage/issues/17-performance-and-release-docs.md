# Performance pass and release docs

Status: ready-for-human
Blocked by: 12, 13, 14, 15, 16

Spec: [Spec checks](../spec.md#spec-checks), [Docs](../spec.md#docs)

## What to build

v1 is measured, checked in the headset, and documented for release.

- **Performance:**
  - `F4CF_PERF_SCOPE` on the sink, the vtable patch and the draw producer;
  - read them through devbench `perf` with 30 numbers live and a Molotov's Ticks;
  - the bar is under 0.1 ms a frame on the game thread: the drain, the aggregation, the pool and the draw;
  - the sink and the patch run on worker threads, outside that bar: record their cost per call and per frame beside it.
- **Headset checks, by the user:**
  - readability against snow, fog and a bright sky;
  - the damage-type palette;
  - the look of a Damage Number against the [prototype's](../research/05-prototype/) chosen one: size, drift, fade and the drop shadow, with devbench `spawn` (`damage`, `crit`, `count`, `targets`) in front of the HMD ([10](10-number-pool-and-draw.md));
  - the Tags and Blocked Damage beside a number: with `bTagCritSneak`, `bTagBodyPart` and `bBlockedDamage` on, devbench `spawn` with `crit`, `blocked` 12 and `tag` ARM, at `fTextScale` 1.0 and 0.5: the Tag reads one line under the number, Blocked Damage right of it and a little lower, both shrinking with `fTextScale` (oriented text in the plane facing the HMD, so no billboard floor), each with its shadow; the agent checked the layout only in numbers, as devbench `state`'s `render.labels` ([15](15-text-tags-and-blocked-damage.md));
  - the crit size: with the defaults every number from 5 damage up is at the 2.2 cap and a crit always is, so a crit is no bigger than another Hit. Kept as the spec has it (the boost before the cap); the other choice is to apply `fCritSizeBoost` after the cap ([10](10-number-pool-and-draw.md));
  - what the earlier tickets left for the player's own weapons:
    - the player's shot shows its number at the impact with the default `sSources` = `player`; the killing shot shows, with its overkill; a shot at the corpse shows nothing ([11](11-hits-become-damage-numbers.md));
    - a Molotov thrown by the player shows about one number a second ([12](12-ticks-become-damage-numbers.md));
    - a burning Target's Tick numbers sit at its torso (the `COM` bone), not above its head, and read well beside the fire's glow ([12](12-ticks-become-damage-numbers.md));
    - a sneak attack shows `SNEAK` and a VATS crit `CRIT`; an aimed headshot shows `HEAD` and an arm shot `ARM` ([15](15-text-tags-and-blocked-damage.md));
    - the player's melee hit on a blocking NPC: an NPC's block took the whole Hit (`percentBlocked` 1, no number); see whether the player's ever blocks part of one, and whether that part should join Blocked Damage ([15](15-text-tags-and-blocked-damage.md));
    - a crit with a laser still shows `cCrit` ([16](16-damage-type-colors.md));
    - with `bColorByDamageType` on, the player's Flamer shows `cFire` and Automatron's Tesla Rifle `cElectrical`: the game types both `dtEnergy`, and a keyword of the weapon's record names the element ([16](16-damage-type-colors.md));
    - the player's thrown grenade and a mine show their number at the Target's torso, the Source class `player` in devbench `state`'s recent numbers ([11](11-hits-become-damage-numbers.md));
    - with `sSources` = `allies`, a companion recruited through dialogue (Dogmeat or a human companion, not the console's `setplayerteammate`) shows its shots, and its mine reports it as `ally` in `state`; dismissed, its Hits stop showing ([11](11-hits-become-damage-numbers.md));
    - with `bLineOfSight` on, aiming down the sights (the gun or a scope in front of the eye) still shows the player's numbers, and a Target half behind low cover (a waist-high crate) shows a Hit on its visible part but not one on a hidden part; with real HMD heights, not the 111 units the agent's runs had with the headset off ([13](13-line-of-sight.md));
    - with `sAnchor` = `head`, numbers read as above the head, neither in the face nor floating far off: 20 units (about 29 cm) over the head bone of a human, a Deathclaw, a Mole Rat and a Protectron; over the highest bone (an eye stalk, an antenna) of a Mister Handy and an Eyebot; and check a Sentry Bot, whose `HeadNod` sits low in its tall body ([14](14-head-anchor.md));
    - any check an earlier ticket lists as not staged by its agent.
- **Docs:**
  - CLAUDE.md: the one-paragraph description of the mod, and a component row each for Capture, Aggregation, Number pool and Renderer;
  - `spec.json`: the About text and the top `help` line.

## Acceptance criteria

- [ ] The perf numbers are recorded here, the worker threads' beside the game thread's, and the game thread's are under the bar, or the overrun goes back to the user.
- [ ] The user signs off on readability and the palette, or names colors to change in the defaults.
- [ ] The user signs off on the checks left for the player's own weapons, or names what failed.
- [ ] CLAUDE.md and `spec.json` describe the shipped mod. pre-commit passes.
