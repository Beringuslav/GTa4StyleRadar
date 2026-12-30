# Independent GTA V Legacy radar rendering analysis

Status: original-solution research plan. No runtime hook is approved, no game-specific address or signature is asserted, and no in-game renderer behavior is claimed as verified.

## 1. Objective and non-negotiable boundaries

Develop an original implementation for the standalone GTA V Legacy executable. The goal is to preserve Rockstar's live radar data and behavior while changing only the gameplay HUD presentation.

In scope:
- small gameplay HUD radar;
- expanded gameplay HUD radar;
- circular viewport covering map imagery, applicable blips/icons, off-screen indicators, and GPS route geometry;
- three live ring meters: health on the right, armor on the bottom, and a contextual left segment that shows special ability on land or oxygen underwater.

Out of scope:
- pause-menu map and all pause-map rendering/layout;
- editing or replacing `minimap.gfx`;
- changing any `graphics.ytd` entries other than the two user-approved manual mask replacements (`radarmasksm` and `radarmasklg`);
- replacing the original map with a static or separately reconstructed map;
- enumerating known blips and repositioning them from script;
- importing another mod's code, signatures, offsets, symbols, or undocumented implementation details without permission and a suitable license.

The original game must continue to own map projection, map tiles, blip registration/filtering/priority/sprite/colour/alpha/fade/scale, mission semantics, GPS destination and route generation, rotation, zoom, perspective, and contextual radar behavior.

## 2. Source policy

Primary technical target: the user's installed standalone GTA V Legacy executable, when it can be inspected and tested.

Permitted supporting sources:
- the project's independently authored code, tests, and documented observations;
- public Script Hook V SDK/API material, for the interfaces it actually exposes;
- public GTA V native catalogs, as candidate descriptions only and subject to verification;
- public Windows and Direct3D documentation for API contracts and graphics-state handling;
- controlled experiments on an owned GTA V Legacy installation.

Cfx/FiveM documentation may be consulted only to understand terminology or formulate questions. It is not evidence that a Cfx native, runtime API, renderer hook, or Scaleform contract exists in standalone GTA V. In particular, do not call `SET_MINIMAP_CLIP_TYPE` (Cfx hash `0xB8B4490C`) from the ASI unless independent standalone evidence is obtained.

Do not use the excluded GameSource repository or FusionFix material. Do not infer game internals from repositories or binaries with unclear provenance.

## 3. Separate the problem into rendering responsibilities

A single "radar hook" is not a sufficiently precise design. The investigation must establish each responsibility independently.

### A. Map imagery

Questions:
- Which original game render pass draws the gameplay radar's map tiles, roads, water, terrain, and interior map imagery?
- Is the radar rendered directly into the frame, into an intermediate target, or through another composition path?
- At what point is its viewport established, and which state distinguishes small gameplay radar from expanded gameplay radar?
- Is any mask or clip state shared with pause-map rendering?

Required result: a build-specific, independently validated render-stage description showing that the candidate affects gameplay map imagery only. Texture masks alone do not prove clipping of other content.

### B. Blips, icons, and off-screen indicators

Treat these as a separate path until evidence proves they share the map's clip.

Questions:
- Where does the game transform world-space blip positions into radar-space coordinates?
- Are icon sprites submitted through the same render target and clip as map pixels?
- Are edge indicators, area/radius markers, player arrow, mission markers, and labels separate submissions?
- Is there a native renderer-owned clip/stencil covering all applicable marker geometry?

Required result: original blip metadata and drawing semantics remain intact, with clipping applied to the full glyph/shape rather than only its center point. Do not manually move a list of known blips toward the circle perimeter.

### C. GPS route

Treat GPS as a third path until common clipping is demonstrated.

Questions:
- Where is route geometry generated and where is its polyline submitted?
- Does the route share the map render target, clip rectangle, stencil, or viewport?
- Are route segments, junctions, destination markers, and special route points rendered by different code paths?
- Can the circular boundary clip each segment without connecting separated visible runs with artificial chords?

