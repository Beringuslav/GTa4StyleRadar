# Ring thickness parameter

## Geometry contract

RingThickness is the radial distance between the ring's outer and inner radii:

```text
RingInnerRadius = RingOuterRadius - RingThickness
```

The same band geometry is used by all three 120-degree status segments. Health, armor and special ability must not receive different thickness values.

## Status segment arrangement

Angles are measured clockwise from the top of the ring (12 o'clock). The three equal segments share boundaries and have this fixed arrangement on `radardisc`:

- **Health:** starts at 12 o'clock and runs clockwise through the upper-right side to the lower-right boundary (4 o'clock).
- **Armor:** starts at 4 o'clock, runs beneath the radar through the bottom-center, and ends at the lower-left boundary (8 o'clock).
- **Special ability:** starts at 8 o'clock and runs up the left side to 12 o'clock.

Each segment spans exactly 120 degrees. Their endpoints touch with no gaps or overlaps, and together they cover the full 360-degree ring. The ring renderer must use this same orientation for the meter fills and `radardisc` alignment; it must not reorder the three meters.

## Separators and contours

Three radial separator centerlines are placed at 0, 120 and 240 degrees. Each runs from the inner radius to the outer radius of the ring band. The renderer applies the black separator stroke; its width remains a renderer/configuration value and is not guessed here.

The inner and outer circular contours follow the band's inner and outer radii. They are black visual outlines and remain independent of meter fill. The purple background in the user's mock-up is only a preview filler; the final asset must have transparent pixels in the center and outside the ring.

`BuildRingSeparatorGeometry` returns the three boundary angles, radial extents and caller-supplied stroke width. It does not rasterize lines or select a colour.

## GTA IV visual reference

The final value must be measured from the original GTA IV HUD at a known native resolution and normalized to the radar's radius. Do not treat earlier illustrative pixel estimates as confirmed measurements. The public IV-SDK projects are modding interfaces, not Rockstar source code or authoritative measurements of the HUD's original geometry.

A reliable measurement requires an unmodified GTA IV HUD screenshot or the relevant original HUD resource, plus pixel/radial analysis. The target GTA V radar's size, aspect ratio and safe-zone transform must then be used to scale the normalized thickness.

## Current status

- Ring band geometry is implemented and unit-tested.
- Radial separator centerline geometry is implemented and unit-tested.
- No final GTA IV thickness measurement is recorded.
- No default pixel thickness is hardcoded.
- The renderer must supply the measured/configured thickness and separator stroke width at runtime.
