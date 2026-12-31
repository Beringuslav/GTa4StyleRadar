# Radar disc asset contract

## Runtime artwork files

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    ├── radardisc.png
    └── radarringback.png
```

The ASI resolves exactly these two PNGs relative to its own module path. The files are separate authored artwork layers and must be preserved as supplied. `radardisc.png` is the front artwork used by this project; `radarringfront.png` is not a runtime asset or dependency. `radarringback.png` is the distinct filled, semi-transparent backing artwork drawn underneath the front layer. Both supplied PNGs are square 256×256 images and must retain that shared canvas size unless the user supplies a replacement pair.

**Important correction:** the current front `radardisc.png` does not have the old white background/white field. Do not use a white-RGB threshold, white-pixel radius estimate, or a white-field fallback to interpret this asset. The front artwork is not a white meter stencil.

## Artwork composition

- Draw `radarringback.png` first, then the meter troughs and fills, then `radardisc.png` above the fills. Draw the separators last.
- Both layers share the same center, scale, orientation, UV mapping and active radar viewport transform.
- Preserve each source PNG's RGBA values and use normal source-alpha compositing. Do not recolor either layer, synthesize a replacement backing, or invent an opacity multiplier.
- The two artwork layers define the visual ring composition. Their role does not, by itself, establish a stencil for the three status-meter fills.
- Meter fill and trough clipping must be produced by the three-sector ring geometry, not by sampling either artwork texture. For the supplied `radardisc.png`, the meter band is the radial gap between the outer edge of its inner alpha outline and the inner edge of its outer alpha outline. Do not use either outline itself as the fill band. The mesh constrains every fill vertex to that measured gap and its fixed 120-degree sector; the optional wave may alter only the fill edge within those same bounds. The artwork textures are sampled only for their own front/back compositing passes. Do not infer meter clipping from white RGB pixels or repurpose either layer's alpha as a sector stencil.
- The transparent center must reveal the original live minimap. Do not bake preview backgrounds into the distributed artwork.

## Status meter layout and rendering requirements

The overlay has exactly three equal 120-degree status sectors:
- Health on the right.
- Armor on the bottom.
- Special ability on the left on land.
- Oxygen replaces special ability in the same left sector underwater; there is no fourth sector.

The shared divider strokes meet at 12, 4 and 8 o'clock. Meter values must come from live game state. The original GTA V radar perspective/vehicle transform, zoom, map tiles, blips and GPS must remain engine-owned. The artwork pair follows the active radar transform; it must not become an independent flat-map replacement.

The wave effect is optional and controlled by `EnableWaveEffect`. Disabling it must not disable artwork compositing or whichever independently verified meter clipping mechanism is ultimately used.

The original horizontal health, armor and special-ability meters must be hidden as part of the HUD replacement; hide them before the radial replacements are tested in-game. Their visibility must not depend on prior in-game validation of the radial meters. Do not leave the original horizontal meters visible as a fallback or treat them as an acceptable interim implementation. This requirement applies only to the original horizontal status meters, not unrelated HUD elements. A successful build or WARP test is not proof of correct in-game appearance.

## Separate gameplay map masks

The gameplay mask references `radarmasksm` and `radarmasklg` are distinct from the two disc artwork layers. They are texture entries in `graphics.ytd`, not runtime files in the `radardisc/` folder. Do not replace the whole dictionary, modify pause-map entries, or patch the archive at runtime. Any manual change to the matching gameplay entries is a separate installation operation and must be based on verified target-build behavior.

The investigation must verify how the game selects and applies the small and large gameplay masks, and confirm that map tiles, engine-rendered blips and GPS remain clipped while preserving the original radar transform.

## Failure behavior and current implementation status

If a required artwork file is missing, unreadable, invalid or outside supported resource bounds, the artwork overlay must fail closed rather than draw an unmasked substitute or crash the game.

The previous white-RGB contract mismatch has been removed from the runtime. The alpha-geometry reader now measures the gap between the two concentric outlines in `radardisc.png`, rather than treating the inner decorative outline as the meter field. The renderer builds meter/trough geometry independently of artwork RGB and per-pixel alpha sampling, draws the troughs and fills beneath the front artwork, and keeps the original RGBA pixels unchanged. Automated tests cover the two-contour measurement and fill directions. Final in-game scale and alignment still require target-build confirmation; do not reintroduce a white-field requirement or alter either supplied PNG.

The CMake post-build step copies both artwork layers beside the ASI. The downloadable CI artifact must include the ASI, default INI, and both PNG files under `radardisc/`; a green workflow that uploads only the ASI and INI is an incomplete package and must fail its packaging validation. The runtime diagnostics tests must account for the packaged files rather than assuming that the test executable's directory contains no artwork. In-game visual correctness remains unverified.

## Source asset preservation

The repository's `assets/radardisc.png` and `assets/radarringback.png` are the user's supplied source files. Preserve them byte-for-byte unless the user explicitly supplies a replacement. Do not reconstruct them from screenshots or generate substitute artwork.
