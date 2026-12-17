# Floating Damage VR

[![standard-readme compliant](https://img.shields.io/badge/readme%20style-standard-brightgreen.svg?style=flat-square)](https://github.com/RichardLitt/standard-readme)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue.svg?style=flat-square)](LICENSE)

> A Fallout 4 VR F4SE plugin that shows the damage of every hit as a number floating in the world, right where it landed.

Shoot a raider and see the health it lost appear at the wound, drift slowly down and fade. Crits, sneak attacks and burning stand out by color, and numbers stay readable at any distance, even through a scope. It works as installed, and every setting applies live from the headset. It is an F4SE plugin (`FloatingDamageVR.dll`) built on the [FO4 Common Framework](https://github.com/ArthurHub/FO4-CommonFramework).

[![Watch the showcase video on YouTube](docs/assets/showcase-video.jpg)](https://youtu.be/MZUUE2ktLxI)

[Watch the showcase video on YouTube](https://youtu.be/MZUUE2ktLxI)

## Table of Contents

- [Features](#features)
- [Install](#install)
- [Usage](#usage)
- [Development](#development)
- [Maintainers](#maintainers)
- [Contributing](#contributing)
- [Support](#support)
- [Acknowledgements](#acknowledgements)
- [License](#license)

## Features

- **The real damage:** the health the target lost, after armor, the body part hit and the game's difficulty. You can also show what armor absorbed, in gray beside it.
- **Crits and sneak attacks** in their own colors, tagged `CRIT` and `SNEAK`. The body part hit can be tagged too: `HEAD`, `ARM`, `LEG`.
- **Damage type colors:** optional colors for energy, fire, cryo, electrical, radiation and poison.
- **Damage over time:** fire, poison and bleeding show about one number a second, in their own color.
- **One number per hit, or a running total:** let each target's hits add up in one number, or merge only the pellets of a shotgun blast.
- **Whose damage:** yours, yours and your companions', or everyone's.
- **Scopes:** through a scope, numbers show on the lens, over the magnified target.
- **Made for VR:** numbers keep their size at any distance, and slow down with the game in VATS. Targets hidden behind cover show none.
- **In-game settings** in Mods Config FO4 VR: size, colors, position, lifetime, drift, limits and more, all applied live.

| | |
| --- | --- |
| ![Energy hits with body part tags, and a red critical head shot](docs/assets/energy-hits-tags.jpg) | ![Cryolator hits colored by damage type](docs/assets/cryolator-damage-type.jpg) |
| ![A running total on a Mirelurk Queen, with the blocked damage in gray](docs/assets/accumulated-total.jpg) | ![A hit seen through a rifle scope](docs/assets/through-scope.jpg) |
| ![A Flamer sweeping a crowd, with a number on everyone it hits](docs/assets/flamer-crowd.jpg) | ![A Super Sledge hit to the torso](docs/assets/super-sledge-torso.jpg) |

## Install

### Requirements

- [F4SE VR](https://f4se.silverlock.org/)
- [VR Address Library for F4SEVR Plugins](https://www.nexusmods.com/fallout4/mods/64879)
- [Mods Config FO4 VR](https://www.nexusmods.com/games/fallout4/mods/110945) for the in-game settings. Without it, the settings are only in the config file.

Install the [Nexus Mods](https://www.nexusmods.com/games/fallout4/mods/112690) package with your mod manager, or extract it into the game's `Data` folder. There is no ESP, so load order doesn't matter, and you can add or remove the mod in the middle of a playthrough.

### Compatibility

- Mods that add weapons or enemies, or change damage, should need no patch: the numbers show the damage the game deals.
- Scope mods that keep the game's scope view, like Scopes Framework, work. With one that draws its own lens, like True Scopes, numbers show as if you weren't scoped.

## Usage

Go shoot something: the defaults need no setup. To change how the numbers look, open Mods Config FO4 VR (hold both thumbsticks pressed in) and pick **Floating Damage VR**.

- [Usage and Configuration Guide](docs/README.md): what the numbers mean, and every setting
- [FAQ and Troubleshooting](docs/faq.md)
- [Changelog](docs/changelog.md)

## Development

```sh
git clone https://github.com/ArthurHub/F4VR-Floating-Damage.git
cd F4VR-Floating-Damage
git submodule update --init --recursive
cmake --preset default
cmake --build --preset release
```

It needs Visual Studio 2022 or 2026 (x64, C++ desktop workload), CMake 4.2+ and `VCPKG_ROOT`. The framework's [Creating a new mod](https://github.com/ArthurHub/FO4-CommonFramework/blob/main/docs/creating-a-new-mod.md) has the toolchain.

- The `default` preset is for Visual Studio 2026, and `vs2022` for 2022.
- `ctest --test-dir build -C Release --output-on-failure` runs the unit tests, which don't need the game.
- `cmake --build --preset package` builds the versioned `.7z` in `build/package/`.
- `cmake --build --preset tracy` is a Release build whose timed sections are also [Tracy](https://github.com/wolfpld/tracy) zones.

The architecture is in [CLAUDE.md](CLAUDE.md), the terms in [GLOSSARY.md](GLOSSARY.md), and the design in [the v1 spec](docs/tickets/floating-damage/spec.md).

## Maintainers

- [@ArthurHub](https://github.com/ArthurHub)

## Contributing

PRs accepted. For larger changes, please open an issue first to discuss what you would like to change.

Code style is enforced by clang-format for C++ and Prettier for JSON through pre-commit: run `pre-commit install` once after cloning. A Release build, the unit tests and pre-commit run on GitHub for every push and pull request to `main`.

## Support

If you like my work, consider helping out.

[![become a patron](https://theartofdev.wordpress.com/wp-content/uploads/2025/06/become_a_patron_button.png)](https://patreon.com/theartofdev)

## Acknowledgements

This mod is built on the work of the Fallout VR modding community and public code.

- Ryan, rsm, McKenzie, alandtse, devartificial, and the other [CommonLibVR](https://github.com/alandtse/CommonLibVR/tree/vr) contributors.
- kassent's Floating Damage and Damage Widgets for flat Fallout 4, and Floating Damage NG for Skyrim, for design inspiration.
- alandtse and RollingRock for [devbench](https://github.com/ArthurHub/devbench), which the mod is tested with in the running game.

## License

[GPL-3.0-or-later](LICENSE) WITH [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS.md).
Specifically, the Modded Code is Fallout 4 and Fallout 4 VR, and the Modding Libraries are
[F4SE and F4SEVR](https://f4se.silverlock.org/) and Windows.

© 2026 Arthur T
