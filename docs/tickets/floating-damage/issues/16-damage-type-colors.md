# Damage-type colors

Status: ready-for-agent
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: the damage type in the Hits section, [Color](../spec.md#color)

## What to build

With `bColorByDamageType` on (off by default), a Hit's number takes its damage type's color.

- **The damage type:** the `damageTypes` entry with the largest value, compared with `physicalDamage` for the physical share. Empty `damageTypes` means physical. It is read in the sink and carried on the record.
- **Map** each damage type form to `cPhysical`, `cEnergy`, `cFire`, `cCryo`, `cElectrical`, `cRadiation` or `cPoison`; an unknown type is physical.
  - Tell a form by its editor ID (`dtEnergy`, `dtRadiationExposure`), as FO4-Cheats-Tools' `src/debugviews/HitLog.cpp` does.
  - The spec names no other: list the game's damage types first, in the Modding-Reference library or in the game, and record the editor ID to color table here. Both radiation types are `cRadiation`.
- **Precedence:** crit > sneak > damage type > `cNormal`. Ticks stay `cNormal`.
- Merged pellets take the type of their biggest Hit.

## Acceptance criteria

- [ ] A unit test covers the largest-entry pick, the empty case, and precedence.
- [ ] In the game, with `sSources` = `everyone`, an NPC's laser rifle shows `cEnergy`, an NPC given a cryolator from the console `cCryo`, and a pistol `cPhysical`, read from `state`'s recent numbers ([who checks what](../spec.md#spec-checks)).

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a crit with the laser still shows `cCrit`.
