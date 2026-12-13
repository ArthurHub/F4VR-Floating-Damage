# How are damage-over-time ticks gathered into Damage Numbers?

Type: grilling
Status: open
Blocked by: 04

## Question

Damage over time ticks every frame, at a fraction of a point each ([04](04-damage-over-time.md)): a bleed is about 0.02 HP a frame for 5 s, and a Molotov's fire is two effects ticking at once. So v1's rule "a dimmer style, and no merging" ([01](01-v1-behavior-and-options.md)) can't hold: one Damage Number per tick would flood the per-Target limit with zeros. Decide how ticks become Damage Numbers:

- What gathers ticks into one number: Target alone, or Target and Source, or the effect too (when the game lets the hook tell effects apart)?
- When a number is shown: on a fixed interval, after a minimum amount gathers, when the effect ends, or as one live number that grows while it ticks.
- Where the result sits on the Target, and whether it counts toward the per-Target and global limits. It has no style of its own ([05](05-look-and-motion.md)).
- What happens to a remainder below 1 when the effect ends.
