# GTa4StyleRadar

A GTA V Legacy PC mod project to develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

## Goal

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — use the current colour of the original in-game health indicator, including its low-health warning colour.
- Armor — use the original in-game armor indicator colour.
- Special ability — occupies the left sector on the surface.
- Air/oxygen — replaces special ability in that same left sector underwater; it never becomes a fourth segment.

Health and armor use live game values and the original HUD palette. On land, special ability is read through an experimental, read-only resolver for the game's internal meter structure. It selects between the single-slot pointer layout and the dual-slot accessor layout using unique executable signatures; missing or ambiguous matches fail closed. No game-version number is used as a compatibility gate. Underwater, oxygen uses `GET_PLAYER_UNDERWATER_TIME_REMAINING` normalized against the remaining-time value observed at the start of the current dive, so no fixed breath maximum or seconds-to-percent constant is assumed. The underwater warning colour follows the original threshold: red below 33%, light blue at or above 33%. The signature-selected ability reader, dive-baseline ratio and Present renderer are not yet verified in game. The radar must retain the game's original map, blips, markers, GPS routes, rotation, zoom, perspective, interior floor plans, and vehicle/flight/swimming behavior.

**Strict scope:** modify only the gameplay HUD radar/minimap. Maps shown inside the pause menu (including the map tab beside graphics settings and other pause-menu sections) are explicitly out of scope and must remain untouched. See [HUD_RADAR_SCOPE.md](docs/HUD_RADAR_SCOPE.md).

## Status

The x64 ASI records the main executable's PE identity, available runtime capabilities, and external `radardisc/radardisc.png` asset in `GTa4StyleRadar.log`. Version numbers are diagnostic metadata, not an allowlist: the runtime attempts to resolve the required Script Hook V exports and register its script thread when the module and APIs are available. Script registration and Present-callback registration are deferred outside `DllMain`. Missing modules, exports, or runtime capabilities are reported rather than rejected solely by version number.

The Script Hook V script thread samples health, armor, underwater context and HUD palette colours, requests the game's `minimap` Scaleform movie, and submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`. On the initial land/underwater handoff it calls `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`; underwater it repeats that pair to suppress the original air update, while on land it reasserts `SET_ABILITY_BAR_VISIBLE(false)` each gameplay frame. Underwater oxygen is normalized against the first valid remaining-time sample of that dive. On land, the script thread reads the primary special-ability meter through the signature-selected structure layout; the D3D11 Present callback only renders the ASI-owned ring using `radardisc/radardisc.png`. The renderer overlays only the three meter fills and their three shared 120-degree divider strokes; it does not generate extra inner/outer ring contours. The signature-selected ability reader and dive-baseline oxygen ratio are experimental and not yet verified in game. The low-air warning changes to the game's red HUD palette colour below 33%. The disc texture alpha masks the ring's meter fills and divider strokes; it does not clip the original map. The original ability clip is hidden on land; the air and ability clips are both suppressed underwater. The Scaleform visibility calls' visual effects remain unverified. Present callback availability, ordering, gameplay-only timing, coordinate alignment, pause-map exclusion and visual output remain unverified in game.

