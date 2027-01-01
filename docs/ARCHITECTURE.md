# Architecture and implementation constraints

## Current state

The current native module is an x64 ASI. Its worker records the main executable's PE identity, available runtime capabilities, and optional ring-asset availability. It resolves Script Hook V exports dynamically and defers script-thread and Present-callback registration until outside `DllMain`. Before registering external callbacks, the worker pins the ASI module for the process lifetime; explicit `FreeLibrary`-based unloading is unsupported. `DllMain` does not call Script Hook V or D3D teardown APIs under the loader lock. Version numbers are not used as a compatibility allowlist; executable-specific hooks require independently validated profiles.

The registered script thread currently runs a diagnostic sampler for health, armour, underwater context, HUD palette colours and land special ability through a signature-selected read-only structure reader adapted from public ScriptHookVDotNet NativeMemory research approved by the user. A unique dual-slot accessor signature selects the function-call layout; a unique single-slot signature selects the pointer-offset layout. Missing, ambiguous, conflicting or invalid matches fail closed. The reader uses structured-exception boundaries around build-sensitive accessor calls and does not use a game-version label. Underwater remaining breath time is normalized against the first valid sample of the dive; this is a diagnostic estimate, not a verified target-HUD percentage or maximum breath capacity. The reader remains experimental: its signatures, calling conventions and structure layout require validation across supported Legacy executable builds. The normal health palette colour is sampled except for the low-health threshold adapted from the supplied Scaleform ActionScript; the original flash/damage animations are not reproduced. The diagnostics worker decodes the external `radardisc/radardisc.png` as RGBA8 through Windows Imaging Component. The D3D11 renderer binds it as a shader resource. The disc pass preserves the sampled artwork's authored RGB and multiplies its source alpha by a separate tint-opacity value. The runtime uses a neutral white RGB tint so the installed radardisc.png supplies its actual appearance rather than being flattened to black. The alpha silhouette is measured to establish the annular ring band. Fill and trough geometry is generated independently of artwork RGB/alpha sampling; the artwork textures are sampled only in their own compositing passes. The mask supports both animated and static fill geometry; `EnableWaveEffect` controls only the wave animation. If the external PNG is missing or invalid, the renderer remains unavailable and does not draw unmasked fill or divider geometry.

The gameplay ring state is enabled independently from original-meter suppression. The script thread requests the ordinary `"minimap"` Scaleform handle through `REQUEST_SCALEFORM_MOVIE`, validates it with `HAS_SCALEFORM_MOVIE_LOADED`, caches it across pause/menu transitions, and reacquires it if a previously loaded handle becomes invalid. When the handle is loaded, the runtime submits the selective `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`, `HIDE_AIR_BAR()` and `SET_ABILITY_BAR_VISIBLE(false)` methods as appropriate to the land/underwater handoff. This path is independent of radial-meter readiness. Diagnostics distinguish request, loaded state, method dispatch and asynchronous method result; they do not claim that the active game-owned movie identity or visible suppression has been confirmed. No hook currently clips or repositions the game's map, blips, player arrow, GPS or other original radar content. Runtime `radardisc` alpha geometry is implemented only for the ASI-owned ring; it does not mask the game's map. Whole-radar top/bottom positioning is not implemented. Do not expose a `Position` setting until a verified transform covers the complete gameplay radar and bypasses the pause-menu map.

The ASI must not patch Scaleform movies or game archives at runtime. The repository contains an installable modified gameplay movie at `assets/minimap.gfx`; it must be manually installed by replacing the existing `minimap.gfx` inside `scaleform_minimap.rpf`. This modified movie hides the original lower horizontal HUD bars, so the ASI must not introduce a second hide mechanism for the same artwork. Before runtime testing, the two gameplay masks must also be manually replaced in `graphics.ytd`: `radarmasksm` from `assets/radarmasksm.png` (small gameplay radar) and `radarmasklg` from `assets/radarmasklg.png` (expanded gameplay radar). These are required asset-preparation steps, not runtime patches. Do not modify `minimap_main_map.gfx`, `pausemap`, `pausemap_mask`, or any pause-menu map assets; do not replace the whole `graphics.ytd` or redistribute modified Rockstar archives.

