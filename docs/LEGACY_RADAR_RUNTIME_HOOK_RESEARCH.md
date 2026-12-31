# Standalone GTA V Legacy radar runtime research

> **Research status clarification (30 December 2026):** This document contains research leads, not proof of a standalone gameplay-radar renderer integration point. Cfx/FiveM material is comparative only; Cfx natives, runtime APIs, Scaleform contracts, and clipping behavior must not be treated as available to a standalone GTA V Legacy ASI. The optional Script Hook V Present callback is a frame-level overlay path only; no gameplay map-renderer hook, shared map/blip/GPS clip, or gameplay-specific render call site is verified. The independent analysis and evidence gates in [INDEPENDENT_RADAR_RENDERING_ANALYSIS.md](INDEPENDENT_RADAR_RENDERING_ANALYSIS.md) take precedence wherever earlier wording sounds conclusive.

Status: target-runtime research only. No map, blip, GPS, clipping, or whole-radar positioning hook is approved or installed. The current ASI resolves Script Hook V APIs at runtime. Its script thread samples health, armour, underwater context and HUD palette colours, requests the game's `minimap` Scaleform movie, and submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`. On land it reads the primary ability meter through the signature-selected single-slot/dual-slot structure resolver; the D3D11 Present callback only renders the ASI-owned ring and does not sample the original yellow ability fill. Underwater, the third segment uses `GET_PLAYER_UNDERWATER_TIME_REMAINING` normalized against the remaining-time value captured at dive start. On initial movie load and land/underwater transitions it submits `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`; underwater it repeats that pair, while on land it reasserts the ability visibility setter during gameplay. The underwater ratio is not yet verified against the original `SET_AIR_BAR` 0–100 display. Health/armour and underwater/ability visual suppression, callback ordering, gameplay-only timing and the visual result remain unverified in game.

## Required result

GTa4StyleRadar must change only the gameplay HUD radar: the ordinary small radar and its expanded gameplay-HUD state. The map opened inside the pause menu is explicitly out of scope and must remain unchanged.

The original game must continue to own map data and behavior: world projection, map tiles, blip registration and filtering, marker priority, sprite selection, colour, alpha/fade, scale, mission semantics, GPS destination and route generation, rotation, zoom, perspective, interiors, and vehicle/aircraft/swimming radar states.

A circular texture or decorative ring is insufficient. The final result must keep the original map, every applicable game-managed blip and the GPS route inside the circular gameplay viewport. Do not enumerate known blips and reposition them from script.

## Evidence boundary

Research must rely on independently verifiable information and direct validation against the intended GTA V Legacy executable. Do not use another mod's code, byte patterns, offsets, symbols, or implementation details without explicit permission from its author and a clear license permitting the intended use.

No map-renderer, blip, GPS, clipping, or whole-radar hook signatures are currently included in the active runtime. The only active signature scan is the read-only special-ability meter resolver, which selects between the single-slot and dual-slot layouts using public ScriptHookVDotNet NativeMemory research. No external mod's game-specific hook signatures or addresses are used. The user's Bully-ish-HudUi source is used only as the visual-rendering reference for the wave and texture-alpha adaptation, not as evidence for a GTA V Legacy hook.

A generated translation or non-Windows representation of game behavior is not the GTA V Legacy executable and is not an acceptable source of PC offsets, ABI, signatures, or implementation code. Material with unclear provenance is excluded from implementation evidence.

## What is currently established

- FiveM/Cfx documentation exposes a rounded minimap/blip clipping control for its own runtime. This demonstrates that texture masking and blip clipping are distinct concerns, but it does not establish that the same control is available to a standalone single-player ASI.
- Script Hook V and ScriptHookVDotNet expose selected HUD/radar controls, but the public APIs examined so far do not establish a general standalone API for changing the renderer's circular clipping boundary.
- `IS_BIGMAP_ACTIVE` appears in Cfx/FiveM native references, but Cfx source registers it through `fx::ScriptEngine::RegisterNativeHandler` and reads Cfx's own `expandedRadar` pointer ([Cfx source](https://github.com/citizenfx/fivem/blob/7ed0acb05ce13a581b6b244ccddee724dfe4a9ea/code/components/extra-natives-five/src/InterfaceExtraNatives.cpp)). This is not evidence that the standalone GTA V Legacy native registry exposes the same handler. Do not call it from the ASI based only on FiveM documentation; standalone expanded-radar detection remains unresolved and must be independently verified against the target executable.
- Public Scaleform research indicates that the minimap movie participates in HUD presentation, but sample movie structures and signatures from other builds must not be assumed to match the user's installed Legacy executable.
- The user-provided `radarmasksm` and `radarmasklg` references are the starting point for the small and expanded gameplay radar. The user's description is a black square/rectangular texture canvas with a circular map region filled by map imagery. Their exact bytes, provenance and alpha semantics have not been independently inspected here; do not label them verified, unmodified Rockstar originals. The source references themselves remain unchanged. The user has explicitly allowed a manually prepared `graphics.ytd` with replacements limited to these two gameplay mask entries if that proves necessary; this is not runtime archive patching, and pause-map resources must remain untouched.
- `radardisc.png` is a separate, transparent, ASI-owned RGBA8 alpha-mask texture. The runtime decodes it and the D3D11 shader applies its alpha to the ASI-owned ring in both wave and static-fill modes. It is not the user's circular map-mask reference and does not clip original map imagery, blips or GPS.

References:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://docs.fivem.net/natives/?_0xB8B4490C
- https://github.com/ThirteenAG/ScriptHookV
- https://github.com/scripthookvdotnet/scripthookvdotnet

## User-provided circular mask references

The user's starting references are `radarmasksm` and `radarmasklg`, previously located in `update/update.rpf/x64/textures/graphics.ytd`. The user clarified that each texture has a black square/rectangular canvas with a circular map region filled as a map would fill a rectangular viewport. The circle is the intended visible map area, not an empty hole or a decorative ring.

The actual files have not been available for byte-level inspection in this development environment. Therefore, this document does not assert their exact dimensions, pixel format, alpha channel, provenance, or how the target Legacy build consumes them. Preserve the exact supplied reference files. If the optional manual archive route is selected, create separate replacement entries only for these two gameplay masks; do not overwrite the source references or assume that the mask alone clips blips and GPS.

The game must continue to own map projection, map updates, blip lifecycle, GPS generation and contextual radar behavior. The remaining research question is how the target build applies the supplied circular mask at the correct gameplay-only rendering stage, and whether blips and GPS share that clip or use separate paths.

## Candidate technical approaches — not yet approved

The implementation research should compare these approaches without assuming any one exists in the target build:

1. **Renderer-owned circular clip** — identify whether the target runtime exposes a gameplay-HUD-only stencil, mask, or equivalent clip state that covers both map pixels and game-managed blips.
2. **Blip projection boundary** — if any blip glyphs are submitted outside a common clip, identify the original projection/submission stage and determine whether its perimeter calculation can be adapted while preserving all original filtering and metadata.
3. **GPS route boundary** — trace route geometry independently. If the route is not covered by the same verified circular clip, identify its own submission path and preserve route ordering, colour, alpha, width, disconnected runs, and special points.
4. **Scaleform presentation** — identify the target-build runtime mechanism for suppressing only the original health, armor, and ability visuals, while retaining satnav, air meter, aircraft indicators, labels, and all unrelated movie behavior.
5. **Original meter presentation first** — preserve the game's own health, armor, special-ability, and oxygen meter update mechanisms, including their live values, capacities, transitions, warning states, colours, and timing. Investigate adapting the original minimap Scaleform presentation so those original mechanisms drive the circular presentation.
6. **Custom presentation fallback only** — consider an ASI-owned arc renderer only for visual behavior that cannot be achieved through a verified original mechanism. The D3D11 ring renderer is wired into the experimental Present callback and is exercised by WARP tests. It is not yet a production-verified presentation path and does not justify replacing the game's meter update system.

A mask, projection adjustment, or hook must not be selected merely because it works for the normal HUD. Its effect on expanded gameplay radar, pause map, custom maps, interiors, and other radar states must be established separately.

## Target-build verification gate

Before installing any runtime hook, the exact supported executable build must provide all of the following:

- executable identity: PE machine, timestamp, image size, and product/build information;
- independently derived function purpose and call-site context;
- unique, validated pattern or another deterministic identification method;
- surrounding disassembly and verified calling convention/argument layout;
- render-thread affinity, pointer lifetime, re-entrancy, and teardown behavior;
- a reliable state distinction between gameplay HUD and pause-menu map;
- evidence that the affected render pass contains only the intended gameplay-HUD elements;
- safe behavior when the build is unknown, the pattern is missing, or multiple matches are found.

If any item is unknown or ambiguous, the hook must remain disabled. A build match or successful compilation is not proof of runtime correctness.

## Acceptance tests

