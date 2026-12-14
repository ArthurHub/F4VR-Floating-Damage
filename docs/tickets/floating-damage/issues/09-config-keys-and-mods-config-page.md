# Config keys and the Mods Config page

Status: ready-for-agent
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

- [ ] pre-commit passes, `config-spec-check` included.
- [ ] A linked unit test reads the embedded TOML and gets every default in the spec's table.
- [ ] In the game, devbench `modsconfigfo4vr` shows the page. Changing a value there updates the file, and the mod reads it back without a restart.
- [ ] The repo's CLAUDE.md says the main section is `[General]`, not the mod's `NAME`.
