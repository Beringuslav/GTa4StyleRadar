# GTa4StyleRadar

A GTA V Legacy PC mod project to develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

## Goal

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — green
- Armor — blue
- Special ability — yellow

The radar must retain the game's original map, blips, markers, GPS routes, rotation, zoom, perspective, interior floor plans, and vehicle/flight/swimming behavior. The three status segments must reflect actual in-game values, not decorative approximations.

**Strict scope:** modify only the gameplay HUD radar/minimap. Maps shown inside the pause menu (including the map tab beside graphics settings and other pause-menu sections) are explicitly out of scope and must remain untouched. See [HUD_RADAR_SCOPE.md](docs/HUD_RADAR_SCOPE.md).

## Status

The repository is at the research and integration-preparation stage. The x64 ASI bootstrap builds successfully and includes pure C++ ring and circular-clipping geometry with automated tests. No runtime hooks, game-state reads, visibility controls, or in-game rendering are implemented yet.

**Runtime-only presentation rule:** the ASI must not edit, patch, replace, or ship a modified `minimap.gfx`. It must leave the game's original Scaleform movie intact and hide only the specific original HUD elements that the new presentation replaces, using a verified runtime-only method. The original map renderer and its data paths must remain active for map tiles, blips, markers, GPS, rotation, zoom, interiors, and contextual radar behavior. The exact safe way to hide individual movie elements is still a research gate; do not claim it is solved until verified on the target build.

## Inspect a target minimap Scaleform

The repository includes a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`. This is analysis only: the project does not modify or replace that file.

1. Export `minimap.gfx` from the exact GTA V Legacy build with OpenIV or CodeWalker.
2. Open that file in JPEXS Free Flash Decompiler and export the ActionScript for `com.rockstargames.gtav.minimap.MINIMAP`.
3. Run:

```powershell
python tools/inspect_minimap_scaleform.py path\\to\\MINIMAP.as
```

The report lists the actual method signatures found in that file and checks for the normal status layouts, satnav attachment and air-meter method. It does not edit the GFX or prove runtime compatibility. Never use a public extracted sample in place of the installed game's own file.

## Build

The native bootstrap is intended to build with CMake and Visual Studio 2022 (MSVC), targeting Windows x64. See docs/SDK_RESEARCH.md, docs/RADAR_RENDERING_MODEL.md and docs/ARCHITECTURE.md.

## Scope and compatibility

- Target: GTA V Legacy for PC.
- GTA V Enhanced is not currently a target.
- Compatibility across game builds must be tested; no universal build compatibility is claimed.
- Script Hook V may be evaluated for native/game-state access, but it is not assumed to expose the internal radar renderer.
- FiveM/Cfx-only APIs are research references, not project dependencies unless independently verified for single-player ASI use.
- Fan-made early-development recreations are visual references only, not official Rockstar assets or proof of the original implementation.

## License

No license has been assigned yet. Do not assume the project is licensed for redistribution.
