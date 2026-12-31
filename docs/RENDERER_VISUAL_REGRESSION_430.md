# Renderer visual regression observed in build #430

## Evidence and current checkpoint

- The latest `main` commit at the time of this record is `12792ae44560b16a38d9372daba58f056bb34d17`.
- GitHub Actions run #430 completed successfully: x64 Release build, unit tests, Scaleform inspector tests, and artifact upload all passed.
- The user tested build #430 in GTA V Legacy and reported a visible disc with a black perimeter and white-looking interior, no visible health/armor/ability-or-oxygen sectors, and an artwork footprint that is too wide: it leaves excess space on the left and appears to overlap the minimap on the right.
- The runtime log confirms that health and armor reach 1.0, the land ability value updates, the underwater source handoff occurs, and the Present callback is invoked. These are state/data observations, not proof of successful fill rendering.
- The user did not approve hiding the original horizontal meters; they remain visible while the radial renderer is being validated.

## Confirmed renderer behavior in the current source

1. The renderer uploads one decoded `radardisc.png` RGBA texture and samples that same texture for the disc quad, meter fills and divider strokes. This is the intended shared-texture architecture, but it is not yet producing the required visual result.
2. In the pixel shader's artwork branch, the renderer currently outputs the sampled source RGB and source alpha directly, multiplied by the disc tint. Consequently, any visible white RGB field in the source image is also drawn as part of the base disc instead of being reserved for the meter layers. This is consistent with the reported white-looking interior and must be corrected without discarding the authored texture or alpha.
3. Meter fills use a white-RGB selection function multiplied by the same source alpha. The source alpha must remain effective; do not turn the texture into an opaque binary mask or replace it with a separate generated mask.
4. Production troughs are currently disabled because all three `emptyMeterColors` default to alpha zero. The requested unfilled color is `#0D2F19`, semi-transparent through the same artwork/mask compositing path. The requested green fill reference is `#35AD4D`. Do not invent a numeric opacity where none was specified.
5. The runtime currently computes `radius = mapRadius / fieldRadiusRatio`, then draws the full artwork quad at that radius with `horizontalScale = 1.12` and a rightward offset of `0.045` radii. With the logged fallback ratio of `0.736`, the artwork's horizontal half-extent is approximately (1.12 / 0.736 = 1.522) times `mapRadius`, before the offset. This is a concrete oversizing factor and is the first layout correction target.
6. The fill geometry is currently built as three equal 120-degree sectors, with health right, armor bottom, and ability/oxygen left. The live meter samplers and underwater handoff are separate from the D3D11 renderer and must not be rewritten as part of this visual fix.
7. The existing `EnableWaveEffect` INI setting controls only the animated fill edge. Alpha masking and fill rendering must remain active when the wave is disabled.

## Correction sequence

1. Preserve the shared `radardisc.png` RGBA texture and its source alpha for both artwork and fill masking. Correct the artwork/fill compositing so the white meter field is not presented as a white background, while the actual authored perimeter artwork, wear, shape and transparent center remain intact.
2. Restore the unfilled/trough layer using the requested `#0D2F19` colour and the same source texture mask. Restore the requested `#35AD4D` green fill reference without inventing alpha values or changing the established health/armor/ability data sources until the intended per-sector colour mapping is verified.
3. Remove the unsupported 1.12 horizontal stretch and 0.045 rightward offset. Derive the artwork footprint from the same gameplay minimap rectangle as the ring, keeping the meter field and artwork perimeter related by the measured/fallback asset-space ratio.
4. Add WARP pixel-readback coverage for the base-disc/white-field compositing, source-alpha preservation, all three sector fills, trough visibility, wave-off masking, and the corrected artwork bounds.
5. Keep original Scaleform meter suppression disabled. Do not claim final HUD acceptance, map/blip/GPS clipping, or correct game alignment until the user performs the next in-game test.

## Scope and source restrictions

- Use the existing D3D11 renderer and the user's own `Beringuslav/Bully-ish-HudUi/source/Radar.cpp` only for the already-approved sprite/UV and wave-rendering technique. Do not transplant RenderWare hooks or introduce another codebase/dependency.
- Preserve the original gameplay map renderer, `radarmasksm`, `radarmasklg`, pause-map behavior and all existing meter readers.
- No new executable-version allowlist or Script Hook V version inference is permitted.
- This record describes the observed regression and planned correction; it does not claim that the renderer has already been fixed.
