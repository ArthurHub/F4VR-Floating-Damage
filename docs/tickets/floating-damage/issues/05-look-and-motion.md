# Look and motion of a Damage Number

Type: prototype
Status: resolved
Blocked by:

## Question

What do a Damage Number's motion and style look like in the headset? Build a rough in-game prototype that spawns test Damage Numbers on demand, with every value below live-tunable. Tune it with the user, who judges it in the headset.

- **Motion:** drift speed, easing curve, how far a number travels, lifetime, the fade's start and length.
- **Readability:** the outline or shadow mechanism. Check it against bright sky, snow, fog and dark interiors.
  - Option 1: dark offset copies drawn first, in the mod.
  - Option 2: an SDF outline added to the framework's text shader, which is framework work.
- **Size:** the baseline at range, the log curve by damage, the crit size boost, and the text Tags' size and offset.
- **Style:** the crit, sneak and damage-over-time styles, Blocked Damage's grey number and its offset, the palette from [v1 behavior and options](01-v1-behavior-and-options.md).
- **Depth:** drawn on top versus hidden behind the world, and whether a number spawned on the hit surface clips into the Target's mesh.

## Constraints

From `external/FO4-CommonFramework/src/core/render/README.md`:

- `PrimitiveDraw::addBillboardText` keeps a constant angular size (capital height `dist * 0.0056 * max(1, size)`), always centered, never rolled. Its size cannot go below 1.
- `addOrientedText` takes a world height and a basis the mod computes, for anything the billboard can't do.
- Color alpha fades a number.
- The text shader has no outline, shadow or glow.
- Occlusion is per layer (`PrimitiveDrawRenderer(name, order, occluded)`), with no depth bias.
- Each frame republishes every live number.

FloatingDamageNG's motion presets (`Modding-Reference\SkyrimVR\Analysis\gold\FloatingDamageNG_MOD_OVERVIEW.md`) are a starting point for the integrator, with no upward arc.

## Answer

Tuned in the headset with the user on 2026-12-13, in a throwaway in-game prototype: real Hits from the player plus a devbench demo stream and bursts, every value live-tunable. Its source is in [research/05-prototype/](../research/05-prototype/). It was judged in an interior and an exterior by day; snow, fog and bright sky were not checked separately.

**Readability: a drop shadow.** One dark copy of each text, drawn first, offset down and right by 10% of the capital height, black at 85% opacity, fading with the text. It is done in the mod with `PrimitiveDraw::addBillboardText`, so the framework needs no change: no SDF outline. Also tried:
- an 8-copy outline: the user's second choice;
- a dark backdrop box behind each text: rejected.

**Motion: a slow, short creep.**
- Each number drifts in a random direction in the view plane, fixed in the world at spawn, limited to the **lower half** (190°–350°, where 0° is right and 90° is up).
- The full drift would be 1.6° of the view from the HMD at spawn, eased out (power 2.5) over 8.96 s. A number lives 1.6 s, though, so it covers about 0.6°: it nearly hovers.
- It starts fading at 0.9 s and is gone at 1.6 s. Lifetime is unchanged from the prototype's start.

**Size: nearly flat.**
- Billboard size 2 for a 1-damage number: a capital is `dist × 0.0056 × 2` high, a constant angular size.
- It grows by 0.15 per tenfold damage, crits are ×1.15, and everything is capped at **2.2**. So the largest number is 10% bigger than the smallest. The user found bigger growth too big.
- Tags are 0.55× the number's size, one line under it.
- Blocked Damage is 0.6× the number's size, right of it and slightly lower.

**Style: a muted palette.**
- Normal: white `#FFFFFF`.
- Crit: a muted brick red `#BE554B` (190, 85, 75).
- Sneak: a muted pale gold `#E1CD96` (225, 205, 150).
- Blocked Damage: grey `#A5A5A5`.
- Tags take their number's color.
- Damage over time gets **no style of its own**: it looks like any other number. This reverses v1's "dimmer style" rule.
- The body-part Tag drops the side: `ARM`, `LEG`, not left or right.
- The per-type palette from 01 was not shown in the headset.

**Depth: drawn on top, lifted 8 units toward the HMD at spawn.** Numbers at a hit on a nearby Target did not clip into it. The occluded layer was not needed.

**Limits as v1 set them.** Global 30 and per-Target 10, with the oldest fading out in 0.15 s. They were checked with a 20-a-second stream and bursts of 20 and 40 on top of it, and read fine.
