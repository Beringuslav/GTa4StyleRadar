# Architecture and implementation constraints

## Current state

The current native module is an x64 ASI with startup diagnostics and a gated Script Hook V script thread. DllMain attempts to resolve the required Script Hook V exports and register the thread using the SDK's script-registration lifecycle. The diagnostics worker reads the main executable's PE identity and file version, records the Script Hook V version, and checks for the optional external ring asset. The script thread waits until the exact user-confirmed pair GTA V Legacy `1.0.3889.0` + Script Hook V `1.0.1158.13` is approved; only then does it call `REQUEST_SCALEFORM_MOVIE("minimap")` and poll `HAS_SCALEFORM_MOVIE_LOADED`. By default it does not call movie methods. An opt-in, one-time diagnostic can call the original `HIDE_HEALTH_ARMOUR` and `SHOW_HEALTH_ARMOUR` methods while the gameplay radar is visible; it is disabled by default and restores the original visibility. No meter values are written, no renderer hooks are installed, and no ring is rendered. The returned handle's identity as the active game-owned HUD movie remains unverified until the visual test is observed in game. Other game/runtime version pairs remain inert.

The design is runtime-only: do not modify, patch, replace, or redistribute a modified `minimap.gfx`. Original Scaleform movies and game assets remain untouched. The ASI must selectively hide only the original gameplay-HUD elements superseded by the new presentation, using a verified runtime mechanism. If no safe per-element runtime visibility mechanism can be proven, stop and investigate rather than silently falling back to editing the GFX.

## Strict HUD-only scope

The project changes only the radar/minimap displayed in the gameplay HUD. The map presented inside the pause menu (including the map tab alongside graphics settings and other pause-menu sections) is explicitly excluded. Do not patch, replace, hook, or otherwise alter the pause-menu map movie, its assets, layout, blips, or behavior. Research involving `minimap_main_map.gfx` is contextual only and is not an implementation target.

The small HUD radar—and its expanded gameplay-HUD state where applicable—must be traced independently. See [HUD_RADAR_SCOPE.md](HUD_RADAR_SCOPE.md).

## Required separation

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and special-ability state through verified interfaces or preserve the game's own live Scaleform value updates.
2. **Radar map and clipping** — retain the original game-rendered map, blips, markers, GPS, rotation, zoom, and contextual radar states.
3. **Original HUD element suppression** — identify the exact original Scaleform clips/components that should be hidden and suppress only those instances at runtime. Do not edit the movie file or disable the entire minimap movie.
4. **Meter presentation** — adapt the original minimap Scaleform meter presentation first, preserving the game's own live update and render path. An ASI-owned renderer is a fallback only if a verified limitation prevents the original movie from producing the required circular presentation.
5. **Native runtime helper** — implement only verified single-player runtime interfaces, with build-aware checks and safe teardown.

## Scaleform runtime-only constraints

The original `minimap.gfx` is read-only and must remain byte-for-byte untouched by this project. Public ActionScript extracts may be inspected to learn movie structure, but they are not assets to patch or package. The user-approved manual texture preparation may replace only the `radarmasksm` and `radarmasklg` entries in `graphics.ytd`; no runtime archive modification or whole-archive distribution is allowed.

The ASI must not disable the entire minimap movie: that could remove satnav, air meter, aircraft indicators, labels, or other original behavior. It must identify and hide only the specific original status visuals that the new ring replaces, while preserving the game's original update path and all unrelated clips. Candidate methods include verified runtime Scaleform clip visibility controls or a narrowly scoped HUD draw suppression hook; neither is approved until its availability, lifetime, and exact effect are proven for the target Legacy build.

The original minimap Scaleform is the first-choice presentation path for health, armor, special ability and air. Preserve its game-driven updates, capacities, contextual ability/air handoff, warning animations, colours and timing. Do not substitute a custom renderer simply to avoid investigating the original movie. Only if the target-build Scaleform is proven unable to produce the required circular geometry without modifying `minimap.gfx` may a custom presentation be considered; document the exact limitation before implementing it. The original map renderer remains responsible for map tiles, blips, markers, GPS and contextual radar states. Do not assume a public ActionScript sample's clip names or method signatures match the target build.

## Circular clipping strategy

No specific internal renderer hierarchy or mask-management function is currently accepted as established for the target Legacy executable. The project must independently discover the actual runtime path before choosing an implementation.

The intended behavior is:

1. Keep the original game map and its native blip/GPS generation.
2. Identify a target-build-verified circular clip that applies to all required gameplay-HUD content, or identify separate original submission paths for content not covered by that clip.
3. Clip complete original marker and GPS geometry only after the game's original transforms, preserving metadata and ordering. Do not reposition individual blips as a substitute for clipping.
4. Apply the circular behavior only to the small/expanded gameplay HUD. Preserve pause-map, custom-map, hidden, and other contextual behavior.
5. Never assume that a mask applied to one visual object also clips every blip, route, overlay, or status element.

