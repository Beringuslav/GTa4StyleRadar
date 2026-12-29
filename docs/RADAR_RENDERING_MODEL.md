# GTA V radar rendering model — research findings

Research status: public-source findings, not yet verified against the user's installed GTA V Legacy build.

## 1. The radar is not one monolithic HUD widget

The strongest current technical lead is a separation between the game-rendered map layer and the minimap Scaleform layer.

### Game-rendered map layer

Public minimap research identifies the game renderer as responsible for map tiles, roads, sea and terrain, player arrow, blips and markers, GPS route line, and interior floor-plan presentation.

This is the layer we must preserve. Replacing it with a separately drawn map would risk losing original behavior and is not an acceptable shortcut.

### Minimap Scaleform layer

The minimap Scaleform movie (minimap.gfx) is reported to own UI elements around the map, including health, armor and special-ability bars; satnav turn arrow and distance panel; underwater air meter; and aircraft yoke and stall warning.

The commonly documented archive location is:
update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf/minimap.gfx

The exact archive path and contents must be checked against each target Legacy build before modifying or packaging assets.

Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

## 2. Important Scaleform behavior

The existing movie exposes SETUP_HEALTH_ARMOUR(healthType). Public reverse-engineering notes report that the game selects a clip/layout through this method and updates the actual health/armor values from live player state.

This gives us a promising route: modify the existing movie's presentation while preserving its existing value-update path. We should not replace live values with values guessed or polled from a second, competing source unless testing proves it necessary.

Do not use the commonly copied layout value 3 as the solution. It selects a golf layout without the normal bars and can also remove or disturb satnav elements. That is useful evidence about the movie's structure, not an implementation for this project.

Preserve the existing satnav, air meter, aircraft indicators, restart behavior, and every other movie method that the game uses.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://blog.jgscripts.com/hiding-health-armour-bars-minimap-gfx
- https://forum.cfx.re/t/how-to-remove-the-health-and-armour-bars-from-the-minimap-both-gfx-and-lua-code-methods/5226665

### Extracted Scaleform class structure

A public GTA V Scaleform extraction contains the ActionScript 2 class `com.rockstargames.gtav.minimap.MINIMAP` and confirms the existence of the health, armor, ability, air, and satnav presentation path. In that sample, `SETUP_HEALTH_ARMOUR` selects small/big/golf clips, resolves the health/armor/ability/air child clips, applies green/blue/yellow colors, and reattaches satnav. The golf layout (type 3) removes the normal bars and is not a solution for this project.

The sample's normal setup and update methods are documented in [SCALEFORM_CLASS_RESEARCH.md](SCALEFORM_CLASS_RESEARCH.md). Its exact game build is unknown, so it is structural evidence only.

### Live meter methods in the minimap movie

