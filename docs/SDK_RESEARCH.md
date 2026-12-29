# GTA V Legacy SDK and rendering research

> **Research status clarification (29 December 2026):** This document contains research leads, not proof of a standalone renderer integration point. Cfx/FiveM material is comparative only; Cfx natives, runtime APIs, Scaleform contracts, and clipping behavior must not be treated as available to a standalone GTA V Legacy ASI. No renderer hook, shared map/blip/GPS clip, or gameplay-only call site is currently verified. The independent analysis and evidence gates in [INDEPENDENT_RADAR_RENDERING_ANALYSIS.md](INDEPENDENT_RADAR_RENDERING_ANALYSIS.md) take precedence wherever earlier wording sounds conclusive.

## Questions that must be answered

1. Which GTA V Legacy game builds are in scope, and how can the runtime build be identified reliably?
2. Which supported interface can provide player health, armor, active character, and special-ability charge/state?
3. How is the minimap/radar composed in the target Legacy build?
4. Is the map viewport rendered through Scaleform/GFx, native rendering calls, or a combination of systems?
5. Can the map viewport be retained while changing its clipping shape and adding a ring overlay?
6. Which radar states are used for interiors, vehicles, aircraft, water, and scripted missions?

## Public references

- Script Hook V: https://www.dev-c.com/gtav/scripthookv/
  - Candidate interface for native/game-state access.
  - Its existence does not establish access to the internal radar renderer.
  - Supported game versions must be checked against the actual installed build.

- ScriptHookVDotNet HUD API: https://nitanmarcel.github.io/scripthookvdotnet/scripting_v3/GTA.UI.Hud.html
  - Documents HUD visibility, radar visibility, zoom, and radar direction/position controls.
  - Does not document a general API for replacing the original radar renderer or changing its clipping mask.

- FiveM Scaleform documentation: https://docs.fivem.net/docs/scripting-manual/using-scaleform/
  - Useful background on Scaleform movie invocation and rendering.
  - FiveM documentation is not proof that the same movie contract or integration point is available to an external ASI in every GTA V Legacy build.

- ScriptHookVDotNet: https://github.com/scripthookvdotnet/scripthookvdotnet
  - Secondary reference for the Script Hook V ecosystem, not a selected core dependency for this native C++ project.

## Findings from public-source research (29 December 2026)

### Distinct radar layers

Public minimap research identifies a split between the game-rendered map layer and the minimap Scaleform movie. The game layer draws map tiles, roads, water, player arrow, blips, GPS line and interior floor plans. The Scaleform movie draws UI elements such as health/armor/ability bars, satnav, air meter and aircraft indicators.

This separation is a major architectural finding: keep the original map renderer and modify only its mask/layout plus the existing Scaleform UI layer. Do not create a replacement map.

Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

### Existing live status values

The same public research identifies SETUP_HEALTH_ARMOUR as the Scaleform method selecting the health/armor/ability presentation. It reports that the game supplies the live health and armor values. The method's golf layout (argument 3) removes normal bars and can disturb satnav behavior; it is not suitable as our implementation.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://blog.jgscripts.com/hiding-health-armour-bars-minimap-gfx

### Circular mask route

The user has identified `update/update.rpf/x64/textures/graphics.ytd` as the target archive for the mask replacement. Public post-Casino-Heist modding notes identify `radarmaskm` as the relevant texture name in this dictionary and report that the older `radarmasksm` / `radarmasklg` route is no longer active in those builds. A FiveM Legacy discussion still mentions `radarmasksm`, so the target Legacy build must be inspected directly before choosing a texture name.

Some community mask packs report color/luminance-based encoding instead of alpha transparency. Do not assume alpha-only masks work. Record dimensions, format, channels, mipmaps, and the target shader's behavior.

Reference: https://www.9mods.net/mod/enhanced-radar-masks-for-minimap

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md) for the target archive inspection checklist.



Public modding material identifies radarmasksm and radarmasklg as the normal/expanded radar mask textures. Cfx documents a rounded blip clip mode and runtime texture replacement for FiveM. These are useful clues, but the Cfx-specific APIs cannot be assumed to exist for a single-player ASI.

References:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://forum.cfx.re/t/release-forza-horizon-4-minimap/1283766/38

### Standalone rounded blip clipping compatibility

