# Radar artwork and meter geometry separation

Status: alpha-derived annular geometry and independent meter meshes are implemented and covered by automated tests; final target-build visual calibration remains unverified.

## Non-negotiable asset roles

- `radardisc.png` is the authored front artwork. It is the GTA IV `radarringfront.png` texture identified for this project, not a generic white mask.
- `radarringback.png` is a distinct authored backing layer beneath the front artwork. It remains a separate texture and render pass.
- Preserve the original RGBA channel values of both images. Do not threshold white RGB values, derive a radius from white pixels, infer a meter field from white regions, or rewrite either decorative texture.
- `radardisc.png` contains two concentric alpha outlines. Measure the outer boundary of the inner outline and the inner boundary of the outer outline; the radial gap BETWEEN them is the meter band. Do not mistake either decorative outline for the fill surface. The measured ratios define geometry only. The renderer must not sample artwork alpha per pixel to clip meter fills or troughs.

## Meter geometry

Build the three fixed 120-degree sectors inside the gap between the two concentric alpha outlines in `radardisc.png`. Once the two gap boundaries are measured, sector/fill geometry is explicit and independent of artwork RGB and per-pixel alpha:

- health on the right;
- armor on the bottom;
- special ability on the left;
- underwater oxygen replaces special ability in that same left sector;
- separators remain at the agreed 12, 4 and 8 o'clock boundaries.

The fill and trough meshes are clipped by the measured annular band and sector geometry. Do not use texture RGB or per-pixel alpha as a fill stencil. Do not use a fourth sector.

## Renderer pass separation

The D3D11 renderer composes independent passes:

1. backing artwork, sampled from `radarringback.png`, preserving its authored RGBA;
2. meter trough geometry, generated independently for the three sectors;
3. active meter fill geometry, generated independently for the three sectors and optionally wave-deformed;
4. front artwork, sampled from `radardisc.png`, preserving its authored RGBA and composited above the fills so both circular outlines remain visible;
5. separators, generated independently from the authored artwork.

The optional wave setting affects only the active fill edge. It must not alter either artwork layer, alpha compositing, trough geometry, or the meter-sector geometry.

## Original-meter suppression

The original horizontal health, armor, ability and oxygen visuals must be suppressed independently of radial-renderer readiness and before radial-meter gameplay validation, because they obstruct the circular minimap. Do not condition suppression on whether the radial renderer is already visible or validated. Diagnostics must distinguish a request, loaded handle, accepted method dispatch and confirmed visible effect; never report suppression as visually confirmed until the target-build evidence exists.

## Acceptance and regression rules

- Asset loading retains decoded RGBA bytes; no threshold-based image rewriting or white-field extraction.
- Unit tests exercise geometry independently of artwork pixel colours and alpha.
- Artwork compositing tests verify source RGBA preservation for front and backing layers independently.
- CI success verifies compilation and tests only. It does not establish in-game visual correctness.
- The prior white-RGB meter-field approach documented in older renderer notes is superseded and must not be extended.
