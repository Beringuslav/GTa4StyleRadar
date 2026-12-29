# Standalone GTA V Legacy radar runtime-hook research

Status: research and target-build identification only. No hook described here is approved for installation. The current GTa4StyleRadar ASI remains bootstrap-only.

## Required result

The ASI must make the gameplay HUD radar circular in behavior, not merely place a circular texture over a rectangular radar. Original game-managed blips, off-screen indicators, waypoint markers and GPS route geometry must stay inside the circular gameplay-HUD viewport. This must not change the pause-menu map.

Preserve the game's own blip registry, filtering, priority, sprite, color, alpha/fade, scale, mission semantics, world-coordinate projection, GPS destination and route generation. Do not enumerate a hand-picked set of blips and reposition them from script.

## Rendering ownership

Public GTA V Legacy research separates the live radar into at least two responsibilities:

- The game-side minimap system calculates blip positions and sends blip display updates to the minimap movie.
- The GPS path is assembled from route points and sent to a Scaleform GPS layer.
- Scaleform presents those elements together with the map and HUD controls.

A texture mask alone is not proof of circular clipping for every display element. A final ring overlay cannot erase content already drawn outside the circle. The current `CircularClipGeometry` module is only a tested mathematical helper; it is not connected to the game.

## Concrete integration leads from a public source mirror

A publicly indexed source mirror named `TheeBabyGoat/GameSource` contains a GTA V-style minimap render-thread implementation. Its provenance and correspondence to the user's installed GTA V Legacy executable are not established. Treat it as a research lead only: do not copy its implementation, offsets, binary material or assume its interfaces match the target build.

The source exposes three particularly relevant conceptual paths:

### Blip update path

`CMiniMap_RenderThread::UpdateIndividualBlip(CBlipComplex*, s32, bool)`

The mirrored implementation performs per-blip eligibility/flag checks, starts from the blip's world position, calculates a radar-space position, applies edge behavior, and updates the Scaleform display object. It also distinguishes display modes and contextual map states. This makes the function family a much stronger candidate for the built-in blip problem than hooks that only suppress map bitmap rendering.

For GTa4StyleRadar, a target-build hook would need to preserve the original function's complete filtering and metadata behavior, then apply a radial boundary operation only to the gameplay HUD case. It must not alter pause-map behavior. The exact point at which the original transform and edge rules have completed must be established from the target executable before choosing whether to adjust the projected point or the final display-object coordinates.

The mirrored source contains both circular and square edge-distance handling, with special branches for pause map, big map, custom map and other contexts. This is a warning not to replace the entire original routine with a simplified clamp. Preserve the game's own short-range disappearance, flashing, area/radius blip, height indicator, edge-arrow, rotation and scaling rules.

### GPS route path

`CMiniMap_RenderThread::RenderNavPath(s32 routeNum, s32 pointCount, Vector3* points, Color32 colour, ...)`

The mirrored implementation receives an ordered route-point array and sends a series of `moveTo` / `lineTo` operations to a Scaleform GPS layer. It also has separate pause-map/custom-map handling and different route-width behavior.

This indicates a separate, concrete GPS integration point: a target-build hook can potentially process each consecutive route segment after the game's existing coordinate offsets have been applied and before the route is submitted to Scaleform. The ASI's segment/polyline clipping helpers are intended for this geometry stage. The hook must preserve route order, colour, alpha, width, route slot, special player-trail points and all original pause-map behavior. Do not assume every point is an ordinary route vertex.

### Mask and render-state path

The mirrored source has a mask setup path that creates a Scaleform mask and applies it to selected movie layers. It also has explicit pause-map state branching. This supports the architectural distinction between map/mask setup and per-blip/GPS updates, but does not authorize us to edit `minimap.gfx` or to reuse the source's mask implementation.

The project rule remains: no modification, replacement or patching of `minimap.gfx`, no modification of `graphics.ytd`, and no effect on pause-menu maps.

Research source:
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.h
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.cpp

## Independent FusionFix confirmation of the blip update function family

A separate public FusionFix source file for GTA V references `CMiniMap_RenderThread::UpdateIndividualBlip` and contains a build-specific pattern used for a heading/precision adjustment inside that code path. It also references the area-blip and heading-indicator routines.