The repository also contains pure C++ ring and circular-clipping geometry, PE identity parsing, a bounded pattern-scanning helper, a pause-map-safe policy model, D3D11 context-state preservation, pixel-readback and renderer test support, plus a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`. These components and tests do not establish that the game's map renderer has been hooked.

**Not implemented or not verified yet:** clipping original map imagery, blips, off-screen indicators, area/radius markers and GPS; handling the expanded gameplay radar; moving the complete gameplay radar; visually confirming the Scaleform visibility setters and the ability structure reader across supported builds. The runtime hides the original ability artwork on land and hides both air and ability clips underwater after the original air-rescale call. The special-ability value comes from the guarded read-only structure resolver; underwater oxygen uses a per-dive remaining-time ratio that still needs comparison with the target Scaleform value. No `Position` setting is exposed; whole-radar top/bottom positioning is deliberately deferred until the end. Pause-map isolation remains unverified in game.

The ASI must not patch or replace Scaleform movies at runtime. The user-supplied modified gameplay `minimap.gfx` is an important candidate manual integration asset: inspect and validate its mask/layout changes against the original before packaging or recommending installation, and retain the original for rollback. Do not modify or replace `minimap_main_map.gfx` or pause-menu map assets. The user-approved manual preparation of only `radarmasksm` and `radarmasklg` in `graphics.ytd` does not itself implement runtime clipping.

## Inspect a target minimap Scaleform

The repository includes a read-only inspector for ActionScript exported from the target game's `minimap.gfx`. The ASI does not patch movies at runtime. The user-supplied modified gameplay `minimap.gfx` is a candidate manual integration asset that must be compared with the original and validated before packaging or recommending installation; keep the original for rollback and leave pause-menu map assets untouched.

1. Export `minimap.gfx` from the exact GTA V Legacy build with OpenIV or CodeWalker.
2. Open that file in JPEXS Free Flash Decompiler and export the ActionScript for `com.rockstargames.gtav.minimap.MINIMAP`.
3. Run:

```powershell
python tools/inspect_minimap_scaleform.py path\\to\\MINIMAP.as
```

The report lists actual method signatures, original meter visibility controls and direct clip assignments, and operations in `healthType == 3` (including `GOLF` attachment, status-container removal and visibility). It also checks normal/expanded status layouts, satnav and air-meter features. It does not inspect the `GOLF` symbol artwork, edit the GFX, or prove runtime compatibility. Never use a public extracted sample in place of the installed game's own file.

## Optional manual radar-mask preparation

The user has permitted a manually prepared `graphics.ytd` if replacing the gameplay mask entries proves necessary to achieve the correct circular radar. This is an optional manual installation route, not a confirmed prerequisite and not a feature the ASI applies at runtime. The only permitted entries are `radarmasksm` and `radarmasklg`, using the corresponding source images in this repository's `assets/` directory.

Open the appropriate `graphics.ytd` with a compatible GTA V archive/texture editor (for example, OpenIV) and replace/import the two named texture entries using the matching images:

- `radarmasksm` ← `assets/radarmasksm.png` (small gameplay radar).
- `radarmasklg` ← `assets/radarmasklg.png` (expanded gameplay radar).

Use the archive location matching your installation method:

**With a mods folder (recommended):**

```text
X:\GTA 5\mods\update\update.rpf\x64\textures\graphics.ytd
```

**Directly in the game archives (without a mods folder):**

```text
X:\GTA 5\update\update.rpf\x64\textures\graphics.ytd
```

Here, `X:\GTA 5` is only an example game-installation path. If using a `mods` folder, edit the copied archive there so the original game archive remains unchanged. Back up the target archive before editing. Do not replace the entire `graphics.ytd`; change only the two named mask texture entries and preserve the rest of the dictionary. The repository's PNGs are individual texture inputs, not a complete game archive.

The ASI does not perform this replacement automatically and does not patch `graphics.ytd` at runtime. Do not select this manual route unless it materially helps or enables the required gameplay mask. Preparing the texture dictionary alone does not implement runtime clipping of map imagery, blips or GPS. The pause-menu map and its `pausemap` / `pausemap_mask` entries must remain untouched. Do not redistribute a modified Rockstar archive.

## External radar ring alpha-mask texture

The ring alpha-mask texture is expected beside the ASI:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The PNG is an external runtime asset required for the masked ring to render. When present and valid, it is decoded as an RGBA8 alpha-mask image without a fixed dimension allowlist and sampled by the ring pixel shader. Its alpha limits the visibility of the ASI-owned ring geometry in both wave-enabled and static-fill modes. If the file is missing or invalid, the ASI loads safely but disables the ring instead of drawing unmasked fills or divider geometry. The PNG does not replace or modify the user-identified `radarmasksm` / `radarmasklg` mask references in `graphics.ytd`, and it does not clip the original game's map, blips or GPS. The correct standalone GTA V Legacy mechanism that applies the map masks to the live gameplay radar must still be verified. Do not use a black overlay to hide rectangular radar remnants. The final PNG bytes, if supplied, still need visual validation in game.

## Install the prototype

Download the `GTa4StyleRadar-x64` artifact from the latest successful GitHub Actions run. Copy **both** files from the ZIP into the GTA V Legacy game root, beside Script Hook V:

- `GTa4StyleRadar.asi`
- `GTa4StyleRadar.ini`

The build generates `GTa4StyleRadar.ini` from the tracked default template and packages it beside the ASI. The active option is `[Radar] EnableWaveEffect=1`; set it to `0` for a static ring fill. The alpha-mask texture is independent of this setting. A whole-radar `Position` option is not exposed yet because moving the complete radar has not been implemented.

## Build

The native ASI is built with CMake and Visual Studio (MSVC), targeting Windows x64. See docs/SDK_RESEARCH.md, docs/RADAR_RENDERING_MODEL.md and docs/ARCHITECTURE.md.

## Scope and compatibility

- Target: GTA V Legacy for PC, with multi-build support as the compatibility goal.
- GTA V Enhanced is not currently a target.
- Intended compatibility target: supported GTA V Legacy builds, including older builds required by Liberty City Preservation Project.
- Compatibility is not yet verified for any gameplay hook or across all Legacy builds. Executable-specific hooks require independently validated compatibility profiles; unknown or unverified builds remain fail-safe with those hooks disabled. See [BUILD_COMPATIBILITY.md](docs/BUILD_COMPATIBILITY.md).
- Script Hook V version numbers are not used as an allowlist or compatibility gate. The project attempts the runtime probe whenever the required module and API exports are available; actual compatibility is determined by runtime capability and behavior, not by version labels. Script Hook V is not assumed to expose the internal radar renderer.
- FiveM/Cfx-only APIs are research references, not project dependencies unless independently verified for single-player ASI use.
- Fan-made early-development recreations are visual references only, not official Rockstar assets or proof of the original implementation.

## License

No license has been assigned yet. Do not assume the project is licensed for redistribution.
