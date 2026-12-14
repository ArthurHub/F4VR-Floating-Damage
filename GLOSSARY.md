# Floating Damage VR

Numbers that float in the world over an actor when it takes damage, so the player sees how hard each hit landed.

## Language

**Hit**:
One application of damage to a Target, as the game reports it. A shotgun blast can be several Hits.
_Avoid_: Damage event, impact

**Tick**:
One frame's health damage to a Target from an effect over time (fire, poison, bleed). Never a Hit: the game reports no Hit for it.
_Avoid_: DoT hit, damage tick event

**Damage Number**:
The floating label shown for one Hit, or for the Ticks one Source dealt one Target over an interval: the damage dealt, drifting away from where it spawned and fading out.
_Avoid_: Popup, widget, floating text

**Tag**:
An annotation on a Damage Number naming what made the Hit special: a critical, a sneak attack, the body part struck.
_Avoid_: Label, flag, suffix

**Target**:
The actor that took the Hit or the Tick. Never the player.
_Avoid_: Victim, enemy, defender

**Source**:
The actor that dealt the Hit or the Tick: the player, an ally, or another actor. A hazard with no actor behind it has no Source.
_Avoid_: Attacker, aggressor, cause

**Blocked Damage**:
The part of a Hit that did not reach the Target's health: what armor and resistances absorbed plus what a block stopped, as one value.
_Avoid_: Prevented damage, resisted damage, mitigated damage
