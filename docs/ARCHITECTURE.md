# Architecture and implementation constraints

## Current state

The current native module is an x64 ASI. Its worker records the main executable's PE identity, available runtime capabilities, and optional ring-asset availability. It resolves Script Hook V exports dynamically and defers script-thread and Present-callback registration until outside `DllMain`. Before registering external callbacks, the worker pins the ASI module for the process lifetime; explicit `FreeLibrary`-based unloading is unsupported. `DllMain` does not call Script Hook V or D3D teardown APIs under the loader lock. Version numbers are not used as a compatibility allowlist; executable-specific hooks require independently validated profiles.

The registered script thread samples live health and armor values, underwater context and HUD palette colours. Underwater oxygen is normalized from `GET_PLAYER_UNDERWATER_TIME_REMAINING` against the first valid sample at the start of that dive; no fixed maximum duration is assumed. On land, the script thread reads the primary special-ability meter through a signature-selected layout adapted from the public ScriptHookVDotNet NativeMemory implementation. A unique dual-slot accessor signature selects the function-call layout; a unique single-slot signature selects the pointer-offset layout. Missing, ambiguous, or conflicting matches fail closed to zero. The resolver does not use a game-version label. The D3D11 Present callback does not sample the original rectangular ability bar. This reader remains experimental: its signatures, calling conventions, and structure layout require validation across supported Legacy executable builds before being treated as a production-compatible path. The normal health palette colour is used except for the low-health threshold adapted from the supplied Scaleform ActionScript; the original flash/damage animations are not reproduced. Before enabling the script thread, the diagnostics worker decodes the external `radardisc/radardisc.png` as RGBA8 through Windows Imaging Component. The renderer binds it as a D3D11 shader resource. The disc pass tints the sampled artwork black while preserving its exact source alpha multiplied by the configured tint opacity. The white-field mask is evaluated independently for meter fills and cannot increase the disc's opacity. The mask is applied for both animated and static fill geometry; `EnableWaveEffect` controls only the wave animation. If the external PNG is missing or invalid, the runtime fails closed and disables the entire ASI-owned ring overlay; it does not draw unmasked fill or divider geometry. The runtime requests the `minimap` Scaleform movie and submits the health/armour visibility request. On initial movie load and land/underwater transitions it calls `HIDE_AIR_BAR()` then `SET_ABILITY_BAR_VISIBLE(false)`. Underwater it repeats that pair to suppress the original air update; on land it reasserts the ability visibility setter during gameplay. These Scaleform visual effects remain unverified on the target Legacy build. Community references describe the movie request as a handle to the running HUD movie, but the visual effect of the health/armour visibility request has not been verified against the target Legacy build. Callback availability, ordering, gameplay-only timing, coordinate alignment, pause-map exclusion, and visual output remain unverified in game.

