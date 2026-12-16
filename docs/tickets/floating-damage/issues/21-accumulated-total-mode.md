# Accumulated total per Target

Status: resolved
Type: task

Spec: [Accumulated mode](../spec.md#accumulated-mode-21), [Config](../spec.md#config-06)

## What to build

An option, as in Cyberpunk 2077, where each Target shows one running total instead of a new number per Hit: a Hit adds its damage to the Target's live total, and once that total has faded out, the next Hit starts a new one.

`sMode` in `[General]`: `"individual"` (the default: a number per Hit, as now) or `"accumulated"`. A string, so a mode that shows both can be added later.

Decided with the user (2026-12-16):

- **One total per Target**, whatever the Source: the player's and a companion's Hits on the same raider add to one number.
- **Ticks keep their own numbers**, as in `individual`, in `cDamageOverTime`: a burn would otherwise keep the total alive for as long as it lasts.
- **A Hit refreshes the total:** its fade starts over (fully visible again), even when it was already fading; only a total that has faded out (or been evicted) is gone, and the next Hit starts a new one. Each Hit added gives a short size bump.
- **Where it sits:** it follows its Target (see the comment of 2026-12-16 below): above the head, the head point; with `sAnchor` hit, the Target's position plus its spawn point's offset, and a Hit more than 50 cm from it moves it to that impact (a jump).
- **What it shows:** the sum of the Hits' exact damage, rounded as a Hit's value is. Color and Tags (crit, sneak, body part, damage type) are the latest Hit's. Blocked Damage sums. The size follows the total (`bSizeByDamage`), capped by `fMaxSize`.
- **Only the total shows,** no individual Hit numbers beside it.
- **Pellets:** `bMergePellets` makes no difference to what a total shows.
- **Distance and sight:** a Hit that would add to a live total adds to it, even beyond `fMaxDistance` or out of sight. A Hit that would start a total goes through the checks as a number does now.

## Acceptance criteria

- [x] Unit tests cover: a Hit adds to its Target's live total (sum, rounding, latest Hit's look, Blocked Damage summed, fade restarted, drift kept); a total that faded out or was evicted takes no Hit; a Tick's or an individual number is never a total; the size bump.
- [x] `sMode` is read, with `individual` for an unknown word, in the shipped file and on the Mods Config page.
- [x] In the game, with `sMode` = `accumulated` and `sSources` = `everyone`, an NPC fight shows one number per Target that grows, read from `state`'s recent numbers and live numbers.

Left for the user's headset session in [17](17-performance-and-release-docs.md): the bump (×1.2 over 0.15 s) and how a growing total reads.

## Comments

### 2026-12-16: built and checked in the game