Public Scaleform method catalogs identify these methods in the `minimap` movie:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`

A recent Scaleform guide reports that the game pushes the health and armor values from the ped's live state. The ability method is present in public decompiled Scaleform method catalogs, but its exact invocation and data path must still be verified in the target Legacy build.

This is the preferred integration direction: preserve the original method inputs and their game-driven update path, and adapt the visual clips that those methods update. Do not substitute guessed percentages or fight the game's per-frame updates with external polling. The ring geometry module accepts the method's value/capacity pair and converts it to a 0–120 degree fill.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

## 3. Circular clipping and mask textures

### Updated texture route from the user's reference

The user has identified the archive `update/update.rpf/x64/textures/graphics.ytd` as the place where the circular-radar mask textures are used and replaced. This is now the first asset path to inspect for the target GTA V Legacy build.

Public modding notes for post-Casino-Heist builds identify `radarmaskm` as the active mask name in that dictionary and say the older `radarmasksm` / `radarmasklg` textures are no longer the active route in those builds. Other FiveM Legacy material still mentions `radarmasksm`, so this must be verified in the target Legacy archive; do not hard-code either naming scheme yet.

Some community mask variants reportedly encode the mask through color/luminance values rather than alpha transparency. We must inspect the target texture's channels and sampling behavior before creating a replacement.

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md) for the exact inspection procedure and caveats.

Community research and existing circle-minimap mods identify radar mask textures named radarmasksm and radarmasklg in the graphics texture dictionary. The small and expanded map use different mask dimensions/layouts. The visible map shape is therefore not necessarily controlled by drawing a circular border over the rectangular radar.

Cfx/FiveM also exposes a framework-specific rounded clip selection and texture replacement workflow. Those APIs are not automatically available to a single-player external ASI. We must verify whether the target Legacy build offers an equivalent native path, or whether the asset override route is the viable solution.

A texture mask alone is not sufficient proof of a correct circular radar. The final result must clip blips and map content consistently, avoid rectangular leftovers, and keep the expanded map behavior correct.

References:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://forum.cfx.re/t/release-forza-horizon-4-minimap/1283766/38
- https://www.gta5-mods.com/misc/circle-map-mod

### Rounded blip clipping: Cfx-only until proven otherwise

A critical compatibility check was completed against public native references.

- Cfx documents `SET_MINIMAP_CLIP_TYPE(int type)` with hash `0xB8B4490C` as a CFX client native. Its documented purpose is to switch the blip clipping object between rectangular and rounded.
- This is not evidence that the same callable native exists in the standalone GTA V Legacy executable or is exposed by Script Hook V.
- A separate GTA V native catalog identifies `DONT_TILT_MINIMAP_THIS_FRAME` as `0x6D14BFDC33B34F55`. Do not confuse that 64-bit GTA native hash with the Cfx clip native.
- Public searches of the queried standalone native catalog did not locate `SET_MINIMAP_CLIP_TYPE`. This is not proof of absence from every game build, but it is enough to prohibit calling it from our ASI without independent verification.

Implementation rule: do not call the Cfx hash from the ASI, do not alias it to a similarly named GTA native, and do not assume that changing `radarmasksm` / `radarmasklg` also clips independently rendered blips. The current supported direction is to investigate build-matched game assets and the actual Legacy rendering path. Any native-based route remains blocked until its presence, hash, signature, and behavior are verified in standalone Legacy.

References:
- https://cfxnatives.dev/natives/SET_MINIMAP_CLIP_TYPE
- https://lsmp.gg/docs/natives/hud
- https://nativedb.scheenen.dev/secure

## 3A. Blip perimeter behavior on a circular radar

The user clarified the remaining visual defect: after replacing `radarmasksm` and `radarmasklg`, map pixels become circular, but location blips (shops, missions, waypoint-related markers) still behave as if their visible perimeter/clamping region were the original rectangular radar. This is not a request to rotate each icon glyph around its own center.

The distinction is important:

- The mask changes which map pixels are visible.
- Blips are rendered by the radar engine as a separate layer.
- The blip layer needs its own rounded clipping/perimeter rule. Moving or rotating individual blip handles is not a general fix and would break world-position accuracy, waypoint behavior, or directional icons.

FiveM/Cfx documents `SET_MINIMAP_CLIP_TYPE(int type)` as a CFX-specific native: type 0 selects rectangular blip clipping and type 1 rounded clipping. Its presence in Cfx documentation is not proof that the standalone GTA V Legacy executable exposes the same native. Do not call Cfx hash `0xB8B4490C` from this ASI unless a matching standalone executable implementation and ABI are independently verified.

### Build-labelled script-facing evidence

A public reverse-engineering project documents GTA V build `1.0.3725.0` using its extracted `frontend.xml`, `hudcolor.dat`, game scripts, and Scaleform archives. Its inventory records 106 HUD blip natives and extensive use of the original engine blip API: creation for coordinates/entities, sprite and color selection, scale/alpha, routes, priorities, short-range filtering, existence checks, and removal. It also records `SET_RADAR_AS_INTERIOR_THIS_FRAME` / `SET_RADAR_AS_EXTERIOR_THIS_FRAME` for switching radar context, and 283 interior map movies in `scaleform_minimap`.

This is useful evidence that the script-facing system is broad and engine-managed, not a short list of shop or mission icons that our mod can safely enumerate. It is **not** evidence of the internal native renderer's exact projection/clamping algorithm, and build 1.0.3725.0 must not be assumed identical to the user's installed Legacy executable.

The implementation must therefore preserve the original blip API and interior/exterior transitions. The missing research target is still below the script-facing API: identify the build-matched native/render submission point where the engine applies the rectangular blip perimeter, or establish a safe render-layer clip that affects only radar blips.

Source: https://github.com/Goodvibes74/gta5-under-the-hood/blob/main/docs/ui/hud-colours-blips.md

Current implementation direction for standalone Legacy:

1. Identify the exact engine-side blip clipping/perimeter state or render path used by the target executable.
2. Determine whether it can be selected or safely adapted through an existing standalone native or a build-verified hook.
3. If the engine path cannot be adapted safely, investigate a bounded render-state/scissor/stencil solution that clips only the radar's blip layer, without replacing the map renderer or redrawing all game blips.
4. Treat the GPS route as a separate validation case; community reports indicate it may use a separate vector path and can still escape a circular mask/clip.
5. Preserve off-screen blip edge behavior, player heading arrow, north marker, vertical indicators, interior maps, expanded radar, and all original waypoint/GPS semantics.

A script that enumerates known blips and changes their coordinates or rotations is explicitly not an acceptable general solution: most built-in mission/world blips are engine-managed, and per-blip rewriting would be incomplete and fragile.

Evidence:
- FiveM guide distinguishes mask pixels from separately clipped blips and documents the Cfx-only rounded clip selector: https://fivem-minimaps.com/guides/fivem-round-minimap
- Cfx native declaration identifies the API namespace as CFX: https://github.com/citizenfx/fivem/blob/master/ext/native-decls/SetMinimapClipType.md
- Community discussion reports GPS route leakage as a separate clipping issue: https://www.reddit.com/r/ModdingLab/comments/1wlxjtv

### Important scope correction: timeline symbols are not proof of the HUD blip path

A second public extraction, from the repository `TomasA7x/GTA-5-Old-Gen-Repository`, provides a symbol table and ActionScript for `minimap_main_map.gfx`. It confirms these names in that extraction:

| Symbol | ID in this extraction |
|---|---:|
| `map` | 34 |
| `mapContainer` | 35 |
| `blipLayer` | 40 |
| `blipContainer` | 41 |
| `mapMaskSquarePause` | 43 |
| `mapMaskSquareBig` | 44 |
| `mapMaskSquare` | 45 |
| `CONTENT` | 48 |

The accompanying `MINIMAP_MAIN_MAP` class resolves the map through `_level0.asRootContainer.asMapContainer.asMapContainer.map`, toggles named map components, and registers map and roads layers. It does **not** read or position `blipLayer` or `blipContainer` in the exported ActionScript.

The symbol IDs differ from the build-3889 extraction. Therefore, IDs must never be hard-coded across builds; resolve by symbol name and inspect the target movie's actual timeline.

Most importantly, this evidence does not establish that `minimap_main_map.gfx` owns the live gameplay HUD blips. The movie may serve a map/overlay context distinct from the small live radar. Public guides describe gameplay blips and GPS as engine-rendered, while the Scaleform movie handles surrounding UI. Until the target build's movie invocation and timeline are verified, `blipLayer` / `blipContainer` remain an investigation lead—not an approved runtime hook point.

The next safe verification is to establish which Scaleform movie is active for (a) the small HUD radar, (b) expanded radar, and (c) pause map, then compare their timeline instances and the engine's blip submission path. Do not add a frame-script clamp to `blipContainer` based on symbol names alone.

Source extraction: https://github.com/TomasA7x/GTA-5-Old-Gen-Repository/tree/main/Documentation/Scaleforms/Scaleform%20Minimap/minimap_main_map.gfx

## 3B. Build 3889: separate minimap-main-map blip containers

The build-3889 public decompile exposes a second movie, `minimap_main_map.gfx`, separate from `minimap.gfx`. Its symbol table names distinct timeline symbols:

- `blipLayer` (symbol 46)
- `blipContainer` (symbol 47)
- `mapMaskSquarePause` (symbol 49)
- `mapMaskSquareBig` (symbol 50)
- `mapMaskSquare` (symbol 51)

Its root ActionScript class is `MINIMAP_MAIN_MAP`. The class registers the map and roads layers and toggles map components, but the decompiled class does not contain a blip world-to-screen transform or a blip perimeter clamp. This is a more precise lead than treating all minimap behavior as one `MINIMAP` class.

The names suggest that the main-map movie has dedicated blip-layer/container objects alongside square mask symbols. This makes the runtime contents and parent/mask relationships of `blipLayer`, `blipContainer`, and the square masks the next specific items to inspect. A Scaleform-side post-update radial clamp over the correct container is a possible route, but it is **not yet proven**: the decompile does not establish the timeline parent hierarchy, coordinate origin, or whether the engine overwrites clip positions after Scaleform frame scripts run.

Do not implement an `onEnterFrame` clamp until the target build confirms:
1. which container actually owns the live built-in blip clips;
2. whether player arrow, edge pointers, waypoint, GPS route, and radius markers share that container or use separate paths;
3. the container's local center and effective radius under normal, expanded, interior, safe-zone, and aspect-ratio layouts;
4. the order in which the game updates clip positions relative to Scaleform frame advancement.

If confirmed, the existing radial projection helper can be evaluated against the actual container-local coordinates. This would preserve the game's world-to-radar transform and adjust only the final perimeter behavior. It remains a candidate, not an implemented fix.

Structural reference: https://github.com/floppystudiodev/GTAV-Scaleforms-Decompiled/tree/main/minimap_main_map.gfx

## 4. Layout and aspect ratio

Community examples also identify minimap layout data in frontend.xml, including separate entries for minimap, minimap_mask, and minimap_blur.

The mask is applied within a screen-space rectangle, so the mask's texture aspect ratio and the minimap component dimensions must be considered together. A mathematically circular source texture can appear elliptical if stretched into a non-square viewport.

The project must calculate and validate the small-map and expanded-map layouts separately, including safe-zone and widescreen behavior.

Reference: https://forum.cfx.re/t/get-and-or-configure-minimap-data/2650210

## 5. Proposed implementation direction

The current evidence favors a layered approach:

1. Preserve the game's native radar/map renderer and all its state.
2. Establish the correct circular mask and clipping behavior for both normal and expanded radar.
3. Adapt the existing minimap Scaleform movie so its live health, armor, and ability values are drawn as three equal 120-degree arcs around the ring.
4. Keep satnav, interior indicators, underwater air meter, aircraft indicators, and other original radar states intact.
5. Use the native ASI only for functions that require runtime integration and have a verified single-player interface. Do not add a speculative hook just to justify an ASI-only architecture.

This may result in an ASI plus build-matched asset package. That is preferable to a fragile ASI-only implementation that discards original functionality.

## 6. Explicit unknowns and validation gates

Not yet established:

- whether the relevant mask replacement can be done at runtime in single-player through a supported native;
- whether the Legacy build accepts the same mask/clip behavior described by Cfx;
- the exact Scaleform ActionScript structure and symbol names in the user's game build;
- how the three arcs should map to the game's actual health, armor and protagonist-specific ability update calls;
- how the modified movie behaves after radar restarts, respawn, pause-menu transitions, resolution changes, big-map toggles and game updates.

Before implementation, obtain and inspect the target build's own minimap.gfx, associated texture dictionary and frontend.xml. Then record exact symbol/function names and compare the unmodified and modified movie.

## 7. Non-negotiable acceptance tests

- The map itself remains the game's map, not a recreated approximation.
- Roads, water, terrain, player arrow, blips, markers and GPS route remain visible and correctly clipped.
- The circular map remains correctly shaped at different aspect ratios and safe-zone settings.
- Small radar and expanded radar both work.
- Health, armor and ability are live values; each occupies exactly one third of the ring.
- Michael, Franklin and Trevor retain their original special-ability mechanics.
- Satnav, interior maps, underwater air meter, aircraft indicators and other radar states continue to work.
- No other HUD component or game mechanic is changed.