The original minimap Scaleform is not modified. The current experimental runtime requests a `minimap` movie handle and submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` during gameplay. On initial movie load and land/underwater transitions it calls `HIDE_AIR_BAR()` then `SET_ABILITY_BAR_VISIBLE(false)`. Underwater, it repeats that pair; on land, it reasserts the ability visibility setter during gameplay. The land ability clip is hidden after the original air-hide/rescale handoff. The external `radardisc/radardisc.png` is required for rendering; a missing or invalid file disables the whole ASI-owned ring. Target-build visual suppression remains unverified. No hook currently clips or repositions the game's map, blips, player arrow, GPS, or other original radar content. Runtime `radardisc` alpha masking is implemented only for the ASI-owned ring; it does not mask the game's map. Whole-radar top/bottom positioning is not implemented. Do not expose a `Position` setting until a verified transform covers the complete gameplay radar and bypasses the pause-menu map.

The ASI must not patch Scaleform movies or game archives at runtime. The user has supplied a modified gameplay `minimap.gfx` whose mask/layout changes reportedly reduce unwanted fragments and the whitish halo around the circular gameplay radar. Treat that modified movie as an important candidate integration asset, not as a forbidden file or a cosmetic overlay. Inspect it against the target game build and compare its timeline/symbol changes with the original before finalizing installation and packaging. If validated, the project may require a manually installed modified gameplay `minimap.gfx`; retain the original for rollback. Do not modify `minimap_main_map.gfx` or pause-menu map assets. The user also permits a separate manual `graphics.ytd` preparation limited to `radarmasksm` and `radarmasklg` if required; pause-map entries must remain untouched and no modified Rockstar archive is redistributed.

## Strict HUD-only scope

The project changes only the radar/minimap displayed in the gameplay HUD. The map presented inside the pause menu (including the map tab alongside graphics settings and other pause-menu sections) is explicitly excluded. Do not patch, replace, hook, or otherwise alter the pause-menu map movie, its assets, layout, blips, or behavior. Research involving `minimap_main_map.gfx` is contextual only and is not an implementation target.

The small HUD radar—and its expanded gameplay-HUD state where applicable—must be traced independently. See [HUD_RADAR_SCOPE.md](HUD_RADAR_SCOPE.md).

## Required separation

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and special-ability state through verified interfaces or preserve the game's own live Scaleform value updates.
2. **Radar map and clipping** — retain the original game-rendered map, blips, markers, GPS, rotation, zoom, and contextual radar states.
3. **Original HUD element suppression** — identify the exact original Scaleform clips/components that should be hidden and suppress only those instances at runtime. Do not edit the movie file or disable the entire minimap movie.
4. **Meter presentation** — the current ASI-owned ring renders the required three 120-degree sectors and wave geometry. Its third segment uses the guarded read-only primary-ability structure resolver on land and the per-dive underwater remaining-time ratio while submerged. Preserve the game's contextual handoff, palette and timing; do not write to or replace the original game-state update logic or map renderer.
5. **Native runtime helper** — implement only verified single-player runtime interfaces, with build-aware checks and safe teardown.

## Scaleform runtime-only constraints

Do not patch GFX or game archives at runtime. The user-supplied modified gameplay `minimap.gfx` is a candidate manually installed project asset and must be inspected and validated before it is packaged or recommended for installation. Preserve the user's original movie for rollback. Keep `minimap_main_map.gfx` and pause-menu map assets read-only. The separately approved manual texture preparation may replace only the `radarmasksm` and `radarmasklg` entries in `graphics.ytd`; no runtime archive modification or whole-archive distribution is allowed.

The ASI must not disable the entire minimap movie: that could remove satnav, air meter, aircraft indicators, labels, or other original behavior. It must identify and hide only the specific original status visuals that the new ring replaces, while preserving the game's original update path and all unrelated clips. Candidate methods include verified runtime Scaleform clip visibility controls or a narrowly scoped HUD draw suppression hook; neither is approved until its availability, lifetime, and exact effect are proven for the target Legacy build.

The original minimap Scaleform remains responsible for its contextual ability/air handoff, warning animations, colours and timing; on land, the ring's numeric ability value is read from the guarded primary ability-meter structure resolver, which selects the single-slot or dual-slot access path from executable signatures. The ASI-owned ring is the current circular presentation layer; it must not synthesize or mutate those values. The original map renderer remains responsible for map tiles, blips, markers, GPS and contextual radar states. Do not assume a public ActionScript sample's clip names or method signatures match the target build.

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
- **D3D11 ring renderer** — attempts to draw the ASI-owned status ring, samples the `radardisc.png` alpha channel in its pixel shader, and supports the independent wave-effect setting. The texture mask applies to both wave and static fill. It does not render or clip the original game radar.
- **RadarTextureAsset** — decodes a bounded square PNG to straight-alpha RGBA8 through Windows Imaging Component and rejects files without usable transparent/visible pixels.
- **D3D11 context-state guard and readback helpers** — preserve/test graphics state and alpha-mask rendering; the asynchronous pixel readback helper remains diagnostic/test infrastructure; it is not the active source of the ability value and does not establish a map/blip/GPS clipping integration point.
- **Scaleform inspector** — read-only Python tool for ActionScript exported from a target `minimap.gfx`. No runtime Scaleform probe or HIDE/SHOW diagnostic is part of the current workflow.

The geometry and policy helpers remain disconnected from the original game's map/blip/GPS renderer. No production map/blip/GPS clipping, whole-radar positioning, or complete original meter suppression is implemented. The land ability value uses the guarded single-slot/dual-slot structure resolver; underwater oxygen uses a per-dive remaining-time ratio. Both remain unverified in-game. The runtime alpha mask applies only to the ASI-owned ring. A successful build or CI run is not proof that the ASI works in game.

## Planned modules

Design boundaries for the remaining runtime integration:

- GameState: validated reads of player and ability state, unless the original movie already supplies the required values.
- RadarAssets: locate the external `radardisc/radardisc.png` ring texture beside the ASI; preserve the original `radarmasksm` / `radarmasklg` source references and all Scaleform assets; a separate manual replacement of only the two gameplay mask entries in `graphics.ytd` is permitted if the circular clipping research selects that route.
- RadarLayout: normal/expanded map geometry, aspect ratio and safe-zone handling.
- MeterPresentation: the ASI-owned ring geometry provides the circular sector presentation while the original minimap Scaleform remains the source of live values and contextual handoff; preserve original clips until their suppression can be verified.
- BuildCompatibility: runtime PE identity, executable section views and signature-based capability detection.
- RuntimeDiagnostics: read-only startup fingerprint and radar-asset report.

The first milestone is a successful x64 build and artifact production. A successful build is not proof that the ASI loads in the game.
