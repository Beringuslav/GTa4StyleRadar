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

The current runtime separates two gates in `src/scaleform_runtime_probe.cpp`:

- `kGameplayRingEnabled=true`: permits the three-segment ring state to be published and the D3D11 Present renderer to attempt drawing.
- `kOriginalMeterSuppressionEnabled=false`: leaves all original horizontal health, armour, ability and air meters visible.

Do not couple these gates again. Do not enable original-meter suppression until the replacement has been visually validated and the exact active game-owned Scaleform movie identity is proven. Earlier Scaleform visibility calls are not automatically safe to restore.

`meter_snapshot visible=1` reports only the script-published overlay state. It does not prove that the Present callback passed all render gates or that pixels were drawn.

## Radar artwork and mask diagnostics

The worker resolves the ASI-relative `radardisc/radardisc.png` path and decodes the PNG through Windows Imaging Component into straight-alpha RGBA8 pixels. The alpha silhouette and visible white RGB meter field are distinct requirements: source alpha preserves the artwork silhouette, while the white RGB field selects the meter-fill area in the shader.

The diagnostics must distinguish:
- filesystem resolution (`radardisc_asset`);
- WIC PNG decoding and retained alpha (`radardisc_texture`);
- alpha-mask validity;
- visible nontransparent white-field presence;
- center-connected runtime radius measurement;
- final radius value and whether it came from runtime measurement or the explicitly documented canonical-artwork fallback.

A radius-measurement failure alone must not reject an asset that passes the older, already-used alpha/white-field predicate. For the canonical artwork, the previously established normalized radius `0.736` is the fallback when runtime measurement cannot resolve it. It is an asset-space fallback and must never be confused with a GTA V build version or compatibility gate. If the white RGB meter field itself is absent, the meter-fill mask is not valid and the renderer must report that explicitly.

The #426 log currently shows `radardisc_asset=found`, `radardisc_texture=loaded`, but `radardisc_mask=unusable` and ratio `0.0000`. That combined status blocks the Present renderer even though ring visibility was published. It is therefore a renderer-asset gate, not evidence that the game-state sampler stopped working.

## Present callback and rendering boundary

The Present callback records that it was invoked. It requires a fresh published state, a visible gameplay state, a usable authored disc/meter mask, a valid radius and a working D3D11 device/swap chain before drawing.

The D3D11 overlay renders only the disc artwork, three meter fills and their separators. It does not hook the game's original radar renderer and does not clip original map tiles, blips, labels, off-screen indicators or GPS route. Circular gameplay clipping remains a separate integration task; do not treat the meter overlay as a replacement map renderer.

## Scaleform boundary

The runtime performs a non-destructive named minimap Scaleform lookup for diagnostics. A `not_found` result or an unverified active movie identity means that no visibility methods may be sent to a guessed handle. Pause-map and unrelated HUD elements must remain untouched.

The user-supplied modified `MINIMAP.as` establishes that `CONTENT.setMask(TIMELINE.mapMask)` is called during initialization. It does not prove that every separately attached HUD clip, blip, label, satnav element or other display path is a descendant of `CONTENT` or is clipped by that mask. Each required content path needs independent verification.

## Multi-build diagnostics

The PE machine, timestamp, image size, GTA V executable version and Script Hook V file version are diagnostic identity fields only. They are not a version allowlist. The project's target is broad compatibility across older and newer x64 GTA V Legacy builds through runtime capability checks and independently validated feature-specific paths.

## Current status

The #426 in-game log establishes that Script Hook V callbacks run, health/armour state is sampled, and the land special-ability reader reaches `ready`. It also establishes that the ring renderer is currently blocked because the combined `radardisc_mask` validation fails. The ring gate is enabled, but original horizontal meter suppression is intentionally disabled. The original radar and map remain game-owned; true circular clipping of map/blips/GPS is not yet implemented.
