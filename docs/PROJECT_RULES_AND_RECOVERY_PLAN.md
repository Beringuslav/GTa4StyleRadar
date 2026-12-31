# Project rules and recovery plan

**Status:** governing project agreement, recorded 31 December 2026. This document supersedes any older wording that conflicts with the user's latest explicit requirements. It records requirements; it does not claim that the features are implemented or validated.

## 1. Workflow and acceptance

- Work on the existing `main` branch only. Do not create branches.
- Before a substantive implementation change, identify the source or mechanism it will be based on. The user approved the source set in the project conversation: the user's own `Beringuslav/Bully-ish-HudUi` for the visual sprite/wave technique; official Script Hook V documentation for the ASI/native runtime boundary; Microsoft Direct3D 11 documentation for GPU resource, sampling and blending behavior; public GTA V NativeDB/CitizenFX references as research leads only; and public Scaleform/GFx references as research leads only. Cfx/FiveM behavior is not proof of standalone Legacy availability.
- Do not use leaked game assets, leaked executable data, questionable dumps, or unverified memory addresses. Use trustworthy SDKs and public documentation. Target-build files supplied by the user may be inspected as user-provided evidence, without redistribution.
- Record new agreements and source findings in the repository before implementation changes. Keep private local paths, account details and other private data out of tracked files.
- Implement real functionality only. No placeholder behavior, fake success states, or speculative hooks presented as working.
- One commit / GitHub Actions run at a time. After each commit, inspect its run. If it is pending or red, do not make another commit; diagnose and fix the failure first. Require green Actions, but do not treat a green build as proof of in-game behavior.
- Do not ask the user to test until the original radar remains intact, the replacement presentation is technically validated, the relevant compatibility checks pass, and the package is genuinely worth testing. Provide only meaningful progress checkpoints.

## 2. Core architecture: adapt the original game

The original GTA V radar, Scaleform and HUD mechanisms are the foundation. Do not replace the original map renderer with a custom map or make an ASI-owned renderer the default source of gameplay behavior.

Preserve the game's original responsibility for:
- map imagery and projection;
- player position and heading;
- every native blip, icon, marker, radius and off-screen indicator;
- GPS route and navigation presentation;
- radar rotation, tilt, zoom, perspective and scale;
- small and expanded gameplay radar states;
- interiors, vehicles, aircraft, swimming and other contextual behavior;
- live health, armor, ability and oxygen values, capacities, state transitions, warning colors and timing wherever original interfaces can provide them.

The ASI may selectively suppress only original gameplay-HUD visuals that conflict with the new circular presentation, and may add the ring artwork and its meter presentation. It must not take over unrelated gameplay behavior. Prefer adapting the original health/armor/ability/air meter lifecycle and its live update path. Reading values and passing them into a replacement renderer is not equivalent to preserving the original system; a custom meter renderer is only a justified presentation fallback after the original mechanism has been investigated and its limitation documented.

## 3. Circular clipping is an engine integration requirement

A decorative circular overlay or a geometry helper is not a solution to map clipping. Identify and validate the actual standalone GTA V Legacy runtime interception point that clips all engine-rendered gameplay radar content to the circular viewport.

The circular clip must cover map imagery, all blips/icons, player marker, GPS route and markers at the perimeter. Do not manually enumerate known blips, move them one by one, or approximate clipping by drawing over rectangular remnants. Preserve original projection and updates. Validate small and expanded gameplay radar separately.

Do not modify `minimap.gfx`, original `radarmasksm` / `radarmasklg`, pause-map assets, or game archives as part of runtime patching. Do not use a black texture overlay to conceal rectangular map remnants. Use the original game's mask/display-area mechanism or a verified runtime equivalent. Any manually prepared asset route requires separate explicit user agreement and target-build validation; never redistribute Rockstar archives.

## 4. Ring artwork and three status sectors

The ring contains exactly three equal 120-degree sectors:
- health on the right;
- armor on the bottom;
- special ability on the left while on land;
- oxygen replaces special ability in that same left sector underwater; never add a fourth sector.

