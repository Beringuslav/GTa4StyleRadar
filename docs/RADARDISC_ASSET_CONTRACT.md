# Radar disc asset contract

## Optional distribution layout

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
- The texture is a high-resolution alpha mask for the ASI-owned ring geometry. Its alpha channel modulates the visibility of the ring fill, separators and contours in the D3D11 pixel shader; its RGB channels are not used as the ring colour. The same alpha mask is applied with wave fill enabled or disabled. It does not replace the original map mask textures and does not provide circular clipping of map tiles, blips or GPS.
- The texture resolution may exceed Rockstar's original mask dimensions; no matching-resolution restriction is imposed.

## Failure behavior

If the optional folder or PNG is missing, inaccessible, not a regular file, not a square PNG, or does not contain both fully transparent and visible pixels, report a clear diagnostic and use an opaque 1x1 fallback mask. The ring geometry can still render without texture masking. Do not crash the game and do not alter the original radar.

The runtime path resolver, WIC PNG decoder, RGBA8 alpha validation, D3D11 texture/SRV/sampler creation, and pixel-shader alpha sampling are implemented. WARP tests exercise transparent and opaque mask regions with both animated and static fill geometry. The final user-supplied radardisc.png bytes have not yet been provided for validation, and no in-game visual result is claimed.

## Original mask separation

The user's confirmed original masks are radarmasksm.png and radarmasklg.png in update/update.rpf/x64/textures/graphics.ytd. They remain untouched. Do not edit graphics.ytd or substitute radardisc.png for either mask.

## Asset status

The reference image is a design reference, not the distributable asset. The final radardisc.png bytes have not yet been supplied or validated against the runtime loader. Do not create a placeholder or reconstruct the artwork from a screenshot. If a custom alpha mask is desired, the real PNG must be provided before its intended ring alignment, alpha shape, colour appearance and edge quality can be visually validated; the geometry-only fallback does not require that file.
