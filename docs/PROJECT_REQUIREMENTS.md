# GTa4StyleRadar — project requirements and acceptance contract

This document records the user-approved project requirements. It is an independently written specification, not a copy of Rockstar source.

## Project target and operating rules

- Target: GTA V Legacy. Support as many Legacy builds as can be validated; do not assume a hook, native, Scaleform handle, signature, or ABI is portable across builds without evidence.
- Prefer one shared ASI plugin where the architecture permits it.
- Preserve compatibility and coexistence with other GTA V modifications.
- Keep code correct and Actions green. A failed Action must be diagnosed and fixed before further changes or commits. Never treat a build-only success as proof of runtime correctness.
- Work on the existing project branch; do not create extra branches.
- Keep private local paths and personal storage locations out of repository documentation, source comments, logs, and commits.
- Record durable project findings and decisions in the repository as work progresses.
- No stubs, placeholders, fake behavior, or claims of completion unsupported by implementation and validation.
- Before adopting a new external codebase or source, identify it and its role to the user and obtain approval. Existing approved sources are listed below.
- Repository content must consist of project-owned code and independently written technical documentation. User-supplied Rockstar materials may be analyzed, but full Rockstar source exports must not be published or redistributed.

## Design objective

Deliver a circular GTA V radar while preserving the original game's radar behavior and data paths. The original game remains responsible for map content, player position, blips, markers, GPS route, rotation, tilt, zoom, perspective, vehicle/interior behavior, and updates. GTa4StyleRadar supplies the presentation layer: the circular artwork and three radial status sectors.

The circular clipping must affect the actual engine-rendered map, every applicable blip/icon/marker, and the GPS route, including content crossing the radar edge. Do not enumerate known blips manually, reposition them individually, cover a rectangular radar with a black texture, or claim that a geometry helper constitutes runtime clipping. Identify and validate the actual render-stage integration point for each supported build.

Preserve small and expanded gameplay radar modes. Do not modify the pause map, pause-menu assets, unrelated HUD components, original minimap Scaleform files, or original mask textures as a shortcut.

## Radar artwork and masks

- The installed `radardisc.png` in the user's `GTA 5/radardisc` runtime asset folder is the actual disc/ring artwork. It is not to be reconstructed from Bully artwork or replaced by a generated disc.
- Preserve the PNG's original RGB artwork, alpha channel, edge detail, and transparent center. The transparent center must reveal the live game-rendered map, blips, and GPS.
- Do not impose a 512x512 limit. High-resolution square artwork, including 1024x1024, 2048x2048, or larger supported assets, must be scaled to the actual radar display size with suitable filtering and mipmaps where appropriate.
- The artwork texture defines the ring/disc appearance and the authored meter-fill region. Its alpha and fill mask must remain respected; do not turn translucent artwork into opaque marker-like fills.
- Keep original `radarmasksm` and `radarmasklg` unchanged. The artwork texture is not a replacement for either gameplay mask.
- Do not edit the game's minimap GFX, original mask assets, or pause-map assets. If research later proves a separate manual gameplay-mask preparation is necessary, keep it strictly limited to the approved gameplay mask entries and do not patch game archives at runtime.
- A larger artwork texture does not solve clipping of engine-rendered map content. Texture rendering and game-renderer clipping are separate responsibilities.

## Three-sector meter layout

There are exactly three equal sectors of 120 degrees around the circular radar:
- Health on the right.
- Armor on the bottom.
- Special ability on the left on land.
- Underwater oxygen replaces special ability in the same left sector. There is never a fourth sector.

