# Standalone GTA V Legacy radar runtime-hook research

Status: research and target-build identification only. No hook described here is approved for installation. The current GTa4StyleRadar ASI remains bootstrap-only.

## Required result

The ASI must make the gameplay HUD radar circular in behavior, not merely place a circular texture over a rectangular radar. Original game-managed blips, off-screen indicators, waypoint markers and GPS route geometry must stay inside the circular gameplay-HUD viewport. This must not change the pause-menu map.

Preserve the game's own blip registry, filtering, priority, sprite, colour, alpha/fade, scale, mission semantics, world-coordinate projection, GPS destination and route generation. Do not enumerate a hand-picked set of blips and reposition them from script.

## Rendering ownership

Public GTA V Legacy research separates the live radar into multiple layers:

- The background root contains the map movie and map tiles.
- A foreground masked root contains the 3D blip container and its foreground overlay, including GPS route layers, radius blips and sonar blips.
- A separate unmasked root contains the 2D blip layer and the health/status container.
- Scaleform mask objects are created dynamically at runtime and assigned to these roots; this is distinct from editing the `minimap.gfx` file or replacing the original mask textures.

A texture mask alone is not proof of circular clipping for every display element. A final ring overlay cannot erase content already drawn outside the circle. The current `CircularClipGeometry` module provides tested geometry primitives but is not connected to the game.

## Strong runtime-mask integration lead

A publicly indexed source mirror named `TheeBabyGoat/GameSource` contains a GTA V-style minimap render-thread implementation. Its provenance and correspondence to the user's installed GTA V Legacy executable are not established. Treat it as a research lead only: do not copy its implementation, offsets, binary material or assume its interfaces match the target build.

The layer setup in the mirror indicates:

- The map movie is attached under a background root.
- The foreground masked root contains the 3D blip container; its foreground overlay contains GPS route layers and radius/sonar blip layers.
- The separate unmasked root contains the 2D blip layer and the health/status container.
- The runtime mask routine creates an empty Scaleform movie clip, draws a filled polygon using `beginFill`, `moveTo`, `lineTo` and `endFill`, then assigns it with `setMask`.
- The mask setup applies masks to the map/background and foreground masked roots. The pause-map path additionally enables a mask on the unmasked root in a specific pause-map state.

### Source-level declarations and state guard

The mirrored header declares `SetMaskOnLayer(bool bSet, s32 iLayer)` as a private static method and `SetMask(bool bSet)` as a public static method. It also exposes an inline `IsInPauseMap()` accessor that returns `ms_MiniMapRenderState.m_bIsInPauseMap`. The render-state structure separately records `m_bIsInBigMap`, `m_bIsInPauseMap`, `m_bIsInCustomMap`, `m_bShouldRenderMiniMap` and other contextual flags.

The source-level GPS declaration is:

`RenderNavPath(s32 routeNum, s32 pointCount, Vector3* points, Color32 colour, float offsetX, float offsetY, bool clipFirstLine, float clipX, float clipY, float roadWidthMiniMap, float roadWidthPauseMap)`

The blip update declaration is:

`UpdateIndividualBlip(CBlipComplex* blip, s32 mapRotation, bool rangeCheckOnly)`

These declarations help define what must be recovered from the target binary, but they are not target-build ABI evidence. The target's exact calling convention, register/stack layout, static state location, enum values and structure offsets must be independently verified. In particular, never infer a pause-map guard from a guessed structure offset.

The mirror also defines `IsInGameMiniMapDisplaying()` as a predicate based on `m_bShouldRenderMiniMap`, `m_bIsInBigMap`, `m_bIsInCustomMap` and `m_bIsInPauseMap`. This is a more precise conceptual guard for small/expanded gameplay-HUD radar than checking only whether the pause menu is active. The target-build implementation and its exact state semantics still need to be verified before use.

The mirrored `SetMask(bool)` implementation calls `SetMaskOnLayer` for the foreground masked root and the background map root. It only enables a mask on the unmasked root when `m_bIsInPauseMap` is true **and** the pause menu is not navigating content; otherwise it explicitly removes that root mask. This is important: the gameplay HUD's 2D blip layer lives in the unmasked root, alongside the health/status container. A gameplay circular mask must therefore be attached to the 2D blip child itself, not to the whole root. During pause-map transitions, the original root-mask behavior must be left intact.

