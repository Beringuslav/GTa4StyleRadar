# GTA V Legacy SDK and rendering research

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
