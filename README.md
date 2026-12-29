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

The repository is at the research and integration-preparation stage. The x64 ASI bootstrap builds successfully and includes a pure ring-geometry module for three equal 120-degree segments, with automated tests for segment layout and value normalization. A read-only inspector is also available for ActionScript exported from the target build's minimap.gfx. Neither component is connected to the game's runtime yet: no radar replacement, game-state hook, rendering hook, or in-game compatibility is implemented.

The technical research now indicates that the radar is composed of distinct layers: the game renderer draws map content and blips, while the minimap Scaleform movie draws several HUD elements around it. The eventual implementation may therefore require a combination of build-matched game assets and a native ASI helper. We will not force an ASI-only design if that would compromise the original radar.

## Inspect a target minimap Scaleform

The repository includes a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`.

1. Export `minimap.gfx` from the exact GTA V Legacy build with OpenIV or CodeWalker.
2. Open that file in JPEXS Free Flash Decompiler and export the ActionScript for `com.rockstargames.gtav.minimap.MINIMAP`.
3. Run:

```powershell
python tools/inspect_minimap_scaleform.py path\\to\\MINIMAP.as
```

The report lists the actual method signatures found in that file and checks for the normal status layouts, satnav attachment and air-meter method. It does not edit the GFX or prove runtime compatibility. Never use a public extracted sample in place of the installed game's own file.

## Audit the target frontend.xml

A read-only inspector inventories the gameplay HUD radar and pause-menu map entries separately. Export `frontend.xml` from the exact installed GTA V Legacy build, then run:

```powershell
python tools/inspect_frontend_minimap.py path\\to\\frontend.xml
```

The report classifies `minimap` / `minimap_mask` / `minimap_blur` as the small gameplay HUD, the `bigmap` group as the expanded gameplay HUD, and `pausemap` / `pausemap_mask` as pause-menu-only entries. It is read-only and never edits the file. See [FRONTEND_RADAR_COMPONENTS.md](docs/FRONTEND_RADAR_COMPONENTS.md).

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
