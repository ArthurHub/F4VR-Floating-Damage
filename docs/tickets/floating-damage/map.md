# Floating Damage VR v1

Label: wayfinder:map

## Destination

An implementation-ready spec for v1 of Floating Damage VR, a public release, at `docs/tickets/floating-damage/spec.md`. It covers how Hits are caught, how a Damage Number looks and moves, and the config surface. It is handed to `/to-issues` for building. This map plans and builds nothing.

**Reached** 2026-12-13: [spec.md](spec.md), written from the resolved tickets below.

## Notes

- **Domain:** Cyberpunk 2077-style floating damage numbers for Fallout 4 VR, on FO4-CommonFramework. Use the terms in [GLOSSARY.md](../../../GLOSSARY.md): Hit, Tick, Damage Number, Tag, Target, Source, Blocked Damage.
- **Skills:**
  - `f4vr-feature` for F4VR types, addresses and hooks.
  - `re-lookup` before trusting a hook address.
  - The devbench MCP tools to drive the running game; read the devbench notes in the user's global CLAUDE.md first.
- **Git:** the user's global rules apply. No branches and no commits unless the user asks. Research findings are written under `docs/tickets/floating-damage/research/` in the working tree, not on a research branch.
- **Reference material:**
  - FO4-Cheats-Tools' damage readout (`C:\Stuff\GitHub\Mine\FO4-Cheats-Tools`):
    - `src/areas/developer/debugviews/HitReadout.cpp`: the `TESHitEvent` sink and the VR label.
    - `src/debugviews/HitLog.*`: merging and limb naming.
    - `src/areas/developer/debugviews/DebugViewsQueries.cpp`: a devbench raw watch that dumps every hit.
  - Damage Widgets (flat FO4, closed source) at `C:\Stuff\Fallout4\MO2 - TMR\mods\Damage Widgets`, for its option set and damage-type palette.
  - In `C:\Stuff\GitHub\Mine\Modding-Reference`:
    - `F4VR\knowledge-base\imgui_ui_overlay_v2_world_elements.md`: an unbuilt design doc for this mod.
    - `Fallout4\Analysis\gold\FloatingDamage_*`: kassent's flat mod.
    - `SkyrimVR\Analysis\gold\FloatingDamageNG_*`: the closest prior art for the look.
    - `F4VR\Analysis\bronze\F4SE_F4TF_DamageTweaks_RE_REFERENCE.md`.
  - The framework's `src/core/render/README.md`: `PrimitiveDraw` billboard and oriented text, occluded layers.
- **Spec checks:** checks the spec carries for the build, not planning tickets. The tickets' own "left as spec checks" lists, plus:
  - Performance: `F4CF_PERF_SCOPE` on the hooks and the draw producer, read through devbench with 30 Damage Numbers live and a Molotov's Ticks, against a bar the spec sets (for example, under 0.1 ms a frame on the game thread).

## Decisions so far

- [v1 behavior and options](issues/01-v1-behavior-and-options.md): a slow random drift in the view plane plus a fade. Shows health damage after resistances, with a blast's pellets merged into one number. Options for Tags, colors, size, anchor, Blocked Damage, Sources, damage over time, line of sight, limits and occlusion. The killing Hit shows. Game time, Roboto, outline required.
- [What does the Modding-Reference design doc settle?](issues/02-reference-design-doc.md): mostly the capture plumbing (one call-site hook, queue to the game thread, a pool); its framework list and depth spike are answered by `f4cf::render`. Its `DamageFrame` is a truncated `RE::HitData` with field meanings its own source doesn't use. It conflicts with v1 on head tracking, pop-in, tick merging, color, eviction and sizing.
- [Which hook gives exact per-Hit data on VR?](issues/03-hook-and-hit-data-on-vr.md): a `TESHitEvent` sink alone. It fires before the damage lands, and `healthDamage` is the true value, overkill and body-part multiplier included. Pellets merge by Source, Target and frame. Blocked Damage is the two resisted fields, and explosions have no position.
- [How are damage-over-time ticks caught?](issues/04-damage-over-time.md): patch `Actor::HandleHealthDamage` (VR slot 0x112), which sees every health loss with its Source, and drop the call each Hit makes by matching it to the Hit sink on the same thread. Ticks come every frame, at fractions of a point, and both feeds run on worker threads.
- [Look and motion of a Damage Number](issues/05-look-and-motion.md): tuned in the headset. A drop shadow drawn in the mod, so the framework needs no change. A slow creep into the lower half that nearly hovers, 1.6 s. A nearly flat size (cap 2.2). Muted brick-red crits, pale-gold sneaks, and no style of its own for damage over time. Drawn on top, lifted 8 units.
- [How are damage-over-time ticks gathered into Damage Numbers?](issues/07-dot-tick-grouping.md): Ticks gather by Target and Source into a stream that shows its whole points every 1 s of game time, carrying the fraction. It ends after 0.25 s without a Tick, flushing a rounded remainder; a killing Tick flushes at once. White, no Tags, at the explosion fallback spot, counted toward the limits.
- [Config surface and defaults](issues/06-config-surface-and-defaults.md): an option or a constant, never TOML-only. Sections `[General]` (the main one), `[Look]`, `[Colors]`, `[Advanced]`; one Mods Config page with Advanced folded. Only motion direction, easing and the shadow stay constants. Text Tags are two switches, off; color by damage type is off; the distance limit is 60 m.
- [How does v1 tell an ally Source?](issues/08-ally-sources.md): the teammate flag (`IsPlayerTeammate`, `niFlags` bit 26), the one `SetPlayerTeammate` sets, read in the hooks on the worker thread. A teammate's explosive reports the teammate; a workshop turret reports itself, so it counts only under "everyone".

## Not yet specified

Nothing. The performance check is a spec check (Notes).

## Out of scope

- Flat Fallout 4: the framework's world text renderer is VR-only.
- Health bars.
- Damage taken by the player.
- Icons on Damage Numbers (they need art).
- A per-damage-type split mode (one Damage Number per type in a Hit).
