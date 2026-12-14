# Number pool and draw, with a devbench spawn action

Status: resolved
Blocked by: 09

Spec: [Architecture](../spec.md#architecture), [Motion](../spec.md#motion), [Text and size](../spec.md#text-and-size), [Color](../spec.md#color), [Depth](../spec.md#depth), the Limits section, [devbench](../spec.md#devbench)

## What to build

A devbench action spawns test Damage Numbers in front of the HMD. They look and move as the spec says, so the look can be judged without a fight. No game damage is caught yet.

- **Number pool**, plain std in `src/numbers/`, unit tested in `tests/numbers/`:
  - a number spawns with a value, a world position, crit and sneak flags, and an HMD position at spawn;
  - it ages on game time, fades from 56% of `fLifetime`, and drifts in a random direction between 190° and 350° in the plane facing the HMD, with `1 − (1 − t/8.96)^2.5` easing over `distance × tan(1.6°) × fDriftScale`;
  - size is `2 × fTextScale × (1 + fSizeGrowth × log10(max(1, value)))`, ×`fCritSizeBoost` for a crit, capped at `fMaxSize × fTextScale`, and never below 1;
  - limits are `iMaxPerTarget` and `iMaxTotal`: the oldest numbers over a limit start an `fEvictionFade` fade and stop counting;
  - the pool is cleared in `onGameSessionLoaded()`.
- **Renderer**, `src/render/`, each frame on the game thread:
  - fills a `render::PrimitiveDraw` with `addBillboardText` (a capital is `distance × 0.0056 × size` high);
  - draws a black copy first as the drop shadow, at 85% times the text's alpha, offset right and down by 10% of the capital height;
  - colors crit `cCrit` and sneak `cSneak` with `bColorCritSneak`, else `cNormal`;
  - publishes to the on-top layer, or with `bHideBehindWorld` to the occluded one (both static renderers).
- **The clock:** find which frame delta follows pause, menus and slowed time (a spec check), and age the numbers by it. The framework has no helper for it. The candidate is CommonLib's `RE::BSTimer` (`delta` against `realTimeDelta`): its `RelocationID`s carry no `// VR:` tag, so verify them first.
- **devbench:**
  - a `spawn` action (value, crit/sneak, count; Blocked Damage and Tag arguments come with [15](15-text-tags-and-blocked-damage.md));
  - its `targets` argument spreads the count over that many fake Targets, 4 by default, so both limits can be tested;
  - `state`, with live numbers by count and per Target, and the last few numbers spawned (value, Target, position, color);
  - the tool's description names floating damage numbers and the pool.

## Acceptance criteria

- [x] Unit tests cover the size curve and its cap, the easing, the fade, and eviction at both limits.
- [x] `spawn` with count 40 over 4 fake Targets in the game: no more than 30 live, with the oldest fading out, as `state` shows.
- [x] `spawn` with count 15 on one fake Target: no more than 10 live.
- [x] Numbers freeze while the pause menu is open: their ages in `state` stop.
- [x] `bHideBehindWorld` switches layers live.

**The user's headset session.** It does not block [11](11-hits-become-damage-numbers.md): the agent goes on once the rest passes.

- [ ] Size, drift, fade and shadow match the [prototype's](../research/05-prototype/) chosen look.
- [ ] The crit size, decided: with the defaults every number from 5 damage up is at the 2.2 cap, and a crit always is, so a crit is no bigger than another Hit ([Text and size](../spec.md#text-and-size)). Keep it, or apply the crit boost after the cap.

## Comments

Built by an agent, 2026-12-13.

**Verified.**
- Unit tests: `tests/numbers/NumberPoolTests.cpp`, 12 cases (the size curve, its cap and the floor of 1, the easing, the fade, aging and a 0 delta, the lift and the drift's plane and direction range, fDriftScale, eviction at both limits, the eviction fade with 0.15 and 0 s, clear), all pass with the linked Config tests (`ctest`, 20/20). The example test is gone.
- In the game (Testing - VR, qasmoke), with `fLifetime` set to 5 for the session so `state` could be read in time:
  - `spawn` count 40 over 4 fake Targets: `live` 30, `evicting` 10, the 10 oldest (serials 41-50) evicted; `drawn` 40 that frame.
  - `spawn` count 15 on 1 Target: that Target `live` 10, its 5 oldest new ones evicting.
  - Pause: with 2 numbers live, the pause menu opened through devbench `menu`: `clock.paused` true, `frameDelta` 0, and the ages stayed at 0.023 s over 209 frames (2.3 s). Closed, they went on (0.98 s a few seconds later).
  - `bHideBehindWorld` set true through devbench `set`: `render.layer` went to `occluded` on the next spawn, the log shows the occluded layer taking the scene depth, and `clear` put it back. No restart.
  - Crit color: `recent` shows `#BE554B` for `crit: true`, `#FFFFFF` otherwise.
- The look itself was not seen: devbench `rendertarget` dumps of the eye-sized targets hold the scene before the overlay pass (no HUD, no numbers). It is on ticket 17's headset list, with the crit-size decision.

**The clock (spec check).**
- `RE::BSTimer`'s IDs (`1256126` singleton, `365546` / `1266509` multipliers) are in every installed VR address library (1.13.1 and 1.14.0): VR 0x145BBC040. The layout matches flat's: the ~560 rip-relative accesses to it in `Fallout4VR.exe` hit the same fields in the same proportions as the ~550 in flat 1.10.163 (`+0x10` 275 vs 267, `+0x14` 79 vs 86, `+0x18` 162 vs 155, `+0x3C` 1 vs 1). Read in the game, `delta` and `realTimeDelta` are the frame time (0.011-0.013 at 90 Hz).
- **`delta` does not stop for the pause menu.** It followed slowed time (`sgtm 0.5`: `delta` 0.0065 against `realTimeDelta` 0.013), but with the pause menu open and the game hour frozen it read the full frame time. So the delta alone fails the spec.
- **Decision:** the clock is `BSTimer::delta`, and 0 while `RE::UI::menuMode` > 0. Read in the game, `menuMode` (UI +0x1E0; the menu map and `uiTimer` at +0x208 confirm the VR layout there) is 1 with the pause menu open and 0 after, and the ages froze with it (above). `Main::QGameSystemsShouldUpdate()` and `Main`'s flags did not change with the pause. Other menus that pause the game raise the same count; a menu that does not (the Pip-Boy in VR) leaves numbers aging, as the game's own time does. `src/game/GameClock.cpp`.

**Decisions.**
- The pool's interface for tickets 11-16: `FloatingDamageVR::spawnNumber(SpawnRequest)`, on the game thread. `SpawnRequest` holds the whole number shown (`int value`; rounding is the aggregation's), the raw spawn point (the pool adds `fLiftCm`), the HMD position at spawn, `crit`, `sneak`, and a `TargetKey` (`std::uint64_t`, the caller's key, such as the Target's form ID). Tags, Blocked Damage and a damage type's color become fields of it, and of `DamageNumber`, as their tickets land.
- The pool takes the config as `PoolSettings` each frame, so `fLifetime`, `fDriftScale`, the size keys and the fades apply to live numbers too. The drift distance is stored without `fDriftScale`, which multiplies it as the number is drawn. A lowered limit evicts at the next spawn, not at once.
- The color is taken from the config as a number draws (crit > sneak > `cNormal` with `bColorCritSneak`), so a color change shows on live numbers.
- The drift's distance is measured to the lifted spawn point, the point drawn; the prototype took it before the lift (8 units of 250 or more).
- An empty frame is published once, not every frame, and only the layer last drawn to is emptied when `bHideBehindWorld` switches or the player unloads (the main menu).
- The crit size is kept as the spec has it (boost, then cap); the choice is on ticket 17's headset list.
- devbench: the tool's description names the numbers and the pool. `spawn` takes `damage` (not `value`, which the generic `set` already declares as a string), `crit`, `sneak`, `count` (≤ 200), `targets` (≤ 30, fake keys 0xffff0001 up, placed side by side) and `distance` (units, 250). `state` has `numbers` (live, evicting, per Target, the list with ages and alpha), `recent` (the last 8: value, Target, crit, sneak, position, color, size), `clock` (frameDelta, gameTime, paused), `render` (layer, drawn) and `config`. The devbench code moved from `FloatingDamageVR.cpp` to `src/devbench/`.

**Left open.** The look and the crit size, in the headset (ticket 17). The Source class and Tags in `recent` come with tickets 11 and 15.
