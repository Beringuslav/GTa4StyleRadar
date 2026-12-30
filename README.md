# GTa4StyleRadar

A GTA V Legacy PC mod project to develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

## Goal

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — use the current colour of the original in-game health indicator, including its low-health warning colour.
- Armor — use the original in-game armor indicator colour.
- Special ability — use the original in-game ability indicator colour while the character is on the surface.
- Air/oxygen — intended to occupy that same third segment underwater. Its normalized live value is not yet sourced from the target HUD, so the current prototype leaves this segment empty rather than deriving a percentage from remaining seconds or a guessed capacity.

These colours must be read from the game's current HUD presentation; do not hardcode RGB/HEX values. The radar must retain the game's original map, blips, markers, GPS routes, rotation, zoom, perspective, interior floor plans, and vehicle/flight/swimming behavior. The three status segments must reflect actual in-game values, not decorative approximations. The third segment is contextual: Health + Armor + Special Ability on the surface, and Health + Armor + Air/Oxygen underwater. It is never a fourth segment. Ring thickness is a separate geometry parameter and must be measured against the GTA IV reference before choosing its final value; no unverified pixel value is hardcoded.

**Strict scope:** modify only the gameplay HUD radar/minimap. Maps shown inside the pause menu (including the map tab beside graphics settings and other pause-menu sections) are explicitly out of scope and must remain untouched. See [HUD_RADAR_SCOPE.md](docs/HUD_RADAR_SCOPE.md).

## Status

The x64 ASI records the main executable's PE identity, GTA V file version, Script Hook V file version, and optional external `radardisc/radardisc.png` asset in `GTa4StyleRadar.log`. Version numbers are diagnostic metadata, not an allowlist: the runtime attempts to resolve the required Script Hook V exports and register its script thread when the module and APIs are available. Script registration and Present-callback registration are deferred outside `DllMain`. Missing modules, exports, or runtime capabilities are reported rather than rejected solely by version number.

The script thread samples live health and armor values and candidate HUD palette colours, then publishes them to an optional D3D11 Present callback that draws an experimental ASI-owned ring. The third segment is intentionally empty: neither the continuous special-ability value nor the target HUD's normalized underwater-air value is currently available to this runtime. Remaining breath seconds are not converted using an observed or assumed capacity. Player health is normalized against the player-ped 100-point base before it is sent to the ring; this is still pending in-game comparison against the original HUD meter. The current prototype also does not reproduce the original low-health warning transition; it uses the normal health palette colour only. The external `radardisc/radardisc.png` is decoded through Windows Imaging Component and its alpha channel is sampled by the D3D11 pixel shader to mask the ASI-owned ring geometry. This texture does not clip the original map. The original Scaleform meters are not suppressed. Present callback availability, ordering, gameplay-only timing, coordinate alignment, pause-map exclusion, and visual output remain unverified in game.

The repository also contains pure C++ ring and circular-clipping geometry, PE identity parsing, a bounded pattern-scanning helper, a pause-map-safe policy model, D3D11 context-state preservation, pixel-readback and renderer test support, plus a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`. These components and tests do not establish that the game's map renderer has been hooked.

**Not implemented yet:** clipping the original map imagery, blips, off-screen indicators and GPS; moving the complete gameplay radar; identifying or modifying the active game-owned minimap Scaleform; suppressing original meter visuals; and reading a verified special-ability percentage. No `Position` setting is exposed until a real whole-radar transform is proven. The pause-menu map remains outside the intended scope, but runtime isolation has not yet been verified because no gameplay-radar render hook is active.

The original `minimap.gfx` remains read-only. The ASI must not edit, patch, replace, or ship a modified copy. The user-approved manual preparation of only `radarmasksm` and `radarmasklg` in `graphics.ytd` does not itself implement runtime clipping.

## Inspect a target minimap Scaleform

The repository includes a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`. This is analysis only: the project does not modify or replace that file.

1. Export `minimap.gfx` from the exact GTA V Legacy build with OpenIV or CodeWalker.
2. Open that file in JPEXS Free Flash Decompiler and export the ActionScript for `com.rockstargames.gtav.minimap.MINIMAP`.
3. Run:

