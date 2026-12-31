# Runtime diagnostics

## Startup and registration

The ASI's `DllMain` performs only minimal module bookkeeping and starts the diagnostics worker. It does not resolve Script Hook V exports, register the script thread, register the Present callback, decode image assets, or create D3D11 resources while the loader lock is held.

The worker waits briefly for `ScriptHookV.dll`, resolves the six required x64 SDK exports (`scriptWait`, `scriptRegister`, `scriptUnregister`, `nativeInit`, `nativePush64`, and `nativeCall`), and resolves the Present callback registration pair as optional capabilities. If the required exports are unavailable, no script thread is registered. If the optional callback pair is unavailable, the script thread may still run but the D3D11 callback is not registered.

Registration is deferred until the worker is running outside `DllMain`. Because `scriptRegister` returns void, `scripthookv_script_register_call_completed=1` means only that the registration call returned. `scripthookv_script_main=entered` is the separate confirmation that Script Hook V invoked the script callback.

Game and Script Hook V file versions are diagnostic metadata, not an allowlist. The runtime attempts capability resolution and registration without rejecting an unfamiliar version string. This does not guarantee that every game/runtime combination is compatible; missing exports or failed runtime behavior must leave the dependent feature inactive.

## Radar alpha-mask asset

The worker resolves the ASI-relative `radardisc/radardisc.png` path and decodes the PNG through Windows Imaging Component before publishing it to the overlay renderer. The loader accepts only a bounded square PNG with RGBA8 output and both fully transparent and visible pixels. The decoded alpha is retained for D3D11 texture creation.

At asset publication, the runtime also measures the center-connected white meter-field radius from the decoded image. The measured ratio is used by the ring geometry instead of a fixed assumed PNG size or hard-coded field-radius ratio. A valid measurement only establishes that the supplied artwork can be interpreted by the current shader; it does not establish correct alignment with the game's actual radar or visual parity with the original HUD.

The log distinguishes:
- `radardisc_asset=found` / `missing_or_unreadable` — filesystem path resolution;
- `radardisc_texture=loaded` / `disabled_missing_or_invalid` — PNG decode and alpha-mask validation.

If the image is missing or invalid, the ASI-owned ring renderer does not initialize. The original radar remains untouched.

## Script thread and diagnostic sampling

The Script Hook V script thread samples:
- player health and maximum health;
- player armour and maximum armour;
- underwater context through `IS_PED_SWIMMING_UNDER_WATER`;
- remaining underwater time through `GET_PLAYER_UNDERWATER_TIME_REMAINING`;
- HUD palette colours through `GET_HUD_COLOUR`;
- special-ability meter data through a read-only, build-sensitive internal structure reader while on land.

The special-ability reader reports its selected layout and a detailed `ability_reader_status`. Its signatures and accessor calls are build-sensitive. The calls are protected by narrow Windows structured-exception boundaries; a fault is reported rather than allowed to terminate the reader loop. This is fault containment, not proof that a signature or calling convention is valid for every executable build.

The current underwater prototype records the first valid remaining-time sample of a dive as its baseline and normalizes subsequent samples against it. That is a per-dive estimate, not a verified target-HUD percentage or a verified maximum breath capacity. It must not be described as exact original oxygen-meter data.

The script thread also checks pause-menu state, radar-hidden state and minimap-rendering state. These checks are provisional and do not constitute a complete classifier for every frontend, expanded-radar, interior or pause-map state.

## Fail-closed gameplay overlay

The current source deliberately defines `kGameplayOverlayEnabled=false` in `src/scaleform_runtime_probe.cpp`. This is a safety gate retained after the earlier in-game regression in which the map and original meters disappeared while the replacement artwork was visibly incorrect.

Consequences of this gate:
- the sampler and diagnostic logging can run;
- the gameplay overlay visibility state is always published as false;
- the Present callback may be registered and invoked, but it does not draw the ring;
- no original health, armour, ability or air HUD element is hidden;
- the runtime does not request the `minimap` Scaleform movie while this gate is false;
- no Scaleform visibility method is submitted while this gate is false.

