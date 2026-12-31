# Radar disc asset contract

## Runtime asset requirement

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    ├── radardisc.png
    └── radarringback.png
```

The two PNGs are external runtime artwork assets. The ASI resolves them relative to its own module path, never relative to the process working directory. `radardisc.png` is required as the front artwork and meter stencil; `radarringback.png` is the separate backing layer intended for the final package. If the front asset is missing or invalid, the overlay remains disabled.

## Image and rendering contract

- `assets/radardisc.png` is the front ring artwork. The user also supplied `assets/radarringback.png`, the separate darker, semi-transparent backing layer. Both source PNGs are 256×256. The front texture's nontransparent white pixels are also used as the meter/trough stencil; its own alpha remains authoritative. Keep the two images separate and preserve their original RGBA values.
- The renderer draws `radarringback.png` first, then `radardisc.png`, using the same center, scale and UV mapping. Each layer is sampled independently and uses its own RGBA values with normal source-alpha compositing. The front layer is no longer recoloured to synthetic black. No independent opacity multiplier is applied to either artwork layer.
- The front texture's white RGB field and authored alpha clip the troughs, fills and divider strokes. The fill alpha remains `whiteField × sourceAlpha × meterColorAlpha`; do not normalize low-alpha artwork into an opaque binary mask. The health fill uses the requested green `#35AD4D`; armor and ability/oxygen retain their existing game-palette sources. WARP tests verify the front artwork's source RGB/alpha. Exact per-pixel alpha statistics still need to be recorded from the supplied source files.
- Alpha masking is independent of `EnableWaveEffect`. Turning the wave off changes only the fill-edge geometry; it must not disable the texture mask or the disc.
- The directional fill mesh clips each meter to its fixed 120-degree sector. Health (right) and special ability / oxygen (left) retain the colored area below a horizontal boundary, so depletion proceeds from top to bottom. Armor (bottom) retains the area left of a vertical boundary, so depletion proceeds from right to left. The optional liquid edge adapts the authored `Bully-ish-HudUi` two-sine mechanic (frequencies 2.2 and 3.7, time speeds 2.4 and 1.65, secondary amplitude ratio 0.28). Its amplitude is limited by 1.2% of the full disc diameter and 18% of the current directional fill depth. The 48 subdivisions approximate the moving boundary within the sector; the wave no longer changes the fill direction or expands the fill radially. Health uses phase 0.0; armor and ability/oxygen use phase 1.4. No RenderWare or Bully-specific game hooks are transplanted.
- The overlay has exactly three equal 120-degree status sectors: health on the right, armor on the bottom, and special ability on the left. Their three shared divider strokes meet at 12, 4 and 8 o'clock. Oxygen replaces special ability in the same left-hand sector underwater; there is never a fourth sector. The texture supplies the perimeter artwork; generated geometry is limited to the three meter fills and three dividers.
- The transparent center reveals the original live minimap. The purple field in the user's visual mock-up was preview-only and must never be baked into the distributed PNG.
- `radardisc.png` does not replace Rockstar's `radarmasksm` or `radarmasklg`, and does not clip map tiles, blips or GPS. Those source references remain separate. The user permits a separate manual `graphics.ytd` preparation limited to the two gameplay mask entries if research proves it necessary; the ASI never patches the archive at runtime, and pause-map entries remain untouched.
- The decoder accepts bounded RGBA PNGs up to 16,384 pixels per axis and a 256 MiB decoded-image budget. 4K assets are supported. Non-square images are center-cropped to a square UV region instead of being stretched; square images use their full UV range. Actual allocation remains subject to the active D3D11 device.

## Failure behavior

If the folder or PNG is missing, inaccessible, not a regular file, not a PNG, outside the supported resource bounds, or lacks the required alpha/white-field pixels, disable the entire ASI-owned ring overlay. Do not draw unmasked meter fills or divider geometry using the opaque 1x1 fallback. No runtime geometry-only fallback is created: the current loader passes an empty image and disables the complete ring overlay until the real artwork is loaded. Do not crash the game and do not alter the original radar.

The ASI-relative path resolvers, WIC RGBA decoder, front-art alpha validation, D3D11 texture/SRV/sampler creation and two-layer shader sampling are implemented. The runtime can load `radarringback.png` separately and draw it below the front layer. The current CI artifact still needs to package both source PNGs into the runtime `radardisc/` directory. WARP tests pass, but the actual in-game appearance remains unverified.

## Current runtime gate

The asset contract describes the dormant ASI-owned renderer. The current source enables the three-sector ring as a controlled visual-test candidate while keeping original Scaleform meter suppression disabled. The original horizontal meters therefore remain visible. A valid asset and a successful WARP test are not evidence that the ring is visually correct in-game or that the original radar is clipped.

## Original mask separation

The user's confirmed original masks are `radarmasksm` and `radarmasklg` in `update/update.rpf/x64/textures/graphics.ytd`. They remain untouched. Do not edit `graphics.ytd` or substitute `radardisc.png` for either mask.

