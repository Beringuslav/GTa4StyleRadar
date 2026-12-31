# Regression recovery: artwork and original-meter suppression

## Historical timeline

The following table records the earlier regression sequence. Its white-field and disabled-suppression descriptions are historical and are not current implementation instructions.

| State | Action / commit | Historical effect |
|---|---|---|
| Earlier active path | #350, `ce64f17b91acb6639b1a93f5cd422a53b7f1ffb4` | Ring publication and earlier alpha/white-field acceptance path existed; Scaleform visibility overrides were active but active movie identity was not proven. |
| Fail-closed regression | #352, `f7820ad4d77a780123913f779b89e02610b1b2ec` | Added `kGameplayOverlayEnabled=false`, disabling both radial publication and original-meter suppression. |
| Additional asset gate | #359, `9c6ee384cadb931756de63fd4f0084a9ce73c928` | Added mandatory center-connected white-field radius measurement; this rejected the canonical black-ring/transparent asset. |
| Partial recovery | #424, `382ecdae467d709b1be0db28479493e78da4ec3d` | Re-enabled ring publication but retained the white-field asset gate. |
| Rejected in-game artifact | #459 | The minimap, blips and GPS were visible, but the `radardisc` artwork was absent and the original horizontal status bars remained visible. |

The #459 log reported a usable alpha mask but no white meter field. It also reported `named_minimap_scaleform_lookup=not_found handle=0`; therefore the old named-lookup branch did not dispatch the visibility methods. Its `original_meter_visibility=suppressed` line was unsupported.

## Current implementation

1. **Artwork:** commits through #471 removed the white-RGB requirement. The alpha silhouette supplies the annular band geometry; fills and troughs are clipped by geometry, not artwork RGB/alpha. The original RGBA artwork is preserved for its own compositing pass.
2. **Scaleform handle:** #472 requests `"minimap"` using `REQUEST_SCALEFORM_MOVIE` and validates the handle using `HAS_SCALEFORM_MOVIE_LOADED`. #473 preserves the handle across pause/menu transitions and reacquires it if a previously loaded handle becomes invalid.
3. **Dispatch semantics:** #474 treats a successful BEGIN/parameter/END sequence as an accepted method dispatch even if no asynchronous result handle is returned. A missing result handle is not misreported as a failed dispatch.
4. **Independent requirements:** original horizontal meter suppression is attempted during gameplay regardless of radial renderer readiness. It must not be coupled to `visible`, palette readiness, alpha geometry or meter samples.
5. **Honest verification:** diagnostics separate request attempted/accepted, handle loaded, method dispatch, asynchronous method result, active movie identity and visible effect. Until in-game confirmation, report `active_game_movie_identity=unverified`, `active_movie_visual_effect=unverified` and `original_meter_visibility=not_verified`.

## Automated verification

Actions #471, #472, #473, #474 and #475 all completed successfully. Each full workflow passed Release build, C++ unit tests, Scaleform inspector tests, radar-artwork package validation and artifact upload. This verifies the source/build/package path, not visual correctness in GTA V Legacy.

## Remaining acceptance boundary

The latest user-provided in-game evidence is still the rejection of artifact #459. The later code changes have not yet been visually confirmed in the target game. Do not claim that the ring is visible or the original bars are hidden based only on CI, a loaded Scaleform handle or accepted method dispatch. The original horizontal bars must be suppressed before radial gameplay validation, independently of whether the radial renderer is ready. Preserve the original minimap, blips, GPS, unrelated HUD and pause-menu map.