The geometry helpers are generic mathematical tools. Their existence does not establish that GTA V exposes a matching runtime mask or that any particular internal layer can be modified safely. See [LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md](LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md).

See [SCALEFORM_CLASS_RESEARCH.md](SCALEFORM_CLASS_RESEARCH.md).

## Meter acquisition constraints

- Health and armor have documented read natives, but health's public native returns an integer even though its underlying value is described as floating point.
- The public native set examined so far exposes boolean special-ability state checks, not a current normalized charge getter.
- `SPECIAL_ABILITY_CHARGE_NORMALIZED` changes the meter; it is not a read operation and must never be used as one.
- Preserve the original minimap Scaleform's live meter updates wherever possible. Do not synthesize the ability percentage from a full/not-full boolean.

## Non-negotiable behavior

- Change only the radar/minimap presentation.
- Preserve map content, blips, markers, GPS routes, rotation, zoom, perspective, and vehicle/aircraft/swimming behavior.
- Display actual health, armor and special-ability values.
- Allocate exactly one third of the ring (120 degrees) to each status segment.
- Keep the rest of the GTA V HUD and game mechanics unchanged.
- Preserve satnav, interior maps, underwater air meter and aircraft radar indicators.
- Read the currently presented HUD colours from the game; never hardcode RGB/HEX values. Health must follow the actual currently displayed health colour, including the low-health red state.

## Research gates before implementation

- Do not assume the radar is a single replaceable Scaleform movie.
- Do not assume Script Hook V exposes the internal radar renderer.
- Do not assume FiveM/Cfx-only natives are available to single-player ASI plugins.
- Do not hard-code offsets or signatures copied from an unverified game build.
- Do not introduce a permanent hook until its purpose, calling convention, lifetime and safe restoration are understood.
- Do not replace original map behavior with a separately drawn approximation.

## Implemented foundation

- **RingGeometry** — pure C++ calculations for three 120-degree sectors, value/capacity normalization, and per-segment fill sweep. The fixed orientation is health upper-right, armor lower half, and special ability upper-left, with shared boundaries at 12, 4, and 8 o'clock. Covered by the `GTa4StyleRadar.RingGeometry` CTest.
- **CircularClipGeometry** — pure C++ GPS segment/polyline clipping, local mask-radius conversion, and closed ellipse-polygon generation. It contains no per-blip repositioning helper. Covered by `GTa4StyleRadar.CircularClipGeometry` tests.
- **BuildIdentity** — reads and validates the loaded main executable's PE fingerprint and bounded section views; covered by PE parser and live test-process checks.
- **PatternScan** — generic bounded wildcard scanner with tests. It is not connected to runtime diagnostics or any game hook.
- **RadarMaskPolicy** — pure policy that distinguishes gameplay contexts from unknown/pause/custom/hidden contexts and gates hypothetical circular clipping separately for map, blip, and GPS content; status and unrelated content are never clipped.
- **RuntimeDiagnostics** — worker that writes the PE fingerprint, game/Script Hook V versions, approval gate, and optional ring-asset availability to `GTa4StyleRadar.log`; it does not scan third-party signatures or install renderer hooks.
- **ScriptHookVApi / ScaleformRuntimeProbe** — fail-closed dynamic export resolver and a script thread gated to the confirmed `1.0.3889.0` / `1.0.1158.13` pair. It requests the original `minimap` Scaleform and checks load state. By default it calls no movie methods; the optional one-time diagnostic is the only current exception and is disabled by default.
- **ScaleformNativeCalls** — tested wrapper for original Scaleform no-argument and boolean methods. It is used only by the opt-in HIDE/SHOW diagnostic to verify whether the returned handle controls the active gameplay HUD movie; it is not normal-operation suppression.
- **Scaleform inspector** — read-only Python tool that reports method signatures and key layout features in ActionScript exported from a target `minimap.gfx`. Covered by Python unit tests.

RingGeometry, CircularClipGeometry and RadarMaskPolicy remain pure helpers not connected to the game's renderer. The Scaleform probe requests and checks the original movie on the approved version pair. No production radar clipping, HUD suppression, meter-value writes, or ring rendering is active; only the opt-in one-time health/armor visibility diagnostic can temporarily call original HIDE/SHOW methods.

## Planned modules

Design boundaries for the remaining runtime integration:

- GameState: validated reads of player and ability state, unless the original movie already supplies the required values.
- RadarAssets: locate the external `radardisc/radardisc.png` ring texture beside the ASI; preserve the user-provided circular `radarmasksm` / `radarmasklg` references and the game's Scaleform assets without modification.
- RadarLayout: normal/expanded map geometry, aspect ratio and safe-zone handling.
- MeterPresentation: first adapt the original minimap Scaleform; keep custom ring geometry/rendering as a gated fallback only.
- BuildCompatibility: runtime PE identity, executable section views and per-build signature profiles.
- RuntimeDiagnostics: read-only startup fingerprint and radar-asset report.

The first milestone is a successful x64 build and artifact production. A successful build is not proof that the ASI loads in the game.
