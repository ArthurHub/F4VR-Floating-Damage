# FAQ and Troubleshooting

Frequently asked questions, troubleshooting steps and compatibility information.

- [Usage and Configuration Guide](README.md)
- [Installation and Requirements](../README.md)
- [Changelog](changelog.md)

Click any question below to expand its answer.

## Contents

- [Getting Started](#getting-started)
- [Missing Damage Numbers](#missing-damage-numbers)
- [Damage Calculation](#damage-calculation)
- [Appearance and Customization](#appearance-and-customization)
- [Compatibility and Performance](#compatibility-and-performance)

## Getting Started

<details>
  <summary>Where are the settings?</summary>

All settings are available directly in VR through [Mods Config FO4 VR](https://www.nexusmods.com/games/fallout4/mods/110945).

Press and hold both thumbsticks to open the configuration menu, then select **Floating Damage VR**.

Settings can also be edited manually in the configuration file. Changes are automatically applied when the file is saved while the game is running.

- Config: `%USERPROFILE%\Documents\My Games\Fallout4VR\Mods_Config\FloatingDamageVR\FloatingDamageVR.toml`
- Log: `%USERPROFILE%\Documents\My Games\Fallout4VR\F4SE\FloatingDamageVR.log`

See [Settings](README.md#settings) for more information.

</details>

<details>
  <summary>Do I need Mods Config FO4 VR?</summary>

No. Floating Damage VR works independently and requires no configuration to get started.

Without Mods Config FO4 VR, you can still customize every setting by editing the TOML configuration file. Mods Config FO4 VR is only required for the in-game configuration interface.

</details>

<details>
  <summary>Can I install or uninstall the mod mid-playthrough?</summary>

Yes. The mod has no ESP, no scripts, and stores no data in your save files.

It can be installed, updated or removed at any point during a playthrough.

</details>

<details>
  <summary>How do I reset the settings to their defaults?</summary>

To reset an individual setting, use the **Reset** button at the end of its row in Mods Config.

To reset all settings, close the game and delete `FloatingDamageVR.toml`. A new configuration file with the default settings will be generated the next time the game starts.

</details>

## Missing Damage Numbers

<details>
  <summary>No damage numbers appear at all</summary>

First, verify that the plugin is loading correctly. The following log file is generated each time the game starts with the plugin loaded:

`%USERPROFILE%\Documents\My Games\Fallout4VR\F4SE\FloatingDamageVR.log`

- **No log file, or an outdated log:** F4SE VR may not be loading the plugin. Make sure you are launching the game through [F4SE VR](https://f4se.silverlock.org/), the mod is enabled in your mod manager, and the [VR Address Library](https://www.nexusmods.com/fallout4/mods/64879) is installed.
- **An up-to-date log:** Verify that **Show damage numbers** is enabled and that the target is within **Max distance**.

If the problem persists, check the log for errors or [report an issue on GitHub](https://github.com/ArthurHub/F4VR-Floating-Damage/issues).

</details>

<details>
  <summary>Why do some hits not display damage numbers?</summary>

There are several possible reasons:

- **Line of sight:** The target was obscured by cover. Disable **Only targets you can see** to display damage against obscured targets.
- **Distance:** The target was beyond **Max distance** (60 meters by default).
- **Zero damage:** The hit was fully absorbed by armor or resistances, or the target was already dead.
- **Damage source filtering:** The damage was dealt by a source excluded by your **Whose damage** setting.
- **Display limits:** During particularly busy combat, older numbers may fade early to make room for new ones. Increase **Max numbers per target** or **Max numbers in all** in Advanced if needed.

See [Whose Damage Shows](README.md#whose-damage-shows) and [Where Numbers Show](README.md#where-numbers-show) for more information.

</details>

<details>
  <summary>Why don't my turrets and settlers generate damage numbers?</summary>

Only companions and other followers are considered allies for damage source filtering. Settlers, turrets and friendly factions are not included.

Set **Whose damage** to **Everyone's** to display their damage as well. This also includes damage dealt by enemies to other targets.

</details>

<details>
  <summary>Can I see the damage I receive?</summary>

No. Damage indicators are displayed on other targets only. Damage received by the player is not displayed.

</details>

## Damage Calculation

<details>
  <summary>Why doesn't the displayed damage match my weapon's damage in the Pip-Boy?</summary>

The Pip-Boy displays your weapon's damage before target-specific damage modifiers are applied.

Floating Damage VR displays the actual damage dealt, accounting for factors such as armor, damage resistances, hit location and game difficulty.

Enable **Show blocked damage** to also display the amount of damage absorbed by the target's armor and resistances.

</details>

<details>
  <summary>Why can a killing blow display more damage than the target's remaining health?</summary>

Killing blows display their full damage rather than being capped at the target's remaining health.

This allows you to see the actual strength of the attack, including any overkill damage.

</details>

<details>
  <summary>Why does my shotgun generate so many small damage numbers?</summary>

By default, each shotgun pellet is treated as an individual hit.

There are two ways to reduce the number of indicators:

- Enable **Merge pellets** to combine damage from a single shotgun blast into one number per target.
- Set **Numbers per target** to **Accumulated** to display a running damage total for each target across multiple attacks.

See [Individual or Accumulated](README.md#individual-or-accumulated) for more information.

</details>

<details>
  <summary>What are the amber numbers that continue appearing after I stop attacking?</summary>

These are damage-over-time indicators, generated by effects such as burning, poison and bleeding.

Continuous damage is aggregated and displayed approximately once per second by default.

Disable **Show damage over time** to hide these numbers, customize their color in **Colors**, or adjust **Damage over time interval** in **Advanced** to change their frequency.

See [Damage Over Time](README.md#damage-over-time) for more information.

</details>

## Appearance and Customization

<details>
  <summary>The damage numbers are too small or too large</summary>

Adjust **Text size** in the **Look** section. Changes take effect immediately, so you can experiment with different sizes during combat.

Numbers maintain a consistent apparent size regardless of their distance from you.

For numbers displayed through scopes, adjust **Scope size** in **Advanced**.

</details>

<details>
  <summary>The numbers disappear before I can read them</summary>

Increase **Lifetime** in **Advanced**.

The default lifetime is 1.6 seconds and can be increased to 5 seconds.

During particularly busy combat, display limits may also cause older numbers to fade prematurely.

</details>

<details>
  <summary>Size by damage is enabled, but high-damage hits don't appear much larger</summary>

Damage-based scaling is intentionally subtle by default to maintain readability and avoid excessive visual clutter.

The default **Max size** limits how large damage numbers can become.

For more pronounced scaling, adjust the following settings in **Advanced**:

- **Max size:** Increase the maximum allowed size, for example to `4.0`.
- **Size growth:** Increase how strongly the damage amount affects number size.
- **Crit size boost:** Increase the additional size multiplier for critical hits.

Make sure **Max size** is sufficiently high to allow the other scaling settings to have an effect.

</details>

<details>
  <summary>There are too many damage numbers on screen</summary>

Several settings can help reduce visual clutter:

- Set **Numbers per target** to **Accumulated** to display running damage totals.
- Enable **Merge pellets** to consolidate shotgun damage.
- Set **Whose damage** to **Yours only**.
- Reduce **Max numbers per target** or **Max numbers in all**.
- Reduce **Lifetime** so numbers fade sooner.

All of these settings can be adjusted live in-game.

</details>

<details>
  <summary>Color by damage type is enabled, but some hits display a different color</summary>

Critical hits, sneak attacks and damage over time take precedence over damage type coloring.

When both coloring modes are enabled, colors are selected in the following priority order:

1. Damage over time
2. Critical hit
3. Sneak attack
4. Damage type
5. Normal damage

Disable **Color crits, sneak attacks and damage over time** if you prefer critical hits and sneak attacks to use their damage type colors instead. Damage over time will then use the normal damage color.

For hits containing multiple damage types, the dominant damage type determines the color. Custom damage types introduced by other mods are treated as physical damage.

See [Colors](README.md#colors) for more information.

</details>

<details>
  <summary>Why can I see damage numbers through walls?</summary>

By default, damage numbers are rendered in front of world geometry to maximize readability.

There are two independent settings that control this behavior:

- **Only targets you can see:** Determines whether a damage number is displayed based on line of sight at the time it appears.
- **Hide behind the world:** Determines whether existing damage numbers can be visually obscured by walls and other objects.

If a target moves behind cover after being hit, its existing damage numbers may remain visible until they fade.

Enable **Hide behind the world** if you want world geometry to occlude damage numbers as well.

See [Where Numbers Show](README.md#where-numbers-show) for more information.

</details>

## Compatibility and Performance

<details>
  <summary>Is it compatible with weapon mods, enemy mods and combat overhauls?</summary>

It should be compatible with most of them.

Floating Damage VR observes the actual damage dealt by the game without modifying damage calculations or combat mechanics.

Mods that introduce new weapons, enemies or damage modifiers should therefore work without compatibility patches.

</details>

<details>
  <summary>Is it compatible with scope mods?</summary>

Compatibility depends on how the scope mod implements its rendering.

- **Vanilla scopes:** Fully supported, including magnified damage number rendering.
- **Scopes Framework:** Supported, as it retains the game's native scope view.
- **True Scopes:** Uses custom lens rendering that is not recognized as the game's native scope view. Damage numbers fall back to standard world-space rendering, and **Max distance** continues to apply.

See [Through a Scope](README.md#through-a-scope) for more information.

</details>

<details>
  <summary>Does it require FRIK?</summary>

No. Floating Damage VR does not depend on FRIK.

</details>

<details>
  <summary>Does it support flat (non-VR) Fallout 4?</summary>

No. Floating Damage VR is designed specifically for Fallout 4 VR.

</details>

<details>
  <summary>What is the performance impact?</summary>

The mod is designed to have minimal performance overhead.

In testing with 30 simultaneous damage numbers and all labels enabled, the average measured overhead was less than **0.1 ms per frame**.

For comparison, at 90 FPS, the total available frame time is approximately 11.1 ms. The measured overhead represents less than 1% of that frame-time budget.

The maximum number of simultaneous damage indicators is configurable through **Max numbers per target** and **Max numbers in all**.

</details>

<details>
  <summary>How do I report a bug?</summary>

Open an [issue on GitHub](https://github.com/ArthurHub/F4VR-Floating-Damage/issues) and include:

- A description of the problem.
- Steps to reproduce it, if possible.
- Expected and actual behavior.
- Relevant mods, particularly if the issue appears to be a compatibility problem.
- Your `FloatingDamageVR.log` file.

The log file is located at:

`%USERPROFILE%\Documents\My Games\Fallout4VR\F4SE\FloatingDamageVR.log`

If the issue is reproducible, set **Log level** to **Debug** in the **Developer** section before reproducing it and collecting the log.

</details>
