# Damage-type colors

Status: resolved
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

- [x] A unit test covers the largest-entry pick, the empty case, and precedence.
- [x] In the game, with `sSources` = `everyone`, an NPC's laser rifle shows `cEnergy`, an NPC given a cryolator from the console `cCryo`, and a pistol `cPhysical`, read from `state`'s recent numbers ([who checks what](../spec.md#spec-checks)).

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a crit with the laser still shows `cCrit`.

## Comments

### 2026-12-13: built and checked in the game

**The game's damage types.** Listed in the game with the new devbench action `damagetypes` (every `BGSDamageType` in the data handler; this load order has Fallout4.esm, the six DLCs and Sim Settlements 2, and only Fallout4.esm defines any). The forms keep their editor IDs on VR.

| Form | Editor ID | Resistance | Color |
|---|---|---|---|
| `00060A80` | `dtElectrical` | `ElectricResist` | `cElectrical` |
| `00060A81` | `dtEnergy` | `EnergyResist` | `cEnergy` |
| `00060A82` | `dtFire` | `FireResist` | `cFire` |
| `00060A83` | `dtCryo` | `FrostResist` | `cCryo` |
| `00060A84` | `dtPoison` | `PoisonResist` | `cPoison` |
| `00060A85` | `dtRadiationExposure` | `RadResistExposure` | `cRadiation` |
| `00060A86` | `dtRadiationIngestion` | `RadResistIngestion` | `cRadiation` |
| `00060A87` | `dtPhysical` | `DamageResist` | `cPhysical` |

Any other editor ID (a mod's own type) is `cPhysical`.

**Surprise: the game types the Cryolator's damage `dtEnergy`.** Cheats-Tools' hit watch on an NPC's Cryolator showed one `damageTypes` entry, `dtEnergy` 20, with `physicalDamage` 0 and no `hitEffect`. The freeze comes from separate hit events with no hit data. The item records agree: Cryolator `dtEnergy` 20, Flamer `dtEnergy` 9, Shishkebab `dtEnergy` 13, Tesla Rifle `dtEnergy` 32. Of the vanilla and DLC weapons, only the Gamma Gun (`dtRadiationExposure`) and the Acid Soaker (`dtPoison`) carry a type other than energy. By the spec's rule alone the Cryolator reads `cEnergy`, and `cCryo`, `cFire` and `cElectrical` would never show for a weapon.
- **Decided:** a Hit whose pick comes out energy takes the element named by a keyword on its weapon's record: `WeaponTypeCryolater` (the game's spelling) gives cryo, `WeaponTypeFlamer` and `WeaponTypeShishkebab` give fire, and `AnimsLightningGun` (the Tesla Rifle, which has no keyword of its own) gives electrical.
- Every other Hit follows the spec's rule.
- The table is plain std (`weaponElement()`), so a weapon is one line to add.
- The other choice was the strict rule: the Cryolator in cyan, and the acceptance check above failing.

**Decided: ties.** The physical share wins only when it is strictly larger than the largest entry; a tie goes to the typed entry, and of equal entries, the first one wins. The two values are not on the same scale: a pipe pistol's `physicalDamage` 6.75 was its health damage, after resistance, while a laser's `dtEnergy` 20 is the base. So a plasma gun (24 physical + 24 energy in its record) reads energy.

**Built:**
- `src/numbers/DamageType.*` (plain std): the editor ID map, the weapon keyword map, `dominantType()` (the largest entry against `physicalDamage`; empty means physical), `pickColor()` (crit > sneak > damage type > `cNormal`, each behind its switch).
- The sink picks the type (`hitDamageType()`) and carries it on `DamageRecord.damageType`.
- Merged pellets take the type of the Hit with the most damage (`HitNumber.damageType`).
- `SpawnRequest` and `DamageNumber` carry `std::optional<DamageType>`. Ticks pass none, so they stay `cNormal`.
- `numberColor()` maps the pick to the config's colors at draw time, so the Tag takes the type color too, and Blocked Damage stays `cBlocked`.
- devbench:
  - `spawn` takes `type`;
  - `state` adds `recent[].damageType` (null for a Tick's) and `config.colorCritSneak` / `colorByDamageType`;
  - new action `damagetypes`.

**Verified:**
- Unit tests: `tests/numbers/DamageTypeTests.cpp` covers the map, the largest-entry pick, the empty case, ties, the weapon keywords, and precedence with each switch. `HitAggregationTests` gains a test for merged pellets taking the biggest Hit's type. All 70 tests pass.
- In the game (Testing - VR, qasmoke, overrides `sSources` = `everyone`, `bColorByDamageType` = true, `fLifetime` 5, `bLineOfSight` off), an ally raider (`as ally`, class `other`) shot a foe raider, read from `state`'s recent numbers:
  - Cryolator given from the console: `damageType` cryo, `#8FD9FF` (`cCryo`).
  - Laser: energy, `#55E7FF` (`cEnergy`).
  - The raider's pipe pistol (7.5 damage) and a 10mm pistol given from the console (8.3), both with empty `damageTypes`: physical, `#F5F2E8` (`cPhysical`).
  - A foe given a Flamer (`dtEnergy` 9 in its Hits): fire, `#FF713D` (`cFire`), which proves the weapon keyword path. The Flamer's burn Ticks stayed `#FFFFFF` with `damageType` null.
  - A Gatling Laser an ally picked up: energy.
  - devbench `spawn type=fire` gave `#FF713D`.
- **Crashes, not the mod's:**
  - The game crashed once in its combat AI (`CombatProjectileAimController`, the actor resurrected mid-fight with `resurrect` while its opponent swapped weapons). No mod frame was in the stack.
  - The relaunch right after it crashed at start in devbench's OpenVR input (`CVRSystem` call to null).
  - Avoid `resurrect` on a fighting NPC: spawn a fresh one.

**Open:**
- The palette in the headset, and a crit with a laser showing `cCrit`, are in ticket 17's list.
- The player's Flamer (`cFire`) and the Tesla Rifle (`cElectrical`, not staged here) are added to that list.
