# Architecture and implementation constraints

## Current state

The current native module is a bootstrap-only x64 ASI. It does not install game hooks, read game memory, call game natives, or render anything.

The radar research indicates that the eventual mod may need both build-matched game assets and a native ASI helper. Do not force an ASI-only design if the original renderer and Scaleform movie can be preserved more safely through asset adaptation.

## Strict HUD-only scope

The project changes only the radar/minimap displayed in the gameplay HUD. The map presented inside the pause menu (including the map tab alongside graphics settings and other pause-menu sections) is explicitly excluded. Do not patch, replace, hook, or otherwise alter the pause-menu map movie, its assets, layout, blips, or behavior. Research involving minimap_main_map.gfx is historical/contextual only and is not an implementation target for this project. The small HUD radar—and its expanded gameplay-HUD state where applicable—must be traced independently.

See [HUD_RADAR_SCOPE.md](HUD_RADAR_SCOPE.md).

## Required separation

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and special-ability state through verified interfaces or preserve the game's own live Scaleform value updates.
2. **Radar map and clipping** — retain the original game-rendered map, blips, markers, GPS, rotation, zoom, and contextual radar states.
3. **Scaleform presentation** — adapt the existing minimap movie for three live 120-degree ring segments while preserving its other UI functions.
4. **Asset compatibility** — keep modified masks, Scaleform files and layout data isolated by verified game build.
5. **Native runtime helper** — add only runtime features that require a verified single-player ASI interface.

## Scaleform preservation constraints

The public extracted GTA V minimap class shows that the normal status layout contains health, armor, ability, air, and satnav clips. Its setup routine applies the game's green/blue/yellow status colors and reattaches satnav. It also contains special behavior for low health, health damage flashes, ability glow, underwater air, and layout restarts.

A target-build patch must preserve the original game-fed method inputs and these behaviors, changing only the status presentation into the ring. Do not replace the normal setup with the golf layout, and do not assume public sample method signatures are valid for the target build.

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

## Research gates before implementation

- Do not assume the radar is a single replaceable Scaleform movie.
- Do not assume Script Hook V exposes the internal radar renderer.
- Do not assume FiveM/Cfx-only natives are available to single-player ASI plugins.
- Do not hard-code offsets or signatures copied from an unverified game build.
- Do not introduce a permanent hook until its purpose, calling convention, lifetime and safe restoration are understood.
- Do not replace original map behavior with a separately drawn approximation.

## Implemented foundation

- **RingGeometry** — pure C++ calculations for three 120-degree sectors, value/capacity normalization, and per-segment fill sweep. Covered by the `GTa4StyleRadar.RingGeometry` CTest.
- **Scaleform inspector** — read-only Python tool that reports the method signatures and key layout features in ActionScript exported from a target `minimap.gfx`. Covered by Python unit tests.

These foundations are not yet connected to the game, do not install hooks, and do not render the radar.

## Planned modules

Design boundaries for the remaining runtime integration:

- GameState: validated reads of player and ability state, unless the original movie already supplies the required values.
- RadarAssets: mask textures and build-matched minimap Scaleform assets.
- RadarLayout: normal/expanded map geometry, aspect ratio and safe-zone handling.
- RingPresentation: health, armor and ability arcs.
- BuildCompatibility: runtime version detection and build-specific integration data.

The first milestone is a successful x64 build and artifact production. A successful build is not proof that the ASI loads in the game.