Required result: route shape, ordering, colour, alpha, width, destination semantics, and disconnected visible runs remain correct. Existing pure polyline helpers are geometry utilities only; they are not proof that the game's GPS path uses them.

### D. Scaleform/HUD elements

Treat `minimap.gfx` as a separate presentation layer, not as proof of map rendering internals.

Questions:
- Which runtime calls update health, armor, special ability, satnav, air meter, aircraft yoke, stall warning, and other movie elements?
- Can only the three original meter visuals be suppressed without editing/replacing the movie and without disturbing other elements?
- Does the movie restart or change state on radar expansion, pause transitions, respawn, resolution changes, or contextual HUD changes?
- Does the game pass meter values and colours into the movie, and can those exact live values/colours be observed without changing game state?

Required result: preserve satnav, air meter, aircraft indicators, labels, and unrelated HUD. Never use a state-changing ability native to obtain a meter reading. A boolean "meter full" state is not a percentage.

### E. Original meter rendering and presentation

The original minimap Scaleform remains the source of the game's live health, armor, ability and air updates. Determine whether its existing clips, transforms, masks or layout variants can be adapted to the circular presentation while retaining original update, warning and transition behavior. The current prototype already uses an experimental D3D11 Present renderer for the ASI-owned ring. It samples the original ability fill from the rendered frame on land; underwater it uses GET_PLAYER_UNDERWATER_TIME_REMAINING normalized against a per-dive starting value. This is a fallback presentation experiment, not permission to replace or disable the original update path. Continue investigating a direct original-Scaleform presentation adaptation, and do not claim the custom renderer is production-verified. A Present overlay is never a substitute for clipping the original map, blips or GPS.

Before accepting or extending this path, verify:
- callback timing relative to the game's HUD composition;
- correct render target, viewport, aspect ratio, safe-zone placement, and expanded-radar behavior;
- preservation/restoration of all touched graphics state;
- device/resource reset and recreation behavior;
- alpha blending and transparent asset handling;
- no drawing over pause-menu map or unrelated frontend screens.

If the callback is too late or lacks the required context, do not compensate with a broad overlay that hides unrelated UI.

## 4. Candidate architecture — hypotheses, not implementation claims

The following are ordered research hypotheses, not claims about the target executable.

1. **Find a common original clip.** Determine whether a game-owned circular clip/stencil can be applied around the complete gameplay radar composition, including map, blips, and GPS. This is the preferred result only if verified.
2. **Find shared internal render stages.** If the three paths differ, identify separate original submission stages and apply narrow, independently validated clipping at each one.
3. **Preserve the original meter system first.** Keep the game's own Scaleform update and rendering path for health, armor, special ability and air. Only consider a custom meter renderer if the target-build movie cannot provide the required circular presentation without modifying `minimap.gfx`, and record that limitation before choosing the fallback.
4. **Fail closed.** If no narrow, verifiable hook exists for a required path, leave that feature disabled rather than installing a speculative hook.

Do not use an external mask overlay as a substitute for clipping. Do not replace the radar with a captured texture or a hand-drawn map.

## 5. Gameplay-only isolation

A candidate hook is acceptable only if its call-site context can distinguish:
- small gameplay HUD radar;
- expanded gameplay HUD radar;
- pause-menu map;
- other frontend/map screens;
- hidden radar and contextual states.

A shared movie name, XML parent block, texture dictionary, or render function name is not sufficient proof of gameplay-only scope.

For each candidate, record its state transitions and prove that the pause map is untouched. If this distinction cannot be made reliably, the hook remains disabled.

## 6. Evidence and validation protocol

For every candidate integration point, keep a record containing:

