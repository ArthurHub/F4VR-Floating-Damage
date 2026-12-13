# How are damage-over-time ticks gathered into Damage Numbers?

Type: grilling
Status: resolved
Blocked by: 04

## Question

Damage over time ticks every frame, at a fraction of a point each ([04](04-damage-over-time.md)): a bleed is about 0.02 HP a frame for 5 s, and a Molotov's fire is two effects ticking at once. So v1's rule "a dimmer style, and no merging" ([01](01-v1-behavior-and-options.md)) can't hold: one Damage Number per tick would flood the per-Target limit with zeros. Decide how ticks become Damage Numbers:

- What gathers ticks into one number: Target alone, or Target and Source, or the effect too (when the game lets the hook tell effects apart)?
- When a number is shown: on a fixed interval, after a minimum amount gathers, when the effect ends, or as one live number that grows while it ticks.
- Where the result sits on the Target, and whether it counts toward the per-Target and global limits. It has no style of its own ([05](05-look-and-motion.md)).
- What happens to a remainder below 1 when the effect ends.

## Answer

Settled with the user, 2026-12-13. [GLOSSARY.md](../../../GLOSSARY.md) now defines **Tick**, and a Damage Number covers the Ticks one Source dealt one Target over an interval as well as a Hit.

**Gathering**
- Ticks gather into a stream keyed by Target and Source. The hook does not tell effects apart, so a Molotov's two fire effects make one stream. No second hook.
- Ticks and Hits stay separate: a Hit's Damage Number never takes in a stream's Ticks.
- The Hit merging option from [01](01-v1-behavior-and-options.md) does not apply to Ticks.

**When a number is shown**
- Each stream shows a Damage Number every 1.0 s of game time, so it freezes in menus. The first comes 1 s after the stream's first Tick. The interval is a config value ([06](06-config-surface-and-defaults.md)).
- Each number shows the whole points gathered in its interval, rounded down; the fraction carries into the next interval. An interval that gathers less than 1 shows nothing and keeps gathering.
- A stream ends after 0.25 s of game time with no Tick. A later Tick starts a new stream.
- When a stream ends, what it gathered since its last number is rounded to the nearest whole number and shown if that is at least 1, else dropped. A burn shorter than one interval shows its total this way.
- When a Tick kills the Target, the stream shows what it has gathered at once, at least 1, as the killing Hit does in 01. Later Ticks fall under 01's dead-Target rule.

**Where and how it shows**
- Each number spawns at the fallback that explosion Hits use ([03](03-hook-and-hit-data-on-vr.md)): the Target's torso, or above the head with the anchor option. The spot is taken fresh for each number. The number then stays put and creeps as in [05](05-look-and-motion.md).
- No style of its own: default white, no Tags, even with color by damage type on (the hook does not know the type). Size follows the same curve as a Hit's number.
- Each number counts toward the per-Target and global limits and is evicted like any other.
- Line of sight and the distance limit are checked once when each number spawns. A number that fails is dropped, and its amount is discarded, not carried.

**Sources and lifetime**
- Ticks with no Source (a hazard placed from the console, likely environmental fire) show only under the "everyone" Sources option.
- A stream whose Target unloads or is deleted is dropped silently. A save load or a new game clears all streams.
