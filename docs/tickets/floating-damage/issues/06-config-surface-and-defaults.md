# Config surface and defaults

Type: grilling
Status: open
Blocked by: 03, 05, 07

## Question

What is v1's config surface? Cover:

- The TOML keys in `[FloatingDamageVR]` for every option in [v1 behavior and options](01-v1-behavior-and-options.md), with their types, defaults and ranges.
- Which values are exposed to players, and which stay as tuning constants.
- The layout of the Mods Config FO4 VR page (`data/mod/ModsConfigFO4/Config/FloatingDamageVR/spec.json`): its sections and order, and which options are hidden behind an advanced section.

Defaults come from the hook facts in [03](03-hook-and-hit-data-on-vr.md) (merging is per frame, so there is no window to tune) the tuned values in [05](05-look-and-motion.md) (motion, size, style), and the tick grouping in [07](07-dot-tick-grouping.md).
