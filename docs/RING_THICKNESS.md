# Ring thickness parameter

## Geometry contract

RingThickness is the radial distance between the ring's outer and inner radii:

```text
RingInnerRadius = RingOuterRadius - RingThickness
```

The same band geometry is used by all three 120-degree status segments. Health, armor and special ability must not receive different thickness values.

The new pure helper BuildRingBandGeometry accepts the outer radius and thickness in the same coordinate units and returns the inner/outer radii. It rejects non-finite, zero, negative and over-wide values.

## GTA IV visual reference

The final value must be measured from the original GTA IV HUD at a known native resolution and normalized to the radar's radius. Do not treat earlier illustrative pixel estimates as confirmed measurements. The public IV-SDK projects are modding interfaces, not Rockstar source code or authoritative measurements of the HUD's original geometry.

A reliable measurement requires an unmodified GTA IV HUD screenshot or the relevant original HUD resource, plus pixel/radial analysis. The target GTA V radar's size, aspect ratio and safe-zone transform must then be used to scale the normalized thickness.

## Current status

- Ring band geometry is implemented and unit-tested.
- No final GTA IV thickness measurement is recorded.
- No default pixel thickness is hardcoded.
- The renderer must supply the measured/configured thickness at runtime.