This suggests a better primary approach than manually moving known blips: hook the target-build runtime mask-creation path and replace the rectangular mask polygon with a circular polygon for gameplay HUD states. Apply the same screen-space boundary to the background map root and the foreground 3D blip/GPS root. This can potentially clip built-in icons and GPS together while preserving their original positions and metadata.

The 2D blip layer requires separate treatment: it shares the unmasked root with the health/status container. Do **not** simply mask the entire unmasked root during gameplay, because that could clip health bars or unrelated HUD elements. First identify which 2D elements need circular clipping; if required, apply a separate mask directly to the 2D blip layer while leaving the health/status container alone.

### Exact circular edge behavior in the public source mirror

The inspected `UpdateIndividualBlip` implementation provides more detail about the existing circular edge path:

- The source mirror initializes `bMiniMapSquare` to `true`.
- Its non-final initialization path sets `bMiniMapSquare = false` when the development parameter `PARAM_minimapRound` is enabled. That parameter is inside `#if !__FINAL` and is not evidence of a retail runtime switch.
- In the edge-position branch, circular mode uses a radial distance limit named `MAX_2D_RADAR_DISTANCE_RADIUS_CIRCLE`; square mode uses a separate rectangular limit and X/Y clamp.
- When a normal blip exceeds the circular limit, the code scales its X/Y vector toward the radar center, preserving direction. In circular mode it marks the blip as edge-of-radar; short-range non-flashing blips may instead be hidden.
- The source excludes radius blips and area blips from this ordinary point-clamp branch. Area blips use `IsAreaBlipOutsideMapBounds` checks, so they need separate full-shape clipping verification.
- When a blip is marked on the radar edge, the code disables its 3D-map presentation path and uses the 2D edge presentation path. This matters because the 2D blip child is not necessarily covered by the same root mask as the map and 3D foreground layer.

The source's example constants (including its circular and square edge distances) are build/source-specific research values only. They are **not** accepted project constants and must not be copied into the ASI as fixed values. The target Legacy executable must supply or verify its own radius, icon inset, zoom behavior and context branches.

This strengthens the preferred approach for ordinary off-screen blips: preserve the game's own per-blip filtering and radial edge-position logic if a corresponding retail code path can be located. Do not enumerate or recreate individual blips. The remaining work is to identify the retail flag/branch in each supported executable build and activate it only for gameplay HUD states, leaving pause/custom map behavior unchanged. The mask still has to cover the map and any 3D blips/GPS that remain in masked layers; the 2D edge icons must be verified independently.

### Existing circular edge-mode flag

The same public source mirror declares a global `bMiniMapSquare`, initialized to `true`. In its non-final initialization path, the development parameter `PARAM_minimapRound` sets this flag to `false`. The blip update routine then selects its circular radial edge-distance logic when the flag is false, and its rectangular edge-clamp branch when it is true.

This is a valuable lead: instead of replacing Rockstar's entire blip update logic, the ASI may be able to activate the game's existing circular blip behavior for gameplay-HUD updates. However, the development parameter is guarded by `#if !__FINAL`, so it cannot be assumed to exist in the retail executable. The global flag also affects any code path that reads it, including pause-map blip updates. Do not write to it globally or permanently until the exact target-build data location and a reliable gameplay-only state guard are verified. Preserve the original value and pause-map behavior.

This flag is a blip-position/edge-behavior lead only. It does not by itself prove circular clipping of GPS route geometry, area/radius blip shapes, or the complete rendered glyph bounds. The runtime Scaleform mask path remains the preferred way to clip the map and foreground 3D blip/GPS layers together.

The pause-map path must remain exactly as the game expects. Do not replace its rectangular/full-map mask with the gameplay circle. The runtime hook must use a target-build-verified pause-map state guard and must preserve the original mask behavior whenever the map is not the gameplay HUD radar.

The helper `BuildEllipseMaskPolygon` generates a closed polygon for a runtime mask. Its local X/Y radii can compensate for non-uniform Scaleform stage transforms; the target adapter must calculate those radii from the actual radar viewport and stage transform. The helper is geometry only, not a hook.

### Blip update fallback

`CMiniMap_RenderThread::UpdateIndividualBlip(CBlipComplex*, s32, bool)`

The mirrored implementation performs per-blip eligibility/flag checks, starts from the blip's world position, calculates a radar-space position, applies edge behavior, and updates the Scaleform display object. It contains both circular and square edge-distance handling, with special branches for pause map, big map, custom map and other contexts. A target-build hook here is a fallback for elements not covered by the mask, not a reason to replace the original filtering or metadata logic.

### GPS route fallback

