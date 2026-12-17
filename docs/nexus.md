# Short description

See the actual damage you deal with floating damage numbers right where your hits land. Distinct colors for critical hits, sneak attacks, damage types and more. Built for VR, with scope support and extensive live in-game customization.

# Full description

[center][size=4][b]Showcase Video[/b][/size][/center]
[center][youtube]MZUUE2ktLxI[/youtube][/center]

[size=3]See exactly how much damage you're dealing without taking your eyes off the fight.

Floating Damage VR displays damage numbers directly in the world, right where your hits land. Numbers drift slowly down from the point of impact before fading away, with distinct colors for critical hits, sneak attacks, damage types and damage over time.

Designed specifically for VR, numbers remain readable at any distance, work through scopes, and respect line of sight. Everything is highly customizable, with settings that take effect immediately without leaving the game.

Works out of the box. Customize as much or as little as you like.[/size]

[center][url=https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/energy-hits-tags.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/energy-hits-tags.jpg[/img][/url] [url=https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/cryolator-damage-type.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/cryolator-damage-type.jpg[/img][/url][/center]

[size=4][b]Features[/b][/size]

[size=3][b][color=#ffd966]Detailed Damage Feedback[/color][/b][/size]
[list]
[*][size=3][b]Actual damage dealt:[/b] Displays the health lost by the target after accounting for armor, resistances, hit location and game difficulty.[/size][/*]
[*][size=3][b]Critical hits and sneak attacks:[/b] Distinct colors and optional CRIT and SNEAK indicators.[/size][/*]
[*][size=3][b]Damage over time:[/b] Burning, poison and bleeding damage displayed in a dedicated color, aggregated into roughly one number per second.[/size][/*]
[*][size=3][b]Damage types (optional):[/b] Distinct colors for energy, fire, cryo, electrical, radiation and poison damage.[/size][/*]
[*][size=3][b]Hit location (optional):[/b] HEAD, ARM or LEG indicators beneath the damage number.[/size][/*]
[*][size=3][b]Blocked damage (optional):[/b] Damage absorbed by armor and resistances displayed in gray alongside the actual damage dealt.[/size][/*]
[/list]

[size=3][b][color=#ffd966]Extensive Customization[/color][/b][/size]
[list]
[*][size=3][b]Individual or accumulated damage:[/b] Display every hit individually or show a running damage total per target. Particularly useful for automatic weapons.[/size][/*]
[*][size=3][b]Shotgun damage:[/b] Display individual pellet damage or combine the entire blast into a single number.[/size][/*]
[*][size=3][b]Damage source filtering:[/b] Show only your damage, damage dealt by you and your companions, or damage dealt by everyone.[/size][/*]
[*][size=3][b]Number placement:[/b] Display numbers directly at the point of impact or above the target's head.[/size][/*]
[*][size=3][b]Appearance and animation:[/b] Customize size, colors, duration, floating distance and the maximum number of simultaneous damage indicators.[/size][/*]
[/list]

[size=3][b][color=#ffd966]Built for VR[/color][/b][/size]
[list]
[*][size=3][b]Distance-independent readability:[/b] Numbers maintain a consistent apparent size regardless of how far away the target is.[/size][/*]
[*][size=3][b]Scope support:[/b] Damage numbers render directly over the magnified target when looking through a scope.[/size][/*]
[*][size=3][b]VATS support:[/b] Damage number animations slow down naturally with the game.[/size][/*]
[*][size=3][b]Line-of-sight awareness:[/b] Numbers are hidden when targets are obscured by cover, preventing them from revealing enemies behind obstacles.[/size][/*]
[*][size=3][b]Minimal performance overhead:[/b] Less than 0.1 ms per frame on average with 30 damage numbers on screen.[/size][/*]
[/list]

[center][url=https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/accumulated-total.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/accumulated-total.jpg[/img][/url] [url=https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/through-scope.jpg][img width=355]https://raw.githubusercontent.com/ArthurHub/F4VR-Floating-Damage/main/docs/assets/through-scope.jpg[/img][/url][/center]

[size=4][b]Settings[/b][/size]

[size=3]All settings can be configured directly in VR through [url=https://www.nexusmods.com/games/fallout4/mods/110945]Mods Config FO4 VR[/url].

Simply [b][color=#ffd966]press and hold both thumbsticks[/color][/b] and select [b]Floating Damage VR[/b].

Every change takes effect immediately, even in the middle of combat. No restarting the game or reloading a save.

Settings can also be edited directly in FloatingDamageVR.toml, with changes automatically applied when the file is saved while the game is running:[/size]

[code]%USERPROFILE%\Documents\My Games\Fallout4VR\Mods_Config\FloatingDamageVR[/code]

[size=4][b]Installation[/b][/size]

[size=3][b]Requirements[/b][/size]
[list]
[*][size=3][url=https://f4se.silverlock.org/]F4SEVR[/url][/size][/*]
[*][size=3][url=https://www.nexusmods.com/fallout4/mods/64879]VR Address Library[/url][/size][/*]
[*][size=3][url=https://www.nexusmods.com/games/fallout4/mods/110945]Mods Config FO4 VR[/url] (for in-game configuration)[/size][/*]
[/list]

[size=3][b]Installation Steps[/b][/size]
[list=1]
[*][size=3]Install using your preferred mod manager, or manually extract the files into the game's Data folder.[/size][/*]
[*][size=3]Launch the game and enjoy![/size][/*]
[/list]

[size=3]No ESP, no load order considerations. Safe to install or uninstall mid-playthrough.[/size]

[size=4][b]Compatibility[/b][/size]
[list]
[*][size=3][b]Weapons, enemies and combat overhauls:[/b] The mod displays the actual damage dealt by the game, so mods that introduce new weapons, enemies or damage mechanics should work without compatibility patches.[/size][/*]
[*][size=3][b]Scope mods:[/b] Compatible with mods that retain the game's native scope view, such as Scopes Framework. For mods that implement their own lens rendering, such as True Scopes, damage numbers fall back to standard world-space rendering.[/size][/*]
[/list]

[size=4][b]Documentation[/b][/size]
[list]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Floating-Damage/blob/main/docs/README.md]Usage and Configuration Guide[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Floating-Damage/blob/main/docs/faq.md]FAQ and Troubleshooting[/url][/size][/*]
[*][size=3][url=https://github.com/ArthurHub/F4VR-Floating-Damage/blob/main/docs/changelog.md]Changelog[/url][/size][/*]
[/list]

[size=4][b]My Other VR Mods[/b][/size]
[list]
[*][size=3][url=https://www.nexusmods.com/fallout4/mods/99342]Immersive Flashlight VR[/url]: A fully customizable, immersive flashlight you can hold, wear or mount on your weapon.[/size][/*]
[*][size=3][url=https://www.nexusmods.com/fallout4/mods/94647]Comfort Swim VR[/url]: A more comfortable swimming experience designed for VR.[/size][/*]
[/list]

[size=4][b]Source Code[/b][/size]

[size=3]Floating Damage VR is open source under the GPL-3.0-or-later license.

[url=https://github.com/ArthurHub/F4VR-Floating-Damage]GitHub: ArthurHub/F4VR-Floating-Damage[/url][/size]

[size=4][b]Support[/b][/size]

[size=3]If you enjoy my mods and would like to support their continued development, consider supporting me on [url=https://patreon.com/theartofdev]Patreon[/url].[/size]

[url=https://patreon.com/theartofdev][img]https://camo.githubusercontent.com/932ed7c82e6cf6c653059af7f533f1aba02ce4f3da0238f3a95da5815985ee2f/68747470733a2f2f7468656172746f666465762e776f726470726573732e636f6d2f77702d636f6e74656e742f75706c6f6164732f323032352f30362f6265636f6d655f615f706174726f6e5f627574746f6e2e706e67[/img][/url]

[size=4][b]Credits / Thanks[/b][/size]
[list]
[*][size=3][b]Cyberpunk 2077[/b] — the primary inspiration for the visual design and behavior of the floating damage numbers.[/size][/*]
[*][size=3]kassent's Floating Damage and Damage Widgets for flat Fallout 4, and Floating Damage NG for Skyrim, for additional design inspiration.[/size][/*]
[*][size=3]Ryan McKenzie, alandtse, devartificial, and all other CommonLib contributors. This mod is built on my fork, [url=https://github.com/ArthurHub/FO4-CommonLib]FO4-CommonLib[/url], which extends CommonLib with improved VR support and cross-version compatibility.[/size][/*]
[*][size=3]alandtse and RollingRock for [url=https://github.com/ArthurHub/devbench]devbench[/url], used for live in-game testing and development.[/size][/*]
[/list]