Do not remove or bypass this gate merely because a build, unit test, shader test, callback registration or diagnostic sample succeeds. Re-enable it only after the actual original-map clipping path, meter data sources, full replacement rendering, original HUD suppression and visual behavior have been independently validated. Original horizontal bars must remain visible until the replacement is genuinely ready; they are not an acceptable final result.

## Present callback and rendering boundary

When registered, the Present callback records that it was invoked. It requires a fresh published state, a visible gameplay state and valid disc artwork before it proceeds to swap-chain and D3D11 rendering. With the current fail-closed gate, the visible-state condition is false and the callback returns without drawing.

The dormant renderer is an ASI-owned D3D11 overlay. It does not hook the game's original radar renderer and does not clip the original map tiles, blips, labels, off-screen indicators or GPS route. Its current coordinate estimate is based on the supplied small-radar mask layout; expanded-radar positioning and verified alignment with the original game map are not implemented. Geometry and shader tests do not establish in-game visual correctness.

## Scaleform boundary

The runtime contains code for requesting the `minimap` Scaleform movie and submitting selective meter-visibility methods, but those operations are inside the disabled gameplay-overlay gate. They are therefore dormant in the current configuration.

The user-supplied modified `MINIMAP.as` establishes that `CONTENT.setMask(TIMELINE.mapMask)` is called during initialization. It does not prove that every separately attached HUD clip, blip, label, satnav element or other display path is a descendant of `CONTENT` or is clipped by that mask. Nor does a successfully requested and loaded Scaleform handle prove that it is the active game-owned HUD movie.

Do not infer that the current runtime hides original bars or controls the active game-owned minimap movie. Before enabling any Scaleform interaction, establish the exact target-build movie identity and prove that the intended method affects only the desired gameplay-HUD elements while preserving satnav, air behavior, aircraft indicators, movie restarts and the pause-menu map.

## Current log fields

The worker records the main executable's PE identity, game and Script Hook V file versions, required export-resolution status, script registration status, script callback entry status, optional Present callback registration and invocation, and radar texture path/decode status.

Every five seconds, `meter_snapshot` records normalized health, armour and third-segment values, the third-segment source, whether the special-ability read is valid, underwater state, player-ped availability, the selected ability-reader layout and the detailed `ability_reader_status`. These values are diagnostic samples, not proof that the replacement HUD is visible or correct. The log does not need raw player coordinates or unrelated state.

## Failure behavior

Failure to create the worker, read the PE headers, resolve the optional asset, decode the PNG, resolve Script Hook V exports, register the optional callback, create D3D11 resources or write the log must not terminate the game. Missing capabilities disable only the dependent path. The original HUD and pause-menu map must remain untouched.

No game memory is patched. No external mod byte patterns, symbols, offsets or implementation details are included in runtime diagnostics. Any future game-specific signature must be independently derived and validated against the exact target executable, with permission and provenance established for every source used.

## Multi-build use

The PE machine, timestamp, image size and file-version fields are diagnostic identity fields only. They do not prove compatibility. The project's compatibility policy is capability-based runtime detection rather than a hardcoded version-pair gate. Each supported GTA V Legacy build still requires independent in-game verification of the actual Script Hook V API behavior and the relevant HUD states.

## Current status

The current build is a fail-closed diagnostics prototype, not a game-test-ready radar replacement. It can collect health, armour, HUD palette, underwater-context and special-ability samples, and it can load and inspect the supplied disc artwork. It does not currently draw the replacement ring, hide original horizontal meters, replace the original map or provide true circular clipping for map/blips/GPS. The original radar and meters are intentionally preserved.

Do not prepare a game-test package until the actual original-map clipping path is established, the radial meter sources and rendering are complete, the replacement matches the original GTA V visual quality at actual display scale, and all original horizontal meter elements can be suppressed without breaking unrelated HUD behavior.
