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
