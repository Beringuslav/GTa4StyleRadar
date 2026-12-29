# Circular GPS route and mask geometry

## Problem being solved

A circular map texture does not guarantee that all game-managed icons and GPS geometry are constrained to a circular viewport. The project must solve the behavior, not merely the appearance.

## Blips and markers

GTa4StyleRadar must not enumerate a selected list of blips and reposition them, nor move individual blips to the circle perimeter as a substitute for clipping.

The required result is a verified original-game clipping boundary that covers the complete rendered marker geometry: ordinary blip sprites, player/heading indicators, off-screen indicators, labels, and area/radius shapes. If the target build does not provide a common clip, each original submission path must be independently identified and clipped without changing the game's blip metadata, projection, filtering, priority, sprite, colour, alpha/fade, scale, or mission semantics.

No blip-position helper is currently approved or connected to the runtime. The previous generic radial-clamping helpers have been removed because they encouraged a per-icon repositioning approach that is not an accepted implementation.

## GPS route geometry

A GPS route is an ordered polyline after the game's original coordinate transforms. Clipping every segment independently is not enough if disconnected visible pieces are later joined with one continuous line.

The helper `ClipSegmentToCircle` clips an individual segment. `ClipPolylineToCircle` builds one or more continuous visible runs. Each run must be submitted as a separate path (a new `moveTo`) so no artificial chord is drawn across an outside portion of the route.

The eventual runtime adapter must preserve route slots, order, colour, alpha, width and any special route-point metadata. It must split or otherwise preserve non-geometric control points before passing ordinary coordinate runs to this geometry helper.

These helpers are geometry only. They are not connected to GTA V's GPS submission path and do not prove that the game's route is submitted as a polyline in the same coordinate space.

## Generic mask polygon geometry

The helper `BuildEllipseMaskPolygon` generates a closed polygon mathematically. It does not create or assign a Scaleform mask, identify a render layer, or edit/replace `minimap.gfx`. The radii are supplied by the caller in whatever local coordinate system is established by a verified target runtime adapter.

The helper `ComputeLocalRadiiForScreenCircle` converts a desired screen-space radius into local X/Y radii by dividing through the absolute stage scale on each axis. This compensates for non-uniform transforms when those transform values are known. The helper does not discover a transform and does not prove that a Scaleform mask path is available.

## Critical limitation

These helpers are **not connected to GTA V's runtime renderer**. They prove and test GPS and mask geometry only. They cannot fix built-in shop/mission blips or GPS route rendering until the target executable's update/submission or runtime mask path is independently identified and safely integrated.

## Runtime integration requirements

1. Identify the target executable build and the actual runtime paths responsible for map, blip, and GPS rendering.
2. Prove which elements are covered by any proposed clip; do not infer a shared render layer from names or third-party source layouts.
3. Keep the pause-menu map on its original rendering path. Do not apply gameplay circular geometry to pause-map state.
4. Clip complete marker geometry rather than repositioning individual markers.
5. Preserve disconnected GPS route portions as separate paths and preserve route metadata.
6. Keep area/radius blips, edge arrows, player arrow, heading indicators and expanded gameplay-HUD behavior under explicit tests.
7. Preserve original filtering, alpha/fade, scale, sprite, colour, priority and mission semantics.

## Evidence and status

FiveM's `SET_MINIMAP_CLIP_TYPE(1)` is documented as a Cfx-only rounded blip clipping selector. It demonstrates that blip clipping is a separate concern from the texture mask, but does not establish a callable standalone Legacy native.

Sources:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://docs.fivem.net/natives/?_0xB8B4490C

Status: GPS segment/polyline clipping, local mask-radius conversion and closed ellipse-polygon geometry are implemented and unit-tested; blip clipping and target-build runtime integration remain unverified and are not claimed complete.
