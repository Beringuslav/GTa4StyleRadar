# Architecture and implementation constraints

## Current state

The current native module is a bootstrap-only x64 ASI. It does not install game hooks, read game memory, call game natives, or render anything.

The user has specified a runtime-only ASI design: do not modify, patch, replace, or redistribute a modified `minimap.gfx`. The original Scaleform movie and game assets remain untouched. The ASI must selectively hide only the original gameplay-HUD elements that are superseded by the new presentation, using a verified runtime mechanism. If no safe per-element runtime visibility mechanism can be proven, stop and investigate rather than silently falling back to editing the GFX.

## Strict HUD-only scope

The project changes only the radar/minimap displayed in the gameplay HUD. The map presented inside the pause menu (including the map tab alongside graphics settings and other pause-menu sections) is explicitly excluded. Do not patch, replace, hook, or otherwise alter the pause-menu map movie, its assets, layout, blips, or behavior. Research involving minimap_main_map.gfx is historical/contextual only and is not an implementation target for this project. The small HUD radar—and its expanded gameplay-HUD state where applicable—must be traced independently.

See [HUD_RADAR_SCOPE.md](HUD_RADAR_SCOPE.md).

## Required separation

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and special-ability state through verified interfaces or preserve the game's own live Scaleform value updates.
2. **Radar map and clipping** — retain the original game-rendered map, blips, markers, GPS, rotation, zoom, and contextual radar states.
3. **Original HUD element suppression** — identify the exact original Scaleform clips/components that should be hidden and suppress only those instances at runtime. Do not edit the movie file or disable the entire minimap movie.
4. **Ring presentation** — render the three live 120-degree segments in an ASI-owned overlay, without taking ownership of the original map renderer.
5. **Native runtime helper** — implement only verified single-player runtime interfaces, with build-aware checks and safe teardown.

## Scaleform runtime-only constraints

The original `minimap.gfx` is read-only and must remain byte-for-byte untouched by this project. Public ActionScript extracts may be inspected to learn the movie structure, but they are not assets to patch or package.

The ASI must not disable the entire minimap movie: that could remove satnav, air meter, aircraft indicators, labels, or other original behavior. It must identify and hide only the specific original status visuals that the new ring replaces, while preserving the game's original update path and all unrelated clips. Candidate methods include verified runtime Scaleform clip visibility controls or a narrowly scoped HUD draw suppression hook; neither is approved until its availability, lifetime, and exact effect are proven for the target Legacy build.

The ring itself should be drawn by an ASI-owned overlay. The original map renderer remains responsible for map tiles, blips, markers, GPS, and contextual radar states. Do not assume a public ActionScript sample's clip names or method signatures match the target build.

## Circular clipping strategy

The current research lead is a runtime Scaleform mask path, not a modified texture or a replacement `minimap.gfx`. A public source mirror shows a background map root and a separate foreground masked root containing the 3D blip container and GPS route layers. The mask is created dynamically by a `SetMaskOnLayer(bool, layer)` routine that draws a filled polygon and assigns it with Scaleform `setMask`.

The intended runtime design is:

1. Generate a closed circular polygon in the target mask's local coordinates.
2. Apply it to the gameplay-HUD map/background root and the foreground 3D blip/GPS root so the original map, built-in icons and GPS are clipped by the same viewport.
3. Treat the 2D blip layer separately. It is a child of the unmasked root, which also contains the health/status container. Never mask the whole unmasked root just to clip 2D blips; target that child layer only if target-build inspection confirms it is required.
4. Preserve the original mask path for pause-menu map states. The gameplay circular mask must never be applied to the pause map.
5. Keep original map textures `radarmasksm` and `radarmasklg` untouched. `radardisc.png` is only the high-resolution visual ring overlay; it is not the clipping mask.

The source mirror also exposes a global square/circle blip-edge mode: its non-final development parameter can switch the blip routine to radial edge handling. This is a fallback research lead, not an approved retail hook. The flag is global and must not be changed in a way that alters pause-map behavior.

All of these are architectural leads only. The exact target Legacy executable's signatures, ABI, render-thread behavior, mask transform, pause-map state guard and 2D-layer lifetime still require verification before installing a hook. See [LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md](LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md).

See [SCALEFORM_CLASS_RESEARCH.md](SCALEFORM_CLASS_RESEARCH.md).

## Meter acquisition constraints

- Health and armor have documented read natives, but health's public native returns an integer even though its underlying value is described as floating point.
- The public native set examined so far exposes boolean special-ability state checks, not a current normalized charge getter.
- `SPECIAL_ABILITY_CHARGE_NORMALIZED` changes the meter; it is not a read operation and must never be used as one.
- Preserve the original minimap Scaleform's live meter updates wherever possible. Do not synthesize the ability percentage from a full/not-full boolean.

## Non-negotiable behavior

- Change only the radar/minimap presentation.
- Preserve map content, blips, markers, GPS routes, rotation, zoom, perspective, and vehicle/aircraft/swimming behavior.
- Display actual health, armor and special-ability values.
- Allocate exactly one third of the ring (120 degrees) to each status segment.
- Keep the rest of the GTA V HUD and game mechanics unchanged.
- Preserve satnav, interior maps, underwater air meter and aircraft radar indicators.

## Research gates before implementation

- Do not assume the radar is a single replaceable Scaleform movie.
- Do not assume Script Hook V exposes the internal radar renderer.
- Do not assume FiveM/Cfx-only natives are available to single-player ASI plugins.
- Do not hard-code offsets or signatures copied from an unverified game build.
- Do not introduce a permanent hook until its purpose, calling convention, lifetime and safe restoration are understood.
- Do not replace original map behavior with a separately drawn approximation.

## Implemented foundation

- **RingGeometry** — pure C++ calculations for three 120-degree sectors, value/capacity normalization, and per-segment fill sweep. Covered by the `GTa4StyleRadar.RingGeometry` CTest.
- **CircularClipGeometry** — pure C++ radial blip projection, icon-safe radius clamping, GPS segment/polyline clipping, and closed runtime-mask polygon generation with local radii compensation for non-uniform Scaleform stage scale. Covered by `GTa4StyleRadar.CircularClipGeometry` tests.
- **Scaleform inspector** — read-only Python tool that reports the method signatures and key layout features in ActionScript exported from a target `minimap.gfx`. Covered by Python unit tests.

These foundations are not yet connected to the game, do not install hooks, and do not render the radar.

## Planned modules

Design boundaries for the remaining runtime integration:

- GameState: validated reads of player and ability state, unless the original movie already supplies the required values.
- RadarAssets: locate the external `radardisc/radardisc.png` ring texture beside the ASI; preserve the game's original mask textures and Scaleform assets without modification.
- RadarLayout: normal/expanded map geometry, aspect ratio and safe-zone handling.
- RingPresentation: health, armor and ability arcs.
- BuildCompatibility: runtime version detection and build-specific integration data.

The first milestone is a successful x64 build and artifact production. A successful build is not proof that the ASI loads in the game.
