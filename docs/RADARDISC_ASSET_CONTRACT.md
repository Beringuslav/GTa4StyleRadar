# Radar disc asset contract

## Optional distribution layout

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The ASI resolves the texture relative to its own module path, never relative to the process working directory.

## Image and rendering contract

- `radardisc.png` is the actual artwork texture, not an alpha-only mask. Its RGB channels provide the visible disc appearance; the expected artwork is black. Its alpha channel defines the disc silhouette and is reused to mask the meter fill, wave, separators and contours.
- The disc is drawn first as a slightly translucent black layer. Its outer radius currently uses a 1.25 scale relative to the smaller gameplay minimap-mask dimension; this was increased after the first in-game review found the ring too small. This is a layout tuning value, not a texture-resolution dependency, and remains subject to visual confirmation. The renderer preserves source RGB and applies an independent opacity multiplier (default alpha 180/255). A white shader tint preserves the texture's own RGB; it does not turn the artwork white.
- The same texture is sampled again for ring layers. For meter fills, only its alpha silhouette is used as a mask; a smooth threshold normalizes intentionally translucent interior alpha so the disc's opacity does not make the health/armor/ability colors look washed out. RGB remains independent of the black background artwork.
- Alpha masking is independent of `EnableWaveEffect`. Turning the wave off changes only the fill-edge geometry; it must not disable the texture mask or the disc.
- The wave implementation adapts the authored `Bully-ish-HudUi` liquid-fill mechanic to the three annular GTA V segments: the same two sine components (frequencies 2.2 and 3.7), time speeds (2.4 and 1.65), secondary amplitude ratio (0.28), and fill-limited amplitude (min(1.2% of the full disc height, 18% of filled depth)). Each of the 48 source columns evaluates the two-sine wave at its midpoint and draws one flat column segment across the sector's angular width; fill depth is radial. The lower armor sector reverses its local horizontal coordinate so its wave travels left-to-right. Health uses the source left-side phase (0.0); the other two sectors use the source right-side phase (1.4). It does not transplant RenderWare or Bully-specific game hooks.
- The ring has three equal 120-degree status segments: health on the right, armor on the bottom, and special ability on the left, matching the user's confirmed in-game #248 orientation. The fixed separators meet at 12, 4 and 8 o'clock. Oxygen replaces special ability in the same left-hand sector underwater; the ring never gains a fourth segment. Separators and inner/outer contours are independent geometry layers.
- The transparent center reveals the original live minimap. The purple field in the user's visual mock-up was preview-only and must never be baked into the distributed PNG.
- `radardisc.png` does not replace Rockstar's `radarmasksm` or `radarmasklg`, and does not clip map tiles, blips or GPS. Those original game masks remain separate and untouched.
- The decoder accepts bounded RGBA PNGs up to 16,384 pixels per axis and a 256 MiB decoded-image budget. 4K assets are supported. Non-square images are center-cropped to a square UV region instead of being stretched; square images use their full UV range. Actual allocation remains subject to the active D3D11 device.

## Failure behavior

If the optional folder or PNG is missing, inaccessible, not a regular file, not a PNG, outside the supported resource bounds, or lacks both transparent and visible alpha pixels, use the opaque 1x1 mask only for geometry fallback and disable the texture-backed disc layer. Never render that white fallback as a visible disc. Do not crash the game and do not alter the original radar.

The ASI-relative path resolver, WIC RGBA decoder, alpha validation, D3D11 texture/SRV/sampler creation and shader sampling are implemented. The renderer has distinct texture-RGB disc and alpha-masked ring paths. WARP/in-game appearance still requires verification with the user's actual PNG and target game; no visual success is claimed.

## Original mask separation

The user's confirmed original masks are `radarmasksm` and `radarmasklg` in `update/update.rpf/x64/textures/graphics.ytd`. They remain untouched. Do not edit `graphics.ytd` or substitute `radardisc.png` for either mask.

## Asset status

The final user-supplied `radardisc.png` bytes have not yet been validated. Do not create a placeholder or reconstruct artwork from a screenshot. The current renderer's alpha shape, black RGB appearance and edge quality must be visually checked against the real asset before claiming final correctness.
