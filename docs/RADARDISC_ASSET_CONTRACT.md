# Radar disc asset contract

## Required distribution layout

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The ASI resolves the texture relative to its own module path, never relative to the process working directory.

## Image and ring appearance contract

- PNG with a transparent background; preserve the alpha channel when loading and rendering.
- The transparent center must reveal the original live minimap. The purple field in the user's visual mock-up is a preview-only filler and must never be baked into the distributed PNG.
- The ring is divided into three equal 120-degree status segments: health on the upper-right, armor across the lower half, and special ability on the upper-left.
- The three segments meet at 12, 4, and 8 o'clock. Their separator centerlines are radial and span only the ring band; the renderer draws them in black, independently of meter fill.
- The ring has separate inner and outer black contour lines. These are outlines of the ring band, not additional meter segments.
- Meter fill colours must come from verified original GTA V HUD palette/value paths at runtime. The mock-up colours are visual candidates only; do not hard-code sampled RGB values or assume a palette index before target-build verification.
- Segment fill, separator lines and ring contours are distinct visual layers. A partially depleted meter must not move or erase the separators or contours.
- The texture is a high-resolution ring artwork/structure overlay only. It does not replace the original map mask textures and does not provide circular clipping of map tiles, blips or GPS.
- The texture resolution may exceed Rockstar's original mask dimensions; no matching-resolution restriction is imposed.

## Failure behavior

If the folder or PNG is missing, inaccessible or not a regular file, report a clear diagnostic and disable only the ring overlay. Do not crash the game and do not alter the original radar.

The current path resolver checks existence only. PNG decoding, alpha validation, GPU upload and draw submission are not implemented yet.

## Original mask separation

The user's confirmed original masks are radarmasksm.png and radarmasklg.png in update/update.rpf/x64/textures/graphics.ytd. They remain untouched. Do not edit graphics.ytd or substitute radardisc.png for either mask.

## Asset status

The reference image is a design reference, not the distributable asset. The final radardisc.png has not yet been supplied or integrated. Do not create a placeholder or reconstruct the artwork from a screenshot. The real PNG must be provided before image dimensions, alpha, colour and edge quality can be validated.