**Draw the three sector dividers** at the shared boundaries between the three meter states. The three divider strokes meet at the center and extend to the intended outer edge of the meter field (nominal junctions at 12, 4 and 8 o'clock). They must remain visible and clean, separate the sectors without becoming extra meter segments, and be masked to the intended artwork. Validate their geometry and appearance together with the fills.

Use the high-resolution `radardisc.png` artwork, preserve its aspect ratio and original alpha, allow dimensions greater than 512x512, and scale it to the actual display size. The transparent center must reveal the original map. Keep the artwork's alpha mask independent of the optional wave effect; masking remains active when the wave is disabled. Do not infer the PNG's exact pixel structure or dimensions without inspecting its actual bytes.

The ring layer owns the artwork, three sector fills, three dividers and optional wave edge only. It must not draw a replacement map, alter game-state values, or replace gameplay radar logic. Use appropriate filtering/mipmaps and smooth, restrained alpha edges; avoid chalky or marker-pen fills. Preserve original game colors and warning states, including distinct darker trough colors for health, armor, ability and oxygen. Fill only the intended meter area and preserve the artwork outline and transparency.

The optional liquid wave applies to health, armor, ability and oxygen. It changes only the visible fill boundary, not the underlying meter values or transitions. Its enable/disable setting is independent of texture alpha masking.

For the visual wave/sprite technique, adapt the user's own `Beringuslav/Bully-ish-HudUi` source: draw the source texture/base first; use the same sprite texture, UV coordinates and source alpha for fill; use the source's 48-column subdivision and two-sine wave boundary as the starting point. Do not copy Bully's sector-side placement into GTA V; GTA V's right/bottom/left arrangement above is authoritative. Do not treat that source as evidence of GTA V runtime clipping.

## 4.1 Original GTA V meter-rendering quality

The health, armor, ability and oxygen sectors must reproduce the visual quality and rendering character of the original GTA V HUD meters, not merely approximate their colors or normalized values. The target is a native-looking result: smooth antialiased edges, correct alpha/compositing, subtle gradients or authored texture detail where the original uses them, correct trough/fill separation, original warning/flash behavior, and the same visual fill treatment and transitions. Avoid hard-edged wedges, crude solid polygons, thick marker-like strokes, chalky fills, jagged boundaries or visibly different opacity.

Treat the target game's original Scaleform meter artwork, symbols, fills, troughs, glows and animation/update paths as the primary source of truth. Inspect the target-build movie and symbol assets, and preserve or adapt its own rendering mechanisms wherever possible. The user's `Beringuslav/Bully-ish-HudUi` sprite/UV/alpha and wave implementation is a visual technique reference only; it is not authority for GTA V's meter appearance. Direct3D 11 blending/filtering documentation informs implementation details but does not define the target artwork.

Do not claim visual parity based only on unit tests, WARP output, matching RGB values, or a successful build. Validate edge quality, alpha, fill/trough appearance, dividers and transitions against the original GTA V HUD at the actual in-game display scale. **The original horizontal health, armor, ability and oxygen bars must never be visible in the finished mod. They are to be fully replaced by the radial sectors; leaving the horizontal bars visible is not an acceptable fallback or completed state.** If the radial replacement is not yet ready, keep the experimental overlay disabled during development rather than presenting a broken replacement or asking the user to test it. The temporary fail-closed development safeguard is not the intended final HUD.

## 5. Original meter state and colors

Preserve the original game's meter values, capacities, colors, alpha, warnings and context transitions. The left sector changes from ability to oxygen because the game is underwater, and returns to ability when the game exits that state. Do not use an arbitrary timer or oxygen percentage threshold to decide which meter is active. The wave never changes the actual value.

The original horizontal health/armor/ability/air visuals must be suppressed independently of radial-renderer readiness and before radial-meter gameplay validation, because they obstruct the circular minimap. Do not gate suppression on radial visibility, texture readiness, palette readiness or meter-state publication. Keep the radial renderer itself fail-closed if its own inputs are invalid, but continue the separate selective suppression path and report dispatch/visual verification honestly. This does not relax the requirement that horizontal bars are never visible in the mod.

Preserve all original trough distinctions; do not guess darker colors by applying arbitrary multipliers. Extract them from the target movie/artwork or observe the target game's actual rendered troughs before implementing them.

## 6. Compatibility and coexistence

- Target GTA V Legacy PC. Support as many Legacy builds as practical.
- Do not use arbitrary version-number allowlists or fingerprints as a substitute for runtime capability detection.
- Validate every hook, calling convention, interface and compatibility profile independently for each supported build. Never assume a function resolved for one build is valid on another.
- Unknown or unverified runtime capabilities fail safely.
- Prefer one ASI if the architecture allows it. Coexist with other mods and preserve unrelated HUD elements and game menus.
- Do not alter pause-menu maps, settings screens or other HUD components.

## 7. Priority order

1. Establish the genuine gameplay map/blip/GPS circular clipping integration while preserving the original radar renderer.
2. Correct the ring artwork and alpha masking, including the three sector fills and the three visible divider strokes.
3. Preserve original health, armor and special-ability meter mechanisms and state behavior.
4. Implement the underwater oxygen replacement in the same left sector, using the game's real underwater context.
5. Verify blips, GPS, markers, scaling, expanded radar, vehicles, interiors, compatibility and coexistence.
6. Move the complete radar between Bottom and Top only after all other work is complete. This late feature must move the entire radar, not only the ring.

## 8. Current recovery boundary

The previous user test of commit `ddec020` / Actions #351 reported an invisible minimap, invisible status bars, a black disc and marker-pen-like fill. The subsequent commit `f7820ad4d77a780123913f779b89e02610b1b2ec` disables the experimental gameplay overlay as a fail-closed development safeguard. Actions #352 passed its Windows x64 build, but this only validates compilation of that safeguard; it does not fix or validate radar rendering.

Do not treat a successful compile as visual acceptance. The old brightness-derived white-field mask is superseded: the canonical artwork is a black ring on transparency, and meter geometry is now derived from its alpha silhouette. The radial renderer and runtime meter readers still require in-game validation. Original horizontal meter suppression is an independent requirement and must be attempted before radial testing; do not keep those bars visible as a safeguard merely because the radial renderer is not yet visually verified. Report the active movie identity and visible effect as unverified until confirmed.

The modified user-supplied `MINIMAP.as` findings are recorded in `docs/MINIMAP_AS_MODIFIED_SOURCE_NOTES.md`. Its `CONTENT.setMask(TIMELINE.mapMask)` proves only that this content clip receives that mask; it does not prove that separately attached blips, labels, satnav or status clips are descendants of the masked clip. Inspect actual target-build timeline ancestry and mask shape before claiming full clipping.

This document is a requirements baseline, not a feature-completion claim. Update implementation status and evidence as each real capability is developed and verified.


## 9. Continuity during an active work session

- Do not end an active work session after a single status message when useful repository, code, test, or Actions work remains. Continue with the next concrete verification or implementation step in the same active session, and provide progress updates only at meaningful checkpoints.
- A status update is not a completion condition. After reporting that an Action is running, continue checking its actual result when the active session permits; after a failure, inspect the failing job and logs, identify the cause, and correct it before unrelated work. After a successful run, verify the full workflow result before moving on.
- Do not create another commit while the previous commit's required workflow is pending or failing. Keep the one-commit/one-Action discipline.
- Be transparent about execution boundaries: work does not continue in the background after the response/session ends. Never promise background work or imply that an unobserved future check has already happened. If the current session must end before a long-running external Action completes, state its exact run and last verified status so it can be resumed accurately.
- The user should be asked to perform an in-game test only at a genuine runtime-validation checkpoint, not as a substitute for analysis, implementation, automated tests, or Actions monitoring.
