# Radar artwork and meter geometry separation

Status: required renderer correction; not yet implemented or visually validated in-game.

## Non-negotiable asset roles

- `radardisc.png` is the authored front artwork. It is the GTA IV `radarringfront.png` texture identified for this project, not a generic mask or a source from which meter geometry may be inferred.
- `radarringback.png` is a distinct authored backing layer beneath the front artwork. It must remain a separate texture and render pass.
- Preserve the original RGBA channel values of both images. Do not threshold white RGB values, derive a radius from white pixels, infer a meter field from white regions, or repurpose either decorative texture as the meter stencil.
- The artwork's alpha is used only for compositing the corresponding artwork layer. It must not be interpreted as a meter-fill geometry definition.

## Meter geometry

Meter geometry is independent of the two artwork textures. Build the three fixed 120-degree sectors from explicit geometry and the agreed radial layout:

- health on the right;
- armor on the bottom;
- special ability on the left;
- underwater oxygen replaces special ability in that same left sector;
- separators remain at the agreed 12, 4 and 8 o'clock boundaries.

The fill and trough must be clipped by sector geometry and explicit radial bounds, not by inspecting texture RGB or alpha. Do not use a fourth sector.

## Renderer pass separation

The D3D11 renderer must compose independent passes:

1. backing artwork, sampled from `radarringback.png`, preserving its authored RGBA;
2. front artwork, sampled from `radardisc.png`, preserving its authored RGBA;
3. meter trough geometry, generated independently for the three sectors;
4. active meter fill geometry, generated independently for the three sectors and optionally wave-deformed;
5. separators, generated independently from the authored artwork.

The optional wave setting affects only the active fill edge. It must not alter either artwork layer, alpha compositing, trough geometry, or the meter-sector mask.

## Acceptance and regression rules

- Asset loading must retain the decoded RGBA bytes; no threshold-based image rewriting or mask extraction.
- Unit tests must exercise geometry independently of artwork pixel colours and alpha.
- Artwork compositing tests must verify source RGBA preservation for front and backing layers independently.
- CI success verifies compilation and tests only. It does not establish in-game visual correctness.
- Do not suppress the original horizontal meters until the radial replacements have been validated in-game.
- The prior white-RGB meter-field approach documented in older renderer notes is superseded by this contract and must not be extended.
