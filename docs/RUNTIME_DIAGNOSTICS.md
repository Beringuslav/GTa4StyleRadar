# Runtime diagnostics

## Startup behavior

On process attach, the ASI first checks whether `ScriptHookV.dll` is already loaded. If so, it attempts the standard Script Hook V SDK registration call during `DLL_PROCESS_ATTACH`, matching the SDK NativeTrainer sample. It then starts a one-shot diagnostics worker and returns from DllMain. The worker runs after the loader lock is released. If Script Hook V was not present during process attach, the worker waits up to 30 seconds for the module and retries registration. The resolver uses the Script Hook V x64 SDK entry points' MSVC-decorated export names. The script callback logs `scripthookv_script_main=entered` when Script Hook V actually invokes it. It performs no native calls until the main executable and Script Hook V file versions match one of the explicitly approved combinations:

- GTA V Legacy `1.0.3725.0` + Script Hook V `1.0.1158.13`;
- GTA V Legacy `1.0.3889.0` + Script Hook V `1.0.1158.13`.

Because `scriptRegister` returns `void`, `scripthookv_script_register_call_completed=1` means only that the registration call returned; `scripthookv_script_main=entered` is the separate runtime confirmation. On an approved pair, the callback requests the original `minimap` Scaleform movie and checks whether the returned handle reports as loaded. This does not yet prove that the handle is the active game-owned HUD movie. That identity requires the opt-in visual visibility test in a real game session.

The worker also reads the loaded main executable PE fingerprint, checks the optional ASI-relative `radardisc/radardisc.png` path, and appends the results to `GTa4StyleRadar.log` beside the ASI.

No game memory is patched and no gameplay hooks are installed. By default, no Scaleform meter methods are called and the HUD is unchanged. If explicitly enabled in `GTa4StyleRadar.ini`, the one-time visibility diagnostic calls the original health/armor hide and restore methods only while the gameplay radar is active; it does not write meter values or render a replacement ring.

Failure to create the worker, read the PE headers, resolve the optional asset, resolve Script Hook V exports, or write the log must not terminate the game. Unknown game/Script Hook V pairs remain inert.

## Evidence policy

No external mod byte patterns, symbols, offsets, or implementation details are included in runtime diagnostics. Any future game-specific signature must be independently derived and validated against the exact target executable, with permission and provenance established for every source used.

A signature is not approved merely because it matches: its function purpose, call sites, ABI, thread constraints, lifetime, and gameplay-HUD-only effect must all be established first.

## Multi-build use

The PE machine, timestamp, and image size are diagnostic identity fields only. They do not prove compatibility. Each supported GTA V Legacy build requires independent runtime validation and in-game verification.

## Current status

The Script Hook V API resolver and Scaleform load probe are implemented, but the active identity of the returned `minimap` handle remains unverified until the opt-in visibility diagnostic is observed in the target game. Circular clipping, map/blip/GPS integration, original Scaleform element suppression as a production feature, live meter acquisition, and ring rendering are not installed.
