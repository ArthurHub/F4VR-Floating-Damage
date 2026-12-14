# Ticks become Damage Numbers

Status: ready-for-agent
Blocked by: 11
Order: 12–16 need only 11, but they share the record, the sink, the renderer and the one running game: build them one at a time, in number order.

Spec: the Ticks section, the Tick streams section

## What to build

Fire, poison and bleed show as one white number a second per Target and Source, with no Tags.

- **Capture:**
  - patch `Actor::HandleHealthDamage` at VR Actor vtable slot 0x112 with `write_vfunc` in `onModLoaded()`, and call the original;
  - call it through the pointer `write_vfunc` returns, never as `actor->HandleHealthDamage(...)`: CommonLib declares that virtual at the flat slot, 0x110, which on VR is a power-attack stub;
  - read `attacker` as the Source (classed as in [11](11-hits-become-damage-numbers.md)) and `|damage|` as the amount; health before is health after plus the amount;
  - drop a Hit's own call: the sink keeps a thread-local list of this frame's Hits (Target, `healthDamage`), and a call matching an entry (`common::fEqual`) is dropped and its entry removed;
  - every other call is a Tick record.
- **Tick streams**, plain std, unit tested:
  - keyed by Target and Source;
  - every `fDotInterval` of game time, show the whole points and carry the fraction;
  - after `fDotIdle` with no Tick, show the remainder rounded to nearest if it is ≥ 1;
  - a killing Tick shows what has gathered at once, at least 1;
  - streams drop when their Target unloads and clear on a load;
  - Ticks need `bDamageOverTime`; Source-less Ticks show only under `everyone`.
- **Spawn point:** the torso fallback (or above the head once [14](14-head-anchor.md) lands), taken fresh for each number, with distance checked per number and the amount discarded on failure.
- **devbench `state`:** add the open streams.

## Acceptance criteria

- [ ] Unit tests cover streams: interval output and the fraction carry, an interval under 1, the idle flush, the killing flush, and a burn shorter than one interval.
- [ ] In the game, a fire or bleed effect cast on a raider by the player from the console, as [04](04-damage-over-time.md)'s probe did, shows about one number a second, white, at the torso, with the default `sSources` = `player`.
- [ ] In an NPC fight under `everyone`, no Hit is shown twice.
- [ ] Spec check: an NPC's shotgun blast's pellet calls don't leak through as Ticks ([04](04-damage-over-time.md)).
- [ ] Spec check: Ticks on a Target that died mid-effect show nothing after the kill.
- [ ] Spec check: an NPC-cast effect reports the NPC as Source.
- [ ] Spec check: whether radiation reaches NPC Health at all; record the result here.

Left for the user's headset session in [17](17-performance-and-release-docs.md), with any check above the agent could not stage: a Molotov thrown by the player.
