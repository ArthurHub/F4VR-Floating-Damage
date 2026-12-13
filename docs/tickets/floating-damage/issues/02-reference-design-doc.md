# What does the Modding-Reference design doc settle?

Type: research
Status: resolved
Blocked by:

## Question

`C:\Stuff\GitHub\Mine\Modding-Reference\F4VR\knowledge-base\imgui_ui_overlay_v2_world_elements.md` is an unbuilt design doc for a floating-damage feature on Fallout 4 VR. Read it against [v1 behavior and options](01-v1-behavior-and-options.md) and answer:

- What does it decide or specify that v1 has not covered yet? For example: the capture plan, anchor modes, sizing policy, capacity and eviction, edge cases, the checklist.
- Where does it conflict with a v1 decision? Name both sides.
- Which of its open questions or spikes are already answered? Its depth-occlusion spike is answered by the framework's occluded `PrimitiveDrawRenderer` layers (`external/FO4-CommonFramework/src/core/render/README.md`).

Report facts with section references. Don't re-decide v1; list what a later ticket or the spec has to take up.

## Answer

The doc settles little that v1 hasn't. What it adds is the capture plan and the plumbing around it: one call-site hook of the Hit-processing call (03 already carries its VR address), plain data queued from the hook and classified on the game thread, a pool of numbers, and painter's order between numbers. Its framework list (billboards, viewer facing, an atlas) and its depth spike are answered by `f4cf::render`'s billboard text and occluded layers. Instanced draw and sizing policies aren't built, and v1 needs neither.

Its `DamageFrame` is FO4-CommonLib's `RE::HitData` cut short at `0xA0`. Its field meanings come from a bronze source, and kassent's own code doesn't use them: he measures Health before and after the call. CommonLib names `0x98` `physicalDamage`, which may explain the doc's "0 for beams" and means `damage2 / damage` is not a limb multiplier. Crit, sneak, the body part and the blocked fields all lie past `0xA0`.

Conflicts, the doc's side first:

- A head anchor that tracks the Target, against v1's static spawn position.
- Pop-in, against none.
- Damage-over-time ticks merged, against unmerged.
- One color first, against color by type in v1.
- Occlusion deferred, against an option in v1.
- Priority eviction, against oldest first.
- Sizing policies as options, against one behavior.
- An `(-N armor)` line from `base - final`, against one grey Blocked Damage value.
- A body-part multiplier, against the body part's name.
- `damage2` as the shown value, against health damage as applied.

For later tickets:

- 03: which float is the applied damage and whether overkill survives, beams against `physicalDamage`, per-type amounts in `damageTypes`, the Blocked Damage fields, the hook's thread.
- 04: tick rates without merging.
- 05: sizing on the constant-angular billboard, depth bias.
- 06: whether motion presets are exposed.
- The spec: threading, the pool, draw order, and what v1 leaves out.

Findings, with section references: [research/02-reference-design-doc.md](../research/02-reference-design-doc.md).
