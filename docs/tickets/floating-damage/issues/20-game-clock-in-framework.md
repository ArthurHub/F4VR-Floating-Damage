# Move the game frame clock into the framework

Status: resolved
Type: task

Spec: [Motion](../spec.md#motion)

## What to build

`src/game/GameClock.cpp` answers a question any mod might ask: how much game time a frame took.

- `gameFrameDelta()` is `RE::BSTimer`'s `delta`, which follows slowed time; on VR its layout and fields were checked in the binary and the game.
- It returns 0 while `isGamePaused()` (`RE::UI::menuMode > 0`), because the timer keeps running through the pause menu.

Move both into the framework's `game/` area (FO4-CommonFramework `src/core/game/`), with its README and a CHANGELOG entry, and call them from the mod. Check flat Fallout 4 too: `BSTimer` and `menuMode` there.

`isScoped()` (`src/game/Scope.cpp`) stays in the mod for now. The framework's `GameMenusHandler::isInScopeMenu()` needs its own registered sink instance, and the framework's `isGameStopped` means something other than `menuMode`. If the framework gains a stateless menu-open query, `isScoped()` can use it.

Whether the framework takes this is the user's call: it adds framework API.

## Acceptance criteria

- [ ] The framework has a game-time frame delta that is 0 while a menu pauses the game, documented in its `game/` README, with flat checked.
- [ ] The mod's `GameClock` files are gone, and the numbers still age by game time: they stop in the pause menu and slow under `sgtm 0.5`.

## Comments

Raised by the code-quality review of 2026-12-15 (altitude and reuse).

**Resolved 2026-12-17.** The framework's `game/GameTime.h` has `getFrameGameTime()` and `isGamePaused()`, and the mod's `GameClock` files are gone.

- In the game: `sgtm 0.5` halved the frame's game time, and it was 0 with the pause menu open and ran on after.
- Flat: `delta` is at +0x10 of the timer in 1.10.163, 1.10.984, 1.11.240 and VR, by the accesses to it in each binary. `menuMode` at +0x1E0 is what flat mods (F4SE Menu Framework) pause the game with. Not run on flat.
