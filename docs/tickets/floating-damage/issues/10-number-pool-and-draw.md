# Number pool and draw, with a devbench spawn action

Status: ready-for-agent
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

- [ ] Unit tests cover the size curve and its cap, the easing, the fade, and eviction at both limits.
- [ ] `spawn` with count 40 over 4 fake Targets in the game: no more than 30 live, with the oldest fading out, as `state` shows.
- [ ] `spawn` with count 15 on one fake Target: no more than 10 live.
- [ ] Numbers freeze while the pause menu is open: their ages in `state` stop.
- [ ] `bHideBehindWorld` switches layers live.

**The user's headset session.** It does not block [11](11-hits-become-damage-numbers.md): the agent goes on once the rest passes.

- [ ] Size, drift, fade and shadow match the [prototype's](../research/05-prototype/) chosen look.
- [ ] The crit size, decided: with the defaults every number from 5 damage up is at the 2.2 cap, and a crit always is, so a crit is no bigger than another Hit ([Text and size](../spec.md#text-and-size)). Keep it, or apply the crit boost after the cap.
