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
- radardisc_texture=loaded / disabled_missing_or_invalid — PNG decode and alpha-mask validation.

If the image is missing or invalid, the D3D11 ring renderer does not initialize and no unmasked ring is drawn. The entire ASI-owned ring overlay is disabled; the game process continues and the original radar remains untouched.

## Script thread and Present callback

The Script Hook V script thread reads health, maximum health, armor, maximum armor, the underwater-swimming context, and candidate HUD palette colours. It does not read underwater breath seconds or a native special-ability percentage. The third-segment input is intentionally initialized to zero on the script thread; the Present callback attempts to replace it with a read-only sample of the original rendered ability/air fill. The gameplay visibility predicate checks that the pause menu is closed, the radar is not hidden, and minimap rendering is enabled. This predicate remains provisional for frontend transitions and expanded-radar states.

The script thread requests the `minimap` Scaleform movie and submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` while gameplay radar is active. It deliberately leaves `ABILITY_BAR_MC` and `AIR_BAR_MC` visible because those clips currently provide the only implemented read-only source for the live contextual third-meter fill. It does not call `HIDE_AIR_BAR()` or `SET_ABILITY_BAR_VISIBLE(false)`; doing so would remove the pixels the current sampler needs. A successful Scaleform BEGIN only confirms that the native accepted the request, not that the handle controls the active game-owned HUD movie or that the artwork was visually hidden.

The Present callback obtains the D3D11 device/context/backbuffer and asynchronously reads a square crop centered on the estimated small-gameplay minimap bounds. On land it searches the yellow ability fill; underwater it searches both light-blue air and the red low-air warning fill. It accepts a horizontal run only after stable repeated samples and draws the ASI-owned status ring. The sample is diagnostic: the exact Scaleform clip bounds and the absence of map-colour collisions have not been verified in game. The callback does not call game natives. The ring renderer uses the white RGB field as an independent fill mask while preserving the disc artwork's original alpha multiplied by tint opacity. `EnableWaveEffect` controls only the fill-edge animation; it does not disable masking or change the authored disc alpha.

The callback is a frame-level overlay path, not a hook into the original radar renderer. It cannot reposition or clip the original map tiles, blips, off-screen indicators, or GPS route. Its invocation is logged separately from registration, but callback ordering, gameplay-only timing, coordinate alignment, and visual output remain unverified in game.

## Current log fields

The worker records the main executable's PE identity, game and Script Hook V file versions, required export-resolution status, script registration status, script callback entry status, the optional Present callback registration request, and the radar texture path/decode status. The fields are deliberately separate: `present_callback_registration_requested=1` means the SDK registration function was called; `present_callback_invoked=1` is written later by the script thread after the callback function has actually run. Callback invocation still does not prove that the supplied pointer was a valid game swap chain or that the renderer produced a correct image. When a valid underwater sample is first observed, the script thread records the underwater context separately from the third-meter fill; it does not infer a normalized air percentage from seconds.

The legacy function/file names RegisterScaleformProbe and scaleform_runtime_probe.cpp are retained in the source tree. The current runtime requests the minimap movie and queues only the health/armour visibility setter. The earlier HIDE_HEALTH_ARMOUR / SHOW_HEALTH_ARMOUR diagnostic was inconclusive and must not be repeated. Ability and air visibility remain unsuppressed pending a live-value acquisition path that does not depend on sampling their rendered clips.

## Failure behavior

Failure to create the worker, read the PE headers, resolve the optional asset, decode the PNG, resolve Script Hook V exports, register the optional callback, create D3D11 resources, or write the log must not terminate the game. Missing capabilities disable only the dependent overlay path. The original HUD and pause-menu map must remain untouched.

No game memory is patched. No external mod byte patterns, symbols, offsets, or implementation details are included in runtime diagnostics. Any future game-specific signature must be independently derived and validated against the exact target executable, with permission and provenance established for every source used.

## Multi-build use

The PE machine, timestamp, image size, and file-version fields are diagnostic identity fields only. They do not prove compatibility. The project's compatibility policy is capability-based runtime detection rather than a hardcoded version-pair gate. Each supported GTA V Legacy build still requires independent in-game verification of the actual Script Hook V API behavior and the relevant HUD states.

## Current status

The ring renderer has a runtime alpha-mask path, and WARP tests exercise the shader mask with both animated and static fill geometry. The asynchronous pixel sampler rejects isolated one-column colour noise, but its square crop is derived from the estimated small-radar mask bounds and uses a nominal 142-pixel reference scale for the 43%-width run heuristic. It is not a verified exact Scaleform clip rectangle and may match unrelated map/HUD pixels; the third-meter value remains diagnostic until the correct clip transform and colour uniqueness are verified against the target game. Health/armour visibility is submitted through the original Scaleform setter; visual effect is not yet verified. Ability and air clips remain visible so their original live fill can be sampled. Original map/blip/GPS clipping, whole-radar positioning, complete original meter suppression, and continuous special-ability acquisition are not implemented. Do not prepare a final game-test package until these integration gates are resolved.
