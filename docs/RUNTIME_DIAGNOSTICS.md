# Runtime diagnostics

## Startup behavior

On process attach, the ASI starts a one-shot worker and immediately returns from DllMain. The worker runs after the loader lock is released. It performs read-only diagnostics only:

- reads the loaded main executable's PE fingerprint;
- checks the optional ASI-relative `radardisc/radardisc.png` path;
- appends the results to `GTa4StyleRadar.log` beside the ASI.

No game memory is patched. No Scaleform objects are changed. No hooks are installed. No third-party byte signatures are scanned. Failure to create the worker, read the PE headers, resolve the optional asset, or write the log must not terminate the game.

## Evidence policy

The previous diagnostic byte patterns were attributed to FusionFix research. FusionFix targets GTA IV, not GTA V. Those patterns are therefore not accepted as GTA V Legacy evidence and have been removed from runtime diagnostics. They must not be used to identify, select, or hook GTA V code.

Future GTA V Legacy signatures must be derived independently from appropriately licensed, verifiable material and validated against the exact target executable. A signature is not approved merely because it matches: its function purpose, call sites, ABI, thread constraints, lifetime, and gameplay-HUD-only effect must all be established first.

## Multi-build use

The PE machine, timestamp, and image size are diagnostic identity fields only. They do not prove compatibility. Each supported GTA V Legacy build requires independent runtime validation and in-game verification.

## Current status

Diagnostics remain read-only. Circular clipping, map/blip/GPS integration, original Scaleform element suppression, live meter acquisition, and ring rendering are not installed.
