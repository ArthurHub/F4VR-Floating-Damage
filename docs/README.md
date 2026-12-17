# Usage and Configuration Guide

Floating Damage VR displays damage numbers directly in the world, at the point of impact. Numbers drift slowly down and fade over time, showing the actual damage dealt to the target after armor, resistances and other damage modifiers.

Designed specifically for Fallout 4 VR, the mod supports scope rendering, distance-independent readability, damage accumulation, and extensive live in-game customization.

Works out of the box with no configuration required.

- [Installation and Requirements](../README.md)
- [FAQ and Troubleshooting](faq.md)
- [Changelog](changelog.md)
- [Showcase Video](https://youtu.be/MZUUE2ktLxI)

## Contents

- [Quick Start](#quick-start)
- [Settings](#settings)
- [Reading a Number](#reading-a-number)
- [Whose Damage Shows](#whose-damage-shows)
- [Individual or Accumulated](#individual-or-accumulated)
- [Damage Over Time](#damage-over-time)
- [Colors](#colors)
- [Where Numbers Show](#where-numbers-show)
- [Through a Scope](#through-a-scope)
- [Size and Motion](#size-and-motion)
- [Config File](#config-file)

## Quick Start

Install the mod and start playing. By default, you'll see:

- **Normal hits:** White damage numbers at the point of impact for damage dealt by you and your companions.
- **Critical hits:** Red numbers with a `CRIT` tag.
- **Sneak attacks:** Gold numbers with a `SNEAK` tag.
- **Damage over time:** Amber numbers for burning, poison and bleeding, aggregated into approximately one number per second per target.

Here are a few settings worth experimenting with in [Mods Config](#settings):

| You want to... | Change |
| --- | --- |
| Make numbers larger or smaller | **Text size** |
| Display a running damage total instead of individual hits | **Numbers per target**: Accumulated |
| Display `HEAD`, `ARM` or `LEG` beneath damage numbers | **Show body part tag** |
| Distinguish lasers, fire, electrical and other damage types by color | **Color by damage type** |
| Combine shotgun pellets into a single damage number | **Merge pellets** |
| See how much damage armor and resistances absorbed | **Show blocked damage** |
| Display only damage you deal | **Whose damage**: Yours only |

## Settings

All settings can be configured directly in VR using [Mods Config FO4 VR](https://www.nexusmods.com/games/fallout4/mods/110945).

**Press and hold both thumbsticks** to open the configuration menu, then select **Floating Damage VR**.

![The Look section of the mod's page in Mods Config FO4 VR](assets/settings-page.jpg)

Changes take effect immediately, allowing you to experiment with settings even in the middle of combat. No game restart or save reload is required.

- **Save:** Persists your changes.
- **Discard:** Reverts your unsaved changes.

Settings are organized into the following sections:

| Section | Settings |
| --- | --- |
| **General** | Enable or disable the mod, damage source filtering, individual or accumulated damage, number placement, blocked damage, tags and damage over time. |
| **Look** | Text size, damage-based scaling, coloring modes, line of sight, world occlusion and shotgun pellet merging. |
| **Colors** | Individual colors for hit types and damage types. Relevant color settings are displayed when their corresponding coloring mode is enabled. |
| **Advanced** | Maximum distance, lifetime, animation, display limits and additional fine-tuning options. |
| **Developer** | Logging level and debug overlay. |

## Reading a Number

![A critical headshot alongside two normal energy hits, with body part tags and damage type coloring enabled](assets/energy-hits-tags.jpg)

Each damage indicator can display several pieces of information:

- **Damage dealt:** The actual damage after accounting for armor, resistances, hit location and game difficulty. Killing blows display their full damage, even if it exceeds the target's remaining health.
- **Critical and sneak attack tags:** `CRIT` or `SNEAK` appears beneath the damage number. If a hit qualifies as both, the critical hit takes precedence.
- **Body part tag (optional):** Displays the affected body part, such as `HEAD`, `ARM` or `TORSO`. Body part names use the game's localization. Explosions and damage over time do not display body part tags.
- **Blocked damage (optional):** A smaller gray number alongside the main damage number, indicating how much damage was absorbed by armor and resistances.

Hits that deal no damage and hits against dead targets do not generate damage numbers.

## Whose Damage Shows

Control which damage sources generate damage numbers.

| Mode | Damage displayed |
| --- | --- |
| **Yours only** | Damage dealt by you, including your grenades and mines. |
| **Yours and allies'** (default) | Damage dealt by you, your companions and other followers. Settlers and friendly factions are not considered allies for this purpose. |
| **Everyone's** | Damage from all sources, including enemies, settlers, turrets and environmental hazards. |

Damage received by the player is never displayed.

## Individual or Accumulated

![Accumulated damage on a Mirelurk Queen, with accumulated blocked damage displayed in gray](assets/accumulated-total.jpg)

Choose how multiple hits against the same target are displayed.

### Individual (Default)

Each hit generates its own independent damage number, with its own position, animation and lifetime.

This mode provides the most detailed feedback for individual attacks.

### Accumulated

Each target displays a single running damage total. Subsequent hits increase the displayed value, briefly enlarge the number and refresh its lifetime.

Once the number fades out, the next hit starts a new total.

This mode is particularly useful for automatic weapons, rapid attacks and sustained combat against large targets.

Accumulated numbers follow their targets as they move. When using impact-based positioning, hits that land sufficiently far from the current number cause it to move toward the new impact location.

This behavior can be configured under **Advanced**:

- **Accumulated: move distance:** The distance threshold for repositioning the number.
- **Accumulated: move time:** The duration of the repositioning animation.

Damage dealt by companions contributes to the same accumulated total. Damage over time is displayed separately.

### Shotgun Pellet Merging

The **Merge pellets** option combines damage from all pellets of a single shotgun blast into one number, rather than displaying each pellet individually.

This provides a less cluttered alternative to displaying individual pellet damage without requiring full damage accumulation.

## Damage Over Time

Continuous damage effects, such as burning, poison and bleeding, apply small amounts of damage every frame. Displaying each damage event individually would create an excessive number of damage indicators.

Instead, Floating Damage VR aggregates these events per target and displays their combined damage at regular intervals.

By default, damage over time is displayed approximately once per second, using a dedicated amber color.

When the damage effect ends or kills the target, any remaining accumulated damage is displayed immediately.

Relevant settings:

- **Show damage over time:** Enable or disable damage over time indicators.
- **Damage over time interval:** Configure how frequently accumulated damage is displayed.
- **Damage over time end:** Configure the inactivity threshold used to determine when a damage effect has ended.

## Colors

![Cryolator damage displayed in ice blue with damage type coloring enabled, alongside a red critical hit](assets/cryolator-damage-type.jpg)

Floating Damage VR supports two independent coloring modes. Every color can be customized individually.

- **Color crits, sneak attacks and damage over time** (enabled by default): Distinguishes special hit types from normal damage.
- **Color by damage type** (disabled by default): Colors each hit according to its primary damage type.

### Color Priority

When multiple coloring rules apply to the same damage number, the following priority determines its color:

1. Damage over time
2. Critical hit
3. Sneak attack
4. Damage type
5. Normal damage

For example, a critical hit from a laser weapon appears in the critical hit color rather than the energy damage color when both coloring modes are enabled.

### Default Colors

| Color | Default | Used for |
| --- | --- | --- |
| Normal | White | Damage without another applicable color |
| Crit | Brick red | Critical hits |
| Sneak attack | Pale gold | Sneak attacks |
| Damage over time | Amber | Burning, poison and bleeding |
| Blocked damage | Gray | Damage absorbed by armor and resistances |
| Physical | Warm white | Bullets, blades and blunt damage |
| Energy | Cyan | Lasers and plasma |
| Fire | Orange | Flamers, the Shishkebab and incendiary weapons |
| Cryo | Ice blue | The Cryolator and cryo mines |
| Electrical | Purple | The Tesla Rifle and electrical damage |
| Radiation | Yellow-green | The Gamma Gun and radiation damage |
| Poison | Green | Poison damage |

## Where Numbers Show

Damage numbers are rendered in world space, with configurable positioning, visibility and occlusion behavior.

### Number Position

- **Where it hit (default):** Numbers appear at the actual point of impact.
- **Above the head:** Numbers appear above the target's head, regardless of where the hit landed.

Damage events without a specific impact location, such as explosions and damage over time, are displayed around the target's torso or above its head, depending on the selected positioning mode.

### Visibility and Occlusion

Two independent settings control how damage numbers interact with the environment:

- **Only targets you can see (enabled by default):** Prevents damage numbers from appearing for targets obscured by walls or other cover. Bodies and glass are not considered cover.
- **Hide behind the world (disabled by default):** Allows world geometry to occlude damage numbers. When disabled, numbers render in front of world geometry for improved readability.

The first setting determines whether a damage number is generated. The second determines whether an existing number can be visually obscured by objects in the world.

### Maximum Distance

**Max distance** controls how far away damage numbers can appear. The default is 60 meters.

The distance limit does not apply when looking through a scope.

Distance and line-of-sight checks are performed when a damage number appears, rather than continuously throughout its lifetime.

## Through a Scope

![Damage displayed through a magnified rifle scope](assets/through-scope.jpg)

Floating Damage VR includes dedicated scope rendering support.

When looking through a supported scope, damage numbers are rendered directly on the scope lens, aligned with the magnified target rather than its unmagnified world-space position.

Numbers maintain a consistent apparent size regardless of scope magnification.

The **Scope size** setting under **Advanced** controls the size of scoped damage numbers relative to normal world-space damage numbers.

## Size and Motion

Damage indicators are designed to remain readable and visually consistent in VR while providing configurable animation and scaling.

- **Distance-independent scaling:** Numbers maintain a consistent apparent size regardless of their distance from the player.
- **Damage-based scaling:** Larger hits can generate larger numbers, making high-damage attacks more visually distinctive.
- **Critical hit scaling:** Critical hits can receive an additional size boost.
- **Floating animation:** Numbers gradually drift away from their initial position before fading out.
- **Game-time synchronization:** Animations follow game time, slowing down during VATS and freezing while the game is paused.
- **Display limits:** Configurable limits prevent excessive visual clutter. By default, up to 15 numbers per target and 50 numbers overall are displayed. When these limits are exceeded, the oldest numbers fade out first.

### Fine-Tuning

| Setting | Effect |
| --- | --- |
| **Text size** | Base size of damage numbers. |
| **Size by damage** | Enables scaling based on the amount of damage dealt. |
| **Size growth** | Controls how strongly damage affects number size. |
| **Crit size boost** | Additional size multiplier for critical hits. |
| **Max size** | Limits damage-based size growth. |
| **Lifetime** | How long a damage number remains visible. |
| **Drift** | How far a number moves during its lifetime. Set to `0` for stationary numbers. |
| **Scope size** | Relative size of numbers displayed through scopes. |

Damage-based scaling is intentionally subtle by default. If you prefer larger numbers for particularly powerful hits, increase **Max size**, followed by **Size growth** or **Crit size boost**.

## Config File

All settings are also available in a TOML configuration file.

The configuration file supports live reloading: changes are automatically applied when the file is saved while the game is running.

**Configuration file:**

```text
%USERPROFILE%\Documents\My Games\Fallout4VR\Mods_Config\FloatingDamageVR\FloatingDamageVR.toml
```

**Log file:**

```text
%USERPROFILE%\Documents\My Games\Fallout4VR\F4SE\FloatingDamageVR.log
```

The configuration file is automatically generated when the game is first launched with the mod installed. Each setting includes an explanatory comment and its supported value range.

### TOML Format

When editing the configuration file manually:

- Boolean values use `true` or `false`.
- String values are enclosed in quotation marks, such as `"individual"`.
- Floating-point values include a decimal point, such as `1.0`.
- Colors use RGB values, such as `{ rgb = [255, 255, 255] }`.

### Configuration Reference

| Setting | Section → key | Default | Range |
| --- | --- | --- | --- |
| Show damage numbers | `[General]` → `bEnabled` | `true` | |
| Whose damage | `[General]` → `sSources` | `"allies"` | `player`, `allies`, `everyone` |
| Numbers per target | `[General]` → `sMode` | `"individual"` | `individual`, `accumulated` |
| Show damage over time | `[General]` → `bDamageOverTime` | `true` | |
| Show blocked damage | `[General]` → `bBlockedDamage` | `false` | |
| Only targets you can see | `[General]` → `bLineOfSight` | `true` | |
| Hide behind the world | `[General]` → `bHideBehindWorld` | `false` | |
| Max distance | `[General]` → `fMaxDistance` | `60.0` | 10–200 m |
| Text size | `[Look]` → `fTextScale` | `0.6` | 0.2–1.5 |
| Size by damage | `[Look]` → `bSizeByDamage` | `true` | |
| Number position | `[Look]` → `sAnchor` | `"hit"` | `hit`, `head` |
| Show crit and sneak tags | `[Look]` → `bTagCritSneak` | `true` | |
| Show body part tag | `[Look]` → `bTagBodyPart` | `false` | |
| Color crits, sneak attacks and damage over time | `[Look]` → `bColorHitKind` | `true` | |
| Color by damage type | `[Look]` → `bColorByDamageType` | `false` | |
| Merge pellets | `[Look]` → `bMergePellets` | `false` | |
| Lifetime | `[Advanced]` → `fLifetime` | `1.6` | 0.5–5 s |
| Drift | `[Advanced]` → `fDriftScale` | `1.5` | 0–3 |
| Max numbers per target | `[Advanced]` → `iMaxPerTarget` | `15` | 1–30 |
| Max numbers in all | `[Advanced]` → `iMaxTotal` | `50` | 5–100 |
| Damage over time interval | `[Advanced]` → `fDotInterval` | `1.0` | 0.25–3 s |
| Damage over time end | `[Advanced]` → `fDotIdle` | `0.25` | 0.1–1 s |
| Push-out fade | `[Advanced]` → `fEvictionFade` | `0.15` | 0–0.5 s |
| Lift toward you | `[Advanced]` → `fLiftCm` | `11.0` | 0–50 cm |
| Size growth | `[Advanced]` → `fSizeGrowth` | `0.15` | 0–1 |
| Crit size boost | `[Advanced]` → `fCritSizeBoost` | `1.15` | 1–2 |
| Max size | `[Advanced]` → `fMaxSize` | `2.2` | 1–5 |
| Scope size | `[Advanced]` → `fScopeScale` | `1.7` | 1–3 |
| Accumulated: move distance | `[Advanced]` → `fAccumulatedMoveCm` | `180.0` | 10–300 cm |
| Accumulated: move time | `[Advanced]` → `fAccumulatedMoveTime` | `0.2` | 0–1 s |

Individual color values are stored in the `[Colors]` section.

The `[Debug]` section provides additional logging and debugging functionality through [FO4-CommonFramework](https://github.com/ArthurHub/FO4-CommonFramework). See the framework's [Debug Configuration Guide](https://github.com/ArthurHub/FO4-CommonFramework/blob/main/docs/debug-config.md) for details.