## Asset status

The user has now added both source files to `assets/`: `radardisc.png` and `radarringback.png`. Their PNG headers identify 256×256 images. Visual inspection confirms two distinct ring-art layers, a light front ring and a darker backing ring. The exact per-pixel alpha profile has not yet been measured. Preserve these source files; do not ask the user to upload them again, create a placeholder, or reconstruct them from a screenshot.


## Current implementation correction (2026-12-30)

The GTA V project layout is health on the right, armor on the bottom, and contextual ability/oxygen on the left; it intentionally does not copy the older left/right segment order from Bully-ish-HudUi. That project is reused for its wave-rendering mechanics, not as the authority for GTA V sector placement. The renderer's meter stencil combines the front PNG alpha silhouette with its white RGB field instead of treating every non-transparent pixel as fillable. The front and backing artworks retain their own authored RGB and alpha; the white meter field is used only by the dark-green trough and active fills. Health uses the requested `#35AD4D` green, while armor and ability/oxygen retain their existing game-palette sources. The artwork quad is scaled by `mapRadius / fieldRadiusRatio` so its smaller authored meter field reaches the gameplay minimap radius. No extra horizontal stretch or rightward offset is used.

The trough color is the user-requested `#0D2F19`, with translucency supplied by the front artwork's source alpha. It is a project styling requirement, not a claim that the numeric value was extracted from Rockstar's Scaleform movie.


The meter geometry uses three 120-degree sector meshes, while the front artwork's white annular region clips the visible trough and fills. The current radius estimator still assumes a center-connected white field; it therefore falls back to 0.736 for the supplied ring-shaped artwork. This fallback is not accepted as final sizing. The next renderer correction must measure the annular white region's outer radius from the actual 256×256 asset before claiming correct scale.


## Dual-layer disc artwork and gameplay minimap masks (2026-12-31)

The user has clarified the intended GTA IV reference composition: `radarringfront.png` is pixel-identical to the project's existing `radardisc.png`, while `radarringback.png` is a filled, semi-transparent backing layer positioned underneath the front artwork. Treat this as a two-layer artwork composition, not as a generated binary stencil and not as a replacement for the game's map clipping masks.

The intended runtime asset layout is:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    ├── radardisc.png
    └── radarringback.png
```

Rendering requirements:
- Draw `radarringback.png` first as the translucent backing, then draw the existing `radardisc.png` front artwork above it. Both layers must share the same center, scale, orientation, UV convention and active radar viewport transform.
- Preserve each PNG's own RGBA values and use normal source-alpha compositing. Do not recolor the full disc to opaque/solid black, derive a substitute backing from the front texture, or invent an opacity value. The backing image's own alpha is authoritative.
- The additional backing layer must not alter the existing three meter sectors, their source values, their colors, or their fixed health-right / armor-bottom / ability-or-oxygen-left layout.
- Keep the original GTA V gameplay map pipeline. The modded circular `radarmasksm.png` and `radarmasklg.png` are separate gameplay map masks, used for the corresponding small and large radar modes. They control clipping of the live map and its engine-rendered blips/GPS; they are not the same asset as either disc-artwork layer.
- Keep the game's vehicle/perspective radar transform, map zoom, blip placement and GPS rendering intact. The artwork pair must follow the active radar transform rather than replacing the minimap renderer with an independent flat map.
- Do not modify pause-map masks or unrelated entries in `graphics.ytd`. No runtime archive patching is permitted. Any manual preparation of the two gameplay mask entries remains a separate, explicitly documented installation step only if verified necessary.
- Do not claim that adding the two artwork layers alone creates circular clipping. Verify that both gameplay mask variants are actually used by the game for their respective radar modes and that map tiles, all blips, and GPS are clipped by the engine's own mask path.

The actual `radarringback.png` source is now present and the renderer can load it independently. Runtime packaging of both artwork files and annular-field radius measurement remain outstanding. GTA V small/large gameplay-mask integration also remains a separate unverified task. Do not synthesize replacement artwork or change the original game mask assets.


### GTA V gameplay mask storage clarification

The small and large circular gameplay masks are texture entries inside the game's `graphics.ytd` dictionary, named `radarmasksm` and `radarmasklg`. They are not standalone PNG files in the mod's `radardisc/` folder and must not be documented or packaged as such.

The mod's external artwork assets remain `radardisc/radardisc.png` and (once supplied and verified) `radardisc/radarringback.png`. These artwork layers do not replace the two `graphics.ytd` entries. Any change to those entries must be treated as a separate game-asset installation/modification operation, with explicit backup and verification; the ASI must not silently patch `graphics.ytd`.

The runtime investigation must establish how GTA V selects and applies the `radarmasksm` and `radarmasklg` dictionary entries for small/large gameplay radar modes, and preserve the engine's map, blip and GPS rendering as well as vehicle perspective.
