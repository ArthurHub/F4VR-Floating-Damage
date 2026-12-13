# Look and motion of a Damage Number

Type: prototype
Status: open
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
