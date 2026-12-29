# Circular blip, GPS route and runtime mask geometry

## Problem being solved

The user's reported defect is not glyph rotation. With circular replacements for radarmasksm and radarmasklg, built-in location icons and GPS can still use the rectangular radar's edge behavior. The result is a round map image with content that crosses the intended circular viewport.

## Blip point projection

After the game's original world-coordinate-to-radar transform has produced a point relative to the radar center, the perimeter operation is radial projection:

```text
d = sqrt(x*x + y*y)
if d <= R: keep (x, y)
if d > R:  (x, y) = (x*R/d, y*R/d)
```

This preserves the bearing of the blip from the player and changes only its distance to the circular edge. It does not rotate the icon artwork, alter the blip's world coordinates, or change GPS destination data.

The helper `ClampBlipToCircle` implements this operation. `ClampBlipToCircleWithExtent` reserves a conservative radial bound for the rendered icon, so the glyph itself can remain inside the circle rather than merely keeping its center inside. The extent must be calculated from the actual rendered sprite size and scale by the eventual runtime adapter; it is not a hardcoded universal value.

## GPS route geometry

A GPS route is an ordered polyline after the game's original coordinate transforms. Clipping every segment independently is not enough if disconnected visible pieces are later joined with one continuous line.

The helper `ClipSegmentToCircle` clips an individual segment. `ClipPolylineToCircle` builds one or more continuous visible runs. Each run must be submitted as a separate path (a new `moveTo`) so no artificial chord is drawn across an outside portion of the route.

The eventual runtime adapter must preserve route slots, order, colour, alpha, width and any special route-point metadata. It must split or otherwise preserve non-geometric control points before passing ordinary coordinate runs to this geometry helper.

## Runtime Scaleform mask geometry

The helper `BuildEllipseMaskPolygon` creates a closed polygon that can be used to construct a Scaleform mask at runtime. It does not edit or replace `minimap.gfx`. The radii are supplied in the mask's local coordinate space.

The helper `ComputeLocalRadiiForScreenCircle` converts a desired screen-space radius into local X/Y radii by dividing through the absolute stage scale on each axis. This compensates for non-uniform Scaleform stage transforms so the mask remains circular in screen pixels. The runtime adapter must supply the actual target-build transform values; the helper does not discover them.

The runtime integration research identifies separate maskable layers for map content and foreground 3D blips/GPS. The 2D blip layer is separate from the health/status container, so it must be handled selectively rather than masking the entire unmasked root and accidentally clipping HUD elements.

## Area and radius blips

Area/radius blips are not point icons. Radially clamping their centers is not sufficient to constrain their full shapes. They need a separate shape-clipping strategy or a verified engine-level circular clip. Edge arrows, player/heading indicators and text labels also need separate rendered-bounds tests.

## Critical limitation

These helpers are **not connected to GTA V's runtime renderer**. They prove and test geometry only. They cannot fix built-in shop/mission blips or GPS route rendering until the target executable's update/submission or runtime mask path is hooked safely.

A per-script loop over user-created blips is insufficient: built-in mission and world blips are engine-managed, and GPS route rendering follows a separate path. The eventual hooks must operate on original game-managed layers or coordinates, after the game's original transforms, while preserving all original metadata and behavior.

## Runtime integration requirements

1. Identify the target executable build and locate the runtime Scaleform mask path or engine blip/GPS submission routines.
2. If using the Scaleform mask path, apply a circular mask to the map root and the foreground 3D blip/GPS root, and selectively handle the 2D blip layer without masking the health/status container.
3. Keep the pause-menu map on its original mask path. Do not apply gameplay circular geometry to pause-map state.
4. Apply an icon-safe radius if any blip point is individually clamped.
5. Preserve disconnected GPS route portions as separate paths and preserve route metadata.
6. Keep area/radius blips, edge arrows, player arrow, heading indicators and expanded gameplay-HUD behavior under explicit tests.
7. Preserve original filtering, alpha/fade, scale, sprite, colour, priority and mission semantics.

## Evidence and status

FiveM's `SET_MINIMAP_CLIP_TYPE(1)` is documented as a Cfx-only rounded blip clipping selector. It demonstrates that blip clipping is a separate concern from the texture mask, but does not establish a callable standalone Legacy native.

A public GTA V-style minimap source mirror and a separate FusionFix source file identify useful function families and the runtime layer structure for target-build research. They do not prove that the current installed Legacy executable has identical code, addresses or ABI. See [LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md](LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md).

Sources:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.cpp
- https://github.com/TheeBabyGoat/GameSource/blob/0742398c38d94cbc2c200648145519a833c4a616/source/frontend/MiniMapRenderThread.h
- https://github.com/ThirteenAG/WidescreenFixesPack/blob/8444289954f4adccb04a575ff9a14143f31a6993/source/GTAV.FusionFix/Minimap.ixx

Status: point projection, icon-safe radial clamping, segment/polyline clipping, local mask-radius conversion and closed runtime-mask polygon geometry are implemented and unit-tested; target-build runtime hooks remain unverified and are not claimed complete.
