# CLAUDE.md

Floating Damage VR (`FloatingDamageVR`) is a C++23 F4SE plugin for Fallout 4 VR, built on the [FO4 Common Framework](external/FO4-CommonFramework/README.md).

When a Source damages a Target, a small number floats in the world where the Hit landed (or above the Target's head): the health it lost, drifting slowly down and fading within `fLifetime` (1.6 s), with a drop shadow. Crits and sneak attacks change its color, and optionally so does the Hit's damage type (energy, fire, cryo, electrical, radiation, poison); optional Tags under it name `CRIT`, `SNEAK` or the body part hit, and Blocked Damage beside it shows what armor absorbed. Shotgun pellets can merge into one number (`bMergePellets`), or each Target can show one running total that its Hits add to while it shows (`sMode` = `accumulated`), and damage over time (fire, poison, bleed) shows about one number a second, in its own color (`cDamageOverTime`). The player picks whose damage shows (the player's own, plus allies', or everyone's), and numbers beyond `fMaxDistance` or hidden from the HMD by cover are skipped. Everything is tuned live through Mods Config FO4 VR. Terms (Hit, Tick, Damage Number, Tag, Target, Source, Blocked Damage) are [GLOSSARY.md](GLOSSARY.md)'s; the design is [docs/tickets/floating-damage/spec.md](docs/tickets/floating-damage/spec.md).

## Build and test

Needs `VCPKG_ROOT` set, Visual Studio 2022 or 2026 (x64), CMake 4.2+, and `git submodule update --init --recursive`.

```bash
cmake --preset default                                    # VS 2026; the vs2022 preset for VS 2022
cmake --build --preset release                            # or debug / tracy / package
ctest --test-dir build -C Release --output-on-failure     # the unit tests
```

- **Presets:** `default` is `cmake-dev + vcpkg + windows + vs2026`, and the `release` / `debug` / `tracy` / `package` build presets build it into `build/`. `tracy` is Release with the Tracy profiler client. In-source builds are blocked.
- **Copy to the game:** `CMakeUserPresets.json` (git-ignored, from `CMakeUserPresets.json.template`) defines a `custom` preset whose `POST_BUILD_COPY_PLUGIN` and `COPY_PLUGIN_BASE_PATH` copy the DLL and PDB to `<path>/F4SE/Plugins/` and `data/mod/`'s content to `<path>/` on each build, for each of several `;`-separated paths (the framework's `f4cf_copy_to_game`, `cmake/copy-to-game.cmake`). The data is copied on every build, even when the DLL is up to date, and only the files that changed; a file deleted from `data/mod/` stays in the game folder. `COPY_PLUGIN_CONFIGURATIONS` limits it to some configurations: `all` (default) or a list such as `Release;Tracy`.
- **Packaging** is its own target, `package_mod` (the `package` preset): it builds the plugin if needed and runs `cmake/package.cmake`, which writes a versioned `.7z` of the DLL and `data/mod/` to `build/package/`. A non-Release archive has the configuration in its name.
- **CI:** `.github/workflows/build.yml` builds Release and runs the unit tests on each push and pull request to `main`; `maintenance.yml` runs pre-commit there and commits its fixes back (a fork's pull request is only checked).

### Unit tests

Catch2, in two executables set up in [tests/CMakeLists.txt](tests/CMakeLists.txt), where a new test file and the sources it covers are listed ([the framework's guide](external/FO4-CommonFramework/docs/mod-tests.md)). `MOD_BUILD_TESTS` (ON) builds them.

- `tests/<area>/*Tests.cpp`: **plain std** logic, compiled with the sources it covers and no PCH, F4SE or CommonLibF4. The first choice: keep game-independent logic in a plain-std file of its own and test it here.
- `tests/linked/<area>/*Tests.cpp`: code that needs the framework and CommonLibF4, linked with them and the mod's embedded resources. There is no game in the process: a test that calls the game crashes with an access violation, so nodes, forms, the player and OpenVR stay out of reach.
- The mod's name and the folder start each test's CTest name (`FloatingDamageVR: linked: Config: ...`), which the VS Code Testing panel shows as a tree. A test file's name is unique across the folders.

Behavior in the game is tested by hand, in the game.

## Code style

- After editing code, run `pre-commit run --files <changed files>`: clang-format for `src/` and `tests/`, Prettier for JSON outside `data/config/`, and the repo's other checks (`.pre-commit-config.yaml`). After cloning, `pre-commit install` once.
- clang-format (`.clang-format`): 180 columns, 4-space indent, CRLF, `T* p`, indented namespaces, braces on their own line for classes, functions and namespaces.
- camelCase variables and functions, PascalCase types; all project code in `namespace floating_damage`.
- Log with the framework's `logger::trace/debug/info/warn/error`.
- Widely used includes go in the precompiled header [src/PCH.h](src/PCH.h).

## Architecture

[src/FloatingDamageVR.cpp](src/FloatingDamageVR.cpp) holds the F4SE exports, which forward to the mod class: a `ModBase` subclass (global `g_floatingDamage`) implementing the framework's lifecycle hooks:

- `onModLoaded()`: F4SE load; patches `Actor::HandleHealthDamage` (VR Actor vtable slot 0x112) for Ticks.
- `onGameLoaded()`: once, when the game finishes loading; registers the Hit sink.
- `onGameSessionLoaded()`: on a new game and on every save load; clears the pool, the Tick streams and the capture's counts.
- `onGameSessionUnloading()`: optional, before each new game and save load, while the old world is still there.
- `onFrameUpdate()`: every frame, at the main menu and while a game loads too: it drains the capture's queue first (dropping the records while no player is loaded), then returns early while `game::isPlayerLoaded()` is false.

| Component  | Files                                                 | Responsibility                                                                    |
| ---------- | ----------------------------------------------------- | --------------------------------------------------------------------------------- |
| **FloatingDamageVR**  | [src/FloatingDamageVR.h](src/FloatingDamageVR.h) / [.cpp](src/FloatingDamageVR.cpp)    | The mod class, the F4SE entry points; owns the pool and the renderer, `spawnNumber()` (the one way a Damage Number starts) and `addToTotal()` (a Hit into its Target's running total), the Tick streams, the frame update (drain the capture, age by game time, spawn the frame's Hit numbers at their spawn points and the streams' numbers at the torso or above the head (`sAnchor`), each within `fMaxDistance` and, with `bLineOfSight`, in sight of the HMD, draw), streams dropped as their Target unloads |
| **Capture** | [src/capture/DamageCapture.h](src/capture/DamageCapture.h) / [.cpp](src/capture/DamageCapture.cpp) | On the game's worker threads: the `TESHitEvent` sink reads `hitData` only into a plain `DamageRecord`, classes the Source (`player`, `ally` by the teammate flag, `other`, `none`), picks the Hit's damage type from its `damageTypes` forms' editor IDs (an energy pick refined by the weapon record's keyword), keeps the Target's handle in it as its native value (the game thread turns it back into a handle, as the Tick streams do), scales the player's Hits by the difficulty's `fDiffMultHPByPC*` (the event's `healthDamage` comes before it), and pushes it into `DamageQueue`, whose frame counter the game thread's drain advances. The `HandleHealthDamage` vtable patch (slot 0x112, the original called through the pointer `write_vfunc` returned: CommonLibF4 declares the virtual at the flat 0x110) drops each Hit's own call by a thread-local list of the frame's Hits (Target and amount, else Target alone) and queues every other health loss as a Tick, the attacker its Source. Touches no config, pool or draw |
| **Aggregation** | [src/numbers/DamageRecord.h](src/numbers/DamageRecord.h), [src/numbers/HitAggregation.h](src/numbers/HitAggregation.h) / [.cpp](src/numbers/HitAggregation.cpp) | **Plain std**, tested in `tests/numbers/`: the record, the Source classes and `sSources` (`showsSource`); a frame's Hit records through `bEnabled`, Sources, dead before and zero, pellets merged (same Source, Target, frame), the value rounded (above 0 and below 1 shows 1); `TickStreams.h` / `.cpp`: Ticks gathered per Target and Source, whole points every `fDotInterval` with the fraction carried, the rest after `fDotIdle`, a killing Tick's stream (and the Target's others) shown at once |
| **Spawn point** | [src/render/SpawnPoint.h](src/render/SpawnPoint.h) / [.cpp](src/render/SpawnPoint.cpp) | Where a number spawns before the pool's lift, with the rule and bone that placed it: with `sAnchor` = `hit`, a Hit's impact, else (an explosion, a Tick stream's number) the Target's torso: its skeleton's `COM` bone, else the center of its world bound, which a burning actor's fire particles swell; with `head`, every number above the head: 20 units × bone scale over the `Head` bone (`HeadNod` for a Protectron or Sentry Bot), else over the highest bone under `COM` (an eye stalk, an antenna), else over the bone its race's head entry targets (a dog, with no `COM`; `BodyParts`), else the root bound's top, else the position + 140; the `fMaxDistance` check |
| **Line of sight** | [src/render/LineOfSight.h](src/render/LineOfSight.h) / [.cpp](src/render/LineOfSight.cpp), [src/render/SightLine.h](src/render/SightLine.h) / [.cpp](src/render/SightLine.cpp) | `bLineOfSight`, once per spawning number on the game thread: `bhkWorld::PickObject` rays (the item-picker filter `0x02420028`) from the HMD to the raw spawn point, in the player's cell. `SightLine` (**plain std**, tested in `tests/render/`) walks the line: actors' bodies (the player's own, a companion's, the Target's) and see-through layers (glass, trigger volumes, weapons, projectiles, small debris) are stepped over, any other layer is cover; a hit within 15 units of the end is the end; no physics world means clear |
| **Number pool** | [src/numbers/NumberPool.h](src/numbers/NumberPool.h) / [.cpp](src/numbers/NumberPool.cpp) | **Plain std**, tested in `tests/numbers/`: `SpawnRequest` in, live `DamageNumber`s out; the limits and eviction, age, fade, size and drift math, and the look constants; a Target's running total (`sMode` accumulated, `addToTotal()`): a Hit sums into it, takes its look, restarts its fade (from `refreshedAt`, the drift keeps `age`) and bumps its size; it follows its Target (`Follow`: the head point, or the Target's position plus an offset), which the mod's `followTargets()` takes each frame, and a Hit over `fAccumulatedMoveCm` from it moves it to its impact (sliding over `fAccumulatedMoveTime`, 0 jumps) |
| **Renderer** | [src/render/NumberRenderer.h](src/render/NumberRenderer.h) / [.cpp](src/render/NumberRenderer.cpp) | Fills a `render::PrimitiveDraw` with each number's text and drop shadow, its Tag and Blocked Damage (as the config shows them), all oriented text in the number's view plane, taken each frame: not the framework's billboard, whose size floor of 1 would stop a number shrinking below an `fTextScale` of 0.5; colors it, and publishes to the on-top or the occluded static layer (`bHideBehindWorld`). While scoped, each number goes where the lens shows its point, in the lens plane at its unscoped size in the eye times `fScopeScale` (the same at any zoom), one off the lens hidden, all in a third static layer at `DRAW_ORDER_DEBUG` (drawn at Submit, over the lens, which covers the player-space pass) |
| **Label layout** | [src/render/LabelLayout.h](src/render/LabelLayout.h) / [.cpp](src/render/LabelLayout.cpp) | **Plain std**, tested in `tests/render/`: the Tag line's text (`CRIT`/`SNEAK`, body part), Blocked Damage's rounding, and where each sits beside its number, in the number's capital height |
| **Damage type** | [src/numbers/DamageType.h](src/numbers/DamageType.h) / [.cpp](src/numbers/DamageType.cpp) | **Plain std**, tested in `tests/numbers/`: the game's damage type editor IDs to the seven color types (unknown is physical), the weapon keywords that name the element of a weapon the game types `dtEnergy` (Cryolator, Flamer, Shishkebab, Tesla Rifle), the largest-entry pick against `physicalDamage`, and the color precedence damage over time > crit > sneak > damage type > `cNormal` (the first three with `bColorHitKind`) that the renderer's `numberColor()` maps to the config's colors |
| **Body parts** | [src/game/BodyParts.h](src/game/BodyParts.h) / [.cpp](src/game/BodyParts.cpp), [src/numbers/BodyPartName.h](src/numbers/BodyPartName.h) / [.cpp](src/numbers/BodyPartName.cpp) | A body part Tag from `damageLimb`: the Target's race `BGSBodyPartData` entry (only parts with a limb condition actor value; a foot is its leg), localized; the plain-std side dropping (shared words with the other side's name kept, any language) and upper case, tested in `tests/numbers/` |
| **Scope** | [src/game/Scope.h](src/game/Scope.h) / [.cpp](src/game/Scope.cpp) | `isScoped()`: the game's ScopeMenu is open (the vanilla scope and Scopes Framework). While scoped, numbers skip the `fMaxDistance` check. `scopeView()` reads the scope camera (`PrimaryWeaponScopeCamera`: its axes, VR `NiCamera::viewFrustum` in tangents) and the lens shown (under `ScopeParent`: the disc `render_circle:0`, or the Recon scopes' `render_square:0`; center, radius or half side, axes, the share of the image it shows) each frame on the game thread. `ScopeLens.h` / `.cpp` (**plain std**, tested in `tests/render/`) maps a world point onto the lens: its tangents in the scope camera's frustum, -1..1 on each axis, at that share of the lens's radius; none off the lens or behind the camera |
| **Game clock** | [src/game/GameClock.h](src/game/GameClock.h) / [.cpp](src/game/GameClock.cpp) | The frame's game time: `RE::BSTimer`'s `delta` (follows slowed time), 0 while `RE::UI::menuMode` says a menu pauses the game (the timer runs on through the pause menu) |
| **devbench** | [src/devbench/FloatingDamageDevBench.h](src/devbench/FloatingDamageDevBench.h) / [.cpp](src/devbench/FloatingDamageDevBench.cpp) | The tool's description; actions `spawn` (test numbers over fake Targets in front of the HMD, with crit, sneak, Blocked Damage, a Tag and a damage type, or as a Tick's number), `sight` (the line-of-sight test from the HMD to a reference's Tick spawn point, each ray's hit layer, an optional other filter), `anchor` (an actor's torso and head points with their rule and bone), `bodyparts` (a race's body parts and their Tags) and `damagetypes` (every damage type form and its color type); and `state`: the pool's numbers, recent spawns with their Tags, color, damage type and origin (hit or tick, Source class, Hits merged or Ticks gathered, exact amount, spawn rule), the open Tick streams, the capture's queue depth and drop counts, the patch's counts (Ticks, Hit calls dropped, unmatched Hits), the clock, the layer and labels drawn, the scope lens mapped onto (and the numbers off it), the config as read. Perf sites: `hitSink`, `tickPatch` (worker threads), `drainCapture`, `advancePool`, `spawnHitNumbers` / `aggregateHits`, `spawnTickNumbers` / `updateStreams`, `lineOfSight`, `NumberRenderer::draw` |
| **Config** | [src/Config.h](src/Config.h) / [.cpp](src/Config.cpp) | The mod's TOML config through `ConfigBase` (global `g_config`), reloaded live      |

### Config

[data/config/FloatingDamageVR.toml](data/config/FloatingDamageVR.toml) is the shipped config. It is embedded in the DLL (resource `IDR_CONFIG`) and written on first run to `%USERPROFILE%\Documents\My Games\Fallout4VR\Mods_Config\FloatingDamageVR\FloatingDamageVR.toml`.

- The main section is `[General]`, not the mod's `NAME` (which names the file only): `Config::DEFAULT_SECTION`, which `onModLoaded()` also hands to devbench as its config actions' default section. Then `[Look]`, `[Colors]` and `[Advanced]`, in the order of the Mods Config page, and the framework's `[Debug]`.
- String choices (`sSources`, `sMode`, `sAnchor`) are lowercase words read into enums (`ShownSources`, `NumberMode`, `NumberAnchor`); an unknown word is the default. Numbers are clamped to their Mods Config slider's range. Colors are `c` keys, `{ rgb = [r, g, b] }`, read with `getColorValue`, no alpha. `sizeGrowth` holds the effective value: 0 while `bSizeByDamage` is off.
- `fScopeScale` (`[Advanced]`, 1.7) is a scoped number's size in the eye over an unscoped one's, the same at any zoom: at 1 a number on the lens is as big as unscoped (measured equal in the game), but text on a small disc close to the eye reads smaller, and 1.7 was tuned in the headset. Not a zoom-scaled size: magnifying the number with the image made it read too big, more so the stronger the scope.
- `[Debug]` holds the framework's keys (log level and pattern, flow flags, data dumps, debug draw): [debug-config.md](external/FO4-CommonFramework/docs/debug-config.md).
- To add a value: a member in `Config.h`, a read in `Config::loadConfigInternal()` (`config[SECTION]["key"].value_or(default)`, the default for a key that is missing or of another type), and the key in the shipped file. Write a float with a decimal point (`1.0`), a string in quotes, and a Windows path in single quotes (`'Textures\FloatingDamageVR\icon.dds'`), where a backslash is not an escape.
- The file is watched and reloaded on change, applied at the start of the next frame, and `loadConfigInternal()` only reads values (an override loads on its setter's thread). Anything that calls into the engine goes in a `subscribeForConfigChangedEvent` callback, which runs on the game thread before the next frame, or in `onFrameUpdate()`.
- Bump `iVersion` in `[Debug]` when the shipped file changes, so existing users' files are migrated; a value whose type changes is left to `updateConfigToLatestVersionCustom`. Saves go through `saveConfigValue(s)`, which change only the values and keep the file's comments and layout.

### Mod data

`data/mod/` is the mod's game `Data` tree, packaged beside the DLL. It ships none of the framework's assets (`Meshes\<mod>\f4cf\`, `Textures\<mod>\f4cf\`: activation spheres, binding-prompt icons, shared VR UI icons), as the mod uses none of those features. A feature that needs them copies them from `external/FO4-CommonFramework/mod-template/data/mod/`, renamed to `FloatingDamageVR`.

`data/mod/ModsConfigFO4/Config/FloatingDamageVR/spec.json` is the mod's page in Mods Config FO4 VR, a config spec of the settings in the TOML. A key added to, renamed in or removed from the TOML changes its row there, with the same default, which pre-commit's `config-spec-check` checks ([the config spec guide](https://github.com/ArthurHub/FO4-Mods-Config/blob/main/docs/for-mod-authors/README.md)).

## Framework

The framework's [CLAUDE.md](external/FO4-CommonFramework/CLAUDE.md) maps its subsystems and lists its traps: most bugs come from running code on the wrong thread (the render, config load, OpenVR and devbench threads) or from a lifetime that ends too soon. Read the matching README, under `external/FO4-CommonFramework/`, before using a subsystem:

| Need                                                         | Read                                                |
| ------------------------------------------------------------ | --------------------------------------------------- |
| Config values, live reload, overrides, migration             | `src/core/config/README.md`                              |
| Controller input, input suppression, haptics                 | `src/vr/input/README.md`                                |
| Rebindable controller bindings                               | `docs/input-binding.md`                             |
| Activation spheres (reach-into-a-zone gestures)              | `docs/activation-spheres.md`, `src/core/game/README.md`  |
| In-world VR UI: panels and buttons from text and images      | `src/vr/vrui/README.md`                                |
| Lines, images and text drawn over the VR view                | `src/core/render/README.md`                              |
| Dear ImGui content on world-space quads, its themed controls | `src/core/imgui/README.md`, `src/core/imgui/controls/README.md` |
| Game state: nodes, skeleton, weapon and menu state, HUD      | `src/core/game/README.md`                                |
| Papyrus: native functions, calling scripts                   | `src/core/game/README.md` (Papyrus)                      |
| Debug draw overlay, the `[Debug]` config keys                | `src/vr/debug/README.md`, `docs/debug-config.md`       |
| Timing a hot path (`F4CF_PERF_SCOPE`), Tracy                 | `src/core/perf/README.md`                                |
| The mod's devbench tool (drive and inspect the running game): keep its description and `state` current as features land | `src/core/devbench/README.md` |
| The mod's page in Mods Config FO4 VR                         | `src/core/modsconfig/README.md`                          |

## License

GPL-3.0-or-later with the Modding Exception (`LICENSE`, `EXCEPTIONS.md`), the framework's terms: the framework and FO4-CommonLib are linked into the DLL. Code or a library added to the mod is under a GPL-compatible license.

## Dependencies

`vcpkg.json` lists them. Its `builtin-baseline` is the framework's, `5cd4931b18d49c77074703cf293a7837ac7506fa`, which CommonLibF4 builds with: keep it, unless CommonLibF4 is verified to build with the new one.

## Agent skills

### Issue tracker

Issues are local markdown files under `docs/tickets/`. See `docs/agents/issue-tracker.md`.

### Triage labels

The five default triage labels, as a `Status:` line in each ticket. See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.
