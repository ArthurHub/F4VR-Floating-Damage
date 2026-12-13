# What the Modding-Reference design doc settles

Research for [02](../issues/02-reference-design-doc.md), read against [v1 behavior and options](../issues/01-v1-behavior-and-options.md). Section numbers (§1 to §6, "banner") are the design doc's own unless a file is named.

## Sources and how far to trust them

- **The design doc:** `C:\Stuff\GitHub\Mine\Modding-Reference\F4VR\knowledge-base\imgui_ui_overlay_v2_world_elements.md`. The library's `F4VR\CLAUDE.md` gives knowledge-base docs no trust tier. Its index row and the doc's banner both say floating damage is not built and that §3 and §4 are largely answered by CommonFramework 0.4. It is a design record, not tested code.
- **Its capture facts (§1)** cite `F4VR\Analysis\bronze\F4SE_F4TF_DamageTweaks_RE_REFERENCE.md` (bronze tier, flat 1.10.163), which credits kassent. kassent's own code is now in the library: `Fallout4\Analysis\gold\FloatingDamage_RE_REFERENCE.md` (gold tier, flat 1.10.64, sig-scanned). The field meanings the doc gives come from the bronze file, not from kassent's code (see [The struct](#the-docs-damageframe-against-fo4-commonlibs-hitdata)).
- **Checked against:**
  - FO4-CommonLib's `RE::HitData` (`external/FO4-CommonFramework/external/FO4-CommonLib/CommonLibF4/include/RE/Bethesda/Events.h`, lines 670-745)
  - the framework's `src/core/render/README.md` and `src/vr/render/PrimitiveDrawRenderer.cpp`
  - `SkyrimVR\Analysis\gold\FloatingDamageNG_MOD_OVERVIEW.md` / `_RE_REFERENCE.md`, for the FloatingDamageNG numbers the doc quotes (40 numbers max, 3.5 m reference, 8x boost: confirmed)

## What it specifies that v1 has not covered

| Doc item | Where | v1 | Takes it up |
|---|---|---|---|
| One capture hook: a 5-byte CALL patch of the `Actor::ProcessDamageFrame` call site, passing `(Actor*, DamageFrame*)` | §1 | Silent on the hook | [03](../issues/03-hook-and-hit-data-on-vr.md), which already lists it as the "HitData-processing call" with a VR address (below) |
| Threading: the hook queues plain data into a ring buffer and the game thread classifies it, so the hook makes no allocation or engine call | §1 *Threading*, §5 | Silent | The spec, once 03 names the hook and its thread |
| `attackData` non-null means melee, unarmed or bash; `ammo` null means melee or gun bash | §1 table | v1 styles nothing by attack kind | Nothing for v1 |
| Pool of numbers, no allocation during play | §5 *presentation* | Silent | The spec |
| Crowd attenuation (FloatingDamageNG: followers x0.85, NPCs x0.70, NPCs beyond a radius culled) | §3, §5 | Not in v1, which has per-Target and global limits instead | The spec, to list as not adopted |
| Data-driven motion presets: one integrator (`rise`, `riseAccel`, `lateral`, `damping`, spread, angle) fed by data files | §3 | Options for lifetime and drift speed only | [05](../issues/05-look-and-motion.md) uses the presets as a starting point; [06](../issues/06-config-surface-and-defaults.md) decides whether any of it is exposed |
| Distance culling | §3, §5 | Agrees: a distance limit from the HMD | [06](../issues/06-config-surface-and-defaults.md) (value) |
| The anchor transform is resolved on the game thread, never in the render callback | §2 note | Silent | Already how the framework works: a frame is filled on the game thread with world points and a `viewerPosition` (render README, *The render-thread contract*) |
| Painter's order between numbers is the mod's, as quads write no depth | §4 *Carry-over caveats* | Silent | The spec (see [Open questions](#its-open-questions-and-spikes)) |

## Conflicts with v1

Each row names both sides. v1 is not re-decided here.

| Topic | The doc | v1 |
|---|---|---|
| **Anchor** | Two modes, "static hit point" and "victim head node", the head mode **tracking** the Target each frame with a fallback when it unloads; "make it a config option and default it once both have been seen in a headset" (§2, §5 *Configurable anchor*) | Hit point by default, above the head as an option; the number **stays where it spawned and does not follow the Target**. The above-head option needs a head position at spawn only, no per-frame re-anchor or unload fallback |
| **Pop-in** | "lifetime, pop-in/fade" (§5 *presentation*) | No pop-in or scale animation; a fade over the end of life |
| **Damage over time merging** | "DoT merging" is a mod-side job (§3); "DoT / rapid-tick merging" (§5). FloatingDamageNG merges ticks over 0.35 s | Ticks get their own dimmer style and **no merging**; merging is only for Hits of one Source on one Target within ~50 ms |
| **Color by damage type** | "Ship single-colour first; colour-by-type is its own work item" (§1 gotcha 4), listed under *Deferred* (§5) | Ships in v1 as an option: Damage Widgets' palette, the largest share's color, the non-physical type when shares are unknown; crit > sneak > type > white |
| **Depth occlusion** | "Not required to ship", deferred (§4) | An option in v1 (on top by default). No longer a cost: the framework ships it as an occluded layer |
| **Eviction** | "Capacity + priority eviction": drop the lowest priority on overflow (§3). FloatingDamageNG sorts in-view, then player, then NPCs nearest first | A per-Target limit (~10) and a global one (~30); when one is reached the **oldest** fades out over ~0.15 s |
| **Distance sizing** | Offer `fixed-world-size` / `constant-angular-size` / `clamped-growth` as policies "rather than hardcoding"; FloatingDamageNG grows numbers up to 8x against a 3.5 m reference (§3) | One behavior: a text size option, a minimum angular size at range, a mild log curve by damage (can be turned off), a crit boost |
| **Blocked Damage** | "Mitigation subtext": `base - final` (`unk94 - damage2`) gives an `(-N armor)` line (§1 *Two derived values*) | One value for armor, resistances **and** a block, as a smaller grey number offset from the main one. 03 lists other fields for it: `resistedPhysicalDamage`, `resistedTypedDamage`, `percentBlocked` |
| **Body part** | The "body-part / perk multiplier" is `damage2 / damage`, "exact", so headshot and limb multipliers come free (§1 *Two derived values*) | The Tag is the body part's **name** (the race's VATS name for the part), no multiplier shown. `RE::HitData::damageLimb` (`0xD0`) is the field for it, past the end of the doc's struct |
| **The value shown** | `0x90 damage2` is "final damage"; for beams, "likely read `damage2`" (§1 table, gotcha 1) | Health damage after resistances **as the game applies it**, including overkill. The doc's own source disagrees with the doc: kassent's code ignores both floats and measures the Target's Health before and after the original call (gold §3.1, §4.1), and DamageTweaks *writes* `damage2` before the original runs (bronze, *DamageFrame Struct Layout*), so it is an input to the calculation, not its result |

## The doc's `DamageFrame` against FO4-CommonLib's `HitData`

The doc's struct (§1, `sizeof 0xA0`) is the same memory as `RE::HitData` (`sizeof 0xE0`, `Events.h:745`), cut short at `0xA0`. Every offset it names matches a CommonLib member:

| Offset | Doc (§1) | `RE::HitData` |
|---|---|---|
| `0x00` | `hitLocation` | `impactData.location` |
| `0x30` | `collisionObj` | `impactData.colObj` |
| `0x40` / `0x44` | `attackerHandle` / `victimHandle` | `aggressor` / `target` (`ActorHandle`) |
| `0x50` | `attackData` | `attackData` |
| `0x58` / `0x60` | `damageSourceForm` / `instanceData` | `weapon` (`BGSObjectInstanceT<TESObjectWEAP>`: object, instance data) |
| `0x80` | `ammo` | `ammo` |
| `0x88` | `void* unk88` | `damageTypes`: an array of (damage type form, value) pairs |
| `0x90` | `damage2`, "final damage" | `healthDamage` |
| `0x94` | `unk94`, "base damage, before resistances" | `totalDamage` |
| `0x98` | `damage`, "`unk94 * distanceMult - mitigated` (0 for beams)" | `physicalDamage` |

What follows from that:

- **The beam gotcha** (§1 gotcha 1) may be no gotcha: if `0x98` is `physicalDamage`, a beam dealing energy damage would read 0 there. That is an inference from CommonLib's name, not tested. It also means `damage2 / damage` is health damage over physical damage, not a clean limb multiplier.
- **The fields v1 needs lie past `0xA0`:**
  - `percentBlocked` (`0xA0`), `resistedPhysicalDamage` (`0xA4`), `resistedTypedDamage` (`0xA8`)
  - `flags` (`0xC4`), with `kCritical`, `kSneakAttack`, `kPredictDamage`, `kBlocked`, `kExplosion`
  - `damageLimb` (`0xD0`)

  The doc's checklist item `static_assert(sizeof == 0xA0)` (§5) would describe the wrong type: v1 reads the hook's argument as `RE::HitData`, as 03 already says.
- **Damage typing:** the doc puts it in the weapon instance (`TBO_InstanceData`, several types per weapon, §1 gotcha 4). CommonLib shows a per-Hit `damageTypes` array at `0x88`. Whether it carries per-type amounts is 03's fact 6.

## Its open questions and spikes

| Item | Where | Status |
|---|---|---|
| **Depth spike 1:** is the main depth readable? | §4 *The spike* | **Answered** by the framework, by another route than the doc's SRV-and-`discard`: it captures the engine's depth-stencil view at a graphics-state commit call site and binds it read-only, so occlusion is the hardware depth test. A layer made `PrimitiveDrawRenderer(name, order, /*occluded*/ true)` is hidden behind the world (render README, *Occlusion by the world*; the doc's banner) |
| **Depth spike 2:** is it still valid at `Submit`? | §4 | **Answered:** no. The engine has unbound it by then, hence the capture; under an upscaler it is cleared before Submit, so the framework copies it mid-frame and resamples it (render README, *Viewport*) |
| `depthScale` under upscalers | §4 *Carry-over* | Handled by the framework's resample |
| Double-wide target layout | §4 | Matches (banner) |
| Reversed-Z | §4 | Forward Z, `LESS_EQUAL`, cleared to 1 (banner). The layer handles the compare; a mod's own callback uses `DrawFrame::sceneDepthComparison` (render README) |
| Hard-edged occlusion | §4 | Still a binary per-pixel test (unchanged by the hardware route, by inference) |
| `depthBias` (imgui-vr-helper uses 0.02 m) | §4 | **Open.** The framework has no depth bias. Already on the map's *Not yet specified* and in 05's *Depth* |
| Only depth-writing scene elements occlude | §4 | Still holds: the capture reads the engine's depth buffer. Effects that write no depth won't hide a number |
| Numbers don't occlude each other; painter's order is the mod's | §4 | **Open for the spec.** A framework layer has no depth test within it and paints lines, fills, images, then text, the last added on top (render README, *Drawing a frame*). The spec picks the order in which overlapping Damage Numbers are added |
| `damage == 0` for beams | §1 gotcha 1 | **Open,** for 03 (see the struct note above) |
| The address is flat 1.10.163; F4VR needs a sig-scan | §1 gotcha 2, §5 | **Partly answered:** 03 carries Address Library ID 881215 (OG `0x140E01630` to VR `0x140E526D0`) and the only `E8` caller at VR RVA `0xDB176D`, byte-checked statically, not yet run in the game |
| RefHandles need `DecRefHandle()` | §1 gotcha 3, §5 | **Answered for this build:** it is the old F4SE API's trap. CommonLib's `ActorHandle::get()` returns a `NiPointer<Actor>` (`BSPointerHandle.h:111`), which releases itself |
| Damage typing is hard | §1 gotcha 4, §5 | **Open,** for 03 (fact 6). v1 has decided to ship color by type regardless |
| Default the anchor once both modes are seen | §2 | **Answered by v1:** hit point by default, no tracking |
| `kassent/FloatingDamage` is not in the library | §6 | **Closed:** `Fallout4\Analysis\gold\FloatingDamage_*` |

### The framework additions (§3)

The doc framed these as ImGui work. The framework built the billboards in `f4cf::render` instead (banner).

| Addition | Status in the framework |
|---|---|
| `world(NiPoint3)` provider | Exists: billboard and oriented text take a world anchor |
| Billboard facing, one HMD position for both eyes | Exists: `PrimitiveDraw::viewerPosition`, set by the mod each frame |
| Shelf packer | Exists as the font's distance-field atlas (2048x2048, glyphs drawn as needed). Damage Numbers are text, so nothing per number is packed |
| Instanced draw | Not built. Not needed for v1, by inference: consecutive content of one texture is one draw whatever its colors (render README, *Draw calls*), so one layer's numbers are one draw |
| Distance sizing policies | Not built. Billboard text has a constant angular size, `dist * 0.0056 * max(1, size)` (`PrimitiveDrawRenderer.cpp:540, 600`), and its size can't go below 1; oriented text takes a world height |
| Capacity and priority eviction | Not in the framework; mod-side, and v1 has set the limits. The per-frame text budget (`TEXT_VERTEX_CAPACITY`, 128k vertices) is far above 30 short numbers |

## The checklist (§5) against v1

| Checklist item | Against v1 |
|---|---|
| Sig-scan `ProcessDamageFrame` for F4VR | Superseded by 03's static VR address; the hook choice is 03's |
| `DamageFrame` struct + `static_assert(sizeof == 0xA0)` | Use `RE::HitData` (`0xE0`) |
| POD ring buffer, classify on the game thread | Not in v1; for the spec |
| RefHandle lookup paired with `DecRefHandle()` | Moot with CommonLib's handles |
| Beam handling, verified against laser and plasma | For 03 |
| Origin tiering from the handles; filters and thresholds | v1's Source option (player / plus allies / everyone); detecting allies is on the map's *Not yet specified* |
| Configurable anchor | v1: hit point or above the head, static |
| `world(NiPoint3)` provider, billboard facing | Exist |
| Shelf packer + atlas capacity + priority eviction | Atlas exists; limits are v1's, oldest first |
| Instanced draw path | Not needed for v1 |
| Distance sizing policies | v1 picks one behavior; 05 sizes it |
| Number pool, lifetime, pop-in/fade | Pool: for the spec. Lifetime: a v1 option. Pop-in: v1 has none |
| Motion integrator + data-driven presets | 05 (the drift) and 06 (what is exposed) |
| DoT / rapid-tick merging, crowd attenuation, distance culling | v1: no merging of ticks, no crowd attenuation, a distance limit |
| RenderDoc depth spike, depth shader, `depthScale`, reversed-Z | Answered by the framework's occluded layers |
| Colour by damage type | In v1 |

## For later tickets and the spec

- **[03](../issues/03-hook-and-hit-data-on-vr.md):**
  - Which of `healthDamage` / `totalDamage` / `physicalDamage` is the applied health loss, against the Health before/after measurement kassent uses. Does that measurement keep overkill, as v1 asks?
  - Whether `physicalDamage` (`0x98`) is 0 for laser and plasma Hits, which would explain the doc's beam gotcha.
  - Read the argument as `RE::HitData`, not the doc's `0xA0` struct; crit, sneak and the body part come from `flags` and `damageLimb`.
  - Does the `damageTypes` array at `0x88` carry per-type amounts (fact 6)?
  - Blocked Damage: the doc's `totalDamage - healthDamage` against the `resisted*` / `percentBlocked` fields (fact 5).
  - The thread the chosen hook runs on, which decides whether the doc's ring buffer is needed.
- **[04](../issues/04-damage-over-time.md):** the doc assumes ticks are merged; v1 does not merge them. The tick rates decide whether unmerged ticks crowd the per-Target limit.
- **[05](../issues/05-look-and-motion.md):**
  - The doc's sizing policies against v1's single behavior, on the framework's constant-angular billboard (size floor 1) or oriented text.
  - Depth bias, and which scene elements don't occlude.
  - FloatingDamageNG's presets as the starting integrator.
- **[06](../issues/06-config-surface-and-defaults.md):** whether motion is exposed as presets or as the two v1 options only; the distance limit's default.
- **The spec:**
  - The ring buffer and threading.
  - The number pool.
  - The order overlapping numbers are added in.
  - That the anchor is a spawn-time position for both modes.
  - That crowd attenuation, pop-in and priority eviction are not in v1.
  - The layer's draw order (`DRAW_ORDER_*`). The framework's non-occluded layers still draw under the game's menus, and the Pip-Boy and wands draw over them (render README, *Under the game's menus*), so v1's "on top of the world" means on top of the world, not of the menus.
