# Renderer visual regression observed in build #430

> **Historical incident record only.** The white-RGB meter-field design described below was superseded by the alpha-silhouette annular geometry implementation. Do not use the old white-field steps as current implementation guidance.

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


## Follow-up regression confirmed in build #432 (2026-12-31)

The user tested build #432 and reported that the disc artwork became too small (its left edge nearly fails to reach the minimap boundary), the central field is now completely empty instead of the intended lightly translucent black mask, and none of the three status fills are visible.

The supplied runtime log confirms:
- the Present callback is invoked;
- the asset loads and the runtime marks its alpha mask and white field as usable;
- health and armor publish as 1.0;
- the land special-ability reader is valid and publishes a changing value (about 0.0114 at the first visible sample);
- the named game-owned minimap Scaleform identity remains unverified, so original meter suppression must remain disabled.

The log does not prove that the renderer's three fill meshes are visually correct. The user explicitly rejects build #432 as a major regression.

### New source-level findings

- Build #432 changed the artwork radius from `mapRadius / fieldRadiusRatio` to `mapRadius`. With the logged fallback ratio 0.736, this reduces the intended full artwork footprint by approximately 26.4%. The correction must restore `mapRadius / fieldRadiusRatio` while keeping the unsupported horizontal stretch (1.12) and rightward offset (0.045) removed. This restores the authored white-field radius to the gameplay minimap radius without repeating the previous horizontal overshoot.
- The current base-disc shader multiplies source alpha by `(1 - whiteField)`, making the entire authored white meter field fully transparent. That is why the center appears as an empty hole. The field must instead render as a black translucent layer, preserving its original source alpha and the disc opacity multiplier; it must not be output as white or discarded.
- The existing active-fill shader already uses the same source texture and combines its white-field selection with source alpha. Keep this shared texture/UV path and retain source alpha; do not generate a second mask or turn the field opaque.
- WARP tests currently assert that the white meter field is transparent in the base pass. Those assertions encode the regression and must be replaced with checks for a black translucent field. Add explicit low-alpha coverage for all three filled sectors, not only one sample sector.
- The user-provided runtime image itself is not present in the repository or Library. Do not claim its exact pixel values beyond the runtime log and the established synthetic WARP fixture.

### Required correction for the next renderer build

1. Restore the full artwork scale using the resolved ratio: `pixelsPerUnit = mapRadius / fieldRadiusRatio`.
2. Keep `horizontalScale = 1.0` and no rightward offset.
3. Draw the white RGB mask field as translucent black in the base-disc pass, preserving source alpha and disc opacity. Keep the same-texture white-field/source-alpha mask for troughs and active fills.
4. Verify health-right, armor-bottom, and ability/oxygen-left using low-alpha WARP pixel readback.
5. Keep original horizontal meter visibility unchanged until a successful in-game test verifies all three radial sectors.

### Implementation recorded for build #434

The renderer now restores the full artwork scale by dividing the gameplay minimap radius by the resolved field-radius ratio, without restoring the previous horizontal stretch or rightward offset. The base shader paints the white mask field black with source alpha and disc opacity instead of making it transparent. The trough remains layered over that base, and the active fill continues to use the same source texture and alpha mask. WARP tests now check the black translucent base field, its alpha composition with the trough, and all three sector fills at the synthetic 35/255 source alpha. These tests are renderer-level evidence only; the user's actual PNG and in-game appearance still require validation.
