# How does v1 tell an ally Source?

Type: task
Status: resolved
Blocked by:

## Question

Under the "player plus allies" Sources option ([06](06-config-surface-and-defaults.md)), an ally is a companion or follower: an actor the game marks as the player's teammate. Settlers and allied factions are not allies, and workshop turrets count only under "everyone" ([01](01-v1-behavior-and-options.md)). Establish in the running game through devbench (AFK) how v1 tells which Sources these are:

- Which test marks a teammate on VR (`Actor::IsPlayerTeammate`, the teammate flag in the actor's boolean bits), and is it cheap enough to run on the hook's worker thread, or must it run on the game thread when the Damage Number is made?
- Does it hold for a companion (Dogmeat, a human companion) and a follower who is not a companion, and not for a settler?
- What does a Hit or a Tick report as its Source when it comes from a companion's thrown grenade or mine, and from a workshop turret (the turret's own ref, its owner, or none)?
- Is a Source that has been deleted or unloaded by the time the game thread runs still safe to test?

## Answer

**An ally is a Source whose teammate flag is set: `RE::IsPlayerTeammate(actor)`, bit 26 of `Actor::niFlags` (f4sevr's `actorFlags` `kFlag_Teammate`).** It is the flag the game's own `SetPlayerTeammate` sets and `GetPlayerTeammate` reads. v1 reads it in the hooks, on the worker thread, while the Source pointer is live, and queues the Source's class (player, ally, other, none) with the Hit or Tick. Nothing about the Source is resolved later, so a Source deleted or unloaded before the game thread runs is no concern.

### Probe

A throwaway build of the mod, run in the game through devbench on 2026-12-13. Its source is in [research/08-probe/](../research/08-probe/). It described every Hit's `aggressor` and `sourceRef` and every `HandleHealthDamage` caller, with the teammate bit read on the calling thread. In the "Floating damage probe start" save, with god mode, it set up:
- Dogmeat, then Deacon, made teammates with the console's `setplayerteammate 1`. The vanilla `FollowersScript` recruits a companion the same way: `SetCompanion` ends in `CompanionActor.SetPlayerTeammate(...)` (`FollowersScript.psc:1066`, Dogmeat at `:965`). The console's `cqf Followers "SetCompanion"` did nothing from the console;
- Deacon armed with a missile launcher;
- a settler (`WorkshopNPC`), a placed guard, and a workshop machinegun turret (`WorkshopTurretTripod`), against four berserk raiders.

### Facts

1. **The bit matches the game.** Each time it was read, the bit agreed with the console's `getplayerteammate`: set after `setplayerteammate 1`, clear before.
   - The game also clears it by itself. A placed `WorkshopNPCGuard` made a teammate lost the flag within a minute, in a settlement cell, while Dogmeat kept it. A dismissed companion is cleared the same way (`FollowersScript.psc:1048`).
   - v1 follows the flag as it is at the moment of the Hit or Tick.
2. **Threads.** The bit read cleanly from the worker threads both feeds run on, across every call of the fight. It is a plain field read; a race with the game thread changing it only moves the answer by a frame.
3. **A teammate's explosive.** Deacon's missiles gave one Hit per raider in the blast, flags `0x00100020` (explosion), with:
   - `aggressor` = Deacon, teammate set;
   - `sourceRef` = the explosion ref (form type 64), `weapon` = the missile launcher.
   - The matching `HandleHealthDamage` calls had attacker = Deacon. So an ally's explosive is attributed to the ally, as the player's is to the player ([03](03-hook-and-hit-data-on-vr.md)).
4. **A workshop turret** reports **itself** as the Source: `aggressor` and attacker = the turret's own actor ref (race Tripod Turret), teammate clear, `sourceRef` = its projectile (form type 69). It is neither the player nor an ally, so its numbers show only under "everyone", as 01 rules.
5. **A settler** is never a teammate (bit clear), so not an ally.
6. **A Hit with no Source:** one explosion Hit had `aggressor` null and `healthDamage` 0. It shows nothing (01's zero-damage rule), and a Source-less Hit with damage follows the Tick rule of [07](07-dot-tick-grouping.md): only under "everyone".

7. **Read `hitData`, not the event's own fields.** `TESHitEvent::target` read as null for every Hit: the game fills the event's own fields only after the sink runs, as 03 found. `hitData.target`, `aggressor`, `sourceRef`, `weapon`, `healthDamage` and `flags` are set.

### Left as spec checks

- A companion's thrown grenade or mine was not seen (Deacon used only the launcher). It is expected to report the companion, as the missile did.
- A companion recruited through dialogue, rather than the console's `setplayerteammate`.