The rounded clipping function commonly shown in FiveM examples is documented by Cfx as a CFX client native (`SET_MINIMAP_CLIP_TYPE`, hash `0xB8B4490C`). It is not currently verified as a native callable by a standalone GTA V Legacy ASI. The GTA native catalog separately lists `DONT_TILT_MINIMAP_THIS_FRAME` at `0x6D14BFDC33B34F55`; this is a different function and must not be mistaken for rounded clipping.

A search of the queried public standalone native catalog did not find `SET_MINIMAP_CLIP_TYPE`. Treat the function as Cfx-only for project implementation purposes unless direct Legacy evidence proves otherwise. No call to hash `0xB8B4490C` should be added to the plugin based only on FiveM documentation.

References:
- https://cfxnatives.dev/natives/SET_MINIMAP_CLIP_TYPE
- https://lsmp.gg/docs/natives/hud
- https://nativedb.scheenen.dev/secure

### Layout metadata

Community research identifies separate minimap, minimap_mask, and minimap_blur entries in frontend.xml. This indicates that component layout and mask geometry need to be considered together, especially for widescreen and safe-zone settings.

Reference: https://forum.cfx.re/t/get-and-or-configure-minimap-data/2650210

### Minimap Scaleform value-update methods

Public decompiled Scaleform method catalogs list:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`

A recent guide reports that the game pushes health and armor values into the minimap movie from the ped's live state. The ability bar has its own Scaleform method in the public method catalog. This gives us a more promising source for the three displayed values than a separate native polling loop.

The exact method signatures and game invocation path must be checked against the target Legacy `minimap.gfx`. Do not assume that a FiveM-compatible build's internal method wiring is identical to every standalone Legacy build.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

### Live meter acquisition: native API limits

Public GTA V native references identify the following read operations:

| Value | Native | Hash | Return |
|---|---|---|---|
| Current entity health | `GET_ENTITY_HEALTH` | `0xEEF059FAD016D209` | int |
| Maximum entity health | `GET_ENTITY_MAX_HEALTH` | `0x15D757606D170C3C` | int |
| Current ped armor | `GET_PED_ARMOUR` | `0x9483AF821605B1D8` | int |
| Maximum player armor | `GET_PLAYER_MAX_ARMOUR` | `0x92659B4CE1863CB3` | int |

The documented `GET_ENTITY_HEALTH` result is an integer cast even though the underlying health value is described as floating point. Therefore, the original minimap Scaleform's existing live update path may be preferable when exact parity with the game's own bar is required.

For special ability, the public native catalog exposes state checks such as:

- `IS_SPECIAL_ABILITY_ACTIVE` — `0x3E5F7FC85D854E15` (BOOL)
- `IS_SPECIAL_ABILITY_ENABLED` — `0xB1D200FE26AEF3CB` (BOOL)
- `IS_SPECIAL_ABILITY_METER_FULL` — `0x05A1FE504B7F2587` (BOOL)
- `IS_SPECIAL_ABILITY_UNLOCKED` — `0xC6017F6A6CDFA694` (BOOL)

The similarly named `SPECIAL_ABILITY_CHARGE_NORMALIZED` (`0xA0696A65F009EE18`) is a meter-changing operation, not a read accessor. The public references examined here did not identify a native that returns the current normalized ability charge.

Implementation rule: do not infer a percentage from the boolean "meter full" state, and never call a charge/deplete/fill native to obtain a reading. Prefer preserving the original minimap Scaleform's game-fed ability value path; if that is insufficient, investigate the exact Legacy build's internal state before implementing a read.

References:
- https://alloc8or.re/gta5/nativedb/?n=0xEEF059FAD016D209
- https://lsmp.gg/docs/natives/entity/get-entity-max-health
- https://lsmp.gg/docs/natives/player/get-player-max-armour
- https://lsmp.gg/docs/natives/player/is-special-ability-meter-full
- https://lsmp.gg/docs/natives/player

## Evidence standard

For every proposed integration point, record:

- exact source or observed behavior;
- exact game build tested;
- relevant interface, signature, or native identifier;
- calling convention and parameter/return types where applicable;
- known limitations and failure behavior;
- whether the finding is documented, experimentally verified, or still a hypothesis.

Do not turn a hypothesis into a hard-coded implementation detail.

## Next research task

Inspect the target Legacy build's own minimap.gfx, mask textures and frontend.xml. We need the actual ActionScript functions, symbol names, texture names and layout values before modifying any game asset. The user cannot currently provide game files, so continue with public-source research and keep all game-build-specific findings explicitly marked as unverified.

See also: docs/RADAR_RENDERING_MODEL.md.
