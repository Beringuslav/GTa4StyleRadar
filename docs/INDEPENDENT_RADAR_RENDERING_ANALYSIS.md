# Independent GTA V Legacy radar rendering analysis

Status: original-solution research plan. No runtime hook is approved, no game-specific address or signature is asserted, and no in-game renderer behavior is claimed as verified.

## 1. Objective and non-negotiable boundaries

Develop an original implementation for the standalone GTA V Legacy executable. The goal is to preserve Rockstar's live radar data and behavior while changing only the gameplay HUD presentation.

In scope:
- small gameplay HUD radar;
- expanded gameplay HUD radar;
- circular viewport covering map imagery, applicable blips/icons, off-screen indicators, and GPS route geometry;
- three live ring meters: health, armor, and special ability.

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

Investigate the original minimap Scaleform meter pipeline first. The game already supplies health, armor, ability and air values to its movie methods; determine whether the existing movie clips, transforms, masks or layout variants can be adapted to a circular presentation while retaining original update, warning and transition behavior. A Direct3D callback may be considered for the dynamic meter artwork only after a concrete limitation of the original Scaleform path is verified and documented. It is never a substitute for clipping the original map, blips or GPS.

Before accepting this path, verify:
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

The current repository has pure C++ geometry helpers, a radar-scope policy model, tests, bootstrap code, and diagnostics. The ASI resolves Script Hook V APIs at runtime, registers its script thread outside `DllMain`, samples live health and armor values plus HUD palette colours, and publishes that state to an optional Present callback. The D3D11 callback currently attempts to draw the ASI-owned status ring; the special-ability percentage is still unresolved, and the callback's availability, ordering, and gameplay-only behavior have not been verified in game. `EnableWaveEffect` controls the ring fill animation. The runtime does not request the game's `minimap` Scaleform or call its meter-visibility methods.

No claim is made that the current ASI:
- clips map imagery, blips, or GPS in game;
- identifies or modifies the game's active `minimap` Scaleform movie;
- calls `HIDE_HEALTH_ARMOUR()`, `SHOW_HEALTH_ARMOUR()`, or other original meter-visibility methods;
- suppresses original Scaleform meter visuals;
- reads the original special-ability percentage or dynamic HUD colours;
- reads the special-ability meter percentage through a verified live source;
- leaves the pause map untouched at runtime (the current absence of hooks means no such runtime modification is being made).

The next implementation gate is to identify a target-build-verified GTA V Legacy mechanism that can reposition and clip the complete gameplay radar (map, blips, player arrow, GPS, mask, and status ring) while explicitly bypassing the pause-menu map. Separately, the special-ability meter source and Present callback timing/context must be verified before the ring can be considered complete. No Scaleform hide/show diagnostic is part of the current workflow.


## 9. Comparative reference: shared radar anchor in Bully-ish-HudUi

The user's separate repository `Beringuslav/Bully-ish-HudUi` was inspected read-only at its current `main` branch, specifically `source/Radar.cpp` and `resources/LeedsHUD.ini`. This is a comparative design reference only; its RenderWare hooks, executable addresses, types, and game-specific implementation are not portable to GTA V and are not copied.

### What the reference actually does

- `Radar.cpp` defines one radar center, `mLeedsHudPos`, and derives the live X/Y coordinates from it using the screen-height scale.
- The replacement radar-disc drawing uses that shared center.
- The map world-to-screen translation uses the same center and a common radar scale. This is the important part: changing only the decorative disc coordinate would not move map content.
- The player/vehicle radar plane (the heading/plane indicator) is also drawn around the same center.
- The translation function has a separate branch for the game's map/frontend context. That branch continues to use the original map zoom and base coordinates rather than the gameplay-radar anchor. This is the reference's pause/frontend isolation principle.
- The inspected `LeedsHUD.ini` does **not** contain a radar top/bottom position option. The reference currently uses a fixed source-level radar center; it does not provide an existing `Position=0/1` implementation.

### GTa4StyleRadar requirement derived from this reference

The intended `[Radar]` setting is a new GTa4StyleRadar feature:

- `Position=0`: original GTA V gameplay-HUD bottom position (default).
- `Position=1`: top position.
- Invalid or missing values must safely fall back to `0`.
- `EnableWaveEffect` remains independent.

A valid implementation must apply one coherent position transform to every verified gameplay-radar path: map viewport/map tiles, blip projection and glyphs, off-screen indicators, player heading/arrow, GPS route, circular mask, and the status ring. It must handle small and expanded gameplay-HUD radar states deliberately. The pause-menu map must bypass the transform and remain unchanged.

The top anchor must be derived from the target GTA V Legacy gameplay layout and viewport/safe-zone behavior, using the user's supplied frontend layout as evidence. Do not copy the Bully coordinates or guess a vertical offset.

### Current integration gate

GTa4StyleRadar's current D3D11 Present callback draws only an ASI-owned status ring. A Present-stage ring cannot move the game's already-rendered map, blips, or GPS. The repository's current research also has no target-build-verified GTA V render/projection hook that safely covers all those paths while excluding the pause map.

Therefore, do not add a visible-but-nonfunctional `Position` INI entry or move only the ring and claim that the radar has moved. The next implementation gate is to identify and validate the original GTA V Legacy gameplay-radar positioning/render path (or a runtime layout mechanism proven to affect the complete gameplay group only). Until that evidence exists, the whole-radar position feature remains unimplemented.
