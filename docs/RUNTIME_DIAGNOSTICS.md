# Runtime diagnostics

## Startup behavior

On process attach, the ASI starts a one-shot worker and immediately returns from DllMain. The worker runs after the loader lock is released. It performs read-only diagnostics only:

- reads the loaded main executable's PE fingerprint;
- reads the bounded .text section;
- scans two research-only radar code anchors;
- checks the optional ASI-relative radardisc/radardisc.png path and appends the results to GTa4StyleRadar.log beside the ASI.

No game memory is patched. No Scaleform objects are changed. No hooks are installed. Failure to create the worker, read the PE headers, read the .text section or write the log must not terminate the game.

## Diagnostic anchors

The two byte patterns are research anchors derived from a separately maintained public GTA V modding project. They are used only to report match counts and offsets. They are not function-entry signatures, not approved hook signatures, and not assumed to match every GTA V Legacy build.

Even a unique match is not permission to hook it. A match must be independently understood against the exact target executable, including surrounding disassembly, call sites, ABI, thread constraints and pause-map isolation.

## Multi-build use

The log's PE timestamp, image size and anchor match counts can help identify which executable build profile is needed. The user's target remains GTA V Legacy across the supported builds they require. Each supported build still needs its own validated signatures and in-game verification.

## Current status

This is the first runtime code path in the ASI beyond the bootstrap. It is diagnostics only. Circular clipping, mask integration, blip/GPS hooks and HUD overlay rendering are still not installed.
