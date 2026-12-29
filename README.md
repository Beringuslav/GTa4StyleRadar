# GTa4StyleRadar

An experimental ASI plugin project for Grand Theft Auto V Legacy (PC).

## Goal

Develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — green
- Armor — blue
- Special ability — yellow

The radar must retain the game's map, blips, markers, GPS routes, rotation, zoom, driving/flight/swimming behavior, and terrain presentation. The three status segments must reflect actual in-game values, not decorative approximations.

## Status

This repository is at the research and bootstrap stage. No radar replacement, game-memory access, rendering hook, or compatibility claim is implemented yet. The first implementation milestone is a minimal x64 ASI build and a verified loading test; rendering and game-state integration will follow only after the relevant interfaces have been established.

## Build

The project is intended to build with CMake and Visual Studio 2022 (MSVC), targeting Windows x64. See `docs/SDK_RESEARCH.md` and `docs/ARCHITECTURE.md` before treating any proposed integration point as verified.

## Scope and compatibility

- Target: GTA V Legacy for PC.
- GTA V Enhanced is not currently a target.
- Compatibility across game builds must be tested; no universal build compatibility is claimed.
- Script Hook V may be evaluated for native/game-state access, but it is not assumed to provide a supported way to replace the original radar renderer.
- Fan-made early-development recreations are visual references only, not official Rockstar assets or proof of the original implementation.

## License

No license has been assigned yet. Do not assume the project is licensed for redistribution.