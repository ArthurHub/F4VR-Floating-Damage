# Config keys and the Mods Config page

Status: resolved
Blocked by:

Spec: [Config](../spec.md#config), [Mods Config page](../spec.md#mods-config-page)

## What to build

Every v1 option exists in the config and on the mod's Mods Config FO4 VR page, read live. Nothing uses the values yet; later slices read them.

- The main section becomes `[General]`: `Config.cpp`'s `DEFAULT_SECTION` is `"General"`, and the shipped TOML's main section is renamed.
- The spec's config table: a member in `Config.h`, a read in `loadConfigInternal()` with its default, and the key in `data/config/FloatingDamageVR.toml`, under `[General]`, `[Look]`, `[Colors]` and `[Advanced]`, in the table's order. Colors are `c` keys read with `getColorValue`, written `{ rgb = [r, g, b] }`. `iVersion` stays 1, and `[Debug]` stays as it is.
- String choices (`sSources`, `sAnchor`) are read into enums. An unknown word falls back to the default.
- `bSizeByDamage` off gives an effective `fSizeGrowth` of 0.
- `spec.json` follows [Mods Config page](../spec.md#mods-config-page):
  - one front page, `applies` `live`, with the version line and About;
  - General, Look and Colors open; Advanced and Developer folded;
  - steppers with a `help` per option, sliders with units, and `cf.color` rows with `"valueOptions": { "alpha": false }`;
  - the three show conditions.
- A dev copy of the config already in `Documents\My Games\Fallout4VR\Mods_Config\FloatingDamageVR\` has the old `[FloatingDamageVR]` layout at the same `iVersion`, so it is not migrated: delete it before the in-game check.

## Acceptance criteria

- [x] pre-commit passes, `config-spec-check` included.
- [x] A linked unit test reads the embedded TOML and gets every default in the spec's table.
- [x] In the game, devbench `modsconfigfo4vr` shows the page. Changing a value there updates the file, and the mod reads it back without a restart.
- [x] The repo's CLAUDE.md says the main section is `[General]`, not the mod's `NAME`.

## Comments

Built by an agent, 2026-12-13.

**Verified.**
- Unit tests: `tests/linked/ConfigTests.cpp`, 8 cases, all pass with the example test (`ctest`, 9/9). They check that the embedded TOML has every key of the spec's table under its section and no `[FloatingDamageVR]` section, that it loads to every default, that a file with none of the keys gives the same defaults, the enum words and their fallback, `bSizeByDamage` off, and the clamp.
- pre-commit, `config-spec-check` included: passes. The checker reports 0 errors and 0 warnings for the spec, and so does Mods Config's own `report` in the game.
- In the game (Testing - VR, qasmoke), with the old dev copy of the config deleted first: the mod wrote the new file on first run. `modsconfigfo4vr page` shows the version line, About, General, Look and Colors open, Advanced and Developer folded. Crit and sneak colors show and the seven type colors are hidden while `bColorByDamageType` is off. After a Save of `bColorByDamageType` = true the file has it.
- Read back: setting `sSources` to `allies` and `bSizeByDamage` off in the menu changed the mod's members during the live preview: devbench `state` showed `sources: allies, sizeGrowth: 0`. Save wrote both to the file and cleared the overrides, and the values stayed. A value saved there (`everyone`) was read at the next launch. An edit of the file on disk was reloaded within a frame, with no restart.

**Decisions.**
- `DEFAULT_SECTION` is a `static constexpr` member of `Config` (`Config::DEFAULT_SECTION`), not a constant local to `Config.cpp`, because `onModLoaded()` also needs it. It is passed to `devbench::setDefaultConfigSection`, since devbench's `config` / `set` / `clear` default to the mod's name, a section the file no longer has.
- Every number is clamped to its slider's range in `loadConfigInternal()`, so a hand-edited 0 can't reach later math (a lifetime or a Tick interval of 0, a limit of 0). Out of range in the file is still valid to Mods Config, which shows it as it is.
- Enum words are read with the framework's `normalizeConfigToken` (any case, spaces ignored), as its own words are. The file and the page write them lowercase.
- devbench `state` now has a `config` block: `enabled`, `sources`, `anchor` (as words) and the effective `sizeGrowth`, read from the members. The spec asks for the Sources and enabled values in `state`. This was the only way to check that the mod, and not just the file, picked up a change. Ticket 10 extends the same provider (`ConfigState` in `FloatingDamageVR.cpp`) with the pool.
- The About text and the top `help` line are written as v1 behaves. Ticket 17 revisits them.

**Left open.** Nobody has seen the page in the headset. devbench reads its rows, which is enough for this ticket.
