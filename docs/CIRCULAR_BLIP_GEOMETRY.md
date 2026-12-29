# Circular blip perimeter geometry

## Problem being solved

The user's reported defect is not glyph rotation. With circular replacements for radarmasksm and radarmasklg, the map image is round but built-in location icons still appear to use the rectangular radar's edge behavior. The icons therefore occupy the rectangle's corners/perimeter instead of being constrained to the circular viewport.

## Correct mathematical operation

After the game's original world-coordinate-to-radar transform has produced a screen-space point relative to the radar center, the perimeter operation is radial projection:

```text
d = sqrt(x*x + y*y)
if d <= R: keep (x, y)
if d > R:  (x, y) = (x*R/d, y*R/d)
```

This preserves the bearing of the blip from the player and changes only its distance to the circular edge. It does not rotate the icon artwork, alter the blip's world coordinates, or change GPS destination data.

The helper in circular_clip_geometry.hpp implements this operation in normalized radar coordinates and has independent C++ tests. It is deliberately isolated from game integration.

## GPS route segment geometry

A GPS route can be represented as a sequence of screen-space line segments after the game's original world-to-radar transform. The helper also exposes ClipSegmentToCircle, which clips one such segment to the filled circular viewport by solving the segment-circle intersection interval.

The tests cover fully-inside segments, a line crossing the full diameter, a tangent, a segment fully outside, an inside-to-outside segment, zero-length segments, and invalid input. This is only a geometry primitive: it does not retrieve or redraw the game's GPS route and is not connected to the runtime renderer.

## Critical limitation

These helpers are **not yet connected to GTA V's renderer**. They prove and test geometry only. They cannot fix built-in shop/mission blips or GPS route rendering until we identify a verified standalone Legacy hook at the point where the engine projects or submits radar content.

A per-script loop over user-created blips is insufficient: built-in mission and world blips are engine-managed, and GPS route rendering may follow another path. The eventual hook must act on the original engine-produced radar points/segments after the world-to-radar transform, while preserving all other blip metadata and drawing behavior.

## Runtime integration requirements

1. Identify the target executable build and locate the engine's blip projection/clamp routine or equivalent render submission point.
2. Confirm whether the game clamps to a rectangular safe area before drawing the blip, and whether that clamp can be replaced with a radial clamp without changing upstream world projection.
3. Apply an icon-safe radius (circle radius minus half the rendered icon extent) so icons do not protrude outside the mask.
4. Keep player arrow, heading/direction indicators, off-screen edge blips, waypoint, GPS route, and expanded gameplay-HUD behavior under explicit tests. The pause-menu map is out of scope and must remain unchanged.
5. Preserve original blip filtering, alpha/fade, scale, sprite, color, priority and mission semantics.

## Evidence and status

FiveM's SET_MINIMAP_CLIP_TYPE(1) is documented as a Cfx-only rounded blip clipping selector. It demonstrates that blip clipping is a separate concern from the texture mask, but does not establish a callable standalone Legacy native.

The public reverse-engineered GTA SA radar implementation is useful only as an algorithmic analogue: it has distinct world-to-radar transforms, point limiting, blip drawing and map drawing routines. It is not evidence for GTA V addresses or ABI.

Sources:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Radar.h
- https://github.com/gta-reversed/gta-reversed/blob/master/source/game_sa/Radar.cpp

Status: point projection and segment clipping geometry are implemented and tested; target-build runtime hook remains unverified and is not claimed complete.
