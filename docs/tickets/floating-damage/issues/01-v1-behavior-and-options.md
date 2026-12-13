# v1 behavior and options

Type: grilling
Status: resolved
Blocked by:

## Question

What does v1 show, how does it behave, and which options does the player get?

## Answer

Settled with the user while charting the map, 2026-12-13.

**What a Damage Number is**
- When a Source deals a Hit to a Target, a Damage Number spawns at the hit point. An option spawns it above the Target's head instead.
- It drifts slowly in a random direction in the plane facing the viewer (up, down, sideways or diagonal), eases out and fades over the end of its life.
- It stays where it spawned in the world and does not follow the Target.
- There is no pop-in or scale animation.

**The value**
- Health damage after resistances, as the game applies it, including overkill (not capped at the Target's remaining health).
- Rounded to an integer. A Hit above 0 and below 1 shows 1, and a zero-damage Hit shows nothing.

**Merging**
- Hits from the same Source on the same Target in the same frame form one Damage Number. This is so a shotgun blast reads as one number.
- [03](03-hook-and-hit-data-on-vr.md) measured the spacing: a blast's pellets all land in one frame, while separate shots are at least 2 frames apart. A time window would merge automatic fire.
- An option turns merging off.
- A merged number keeps the crit/sneak Tags if any of its Hits had them, and the body part of the Hit that did the most damage.

**Blocked Damage**
- An option, off by default.
- One value covering what armor and resistances absorbed plus what a block stopped.
- Shown as a smaller grey number offset from the main one.

**Tags**
- By default, crit and sneak change the style: a bigger number and its own color.
- Text Tags are two options, crit/sneak and body part, both off ([06](06-config-surface-and-defaults.md)), shown as a small line under the number: `CRIT`, `SNEAK` and the body part.
- The body part is the game's own name for the part hit, as VATS shows it, taken from the Target's race and localized. Every part is supported (head, arms, legs, a claw, an antenna), without its side: `ARM`, not left or right ([05](05-look-and-motion.md)). [03](03-hook-and-hit-data-on-vr.md) verifies the mapping from the hit data.
- No icons.

**Color**
- Two options: color by damage type, and color by crit/sneak.
- Precedence: crit > sneak > damage type > default white.
- A Hit with several damage types takes the color of the type with the largest share. Where per-type amounts are not available, the non-physical type wins.
- The default palette is Damage Widgets':

  | Type | Color |
  |---|---|
  | physical | `#F5F2E8` |
  | energy | `#55E7FF` |
  | fire | `#FF713D` |
  | cryo | `#8FD9FF` |
  | electrical | `#A879FF` |
  | radiation | `#C9FF43` |
  | poison | `#63E66B` |

  Each color can be overridden in the TOML.
- No per-type split.

**Size**
- A text size option scales the baseline.
- Numbers keep a minimum angular size at range, so they stay readable far away.
- A mild log curve makes bigger Hits bigger. An option turns it off.
- Crits are bigger on top of that.

**Sources and Targets**
- An option picks the Sources:
  - the player only (the default)
  - the player plus allies (companions, followers: the game's player teammates; not settlers or allied factions); how they are told apart is [08](08-ally-sources.md)
  - everyone
- The player covers everything the game attributes to the player, including thrown grenades and the player's mines. Workshop turrets are not the player; they count under "everyone".
- Never on the player as Target.
- Nothing on a Target that was already dead before the Hit. The Hit that kills the Target still shows its number.
- Friendly and neutral Targets do show.
- Hits on a Target the player has no line of sight to spawn nothing. This is an option, on by default, checked once when the number spawns.

**Damage over time**
- Fire, poison, bleed and radiation ticks get Damage Numbers. An option, on by default.
- A dimmer style, and no merging. Superseded: no style of its own ([05](05-look-and-motion.md)), and ticks come every frame ([04](04-damage-over-time.md)), so they gather into one number per Target and Source each second ([07](07-dot-tick-grouping.md)).

**Kills**
- No special styling.

**Limits and timing**
- A distance limit, measured from the HMD. A Hit beyond it spawns nothing.
- A per-Target limit (around 10) and a global limit (around 30). When one is hit, the oldest Damage Number fades out fast (~0.15 s) instead of vanishing.
- Options for lifetime and drift speed.
- Game time is the clock: numbers freeze while the game is paused or a menu stops time, and slow with time-slowing effects.

**Drawing**
- Drawn on top of the world by default. An option hides numbers behind world geometry.
- An outline or shadow is required for readability: a drop shadow, picked in [05](05-look-and-motion.md).
- Font: the framework's default, Roboto Medium.

**Out of scope:** see the map.