This is useful independent evidence that the blip update function family is present in a maintained GTA V modding target and can be located with pattern scanning. However, the published pattern is a mid-function code location used for a different correction; it is **not** a verified function-entry hook or a ready-made radial-clipping hook. Do not copy it as the GTa4StyleRadar hook signature or assume it matches every Legacy executable build.

The inspected FusionFix file does not establish a GPS `RenderNavPath` hook. The GPS route path therefore remains a separate target-build identification task.

Source:
- https://github.com/ThirteenAG/WidescreenFixesPack/blob/8444289954f4adccb04a575ff9a14143f31a6993/source/GTAV.FusionFix/Minimap.ixx

## A separate Legacy ASI hook example — and why it is not our solution

The public `WorldTravelTeam/ASI` source contains minimap hooks for:

- `CMiniMap_RenderThread::RenderBitmaps`
- `CSupertiles::Render`

It demonstrates build-sensitive pattern scanning and MinHook use in a standalone Legacy ASI, but those hooks suppress map bitmap/supertile rendering. They do not establish the blip update or GPS route submission hooks needed here. They are not approved for this project, especially because their effects may include map contexts outside the gameplay HUD.

Source:
- https://github.com/WorldTravelTeam/ASI/blob/4a0bd0d6359cf455a02ac237b6e815d441064cb2/WorldTravel/src/Minimap.cpp

## Required target-build verification

The public source names are leads, not usable hook signatures. For the exact target GTA V Legacy executable, the next task is to identify and verify:

1. The target-build function corresponding to the blip update/projection path.
2. The target-build function corresponding to GPS route point submission.
3. Whether either function is called for pause-map rendering, and the exact reliable state guard separating gameplay HUD from pause map.
4. Whether small and expanded gameplay HUD radars share the same functions or require separate handling.
5. The calling convention, argument layout, pointer validity, thread affinity, lifetime and re-entrancy behavior.
6. Unique signature match count and surrounding disassembly for each supported executable build.

For every hook, record the executable product/build version and PE timestamp, signature, match count, disassembly, ABI, thread constraints, state guard, failure behavior and teardown behavior. If a signature is missing or ambiguous, do not install the hook.

## Geometry integration contract

- Blips: apply radial clamping to the game's already-projected radar-space position, preserving bearing and original blip metadata. Account for the rendered icon extent so the glyph itself does not cross the circular boundary. Do not move world coordinates.
- GPS: clip each already-projected route segment against the same circle before the original Scaleform submission. Preserve line style, route slot, order, colour, alpha, width and any special route points.
- Area/radius blips: do not treat them as point icons; they need a separate shape-clipping strategy or a proven engine-level circular clip.
- Edge arrows and player/heading indicators: preserve original semantics and test their artwork bounds separately.
- Small and expanded gameplay HUD: handle only the in-game HUD radar states.
- Pause map: never change its blip positions, route, mask, viewport or rendering.

A render-pass stencil/mask approach may be evaluated only if disassembly proves that all in-scope gameplay radar content is rendered within a uniquely identifiable pass and the pause map is outside it. A rectangular scissor is not a circular clip.

## Mask and asset boundaries

The user's confirmed original game textures are `radarmasksm` and `radarmasklg`, located in `update/update.rpf/x64/textures/graphics.ytd`. They remain untouched and are not replaced by `radardisc.png`.

The external `radardisc.png` is a separate, ASI-owned visual ring asset. It may use a higher resolution than Rockstar's original textures; its resolution is not constrained to match the original mask dimensions. It does not replace the game's map mask and cannot solve blip/GPS clipping by itself.

## Current implementation status

- Radial blip point projection: pure geometry helper implemented and unit-tested; no runtime connection.
- Icon-safe radial clamping: geometry helper implemented and unit-tested; no runtime connection.
- GPS segment and continuous-polyline clipping: geometry helpers implemented and unit-tested; no runtime connection.
- Target-build blip update hook: candidate function family identified from a public source mirror and independently referenced by FusionFix; exact target signature/ABI/state guard not yet verified.
- Target-build GPS route hook: candidate function family identified from a public source mirror; exact target signature/ABI/state guard not yet verified.
- Gameplay-HUD-only boundary: not yet proven in the target executable.
- Pause-map non-interference: mandatory acceptance condition; not runtime-verified.

No in-game test or runtime clipping implementation can be claimed until the target executable paths are identified, hooked safely and exercised in the game.