**Decided: the drift carries on.** A Hit restarts the fade and the lifetime, not the drift: `DamageNumber` keeps its `age` (the drift's clock) and gains `refreshedAt`, the age of the last Hit, from which the fade and the lifetime count (`shownFor()`). Restarting the drift too would snap the number back to its spawn point on every Hit. A number that is not a total has `refreshedAt` 0, so nothing changes for it.

**Built:**
- `NumberPool::addToTotal()` (plain std): finds the Target's live total, sums `amount` and Blocked Damage, rounds with `shownValue()`, takes the latest Hit's crit, sneak, body part and damage type, restarts the fade. `numberBump()` is the size factor the renderer applies.
- `NumberContent` carries `amount` (the exact damage) and `total`; `DamageNumber` carries `refreshedAt` and `hits`.
- `spawnHitNumbers()`: with `sMode` accumulated, a Hit first tries the Target's total and only takes a spawn point, the distance and the sight check when there is none.
- Config: `sMode` in `[General]`, `NumberMode`, a stepper on the Mods Config page. `iVersion` stays 1, as v1 has not shipped.
- devbench: `spawn accumulated=true`; `state` lists `total`, `hits`, `shownFor` per number, `total` / `totalHits` on recent numbers, `origin.addedToTotal`, and `config.mode`.

**Verified:**
- Unit tests: four new `NumberPool` tests (sum and latest look, fade restarted with the drift kept, no total to add to, the bump), and `sMode` in the linked config tests. All 87 pass.
- In the game (Testing - VR, qasmoke, overrides `sMode` = `total`, `sSources` = `everyone`, `bLineOfSight` off): devbench `spawn total count=6 targets=2` gave 2 totals and 4 Hits added. A foe raider's laser killed an ally raider in 12 Hits: one number (serial 5) that grew 87, 104 ... 191, 225 (17.3 a Hit, the last 34.7 and fatal), its position unchanged, each later Hit `addedToTotal` with no spawn point.

### 2026-12-16: the mode renamed

The user renamed the mode's word from `total` to `accumulated` (`sMode = "accumulated"`, `NumberMode::Accumulated`, devbench `spawn accumulated=true`). The number it shows is still called a running total in the code (`addToTotal()`, `content.total`). The in-game check above ran under the old word.

### 2026-12-16: a total follows its Target

A total left where its first Hit spawned it hung in the air once its Target moved, the longer as Hits kept refreshing it, and above the head it stopped being above the head. Decided with the user:

- **It follows its Target**, each frame (`followTargets()`, then `NumberPool::follow()`): above the head, the head point taken now (`Follow.head`, offset 0); with `sAnchor` hit, the Target's position plus the offset its spawn point had from it. The lift toward the HMD is taken where the HMD is now. A Target that no longer resolves or has no 3D leaves its total in place. The drift carries on from there.
- **With `sAnchor` hit, a Hit more than 50 cm (`look::FOLLOW_JUMP_CM`) from where the total is now moves it to the impact**: a jump, not a glide (the user's call), and it follows from there with the new offset. An explosion's Hit (no impact) never moves it. 50 cm is a first guess, for the headset session.
- Individual numbers stay fixed: they live 1.6 s.

**Verified in the game** (qasmoke, overrides `sMode` accumulated, `sSources` everyone, `bLineOfSight` off, a foe and an ally raider):
- `sAnchor` head: the ally moved 36 units (y -1233.8 to -1198.0) and its new total sat at y -1197.6, `follows` head.
- `sAnchor` hit: an ally's total spawned at the impact (-2395, -1578, 65) and, as the ally ran about 330 units, was at (-2671, -1760, 65) beside it at (-2698, -1766), `follows` hit.
- No jump happened in these fights: every later Hit landed within 50 cm of the total. The jump is covered by the unit tests.
- `followTargets` cost p99 0.002 ms a frame. 90 unit tests pass.

### 2026-12-16: the move made configurable

In the headset, 50 cm made a total jump often. Both are config now, for the user to try (and maybe drop later): `fAccumulatedMoveCm` (50, 10–300) and `fAccumulatedMoveTime` (0 jumps, up to 1 s), in `[Advanced]`, shown on the Mods Config page while `sMode` is accumulated. A slide eases out (`1 - (1 - t)^2`) from where the total is to the new offset (`followOffset()`), and the distance check measures from where the total is mid-slide. Two unit tests: the slide's path, and a larger distance holding the total.

### 2026-12-16: the point above the head reworked

In the headset, numbers above the head sat too low, and jumped about with Targets whose head moves a lot against the body, in both modes. Decided with the user:

- **Over the body, at the tallest head height.** The point is over the `COM` bone (else the bound's center), at the tallest the head bone (`Head`, `HeadNod`, the highest bone under `COM`, or the race's head entry's bone) has stood above the feet this session, kept per Target while it is alive (`HeadHeights`, plain std). It applies to every number above the head: Hits, Ticks, and accumulated totals following it.
- **The gap scales with the Target:** `fHeadGap` (0.25, `[Advanced]`, on the page while `sAnchor` is head) of that height, at least the old 20 units times the bone's scale.
- **Accumulated totals above the head keep drifting down**, relative to the point they follow, as they did.
- **Rejected: the base object's bound (OBND) as the height.** Read in the game: a raider's top is 128 (head bone 118), but a Protectron's is 112 at its scale against a `HeadNod` at 127, and an Alpha Deathclaw's 196 is 65 above its hunched head (131).

**Verified in the game** (qasmoke, devbench `anchor`), the head point against the old one:

| Target | Point | Height | Gap |
|---|---|---|---|
| Raider | over `COM` | 148 (head 118) | 30 |
| Alpha Deathclaw | over `COM` (its head is 120 ahead) | 180 (head 144) | 36 |
| Glowing Mole Rat | over the bound's center (no `COM`) | 50 (head 26) | 24 (the floor, at bone scale 1.2) |
| Protectron | over `COM` | 160 (`HeadNod` 128) | 32 |

As the Deathclaw walked 300 units, its point followed its `COM` and stayed at 180.4 while the `COM` bobbed 124–127. 95 unit tests pass (three new: the kept height, a dead Target's measure, the gap).

### 2026-12-17: the point above the head back to the head bone

In the headset the reworked point didn't hold: the tallest height kept an Alpha Deathclaw's numbers high after it reared up, and a Mirelurk Queen's sat too low. A smoothed height was built next and dropped unshipped. Decided with the user: no more work on it; the point above the head is again 20 units (times the bone's scale) over the head bone, as [14](14-head-anchor.md) and [19](19-head-bone-from-race-data.md) left it. `fHeadGap` and `HeadHeights` are gone. An accumulated total above the head still follows that point, so it moves with the head.