## Strict HUD-only scope

The project changes only the radar/minimap displayed in the gameplay HUD. The map presented inside the pause menu (including the map tab alongside graphics settings and other pause-menu sections) is explicitly excluded. Do not patch, replace, hook, or otherwise alter the pause-menu map movie, its assets, layout, blips, or behavior. Research involving `minimap_main_map.gfx` is contextual only and is not an implementation target.

The small HUD radar—and its expanded gameplay-HUD state where applicable—must be traced independently. See [HUD_RADAR_SCOPE.md](HUD_RADAR_SCOPE.md).

## Required separation

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and special-ability state through verified interfaces or preserve the game's own live Scaleform value updates.
2. **Radar map and clipping** — retain the original game-rendered map, blips, markers, GPS, rotation, zoom, and contextual radar states.
3. **Original HUD element suppression** — the manually installed modified `assets/minimap.gfx` hides the original lower horizontal health, armour, ability and oxygen bars. This is a required offline asset-preparation step. Do not duplicate that same responsibility with an ASI-side hide mechanism, and do not disable the entire minimap movie.
4. **Meter presentation** — the ASI-owned ring renderer is enabled as an experimental candidate and contains the required three 120-degree sectors and wave geometry; visible in-game behavior is not yet verified. Its diagnostic third-segment input uses the guarded read-only primary-ability structure resolver on land and the per-dive underwater remaining-time estimate while submerged. Preserve the game's contextual handoff, palette and timing; do not write to or replace the original game-state update logic or map renderer.

5. **Native runtime helper** — implement only verified single-player runtime interfaces, with build-aware checks and safe teardown.

## Scaleform runtime-only constraints

Do not patch GFX or game archives at runtime. The project-owned modified gameplay `assets/minimap.gfx` is a manual installation asset, not a runtime patch: replace the existing `minimap.gfx` inside `scaleform_minimap.rpf` with it. Its purpose includes hiding the original lower horizontal HUD bars; no duplicate ASI-side hide operation is required for those bars. Also replace only `radarmasksm` and `radarmasklg` in `graphics.ytd` with `assets/radarmasksm.png` and `assets/radarmasklg.png`, respectively. Both operations are required before runtime testing. Keep all other `graphics.ytd` entries unchanged. Never modify `minimap_main_map.gfx`, `pausemap`, `pausemap_mask`, or any pause-menu map assets.

The ASI must not disable the entire minimap movie: that could remove satnav, air meter, aircraft indicators, labels, or other original behavior. It must identify and hide only the specific original status visuals that the new ring replaces, while preserving the game's original update path and all unrelated clips. Candidate methods include verified runtime Scaleform clip visibility controls or a narrowly scoped HUD draw suppression hook; neither is approved until its availability, lifetime, and exact effect are proven for the target Legacy build.

The original minimap Scaleform remains responsible for its contextual ability/air handoff, warning animations, colours and timing. The current diagnostic sampler reads land ability from the guarded primary ability-meter structure resolver, which selects the single-slot or dual-slot access path from executable signatures; the per-dive underwater ratio is only an estimate. The ASI-owned ring is intended to become the circular presentation layer, but it is not drawn while the fail-closed gate is false. It must not synthesize or mutate the game's meter values. The original map renderer remains responsible for map tiles, blips, markers, GPS and contextual radar states. Do not assume a public ActionScript sample's clip names or method signatures match the target build.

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
- Display actual health, armor and special-ability values on land; use underwater air in the same third segment while submerged.
- Allocate exactly one third of the ring (120 degrees) to each status segment.
- Keep the rest of the GTA V HUD and game mechanics unchanged.
- Preserve satnav, interior maps, underwater air meter and aircraft radar indicators.
- Read the currently presented HUD colours from the game; never hardcode RGB/HEX values. Health must follow the actual currently displayed health colour, including the low-health red state.

## Research gates before implementation

