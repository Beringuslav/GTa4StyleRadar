## Build-version evidence correction

The runtime log fields are distinct and must never be conflated:

- `main_file_version` reports the detected GTA V executable version. The user's supplied log reports `1.0.3725.0`.
- `scripthookv_file_version` reports the installed Script Hook V version. The same log reports `3889.0.1158.13`.

The Script Hook V version does not establish the GTA V executable version. Do not describe the user's game as GTA V `1.0.3889.0`, infer that build from Script Hook V's version, or use it as a target compatibility baseline without separate executable-version evidence. For the supplied log, the only established GTA V executable version is `1.0.3725.0`.

# Regression recovery: restore the earlier meter path

## User-reported regression

The latest in-game log supplied on 2026-12-31 shows that the current build has regressed from earlier builds which displayed at least a partial health, armor, special-ability and underwater-air meter presentation.

Relevant observations from that log:

- `meter_snapshot visible=0` is expected from the hard-disabled gameplay overlay gate; it does not mean the player has no HUD meters.
- Health and armor native sampling are alive (`health=1.0000`, `armor=1.0000` in the later snapshots).
- The third segment is unavailable on land because the special-ability reader reports `main_text_unavailable`.
- The new named Scaleform lookup reports `not_found`; it has not found a loaded `minimap` handle.
- The runtime reports game executable version `1.0.3725.0` while Script Hook V reports `3889.0.1158.13`. This is a material environment detail to verify before drawing conclusions about build-sensitive signatures.

## Confirmed regression point

Commit `f7820ad4d77a780123913f779b89e02610b1b2ec` (2026-12-31, `Fail closed after first in-game visual regression`) introduced `kGameplayOverlayEnabled=false` and gated both:

1. publishing the ring as visible; and
2. all Scaleform visibility override calls.

The previous runtime at `ce64f17b91acb6639b1a93f5cd422a53b7f1ffb4` had no such gate. It retained the state sampler, three-segment ring publication, underwater/land handoff, and original meter visibility calls. Therefore the current `visible=0` result is a deliberate consequence of the fail-closed change, not a new game-state reading failure.

The fail-closed change was a safety response to an in-game visual regression. It must not be deleted blindly: it also prevented the then-unverified Scaleform calls from hiding original meters while the replacement was visually incorrect. Recovery must separate ring presentation from original-meter suppression so that restoring the earlier renderer does not automatically hide the game's working bars.

## Confirmed Scaleform native-contract issue

The earlier request-based runtime used `0xDF6E5987D2B4D140` as `HAS_SCALEFORM_MOVIE_LOADED(handle)`. That hash belongs to `HAS_SCALEFORM_SCRIPT_HUD_MOVIE_LOADED(hudComponent)`, not the handle-based loaded check. The correct handle-based native is `0x85F01B8D5B90570E`.

The recent replacement lookup uses a named-loaded query and returns `not_found` in the supplied game log. It has not established the active gameplay movie identity. Neither the old request-based handle nor the new named lookup currently justifies sending visibility commands to the game's active minimap movie.

## Special-ability reader failure

The current status `main_text_unavailable` is returned before any ability signatures are scanned. The failure is in obtaining a readable executable `.text` view, not yet evidence that the signatures themselves are absent.

The restriction was introduced in the PE section reader history:

- `c25b56e3a7250428d431cf16997621bd315b859d` added the main-module `.text` section reader and explicitly rejected a section that crossed a single `VirtualQuery` region.
- `7f439c8d9e8e1c94cf6f0466c91214465b88a5e3` required the section to be executable.
- `9b0b860a1eb5f21fb668c683051195e0d0c3a075` tightened the allocation/type checks.
- The current implementation still requires the entire PE `.text` section to fit inside the one region returned by `VirtualQuery(sectionBase)`.

This is a plausible cause for `main_text_unavailable` in a large game executable, but it is not yet proven. The reader now validates the complete section by walking consecutive `VirtualQuery` regions, requiring every covered region to be committed, readable, executable, and part of the same main-module image allocation. It does not weaken those safety checks. Deterministic tests cover a valid multi-region section, a gap, non-image, non-executable and unreadable regions, an uncommitted region, a mismatched allocation base, and address overflow. This removes the old single-region assumption; whether it resolves the supplied game log still requires the next in-game diagnostic.

## Additional renderer gate discovered during recovery

Commit `9c6ee384cadb931756de63fd4f0084a9ce73c928` replaced the previously hard-coded `0.736` meter-field radius with a runtime measurement. Since that change, `SetRadarOverlayMaskImage` marks the artwork usable only when the PNG decodes, `HasUsableDiscMask()` succeeds, and `TryMeasureWhiteMeterFieldRadiusRatio()` succeeds. `OnPresent` refuses to draw if this combined flag is false. Consequently, the existing log line `radardisc_texture=loaded` proves only successful PNG decoding; it does not prove that the white-field measurement succeeded or that the renderer considers the asset usable. The actual PNG bytes are not available in the repository, so the measurement must not be declared faulty or correct by assumption. When the ring path is restored for controlled testing, log the mask-validation result and measured radius separately from the PNG decode result. Do not silently reinstate a fixed radius without inspecting the actual installed asset.

## Recovery order

1. Preserve the earlier meter sampler and ring renderer; do not replace them with a fresh implementation.
2. Fix and diagnose the main-module `.text` range validation so the existing ability reader can reach signature scanning. Then inspect the next exact failure status; do not assume the current signatures match every executable build.
3. Add separate runtime diagnostics for decoded PNG, usable alpha/white-field mask, and measured radius. Do not assume `radardisc_texture=loaded` means the renderer can use the image.
4. Separate the gameplay ring-render gate from the original Scaleform meter-suppression gate. The ring may be brought back for a controlled visual test while the original horizontal meters remain visible. Never hide those original meters until the replacement has been visually validated.
5. Keep Scaleform visibility calls disabled until a non-destructive method proves the exact active game-owned minimap movie. A successful named lookup by itself is not proof of movie identity.
6. Compare against the pre-regression implementation and test the complete output. Do not treat a green build as proof of in-game visual correctness.
7. Keep the requested three-segment layout and existing `radardisc.png` asset contract. Do not replace the original map renderer, alter pause-map assets, or reintroduce the previous black/opaque marker-like fill regression.

The runtime recovery now separates the two gates: the earlier three-segment ring renderer is enabled for a controlled visual test, while original Scaleform meter suppression remains disabled. This restores the previous partial ring presentation without risking another invisible-HUD regression. The runtime also logs whether the installed PNG passed the alpha/white-field validation and the measured meter-field radius; a successful PNG decode alone is not treated as sufficient. This is still an experimental presentation test, not a final HUD or proof of in-game correctness.
