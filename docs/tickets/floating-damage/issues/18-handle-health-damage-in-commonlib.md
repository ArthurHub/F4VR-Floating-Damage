# Declare Actor::HandleHealthDamage at its VR slot in FO4-CommonLib

Status: resolved
Type: task

Spec: the Ticks section of [spec.md](../spec.md)

## What to build

The Tick patch hard-codes what belongs in FO4-CommonLib. `src/capture/DamageCapture.cpp` holds the VR Actor vtable slot (`HANDLE_HEALTH_DAMAGE_SLOT = 0x112`) and the game function's RVA (`HANDLE_HEALTH_DAMAGE_OFFSET = 0xE52500`, VR 0x140E52500). It checks the slot against that RVA before `write_vfunc`, and it calls the original through the pointer `write_vfunc` returned. The reason: CommonLibF4's `Actor.h` declares `virtual void HandleHealthDamage(Actor*, float)` at the flat slot `0x110`. On VR, slot 0x110 is a power-attack stub, so calling `actor->HandleHealthDamage()` there runs the wrong function, and the next mod that needs it has to rediscover this.

- In FO4-CommonLib (submodule under `external/FO4-CommonFramework/external/FO4-CommonLib`), make the declaration right on VR, following its CLAUDE.md:
  - Make `Actor::HandleHealthDamage` a non-virtual wrapper that calls through `REL::RelocateVirtual<Fn>(0x110, 0x112, this, ...)`, as VR's shifted NetImmerse virtuals are handled.
  - Or add the slot to `RE/Bethesda/VRHookSites.h` with the bytes the unpatched game has there.
  - Tag it `// VR: tested` (checked in [04](04-damage-over-time.md)'s probe and in the game since), and run VRAddressCheck before committing.
- In the mod, take the slot and the expected function from CommonLib instead of the two constants. Keep the check that warns and chains when another mod already holds the slot.
- Commit order: the CommonLib change, then the framework's submodule bump and CHANGELOG line, then the mod.

## Acceptance criteria

- [ ] CommonLib's `Actor::HandleHealthDamage` reaches the game's function on VR; flat builds are unchanged.
- [ ] VRAddressCheck passes.
- [ ] The mod has no vtable slot or RVA constants of its own for HandleHealthDamage.
- [ ] In the game, a Molotov's Ticks still show and a Hit's own call is still dropped (devbench `state`'s `capture.patch`: `ticks` grow, `unmatchedHits` stays 0).

## Comments

Raised by the code-quality review of 2026-12-15 (altitude): the fix belongs in the library, not in the mod.

**Resolved 2026-12-17,** another way than asked: the capture moved to the framework.

- **The premise was wrong.** In a VR-only build, as this mod's, CommonLib's declaration is at slot 0x112 since its `617ed15` (2026-11-11), which added VR's extra `Actor` virtuals: a compiled call goes through `[vtable+0x890]`. The `// 110` beside it is the flat number. Only the cross build (`FALLOUT_CROSS_VR`, devbench's) has it at the flat slot. A non-virtual wrapper would have moved every later slot.
- **CommonLib** has the slot for a hook, `Actor::HandleHealthDamageSlot()`, and the game's own difficulty rule, `GamePlayFormulas::GetDifficultyMultiplier`. `PlayerCharacter`'s vtable holds the same function at the same slot. Flat has it at 0x110 in 1.10.163, 1.10.984 and 1.11.240 (read in the binaries, not run).
- **The framework** hooks it: `subscribeToHealthLoss` (`game/Hits.h`) hands over each loss of health with the ID of the hit it comes from. The mod has no sink, patch, slot or address of its own.
- **In the game** (VR, Very Hard): 377 losses of hits, 4 kills among them, each matched its hit's target and amount, and none was missing; the player's bleed and fire were Ticks. The player's own weapon hits could not be fired through devbench.
