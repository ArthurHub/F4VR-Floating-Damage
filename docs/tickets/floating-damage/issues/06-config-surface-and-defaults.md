# Config surface and defaults

Type: grilling
Status: resolved
Blocked by: 03, 05, 07

## Question

What is v1's config surface? Cover:

- The TOML keys in `[FloatingDamageVR]` for every option in [v1 behavior and options](01-v1-behavior-and-options.md), with their types, defaults and ranges.
- Which values are exposed to players, and which stay as tuning constants.
- The layout of the Mods Config FO4 VR page (`data/mod/ModsConfigFO4/Config/FloatingDamageVR/spec.json`): its sections and order, and which options are hidden behind an advanced section.

Defaults come from the hook facts in [03](03-hook-and-hit-data-on-vr.md) (merging is per frame, so there is no window to tune) the tuned values in [05](05-look-and-motion.md) (motion, size, style), and the tick grouping in [07](07-dot-tick-grouping.md).

## Answer

Settled with the user, 2026-12-13.

**Two tiers.** A value is either a player option, in the TOML and on the Mods Config page, or a constant in code. No key lives only in the TOML. The constants:
- the motion direction (the lower half, 190°–350°), its easing (power 2.5) and travel time (8.96 s), which shape the motion tuned in [05](05-look-and-motion.md);
- the drop shadow;
- the fade start, at 56% of the lifetime.

Everything applies live: the mod reads every value on each config reload.

### TOML

The file mirrors the page: `[General]`, `[Look]`, `[Colors]`, `[Advanced]`, then the framework's `[Debug]`. The main section is `[General]`, not the mod's name: `Config.cpp`'s `DEFAULT_SECTION` becomes `"General"`. The framework reads no section named after the mod, and the repo's CLAUDE.md line saying the main section must match `NAME` changes with it. `iVersion` stays 1, as the file has never shipped. A string choice is a lowercase word.

| Section | Key | Default | Range | Meaning |
|---|---|---|---|---|
| General | `bEnabled` | true | | Off stops new Damage Numbers; numbers already shown finish |
| | `sSources` | `"player"` | `player`, `allies`, `everyone` | The Sources shown ([01](01-v1-behavior-and-options.md)). What counts as an ally is still fog on the map |
| | `bDamageOverTime` | true | | Ticks get Damage Numbers ([07](07-dot-tick-grouping.md)) |
| | `bBlockedDamage` | false | | |
| | `bLineOfSight` | true | | |
| | `bHideBehindWorld` | false | | The occluded layer instead of drawing on top |
| | `fMaxDistance` | 60.0 | 10–200 | Meters from the HMD, at 70 game units a meter |
| Look | `fTextScale` | 1.0 | 0.5–2.0 | Multiplies the baseline size and the cap |
| | `bSizeByDamage` | true | | The log curve |
| | `sAnchor` | `"hit"` | `hit`, `head` | |
| | `bTagCritSneak` | false | | The `CRIT` and `SNEAK` text Tags |
| | `bTagBodyPart` | false | | The body-part text Tag |
| | `bColorCritSneak` | true | | |
| | `bColorByDamageType` | false | | The saturated type palette was never seen in the headset |
| | `fLifetime` | 1.6 | 0.5–5 | Seconds; the fade starts at 56% of it |
| | `fDriftScale` | 1.0 | 0–3 | A multiplier on the drift distance; 0 hovers |
| Colors | `cNormal` | `rgb = [255, 255, 255]` | | |
| | `cCrit` | `rgb = [190, 85, 75]` | | |
| | `cSneak` | `rgb = [225, 205, 150]` | | |
| | `cBlocked` | `rgb = [165, 165, 165]` | | |
| | `cPhysical`, `cEnergy`, `cFire`, `cCryo`, `cElectrical`, `cRadiation`, `cPoison` | 01's palette | | |
| Advanced | `iMaxPerTarget` | 10 | 1–30 | |
| | `iMaxTotal` | 30 | 5–100 | |
| | `bMergePellets` | true | | |
| | `fDotInterval` | 1.0 | 0.25–3 | Seconds between a stream's numbers |
| | `fDotIdle` | 0.25 | 0.1–1.0 | Seconds without a Tick that end a stream |
| | `fEvictionFade` | 0.15 | 0–0.5 | Seconds |
| | `fLiftCm` | 11.0 | 0–50 | The lift toward the HMD at spawn (8 game units) |
| | `fSizeGrowth` | 0.15 | 0–1 | Size added per tenfold damage |
| | `fCritSizeBoost` | 1.15 | 1–2 | |
| | `fMaxSize` | 2.2 | 1–5 | The size cap, before `fTextScale` |

Colors are framework color keys without alpha: the fade owns the alpha.

### Mods Config page

One page, the front page, with `applies` `live`:

1. The version line.
2. **About.**
3. **General**, **Look**, **Colors**: open sections with their keys, in the TOML's order.
4. **Advanced**: folded shut.
5. **Developer**: folded shut, as now (log level, debug draw).

- The crit and sneak colors show only while `bColorCritSneak` is on, the seven type colors only while `bColorByDamageType` is on, and `fDotInterval` and `fDotIdle` only while `bDamageOverTime` is on.
- `sSources` and `sAnchor` are steppers, with a `help` for each option.
- Numbers are sliders with units (`m`, `s`, `cm`); colors are `cf.color` rows with `"alpha": false`.
- No Help section until the mod has a wiki URL.