`CMiniMap_RenderThread::RenderNavPath(s32 routeNum, s32 pointCount, Vector3* points, Color32 colour, ...)`

The mirrored implementation receives an ordered route-point array and sends a series of `moveTo` / `lineTo` operations to a Scaleform GPS layer. It also has separate pause-map/custom-map handling and different route-width behavior.

If the foreground mask does not clip the GPS layer in the target build, this is a separate candidate route hook. Process each consecutive projected route segment before Scaleform submission, preserve disconnected visible runs as separate `moveTo` paths, and retain route order, colour, alpha, width, route slot and special player-trail points.

Research source:
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.h
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.cpp

## Independent FusionFix confirmation of the blip update function family

A separate public FusionFix source file for GTA V references `CMiniMap_RenderThread::UpdateIndividualBlip` and contains a build-specific pattern used for a heading/precision adjustment inside that code path. It also references the area-blip and heading-indicator routines.

This is useful independent evidence that the blip update function family is present in a maintained GTA V modding target and can be located with pattern scanning. However, the published pattern is a mid-function code location used for a different correction; it is **not** a verified function-entry hook or a ready-made radial-clipping hook. Do not copy it as the GTa4StyleRadar hook signature or assume it matches every Legacy executable build.

The inspected FusionFix file does not establish a GPS `RenderNavPath` hook. The GPS route path therefore remains a separate target-build identification task.

Source:
- https://github.com/ThirteenAG/WidescreenFixesPack/blob/8444289954f4adccb04a575ff9a14143f31a6993/source/GTAV.FusionFix/Minimap.ixx

## Independent WebAssembly-port cross-check

The public `caruno-git/playgta5-to-rust` project contains a generated Rust translation of a GTA V WebAssembly build. Its generated function catalog identifies:

- `CMiniMap_RenderThread::SetMaskOnLayer(bool, int)` as function index 35261;
- `CMiniMap_RenderThread::RenderNavPath(...)` as function index 35417.

The translated call graph shows `SetMaskOnLayer` being called from minimap container setup, minimap property setup, pause-menu setup and container removal. It also shows the GPS control path calling `RenderNavPath`. This is an independent behavioral cross-check for the function roles and their separation.

This repository is a translation of a browser/WebAssembly game build, not the Windows GTA V Legacy executable. Its function indexes, linear-memory addresses, ABI and generated Rust are **not** usable as PC hook signatures, offsets or calling conventions. Use it only to corroborate behavior and call relationships.

Sources:
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035261_cminimap_renderthread_setmaskonlayer_bool_int.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035417_cminimap_renderthread_rendernavpath_int_int_rage_vector3_ptr_rag.rs
- https://github.com/caruno-git/playgta5-to-rust

## SetMaskOnLayer and GPS call-graph isolation

The independent WebAssembly translation exposes an important constraint that was not visible from the function names alone:

- `SetupContainers` calls `SetMaskOnLayer(true, 0)`, `SetMaskOnLayer(true, 1)`, and conditionally `SetMaskOnLayer(condition, 2)`.
- `SetupMiniMapProperties` makes the same three calls.
- `SetupForPauseMenu` also makes the same three calls.
- `RemoveContainers` calls `SetMaskOnLayer(false, 0/1/2)`.

Therefore, `SetMaskOnLayer(bool, int)` is a shared mask-management routine used by both gameplay radar setup and pause-menu setup. **A hook that replaces every call with a circular mask would violate the pause-map exclusion.** The function name or its layer index alone does not distinguish the context. A target-build-verified gameplay-state guard is mandatory, and original arguments/behavior must be forwarded unchanged for pause-map, custom-map and non-gameplay contexts.

The WebAssembly translation also shows `SetupForPauseMenu` invoking `UpdateWithActionScriptOnRT`, while the normal minimap property path forces a GPS update and the ActionScript update path calls `RenderNavPath` with route points. This confirms that GPS route submission is a separate render-thread path from the generic mask setup. The presence of a mask call does not prove that the GPS line is covered by that mask in every target build; that must be verified by following the actual render-layer assignment and observing the result.

The observed `SetMaskOnLayer` argument pairs (0, 1, 2) are WebAssembly-port call-site values only. Do not assign semantic names such as "map", "3D blips" or "2D blips" to those numeric layer IDs without corroborating the target build. Likewise, do not use the WASM function indexes or memory addresses as Windows hook offsets.