Draw exactly three clear separator ticks/strokes at the sector boundaries (nominally 12, 4, and 8 o'clock). They separate the three states; they must not create another sector or change the agreed orientation.

All three sectors must use the installed artwork's intended fill region and preserve its contour and transparency. Fill direction, sector geometry, and divider placement must match the agreed design and be covered by tests and accurate diagnostics.

## Meter data and original game behavior

- Use live health, armor, special-ability, and underwater-air state from the game.
- Context switching between special ability and oxygen must follow the game's actual underwater state and logic, not an arbitrary timer or oxygen threshold.
- On surfacing, the left sector returns to special ability.
- The wave effect may animate the fill edge, including oxygen, but must never alter the underlying meter value.
- Use the original game's palette, including health low-state warning behavior, armor, ability/air colors, and any relevant warning/flash transitions.
- Reproduce the original dark trough/empty-track colors separately for each meter. Do not guess missing colors.
- Preserve original game mechanisms wherever possible, including the original HUD/Scaleform meter rendering and update paths. Do not merely sample values and send them to a wholly unrelated renderer if the original renderer can be adapted to the radial presentation.
- Custom rendering is a justified fallback only when the original mechanism cannot technically provide the required radial layout. Any such exception must be supported by research and explained.
- The final interface must fully replace the original horizontal health, armor, ability, and oxygen bars. Hide these original horizontal bars before the radial replacements are tested in-game; their suppression must not wait for radial-meter validation. They consume HUD space and obstruct/reduce visibility of the circular minimap, which is a direct functional conflict with the project's core objective. Suppress only these original status bars; preserve the minimap, map content, blips, GPS, and unrelated HUD elements. A successful build or WARP test is not proof that the radial replacements look correct in-game.

## Visual quality acceptance

The radial meters must visually match the rendering character of the original GTA V HUD, not merely its RGB values or percentages. Acceptance includes:
- antialiased, smooth sector and fill boundaries;
- correct alpha blending and compositing;
- original-like opacity, gradients, texture detail, and trough/fill separation;
- correct palette and low-health/low-air warnings;
- smooth fill transitions and wave behavior;
- no chalky, marker-pen, jagged, crude polygon, or hard-edged wedge appearance.

A successful compile, unit test, WARP render, matching RGB value, or successful native dispatch does not prove visual parity. Do not claim final visual correctness until the user has verified the result in the target game at actual display scale.

## Approved technical source roles

- User-owned `Beringuslav/Bully-ish-HudUi`, especially `source/Radar.cpp`: approved reference for sprite/UV rendering techniques, alpha preservation, fill masking, and the 48-slice two-sine wave mechanism. It is not the authority for GTA V sector placement, GTA V appearance, or GTA V runtime hooks. Adapt its techniques to GTA V/D3D11; do not transplant Bully/RenderWare hooks.
- Official Script Hook V by AB Software Development: lifecycle, script registration, Present callback and native access, subject to the applicable SDK license and build validation.
- Microsoft Direct3D 11 documentation: texture formats, filtering, mipmaps, alpha blending, shaders, and render-state preservation.
- Public GTA V NativeDB references, including CitizenFX: native names and documented behavior as research leads, not proof of standalone Legacy behavior.
- Public Scaleform GFx documentation and user-supplied source material: understand the original movie's presentation and update behavior. User-supplied Rockstar source is for analysis only and must not be copied in full into this repository.
- No leaked GTA V build assets, leaked executable material, or unverified memory addresses/signatures as a source of implementation.

## Work order

1. Preserve and document the approved requirements and current evidence.
2. Diagnose existing code and Action failures before adding features.
3. Establish the original GTA V meter rendering/update paths and determine which can be adapted.
4. Complete and validate the circular radar clipping integration for map, blips, icons, and GPS.
5. Complete the artwork-aligned three-sector meters, dividers, original colors/troughs, warning states, and underwater context switching.
6. Validate visual quality and runtime stability across supported Legacy builds and with other modifications.
7. Implement whole-radar Bottom/Top positioning last; it must move the entire radar, not only the ring.

## Current known implementation limits (2026-12-31)

- The D3D11 artwork/ring renderer and selective Scaleform meter-suppression calls exist, but the latest in-game result rejects the current package: `radardisc` is absent and the original horizontal status bars remain visible. The current runtime still has a white-RGB dependency that prevents the supplied front artwork from reaching the renderer. The current artwork draw order also places the backing/front artwork before the trough and fill meshes, so the fills can cover the artwork rather than being composed as independent layers.
- The repository contains the canonical source files `assets/radardisc.png` and `assets/radarringback.png` (both documented as 256×256). `radardisc.png` is the black front ring on transparent background; `radarringback.png` is the separate dark backing ring. These files are already available in the repository and must be inspected there before claiming they are missing. Preserve both files byte-for-byte.
- Current code contains a three-sector fill plan and divider geometry, but this alone does not establish correct final appearance or complete integration.
- Actual circular clipping of engine-rendered map, blips, icons, and GPS is not yet demonstrated.
- Exact original empty/trough colors and complete GTA V meter-rendering parity are not yet established.
- The latest log reports `named_minimap_scaleform_lookup=not_found handle=0`; the visibility methods are therefore not dispatched to a verified active gameplay movie. The diagnostic `original_meter_visibility=suppressed` is false and must be removed. The current `IsMinimapScaleformLoaded()` path uses a named-loaded lookup but does not request and cache the `minimap` Scaleform handle through the normal request/load lifecycle. Do not claim suppression from a compile-time flag or a method request that never reached a valid handle.
- Do not request another in-game test until artwork rendering and original-bar suppression each have a technically supported implementation, truthful runtime diagnostics, and the full automated workflow passes.

## Latest rejected in-game result (2026-12-31)

The user's test of artifact #459 remains the latest in-game evidence. The minimap, blips and GPS were visible, but the `radardisc` artwork was absent and the original horizontal health, armour and ability/oxygen bars remained visible. That result rejects artifact #459 as a working gameplay HUD; it does not describe the later code commits listed below.

### What the supplied log established

- `radardisc_asset=found` and `radardisc_texture=loaded`: both the file and PNG decode path worked.
- `radardisc_alpha_mask=usable`, but `radardisc_white_meter_field=missing`: the image is a black ring on transparency, not a white meter stencil.
- The previous implementation incorrectly required a white-RGB field and derived meter clipping/radius from it. That rejected the valid artwork before the renderer could draw it.
- `named_minimap_scaleform_lookup=not_found handle=0`: the previous named-loaded lookup did not provide a handle, so no visibility method could be dispatched through that path.
- `original_meter_visibility=suppressed` was false reporting: a compile-time flag or unsubmitted method was not proof that the original bars had been hidden.

### Implementation changes since that rejection

1. **Artwork and meter geometry:** the renderer now accepts the authored alpha silhouette and measures the annular band from alpha geometry. Meter fills and troughs are generated from sector/ring geometry independently of artwork RGB and alpha sampling. White-pixel thresholds and white-field radius logic are no longer requirements. Action #471 passed the full workflow.
2. **Minimap Scaleform handle:** the runtime now requests the ordinary `"minimap"` movie with `REQUEST_SCALEFORM_MOVIE`, validates the returned handle with `HAS_SCALEFORM_MOVIE_LOADED`, and caches it across pause/menu transitions. If a previously loaded handle becomes unloaded, it is discarded and requested again. Actions #472 and #473 passed the full workflow.
3. **Dispatch diagnostics:** the runtime distinguishes request attempted/accepted, handle loaded, health/armour method dispatch, third-meter method dispatch, and any asynchronous ActionScript result. A zero asynchronous result handle no longer gets confused with a rejected method dispatch. Action #474 passed the full workflow.

### Current acceptance boundary

Actions #471–#475 completed successfully, including Release build, C++ tests, Scaleform inspector tests, PNG package validation and artifact upload. This verifies the current code and package pipeline, not the visible in-game result.

The current runtime attempts original-meter suppression independently of radial-meter readiness. It must not be gated on the radial overlay's visibility, palette, texture readiness or meter snapshot. However, the runtime continues to report `active_game_movie_identity=unverified`, `active_movie_visual_effect=unverified`, and `original_meter_visibility=not_verified` until the target build provides in-game evidence. Do not claim that the bars are visually hidden or that the radial artwork is visually correct based only on CI or method dispatch.

The original horizontal bars must be suppressed before radial-meter gameplay validation because they obstruct the circular minimap. Keep this suppression path independent from the radial renderer; do not treat leaving the horizontal bars visible as an acceptable fallback. Do not request another in-game test until the current implementation, diagnostics and full workflow are ready and the user explicitly moves to that test stage.

## Repository-first verification rule (2026-12-31)

Before reporting that a source file, image, test, or implementation is unavailable, inspect the current repository tree and the relevant path on the active project branch. In particular, the canonical artwork is already stored at `assets/radardisc.png` and `assets/radarringback.png`; do not ask the user to upload those files again. The front artwork is a black ring on a transparent background, not a white meter field. The documented asset contract in `docs/RADARDISC_ASSET_CONTRACT.md` and `docs/RADAR_ARTWORK_AND_METER_MASK_SEPARATION.md` is authoritative over stale white-field assumptions in implementation or older notes.
