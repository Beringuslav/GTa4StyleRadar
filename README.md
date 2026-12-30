# GTa4StyleRadar

A GTA V Legacy PC mod project to develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

## Goal

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — use the current colour of the original in-game health indicator, including its low-health warning colour.
- Armor — use the original in-game armor indicator colour.
- Special ability — use the original in-game ability indicator colour while the character is on the surface.
- Air/oxygen — occupies that same third segment while the character is underwater; when the character surfaces, the original special-ability presentation returns. The air value and transition must follow the game's own live meter/update behavior, including Lung Capacity effects; do not estimate it from a fixed maximum time.

These colours must be read from the game's current HUD presentation; do not hardcode RGB/HEX values. The radar must retain the game's original map, blips, markers, GPS routes, rotation, zoom, perspective, interior floor plans, and vehicle/flight/swimming behavior. The three status segments must reflect actual in-game values, not decorative approximations. The third segment is contextual: Health + Armor + Special Ability on the surface, and Health + Armor + Air/Oxygen underwater. It is never a fourth segment. Ring thickness is a separate geometry parameter and must be measured against the GTA IV reference before choosing its final value; no unverified pixel value is hardcoded.

**Strict scope:** modify only the gameplay HUD radar/minimap. Maps shown inside the pause menu (including the map tab beside graphics settings and other pause-menu sections) are explicitly out of scope and must remain untouched. See [HUD_RADAR_SCOPE.md](docs/HUD_RADAR_SCOPE.md).

## Status

The x64 ASI records the main executable's PE identity, GTA V file version, Script Hook V file version, and optional external `radardisc/radardisc.png` asset in `GTa4StyleRadar.log`. Game and Script Hook V version numbers are diagnostic metadata only: no version-pair allowlist blocks initialization or the Scaleform probe. If `ScriptHookV.dll` is already loaded, the ASI checks for the required Script Hook V script/native exports and calls the SDK registration function during `DLL_PROCESS_ATTACH`, following the SDK sample. If the module is not present yet, a worker waits up to 30 seconds and retries outside the loader lock. The log separately records when the registration call returns and when the registered script callback actually enters. Once the callback is available, it attempts to request the original `minimap` Scaleform on any version combination and checks whether the handle reports as loaded. Missing modules, exports, or runtime functionality are reported as capability failures rather than version rejections. By default, no Scaleform meter methods are called. An explicit one-time visibility diagnostic can be enabled in `GTa4StyleRadar.ini`; it calls the original health/armor hide and restore methods only while the gameplay radar is active, and is disabled by default. The returned handle's identity as the active game-owned HUD movie remains unverified until the visual test is observed in game. See [docs/IN_GAME_PROBE_TEST.md](docs/IN_GAME_PROBE_TEST.md) for the in-game verification procedure.

The repository also includes pure C++ ring geometry, GPS polyline clipping geometry, runtime-mask polygon geometry, PE build identity parsing, a generic bounded wildcard pattern-scanning helper, a pause-map-safe circular-mask policy model, a D3D11.1 context-state guard tested on WARP, and an off-screen D3D11 ring renderer tested on WARP. These components are covered by automated tests but are not yet connected to the game's radar renderer. The pattern-scanning helper is a standalone utility; it is not currently used by runtime diagnostics or by a game hook.

**Original-meter-first rule:** health, armor, special ability and underwater air must continue to use GTA V's original minimap Scaleform update and rendering mechanisms wherever possible. The game must remain the source of their live values, capacities, transitions, warning states, colours and timing. Do not replace these with a custom D3D meter renderer merely because a geometry test works. A custom presentation is only a fallback if a specific limitation of the original Scaleform path is verified and documented. The ASI must not edit, patch, replace, or ship a modified `minimap.gfx`; preserve the original map renderer and all unrelated Scaleform behavior.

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

## External radar ring texture

The optional ring texture is distributed beside the ASI:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    └── radardisc.png
```

The PNG is a separate visual ring overlay with a transparent background. It does not replace or modify the user-identified `radarmasksm` / `radarmasklg` mask references in `graphics.ytd`, and it does not perform map, blip or GPS clipping. The circular mask references are the starting point for the map shape; the correct standalone GTA V Legacy mechanism that applies them to the live gameplay radar must still be verified. Do not use a black overlay to hide rectangular radar remnants. If the optional ring file is absent, the ASI records the missing asset and must leave the game running safely. The repository does not contain a placeholder image; the actual PNG bytes must be supplied and validated before distribution.

### Optional original Scaleform visibility diagnostic

`GTa4StyleRadar.ini.example` contains the optional setting. Copy it beside the ASI as `GTa4StyleRadar.ini` and keep `EnableVisibilityTest=0` for normal operation. When explicitly set to `1`, the ASI attempts the diagnostic on any GTA V Legacy / Script Hook V version combination for which the required runtime API is available. It waits for a visible gameplay radar, calls the original `HIDE_HEALTH_ARMOUR` method for up to 60 frames, and then calls `SHOW_HEALTH_ARMOUR` to restore it. It skips the test while the pause menu is active or the radar is hidden/not rendering. This one-time test changes visibility briefly but does not write meter values or draw a replacement ring. Set the option back to `0` after the test.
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