| Field | Required evidence |
|---|---|
| Target | Exact GTA V Legacy executable build and PE identity |
| Purpose | Independently established function/render-pass responsibility |
| Provenance | How the candidate was found; no borrowed signatures or undocumented third-party inference |
| Context | Caller/call-site and surrounding control flow |
| ABI | Calling convention, parameters, return type, register/stack use |
| Thread | Render/game thread, re-entrancy, synchronization |
| Lifetime | Object/pointer lifetime, reset/recreation, teardown |
| Scope | Proof that only the intended gameplay HUD component is affected |
| Failure mode | Missing, ambiguous, or unsupported target must disable the hook safely |
| Status | Hypothesis, documented, experimentally observed, or verified in game |

Evidence progression:
1. Document public API contracts without claiming hidden renderer access.
2. Form a hypothesis from original-game behavior.
3. Inspect the exact owned Legacy build when available.
4. Validate the candidate through controlled, reversible experiments.
5. Test small and expanded gameplay radar separately.
6. Explicitly test pause-map isolation and other contextual states.
7. Only then consider a narrowly gated runtime implementation.

Compilation, a matching byte pattern, or a successful ASI load is not runtime proof.

## 7. Test matrix

| Case | Expected result |
|---|---|
| Small gameplay radar | Circular map, blips, off-screen markers, and GPS all clipped |
| Expanded gameplay radar | Deliberate, separately verified behavior |
| Pause-menu map | Completely unchanged |
| Interior radar | Original behavior preserved unless separately supported |
| Vehicle/aircraft/swimming | Original contextual behavior preserved |
| Area/radius blips | Full marker shape clipped correctly |
| Player arrow and labels | No glyph leakage outside the circle |
| GPS with bends/disconnected runs | No artificial connecting chords |
| HUD colour setting changed | Ring uses the corresponding live game colours |
| Low health | Health segment follows the original low-health colour transition |
| Special ability charging/depleting | Segment follows the actual live meter value |
| Unknown executable build | Runtime hooks remain disabled |
| Missing ring texture | Clear diagnostic; no crash |

## 8. Current repository status

The current repository has pure C++ geometry helpers, a radar-scope policy model, tests, bootstrap code, and diagnostics. The ASI resolves Script Hook V APIs at runtime and registers its script thread outside `DllMain`. The script thread reads health, armor, underwater context and HUD palette colours, requests the game's `minimap` Scaleform movie, and submits only `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`. The D3D11 Present callback asynchronously reads a minimap-stage crop and samples the original yellow ability fill for the left segment on land; underwater the left segment uses `GET_PLAYER_UNDERWATER_TIME_REMAINING` normalized against the remaining-time value captured at dive start. The ASI-owned ring renderer uses `radardisc.png` and the adapted wave-fill mechanics. The ability sampler rejects isolated one-column colour noise, expires accepted values after 30 frames, and requires three consecutive missing samples before treating a previously established fill as empty. The underwater baseline ratio is a proxy for the original 0–100 air display and is not yet verified against `SET_AIR_BAR`; it uses no fixed air maximum or undocumented memory offset. `EnableWaveEffect` controls only the fill-edge animation. The oxygen segment changes to the HUD red warning colour below 33%, matching the documented original threshold.

This runtime remains experimental and has not been validated in game. The health/armour visibility request's visual effect is unverified. On land, the ability clip remains visible because its rendered fill is the current read-only value source. Underwater, the runtime calls `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`; the left segment instead uses the per-dive remaining-breath ratio, whose equivalence to the original `SET_AIR_BAR` display is unverified. The visual effects of these calls, the Present callback's actual ordering, gameplay-only timing, screen placement, alpha appearance and pause-map exclusion are also unverified. The current map crop uses the small gameplay radar layout; expanded-radar support is not established.

No claim is made that the current ASI:
- clips map imagery, blips, off-screen indicators, player arrow, area/radius markers, or GPS in game;
- has a target-build-verified map/blip/GPS render hook or a common circular clip;
- hides all original status artwork (only the health/armour setter is submitted; ability/air remain visible);
- has visually verified health/armour suppression or fully suppresses the original Scaleform meters;
- reads a native special-ability scalar or native oxygen seconds; the third segment is an experimental pixel-derived visual sample;
- supports the expanded gameplay radar or a whole-radar top/bottom position transform;
- has in-game-proven pause-map isolation, even though the pause map is explicitly out of scope and the runtime checks the pause-menu state.

