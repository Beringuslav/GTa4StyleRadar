# Runtime diagnostics

## Startup and registration

The ASI's DllMain performs only minimal module bookkeeping and starts the diagnostics worker. It does not resolve Script Hook V exports, register the script thread, register the Present callback, decode image assets, or create D3D11 resources while the loader lock is held.

The worker waits briefly for ScriptHookV.dll, resolves the six required x64 SDK exports (scriptWait, scriptRegister, scriptUnregister, nativeInit, nativePush64, and nativeCall), and resolves the Present callback registration pair as optional capabilities. If the required exports are unavailable, no script thread is registered. If the optional callback pair is unavailable, the script thread may still run but the D3D11 overlay remains inactive.

Registration is deferred until the worker is running outside DllMain. Because scriptRegister returns void, scripthookv_script_register_call_completed=1 means only that the registration call returned. scripthookv_script_main=entered is the separate confirmation that Script Hook V invoked the script callback.

Game and Script Hook V file versions are diagnostic metadata, not an allowlist. The runtime attempts capability resolution and registration without rejecting an unfamiliar version string. This does not guarantee that every game/runtime combination is compatible; missing exports or failed runtime behavior must leave the dependent feature inactive.

## Radar alpha-mask asset

The worker resolves the ASI-relative radardisc/radardisc.png path and decodes the PNG through Windows Imaging Component before enabling the script thread. The loader accepts only a bounded square PNG with RGBA8 output and both fully transparent and visible pixels. The decoded alpha is retained for D3D11 texture creation.

The log distinguishes:
- radardisc_asset=found / missing_or_unreadable — filesystem path resolution;
- radardisc_texture=loaded / invalid_or_unsupported / missing — PNG decode and alpha-mask validation.

If the image is missing or invalid, the D3D11 ring renderer does not initialize and no unmasked ring is drawn. This is a fail-closed visual fallback; the game process continues.

## Script thread and Present callback

The Script Hook V script thread samples health, armor, HUD palette colours, and underwater breath time using native calls. Its current gameplay visibility predicate checks that the pause menu is closed, the radar is not hidden, and minimap rendering is enabled. This predicate is provisional; it is not yet a complete classifier for every frontend, expanded-radar, interior, or pause-map state.

The script thread publishes a snapshot for the optional Present callback. The callback receives the swap-chain pointer, obtains the D3D11 device/context/backbuffer, and attempts to draw the ASI-owned status ring. It does not call game natives. The ring renderer samples the radardisc.png alpha channel in its pixel shader. That mask is applied identically when EnableWaveEffect=1 and when EnableWaveEffect=0; the INI setting changes only the fill geometry animation. While the ped is swimming underwater, the third segment uses GET_PLAYER_UNDERWATER_TIME_REMAINING normalized against the maximum observed above-water sample for that ped. On land, the special-ability segment remains empty; the original Scaleform air clip is not suppressed.

The callback is a frame-level overlay path, not a hook into the original radar renderer. It cannot reposition or clip the original map tiles, blips, off-screen indicators, or GPS route. The callback's invocation can now be distinguished from the registration request in the log; its ordering, gameplay-only timing, and visual output remain unverified in game.

## Current log fields

The worker records the main executable's PE identity, game and Script Hook V file versions, required export-resolution status, script registration status, script callback entry status, the optional Present callback registration request, and the radar texture path/decode status. The fields are deliberately separate: `present_callback_registration_requested=1` means the SDK registration function was called; `present_callback_invoked=1` is written later by the script thread after the callback function has actually run. Callback invocation still does not prove that the supplied pointer was a valid game swap chain or that the renderer produced a correct image. When a valid underwater sample is first observed, the script thread adds `underwater_air_meter=active` with the native source and maximum-observed-surface-sample capacity method.

The legacy function/file names RegisterScaleformProbe and scaleform_runtime_probe.cpp are retained in the source tree, but the current runtime path does not request the minimap Scaleform movie and does not call HIDE_HEALTH_ARMOUR, SHOW_HEALTH_ARMOUR, or other meter-visibility methods. The earlier opt-in HIDE/SHOW experiment is not part of the current workflow and must not be repeated.

## Failure behavior

Failure to create the worker, read the PE headers, resolve the optional asset, decode the PNG, resolve Script Hook V exports, register the optional callback, create D3D11 resources, or write the log must not terminate the game. Missing capabilities disable only the dependent overlay path. The original HUD and pause-menu map must remain untouched.

No game memory is patched. No external mod byte patterns, symbols, offsets, or implementation details are included in runtime diagnostics. Any future game-specific signature must be independently derived and validated against the exact target executable, with permission and provenance established for every source used.

## Multi-build use

The PE machine, timestamp, image size, and file-version fields are diagnostic identity fields only. They do not prove compatibility. The project's compatibility policy is capability-based runtime detection rather than a hardcoded version-pair gate. Each supported GTA V Legacy build still requires independent in-game verification of the actual Script Hook V API behavior and the relevant HUD states.

## Current status

The ring renderer now has a runtime alpha-mask path, and WARP tests exercise the shader mask with both animated and static fill geometry. The Script Hook V sampler now has an underwater-air source based on GET_PLAYER_UNDERWATER_TIME_REMAINING and a cached surface capacity sample; its in-game behavior is not yet verified. The optional Present callback and visual ring also remain unverified in game. Original map/blip/GPS clipping, whole-radar positioning, original Scaleform element suppression, and a verified special-ability percentage are not implemented. Do not prepare a game-test package until the whole-radar integration and meter-source gates are resolved.
