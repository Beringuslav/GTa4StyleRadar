# Circular blip, GPS route and mask geometry

## Problem being solved

A circular map texture does not guarantee that all game-managed icons and GPS geometry are constrained to a circular viewport. The project must solve the behavior, not merely the appearance.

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

## Generic mask polygon geometry

The helper `BuildEllipseMaskPolygon` generates a closed polygon mathematically. It does not create or assign a Scaleform mask, identify a render layer, or edit/replace `minimap.gfx`. The radii are supplied by the caller in whatever local coordinate system is established by a verified target runtime adapter.

The helper `ComputeLocalRadiiForScreenCircle` converts a desired screen-space radius into local X/Y radii by dividing through the absolute stage scale on each axis. This compensates for non-uniform transforms when those transform values are known. The helper does not discover a transform and does not prove that a Scaleform mask path is available.

## Area and radius blips

Area/radius blips are not point icons. Radially clamping their centers is not sufficient to constrain their full shapes. They need a separate shape-clipping strategy or a verified engine-level circular clip. Edge arrows, player/heading indicators and text labels also need separate rendered-bounds tests.

## Critical limitation

These helpers are **not connected to GTA V's runtime renderer**. They prove and test geometry only. They cannot fix built-in shop/mission blips or GPS route rendering until the target executable's update/submission or runtime mask path is independently identified and safely integrated.

A per-script loop over user-created blips is insufficient: built-in mission and world blips are engine-managed, and GPS route rendering may follow a separate path. The eventual integration must preserve original metadata and behavior.

## Runtime integration requirements

1. Identify the target executable build and the actual runtime paths responsible for map, blip, and GPS rendering.
2. Prove which elements are covered by any proposed clip; do not infer a shared render layer from names or third-party source layouts.
3. Keep the pause-menu map on its original rendering path. Do not apply gameplay circular geometry to pause-map state.
4. Apply an icon-safe radius if any blip point is individually clamped.
5. Preserve disconnected GPS route portions as separate paths and preserve route metadata.
6. Keep area/radius blips, edge arrows, player arrow, heading indicators and expanded gameplay-HUD behavior under explicit tests.
7. Preserve original filtering, alpha/fade, scale, sprite, colour, priority and mission semantics.

## Evidence and status

FiveM's `SET_MINIMAP_CLIP_TYPE(1)` is documented as a Cfx-only rounded blip clipping selector. It demonstrates that blip clipping is a separate concern from the texture mask, but does not establish a callable standalone Legacy native.

Sources:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://docs.fivem.net/natives/?_0xB8B4490C

Status: point projection, icon-safe radial clamping, segment/polyline clipping, local mask-radius conversion and closed ellipse-polygon geometry are implemented and unit-tested; target-build runtime integration remains unverified and is not claimed complete.