The next implementation gates are to establish (1) a reliable third-meter value path that can continue after the original ability/air artwork is hidden, (2) a target-build-verified clipping mechanism covering map imagery, every applicable blip/indicator and GPS while excluding the pause map, and (3) expanded gameplay-radar behavior. The agreed whole-radar `Position=0/1` option is deliberately deferred until the end, after the other radar functions are complete. No `HIDE_HEALTH_ARMOUR()` / `SHOW_HEALTH_ARMOUR()` diagnostic is part of the current workflow.


## 9. Comparative reference: shared radar anchor in Bully-ish-HudUi

The user's own repository `Beringuslav/Bully-ish-HudUi` was inspected read-only at its `main` branch, specifically `source/Radar.cpp` and `resources/LeedsHUD.ini`. Its authored rendering mechanisms are an approved implementation source for this project: the relevant radar-disc, alpha-mask, wave-fill and shared-anchor logic is being adapted to GTA V's D3D11/Scaleform environment. The original RenderWare calls, executable addresses, game-specific types and hook mechanics are not portable and are not copied.

### What the user's source actually does and what is being adapted

- `Radar.cpp` defines one radar center, `mLeedsHudPos`, and derives the live X/Y coordinates from it using the screen-height scale. The shared-anchor principle is being carried into GTa4StyleRadar's layout model.
- The replacement radar-disc drawing uses that shared center; the disc artwork is separately masked by its authored alpha.
- The wave fill is based on the source's two sine components and its own per-indicator draw-area normalization. GTa4StyleRadar adapts those mechanics to the fixed right/bottom/left 120-degree sectors rather than copying the original game's RenderWare calls.
- The map world-to-screen translation uses the same center and a common radar scale. This is important source evidence for a future whole-radar transform: moving only the decorative disc would not move map content. The GTA V equivalent is not yet connected to the original map renderer.
- The player/vehicle radar plane (the heading/plane indicator) is also drawn around the shared center in the source.
- The translation function has a separate branch for the game's map/frontend context. That branch continues to use the original map zoom and base coordinates rather than the gameplay-radar anchor. This is the reference's pause/frontend isolation principle.
- The inspected `LeedsHUD.ini` does **not** contain a radar top/bottom position option. The reference uses a fixed source-level radar center; it does not provide an existing `Position=0/1` implementation.

### GTa4StyleRadar requirement derived from this reference

The planned `[Radar]` setting is a new GTa4StyleRadar feature, deliberately postponed until the final implementation stage after all other radar functions are complete:

- `Position=0`: original GTA V gameplay-HUD bottom position (default).
- `Position=1`: top position.
- Invalid or missing values must safely fall back to `0`.
- `EnableWaveEffect` remains independent.

When this deferred feature is resumed, a valid implementation must apply one coherent position transform to every verified gameplay-radar path: map viewport/map tiles, blip projection and glyphs, off-screen indicators, player heading/arrow, GPS route, circular mask, and the status ring. It must handle small and expanded gameplay-HUD radar states deliberately. The pause-menu map must bypass the transform and remain unchanged.

The top anchor must be derived from the target GTA V Legacy gameplay layout and viewport/safe-zone behavior, using the user's supplied frontend layout as evidence. Do not copy the Bully coordinates or guess a vertical offset.

### Current integration gate

GTa4StyleRadar's current D3D11 Present callback draws the ASI-owned status ring only; it cannot move the game's already-rendered map, blips, or GPS. The repository has no target-build-verified GTA V render/projection hook that safely covers all those paths while excluding the pause map.

Do not add a visible-but-nonfunctional `Position` INI entry or move only the ring and claim that the radar has moved. The whole-radar position feature remains intentionally postponed until the final stage. When resumed, identify and validate the original GTA V Legacy gameplay-radar positioning/render path (or a runtime layout mechanism proven to affect the complete gameplay group only).
