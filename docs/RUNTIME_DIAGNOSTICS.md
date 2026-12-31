# Runtime diagnostics

## Startup and registration

The ASI's `DllMain` performs only minimal module bookkeeping and starts the diagnostics worker. It does not resolve Script Hook V exports, register the script thread, register the Present callback, decode image assets, or create D3D11 resources while the loader lock is held.

The worker waits briefly for `ScriptHookV.dll`, resolves the six required x64 SDK exports (`scriptWait`, `scriptRegister`, `scriptUnregister`, `nativeInit`, `nativePush64`, and `nativeCall`), and resolves the Present callback registration pair as optional capabilities. Registration is deferred until the worker is running outside `DllMain`.

Because `scriptRegister` returns void, `scripthookv_script_register_call_completed=1` means only that the registration call returned. `scripthookv_script_main=entered` separately confirms that Script Hook V invoked the script callback. Game and Script Hook V file versions are diagnostic metadata, not an allowlist; the runtime probes capabilities rather than rejecting unfamiliar version strings.

## Live meter sampling

The Script Hook V script thread samples:
- health and maximum health;
- armour and maximum armour;
- underwater context through `IS_PED_SWIMMING_UNDER_WATER`;
- remaining underwater time through `GET_PLAYER_UNDERWATER_TIME_REMAINING`;
- HUD palette colours through `GET_HUD_COLOUR`;
- land special-ability meter data through a read-only internal structure reader.

The special-ability reader reports its selected layout and detailed `ability_reader_status`. Its signatures and accessor calls are build-sensitive; exception containment is not proof that every build has the same ABI or layout.

The #426 in-game log confirms the reader reached `dual_slot` / `ready` with `ability_reader_valid=1`. Keep that working path. The current underwater prototype records the first valid remaining-time sample of a dive as its baseline; this is a per-dive estimate, not verified original-HUD oxygen data.

## Ring state and original meters

The runtime keeps two independent gameplay paths:

- `kGameplayRingEnabled=true` permits publication of the three-sector radial state. The Present renderer still requires a fresh gameplay snapshot, usable artwork geometry, and a valid D3D11 device/swap chain.
- `kOriginalMeterSuppressionEnabled=true` independently attempts to hide the original horizontal health, armour, ability and air visuals during gameplay. It is not conditional on radial renderer readiness or radial visibility.

The Scaleform path requests `"minimap"` through `REQUEST_SCALEFORM_MOVIE`, checks the returned handle with `HAS_SCALEFORM_MOVIE_LOADED`, caches it across pause/menu transitions, and reacquires it if a previously loaded handle becomes invalid. It submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`; the third slot preserves the original handoff by calling `HIDE_AIR_BAR()` before `SET_ABILITY_BAR_VISIBLE(false)`.

Diagnostics must keep these states separate:
- request attempted / request accepted;
- handle loaded;
- health/armour method dispatch accepted;
- third-meter method dispatch accepted;
- asynchronous ActionScript result handle and result, if available;
- active gameplay movie identity and visible effect.

A method dispatch being accepted does not prove that the handle is the active game-owned HUD movie or that the original artwork visibly disappeared. Until confirmed in-game, report `active_game_movie_identity=unverified`, `active_movie_visual_effect=unverified`, and `original_meter_visibility=not_verified`. Never report `suppressed` from a compile-time flag or a request that was not dispatched.

`meter_snapshot visible=1` reports only the script-published overlay state. It does not prove that the Present callback passed all render gates or that pixels were drawn.

## Radar artwork and mask diagnostics

The worker resolves the ASI-relative `radardisc/radardisc.png` path and decodes the PNG through Windows Imaging Component into straight-alpha RGBA8 pixels. The front artwork is a black ring on a transparent background; it does not contain a white meter field.

The alpha silhouette is measured along radial rays to establish the annular inner and outer radii. Meter fills and troughs are generated from the annular band and fixed 120-degree sector geometry. Artwork RGB and per-pixel alpha are not sampled as a meter stencil. The front and backing textures are sampled only for their own artwork compositing passes. The optional wave changes only the fill edge within the same sector bounds.

The diagnostics distinguish:
- filesystem resolution (`radardisc_asset`);
- WIC PNG decoding (`radardisc_texture`);
- alpha-mask validity (`radardisc_alpha_mask`);
- alpha-ring geometry measurement and inner/outer radius ratios.

A missing white-RGB region is expected for the canonical asset and must not reject it. Do not add white-pixel thresholds, white-field fallbacks, or RGB-derived radius estimates. If alpha geometry cannot be measured or the asset is invalid, fail closed rather than drawing unmasked fill or divider geometry.

## Multi-build diagnostics

The PE machine, timestamp, image size, GTA V executable version and Script Hook V file version are diagnostic identity fields only. They are not a version allowlist. The project's target is broad compatibility across older and newer x64 GTA V Legacy builds through runtime capability checks and independently validated feature-specific paths.

## Current status

The #459 in-game result remains the latest visual evidence: the ring was absent and the original horizontal bars remained visible. The alpha-ring artwork path and the requested-Scaleform suppression path have since been implemented and Actions #471–#477 passed in full. Their in-game visual effect is still unverified. The original radar/map remain game-owned; true circular clipping of map/blips/GPS is not yet implemented.
