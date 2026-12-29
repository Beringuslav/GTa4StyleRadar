# Runtime diagnostics

## Startup behavior

On process attach, the ASI starts a one-shot worker and immediately returns from DllMain. The worker runs after the loader lock is released. It performs read-only diagnostics only:

- reads the loaded main executable's PE fingerprint;
- reads the bounded .text section;
- scans two public FusionFix minimap mid-function anchors;
- checks the optional ASI-relative radardisc/radardisc.png path and appends the results to GTa4StyleRadar.log beside the ASI.

No game memory is patched. No Scaleform objects are changed. No hooks are installed. Failure to create the worker, read the PE headers, read the .text section or write the log must not terminate the game.

## Diagnostic anchors

The two patterns are research anchors from a public FusionFix source file:

- a mid-function location inside UpdateIndividualBlip;
- a location inside IsAreaBlipOutsideMapBounds.

They are used only to report match counts and offsets. Even a unique match is not permission to hook it. The blip anchor is not a function entry. Neither pattern is assumed to match every GTA V Legacy build.

## Multi-build use

The log's PE timestamp, image size and anchor match counts can help identify which executable build profile is needed. The user's target remains all GTA V Legacy builds, including older builds required by Liberty City Preservation Project. Each supported build still needs its own validated signatures and in-game verification.

## Current status

This is the first runtime code path in the ASI beyond the bootstrap. It is diagnostics only. Circular clipping, mask replacement, blip/GPS hooks and HUD overlay rendering are still not installed.
