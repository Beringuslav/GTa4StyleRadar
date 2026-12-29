# Architecture and implementation constraints

## Current state

The current native module is a bootstrap-only x64 ASI. It does not install hooks,
read game memory, call game natives, or render anything.

## Required separation

The implementation should keep these concerns separate:

1. **Game-state acquisition** — obtain health, armor, protagonist identity, and
   special-ability state through verified interfaces.
2. **Radar rendering integration** — identify the actual radar/minimap rendering
   path and determine whether its existing presentation can be extended safely.
3. **Circular presentation** — render a circular map viewport and three live
   perimeter segments without replacing unrelated HUD components.
4. **Compatibility layer** — isolate build-sensitive addresses, signatures, and
   structures from stable logic.

## Non-negotiable behavior

- Change only the radar/minimap presentation.
- Preserve map content, blips, markers, GPS routes, rotation, zoom, perspective,
  and vehicle/aircraft/swimming behavior.
- Display health, armor, and special-ability values from live game state.
- Allocate exactly one third of the ring (120 degrees) to each status segment.
- Keep the rest of the GTA V HUD and game mechanics unchanged.

## Research gates before implementation

No rendering hook or memory address should be added until its purpose and
compatibility have been established. In particular:

- Do not assume the radar is a replaceable Scaleform movie.
- Do not assume Script Hook V exposes the original radar renderer.
- Do not hard-code offsets or signatures copied from an unverified game build.
- Do not introduce a permanent hook until its original instructions, calling
  convention, lifetime, and safe restoration have been understood.

## Planned modules

The following are design boundaries, not implemented modules yet:

- GameState: validated reads of player and ability state.
- RadarBackend: verified integration with the existing radar/map renderer.
- RingOverlay: health, armor, and special-ability arc drawing.
- BuildCompatibility: version detection and build-specific integration data.

The first milestone is only a successful x64 build and artifact production.
A successful build is not proof that the ASI loads in the game.
