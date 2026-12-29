# GTA V Legacy SDK and rendering research

## Questions that must be answered

1. Which GTA V Legacy game builds are in scope, and how can the runtime build
   be identified reliably?
2. Which supported interface can provide player health, armor, active character,
   and special-ability charge/state?
3. How is the minimap/radar composed in the target Legacy build?
4. Is the map viewport rendered through Scaleform/GFx, native rendering calls,
   or a combination of systems?
5. Can the map viewport be retained while changing its clipping shape and
   adding a ring overlay?
6. Which radar states are used for interiors, vehicles, aircraft, water, and
   scripted missions?

## Public references to evaluate

- Script Hook V: https://www.dev-c.com/gtav/scripthookv/
  - Candidate interface for native/game-state access.
  - Its existence does not establish access to the internal radar renderer.
  - Supported game versions must be checked against the actual installed build.

- FiveM Scaleform documentation:
  https://docs.fivem.net/docs/scripting-manual/using-scaleform/
  - Useful background on Scaleform movie invocation and rendering.
  - FiveM documentation is not proof that the same movie or integration point
    is available to an external ASI in every GTA V Legacy build.

- ScriptHookVDotNet:
  https://github.com/scripthookvdotnet/scripthookvdotnet
  - Secondary reference for the Script Hook V ecosystem, not a selected core
    dependency for this native C++ project.

## Evidence standard

For every proposed integration point, record:

- the exact source or observed behavior;
- the game build tested;
- the relevant interface, signature, or native identifier;
- calling convention and parameter/return types where applicable;
- known limitations and failure behavior;
- whether the finding is documented, experimentally verified, or still a hypothesis.

Do not turn a hypothesis into a hard-coded implementation detail.

## Current conclusion

The project has not yet established a verified way to replace or reshape the
original radar while preserving its full behavior. That is the primary
technical research task after the bootstrap build.


## Findings from the first public-source pass (29 December 2026)

### HUD and Scaleform interfaces

- The Script Hook V .NET HUD API exposes operations such as showing/hiding the
  radar, reading/writing radar zoom, and locking/unlocking radar direction or
  position. These are useful controls, but they do not expose a documented
  operation for changing the radar's clipping shape or replacing its renderer.
  Reference: https://nitanmarcel.github.io/scripthookvdotnet/scripting_v3/GTA.UI.Hud.html
- The FiveM Scaleform guide confirms that GTA V uses Scaleform GFx for GUI
  content and documents the general movie-call workflow. It does not identify
  the exact Legacy radar movie contract or prove that replacing that movie is
  sufficient to preserve every native radar state.
  Reference: https://docs.fivem.net/docs/scripting-manual/using-scaleform/
- The Script Hook V .NET Scaleform wrapper demonstrates the general movie
  request/render API, but it is a managed wrapper and not proof of a stable
  native ASI hook into the original radar.
  Reference: https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Scaleform.cs

### Minimap assets and renderer clues

- Public community documentation describes the minimap as using map tiles,
  textures, metadata, and geometry assets. This suggests that map artwork,
  map composition, and HUD presentation must be investigated as separate layers.
  Reference: https://fam-tools.com/guides/fivem-map-tiles-and-radar-textures
- A public community project describes the minimap and pause map as tiled map
  content. This is useful background only; it is not an authoritative description
  of all Legacy renderer internals.
  Reference: https://github.com/alexlicuriceanu/extra-map-tiles
- FiveM-specific Scaleform overlays and APIs cannot be assumed to be available
  to a single-player external ASI. Treat them as architectural clues, not a
  dependency or implementation route.

### Decision

Do not replace the radar with a standalone drawn map. The next research target
is to establish whether Legacy exposes a safe way to retain the game's own map
render target and change only its viewport/mask, while drawing the three
status arcs as a separate overlay. The public material reviewed so far does
not prove that such a hook is available through Script Hook V alone.