- Do not assume the radar is a single replaceable Scaleform movie.
- Do not assume Script Hook V exposes the internal radar renderer.
- Do not assume FiveM/Cfx-only natives are available to single-player ASI plugins.
- Do not hard-code executable addresses or build-specific signatures from an unverified game build. Structure-relative fields must be sourced, validated, and read-only; signature selection must fail closed when missing or ambiguous.
- Do not introduce a permanent hook until its purpose, calling convention, lifetime and safe restoration are understood.
- Do not replace original map behavior with a separately drawn approximation.

## Implemented foundation

- **RingGeometry** — pure C++ calculations for three 120-degree sectors, value/capacity normalization, and per-segment fill sweep. Covered by automated tests.
- **CircularClipGeometry** — pure C++ GPS segment/polyline clipping, local mask-radius conversion, and closed ellipse-polygon generation. It is not connected to the game's renderer.
- **BuildIdentity** — reads and validates the loaded main executable's PE fingerprint and bounded section views.
- **PatternScan** — generic bounded wildcard scanner with tests. It is not connected to runtime diagnostics or any game hook.
- **RadarMaskPolicy** — pure policy that distinguishes gameplay contexts from unknown/pause/custom/hidden contexts and models separate map, blip, and GPS gates. It is not proof of a live game context hook.
- **RuntimeDiagnostics** — records PE identity, game/Script Hook V versions, resolved capabilities, and optional ring-asset availability.
- **ScriptHookVApi** — dynamically resolves the Script Hook V exports used by the script thread and optional Present callback. Registration is deferred outside `DllMain`; successful resolution is not proof of in-game callback behavior.
- **D3D11 ring renderer** — implements the ASI-owned status ring, samples the `radardisc.png` alpha channel in its pixel shader, and supports the independent wave-effect setting. The texture mask applies to both wave and static fill. WARP tests exercise the renderer, but the compile-time safety gate prevents it from drawing in the current runtime. It does not render or clip the original game radar.
- **RadarTextureAsset** — decodes a bounded square PNG to straight-alpha RGBA8 through Windows Imaging Component and rejects files without usable transparent/visible pixels.
- **D3D11 context-state guard and readback helpers** — preserve/test graphics state and alpha-mask rendering; the asynchronous pixel readback helper remains diagnostic/test infrastructure; it is not the active source of the ability value and does not establish a map/blip/GPS clipping integration point.
- **Scaleform inspector** — read-only Python tool for ActionScript exported from a target `minimap.gfx`. No runtime Scaleform probe or HIDE/SHOW diagnostic is part of the current workflow.

The geometry and policy helpers remain disconnected from the original game's map/blip/GPS renderer. No production map/blip/GPS clipping or whole-radar positioning is implemented. The original lower horizontal health, armour, ability and air bars are hidden by the required manually installed modified gameplay `assets/minimap.gfx`; that is an asset-preparation responsibility, not an ASI runtime suppression feature. The land ability sampler uses the guarded single-slot/dual-slot structure resolver; underwater oxygen uses a per-dive remaining-time estimate. Both remain unverified in-game and are diagnostic only. The runtime alpha mask applies only to the experimental ASI-owned ring candidate; it does not mask the game's map. A successful build or CI run is not proof that the ASI works in game.

## Planned modules

Design boundaries for the remaining runtime integration:

- GameState: validated reads of player and ability state, unless the original movie already supplies the required values.
- RadarAssets: locate the external `radardisc/radardisc.png` ring texture beside the ASI; preserve the original `radarmasksm` / `radarmasklg` source references and all Scaleform assets; a separate manual replacement of only the two gameplay mask entries in `graphics.ytd` is permitted if the circular clipping research selects that route.
- RadarLayout: normal/expanded map geometry, aspect ratio and safe-zone handling.
- MeterPresentation: the ASI-owned ring geometry provides the circular sector presentation while the original minimap Scaleform remains the source of live values and contextual handoff; preserve original clips until their suppression can be verified.
- BuildCompatibility: runtime PE identity, executable section views and signature-based capability detection.
- RuntimeDiagnostics: read-only startup fingerprint and radar-asset report.

The first milestone is a successful x64 build and artifact production. A successful build is not proof that the ASI loads in the game.
