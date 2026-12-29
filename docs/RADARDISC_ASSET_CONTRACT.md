# Radar disc asset contract

## Required distribution layout

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The ASI resolves the texture relative to its own module path, never relative to the process working directory.

## Image contract

- PNG with a transparent background.
- Preserve the alpha channel when loading and rendering.
- The texture is a high-resolution visual ring overlay only.
- The ring's three status segments use a fixed clockwise-from-top arrangement: health on the upper-right, armor across the lower half, and special ability on the upper-left. All three are equal 120-degree arcs meeting at 12, 4, and 8 o'clock.
- It does not replace the original map mask textures and does not provide circular clipping of map tiles, blips or GPS.
- The texture resolution may exceed Rockstar's original mask dimensions; no matching-resolution restriction is imposed.

## Failure behavior

If the folder or PNG is missing, inaccessible or not a regular file, report a clear diagnostic and disable only the ring overlay. Do not crash the game and do not alter the original radar.

The current path resolver checks existence only. PNG decoding, alpha validation, GPU upload and draw submission are not implemented yet.

## Original mask separation

The user's confirmed original masks are radarmasksm.png and radarmasklg.png in update/update.rpf/x64/textures/graphics.ytd. They remain untouched. Do not edit graphics.ytd or substitute radardisc.png for either mask.

## Asset status

The reference URL previously supplied for radardisc.png did not yield the actual image bytes in the working environment. No placeholder or reconstructed image is included. The real PNG must be provided before image dimensions, alpha, colour and edge quality can be validated.