- Small gameplay radar is circular; all applicable map pixels, blips, off-screen indicators, and GPS geometry remain inside the circle.
- Expanded gameplay-HUD radar is handled intentionally and independently verified.
- Pause-menu map is byte-for-byte and behaviorally untouched by the ASI.
- Custom-map, interior, aircraft, swimming, and other contextual radar states retain original behavior unless explicitly validated.
- Area/radius blips are clipped as shapes, not treated as point icons.
- Player arrow, heading indicators, labels, and icon extents do not leak beyond the circle.
- GPS route clipping does not join disconnected visible portions with artificial chords.
- Original blip metadata, priority, colour, alpha/fade, scale, and mission semantics remain intact.
- No runtime patching of `minimap.gfx` or `graphics.ytd` occurs. The optional manual archive route, if selected, changes only `radarmasksm` and `radarmasklg`; `pausemap` and `pausemap_mask` remain untouched, and no modified Rockstar archive is redistributed.

## Current implementation status

The repository contains tested, pure geometry helpers for radial point projection, icon-safe clamping, circle-segment/polyline clipping, and local ellipse-mask polygon generation. It also contains a pure policy model for distinguishing gameplay contexts from pause/custom/hidden contexts.

Pure geometry and policy helpers are not connected to the game's map renderer. The ASI samples health/armour, underwater context and HUD colours on its Script Hook V script thread, requests the `minimap` movie, and submits the health/armour visibility setter. On land, the script thread reads special ability through the signature-selected structure resolver; the Present callback only draws the ASI-owned status ring using the external `radardisc.png` alpha mask decoded through WIC. Underwater, the script thread reads `GET_PLAYER_UNDERWATER_TIME_REMAINING` and normalizes it against the per-dive starting value; this proxy is not yet verified against the original Scaleform `SET_AIR_BAR` display. The original ability clip is explicitly hidden on land after the air-hide/rescale handoff; underwater the runtime repeats the original air hide/handoff and then hides ability. WARP tests exercise the alpha mask and wave/static fill modes. Pixel sampler and D3D11 readback code remain test-only and are not part of the production ASI target. The visual effects of all Scaleform visibility requests remain unverified. The runtime does not clip or reposition the original map, blips, or GPS. The callback and visual result remain unverified in game.


## Additional public rendering and state evidence (29 December 2026)

### Historical PC render-pipeline observation

A 2015 PC DirectX 11 graphics study describes minimap map tiles rendered into the main image buffer under a scissor test that restricts drawing to the bottom-left region, followed by small icons and widgets drawn over the map. This supports treating the map-tile path and overlay/icon paths as potentially separate responsibilities.

This is historical evidence only. It is not proof of the current Legacy build's implementation, and it does not identify the current scissor call site, the GPS route submission path, or which blips share a clip. Do not derive signatures, offsets, or a hook from this study.

Reference: https://cgvr.cs.uni-bremen.de/teaching/vr_literatur/GTA%20V%20-%20Graphics%20Study%20-%20Adrian%20Courreges.pdf (UI / Mini-Map section, 2 November 2015)

### Read-only native state queries and big-map boundary

Public native references list:

- `IS_RADAR_HIDDEN()` — `0x157F93B036700462`.
- `IS_MINIMAP_RENDERING()` (formerly `_IS_RADAR_ENABLED`) — `0xAF754F20EB5CD51A`.
- `IS_PAUSE_MENU_ACTIVE()` — `0xB0034A223497FFCB`.
- `IS_PAUSEMAP_IN_INTERIOR_MODE()` — `0x9049FE339D5F6F6F`.
- `SET_BIGMAP_ACTIVE(toggleBigMap, showFullMap)` — `0x231C8F89D0539D8F`, a state-changing operation.

These do not provide a complete context classifier. Pause-menu-active is not equivalent to pause-map-page-active; pause-map-interior-mode only identifies an interior mode; minimap-rendering does not provide viewport bounds. The original-game native catalogue lists `SET_BIGMAP_ACTIVE` but the `IS_BIGMAP_ACTIVE` query seen in Cfx material is not established as a standalone native. Do not call `SET_BIGMAP_ACTIVE` to infer state. These values are not sufficient by themselves to classify every radar context. No clipping, repositioning, or overlay gate may depend on them until their behavior is observed across all relevant states on the exact target build.

References:
- https://lsmp.gg/docs/natives/hud/is-minimap-rendering
- https://lsmp.gg/docs/natives/hud/is-pausemap-in-interior-mode
- https://docs.mint-mp.com/api/javascript/natives/hud.html
- https://lsmp.gg/docs/natives/hud/set-bigmap-active