```powershell
python tools/inspect_minimap_scaleform.py path\\to\\MINIMAP.as
```

The report lists actual method signatures, original meter visibility controls and direct clip assignments, and operations in `healthType == 3` (including `GOLF` attachment, status-container removal and visibility). It also checks normal/expanded status layouts, satnav and air-meter features. It does not inspect the `GOLF` symbol artwork, edit the GFX, or prove runtime compatibility. Never use a public extracted sample in place of the installed game's own file.

## Prepare the radar masks in graphics.ytd

The circular-radar setup requires the `radarmasksm` and `radarmasklg` texture entries in the game's `graphics.ytd` texture dictionary to be prepared with the corresponding mask images from this repository's `assets/` directory. This is a manual installation step; the ASI does not edit game archives.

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

The ASI does not perform this replacement automatically. The runtime method that applies the masks to the gameplay radar is still subject to the research and verification requirements below; preparing the texture dictionary alone does not mean circular clipping is already implemented. The pause-menu map must remain untouched.

## External radar ring alpha-mask texture

The ring alpha-mask texture is expected beside the ASI:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The PNG is optional. When present and valid, it is decoded as a square RGBA8 alpha mask and sampled by the ring pixel shader. Its alpha limits the visibility of the ASI-owned ring geometry in both wave-enabled and static-fill modes. When absent or invalid, the runtime uses an opaque 1x1 fallback so the generated ring geometry can still render without texture masking. The PNG does not replace or modify the user-identified `radarmasksm` / `radarmasklg` mask references in `graphics.ytd`, and it does not clip the original game's map, blips or GPS. The correct standalone GTA V Legacy mechanism that applies the map masks to the live gameplay radar must still be verified. Do not use a black overlay to hide rectangular radar remnants. The final PNG bytes, if supplied, still need visual validation in game.

## Install the prototype

Download the `GTa4StyleRadar-x64` artifact from the latest successful GitHub Actions run. Copy **both** files from the ZIP into the GTA V Legacy game root, beside Script Hook V:

- `GTa4StyleRadar.asi`
- `GTa4StyleRadar.ini`

The build generates `GTa4StyleRadar.ini` from the tracked default template and packages it beside the ASI. The active option is `[Radar] EnableWaveEffect=1`; set it to `0` for a static ring fill. The alpha-mask texture is independent of this setting. A whole-radar `Position` option is not exposed yet because moving the complete radar has not been implemented.

## Build

The native ASI is built with CMake and Visual Studio (MSVC), targeting Windows x64. See docs/SDK_RESEARCH.md, docs/RADAR_RENDERING_MODEL.md and docs/ARCHITECTURE.md.

## Scope and compatibility

- Target: GTA V Legacy for PC, with multi-build support as the compatibility goal.
- First reference executable version: **1.0.3725.0**, reported by the user from the Windows file properties of `GTA5.exe`. This is a reference target, not a claim that its runtime hooks or Scaleform contracts have been verified.
- GTA V Enhanced is not currently a target.
- Intended compatibility target: supported GTA V Legacy builds, including older builds required by Liberty City Preservation Project.
- Compatibility is not yet verified for any gameplay hook or across all Legacy builds. Each executable build requires its own fingerprint and independently validated HUD/Scaleform behavior; unknown or unverified builds must remain fail-safe with gameplay hooks disabled. See [BUILD_COMPATIBILITY.md](docs/BUILD_COMPATIBILITY.md).
- Script Hook V version numbers are not used as an allowlist or compatibility gate. The project attempts the runtime probe whenever the required module and API exports are available; actual compatibility is determined by runtime capability and behavior, not by version labels. Script Hook V is not assumed to expose the internal radar renderer.
- FiveM/Cfx-only APIs are research references, not project dependencies unless independently verified for single-player ASI use.
- Fan-made early-development recreations are visual references only, not official Rockstar assets or proof of the original implementation.

## License

No license has been assigned yet. Do not assume the project is licensed for redistribution.