Source call sites:
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035256_cminimap_renderthread_setupcontainers.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035404_cminimap_renderthread_setupminimapproperties_bool.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035408_cminimap_renderthread_setupforpausemenu_bool.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035299_cminimap_renderthread_removecontainers.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035406_cminimap_renderthread_updatewithactionscriptonrt_bool_bool.rs
- https://github.com/caruno-git/playgta5-to-rust/blob/6cdaf150d02f51dd467f0df550293d158906bf0a/linked/generated/gen008/src/f_035417_cminimap_renderthread_rendernavpath_int_int_rage_vector3_ptr_rag.rs

## A separate Legacy ASI hook example — and why it is not our solution

The public `WorldTravelTeam/ASI` source contains minimap hooks for:

- `CMiniMap_RenderThread::RenderBitmaps`
- `CSupertiles::Render`

It demonstrates build-sensitive pattern scanning and MinHook use in a standalone Legacy ASI, but those hooks suppress map bitmap/supertile rendering. They do not establish the blip update or GPS route submission hooks needed here. They are not approved for this project, especially because their effects may include map contexts outside the gameplay HUD.

Source:
- https://github.com/WorldTravelTeam/ASI/blob/4a0bd0d6359cf455a02ac237b6e815d441064cb2/WorldTravel/src/Minimap.cpp

## Required target-build verification

The public source names are leads, not usable hook signatures. For the exact target GTA V Legacy executable, the next task is to identify and verify:

1. The target-build runtime mask-creation function and its call sites for map, foreground 3D blips/GPS and the 2D blip layer.
2. The target-build state guard that distinguishes gameplay HUD from pause-map rendering.
3. Whether the mask routine is called again after minimap restart, big-map transition, resolution change, respawn or Scaleform movie recreation.
4. The target-build blip update/projection function for any elements outside the mask.
5. The target-build GPS route point submission function if the GPS layer is not covered by the foreground mask.
6. The calling convention, argument layout, pointer validity, render-thread affinity, lifetime and re-entrancy behavior.
7. Unique signature match count and surrounding disassembly for each supported executable build.

For every hook, record the executable product/build version and PE timestamp, signature, match count, disassembly, ABI, thread constraints, state guard, failure behavior and teardown behavior. If a signature is missing or ambiguous, do not install the hook.

## Geometry integration contract

- Primary mask: create a true circle in screen space, using the actual mask viewport and inverse stage transform.
- Map and foreground 3D blips/GPS: apply the same gameplay-HUD circular mask to both layers.
- 2D blips: mask the specific 2D blip layer only if required; do not mask the whole unmasked root because it also contains health/status elements.
- Blips outside the mask: use radial point clamping only as a verified fallback, preserving original metadata and icon bounds.
- GPS outside the mask: use segment/polyline clipping only if the Scaleform layer is not already covered by the mask.
- Area/radius blips: ensure the entire shape is clipped by the mask; do not treat them as point icons.
- Pause map: preserve its original mask, blip positions, route, viewport and rendering without modification.

A render-pass stencil/mask approach may be evaluated only if disassembly proves that all in-scope gameplay radar content is rendered within the identified maskable layers and the pause map is outside the gameplay branch. A rectangular scissor is not a circular clip.

## Mask and asset boundaries

The user's confirmed original game textures are `radarmasksm` and `radarmasklg`, located in `update/update.rpf/x64/textures/graphics.ytd`. They remain untouched and are not replaced by `radardisc.png`.

The external `radardisc.png` is a separate, ASI-owned visual ring asset. It may use a higher resolution than Rockstar's original textures; its resolution is not constrained to match the original mask dimensions. It does not replace the game's map mask and cannot solve blip/GPS clipping by itself.

## Current implementation status

- Radial blip point projection and icon-safe clamping: geometry implemented and unit-tested; no runtime connection.
- GPS segment and continuous-polyline clipping: geometry implemented and unit-tested; no runtime connection.
- Closed runtime Scaleform mask polygon: geometry implemented and unit-tested; no runtime connection.
- Target-build runtime mask hook: strong layer/function candidate identified from a public source mirror; exact target signature/ABI/state guard not yet verified.
- Existing circular blip edge-mode flag: candidate global and development-only round-mode parameter identified in the source mirror; retail data location and gameplay-only control remain unverified.
- Target-build 2D blip layer: separate from health/status root in the research mirror; exact target-build clipping needs verification.
- Pause-map non-interference: mandatory acceptance condition; not runtime-verified.

No in-game test or runtime clipping implementation can be claimed until the target executable paths are identified, hooked safely and exercised in the game.
