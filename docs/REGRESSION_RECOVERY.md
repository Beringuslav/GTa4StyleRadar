# Regression recovery: restore the earlier meter path

## Build-version evidence correction

The runtime log fields are distinct:

- `main_file_version` reports the GTA V executable version.
- `scripthookv_file_version` reports the Script Hook V version.

The supplied #426 log reports GTA V executable `1.0.3725.0` and Script Hook V `3889.0.1158.13`. The latter is not a GTA V version and must never be treated as one. Neither field is a compatibility allowlist.

## Historical source comparison

The regression is visible in the repository history; it should not have required another user explanation.

| State | Action / commit | Ring publication and rendering | Original meter suppression | Disc radius rule |
|---|---|---|---|---|
| Earlier active path | #350, `ce64f17b91acb6639b1a93f5cd422a53b7f1ffb4` | `ShouldPublishGameplayOverlay(...)` could publish the ring; Present renderer required the decoded asset and the older alpha/white-field mask predicate | Scaleform visibility overrides were active. This was unsafe to restore blindly because movie identity and visual behavior were not proven | Known asset ratio `0.736`; no runtime radius-measurement gate |
| Fail-closed regression | #352, `f7820ad4d77a780123913f779b89e02610b1b2ec` | Added `kGameplayOverlayEnabled=false`, forcing published visibility false | The same gate also disabled the original-meter visibility calls | Still the earlier fixed-ratio path |
| Additional asset gate | #359, `9c6ee384cadb931756de63fd4f0084a9ce73c928` | Ring remained disabled by the #352 gate | Still disabled by the #352 gate | Replaced the known ratio with a mandatory center-connected white-field radius measurement; measurement failure marked the entire artwork unusable |
| Partial recovery | #424, `382ecdae467d709b1be0db28479493e78da4ec3d` | Re-enabled ring publication and Present rendering | Kept original-meter suppression disabled, which is the correct safety separation | Kept the new mandatory measurement gate, so the ring could still be rejected before drawing |
| In-game result | #426, `45816f387d587d1e6c9b2728eb05e7f7eb763fec` | `meter_snapshot visible=1` and ring candidate were published, but no visible ring is proven: the asset gate rejected the renderer input | Disabled; original horizontal meters were preserved | `radardisc_texture=loaded`, but `radardisc_mask=unusable` and measured ratio `0.0000`; Present returns before rendering |

Action #350's source and successful CI artifact establish that the earlier implementation path existed and compiled. They do not, on their own, prove that every part of that build was visually correct in-game. The user's report that earlier builds showed partial meter presentation is the in-game evidence that motivates restoring that path rather than keeping the regression.

## Exact findings from the #426 in-game log

- The special-ability reader is no longer failing at PE section access. It reports `ability_reader_mode=dual_slot`, `ability_reader_status=ready`, and `ability_reader_valid=1`; the sampled value changes from `0.0118` to `0.0328`.
- Health and armour samples reach `1.0000` in the later snapshot. The Script Hook V script callback and Present callback are both confirmed entered/invoked.
- `meter_snapshot visible=1` means the script published a visible gameplay-overlay state. It does **not** prove that the D3D11 ring was drawn.
- The ring is rejected by the asset gate. `radardisc_texture=loaded` means the WIC decode and alpha-mask loading path succeeded; it does not mean the separate disc/white-field validation and radius measurement succeeded.
- The current log combines the older alpha/white-field predicate and the newer radius measurement into one `radardisc_mask=unusable` result. It cannot tell which sub-condition failed.
- The named minimap lookup is `not_found`, and active game movie identity remains unverified. Original meter suppression must remain disabled.

## Recovery decisions

1. Preserve the current live health/armour sampler, dual-slot special-ability reader and underwater handoff. The #426 log confirms the land ability reader is working; do not rewrite it.
2. Keep the ring gate separate from original-meter suppression. The ring may render for visual validation while original horizontal bars remain visible. Do not reactivate the old Scaleform suppression calls merely to imitate #350.
3. Restore the earlier proven asset-acceptance path: a decoded image must retain its authored alpha silhouette and visible white meter field. The later center-connected radius estimator must not be allowed to discard an otherwise valid asset solely because its measurement algorithm cannot obtain a radius.
4. Use the previously established `0.736` ratio as an explicitly labelled fallback for the same canonical `radardisc.png` artwork when runtime measurement fails. Prefer a valid runtime measurement when available, and log which source was used. This is an artwork-space ratio, not a GTA V executable-version rule.
5. Log alpha-mask validity, visible white-field presence, runtime-measurement success and radius source separately. If the required white field itself is absent, do not claim that meter fill rendering is available.
6. Keep Scaleform visibility writes disabled until the active game-owned minimap movie identity and the precise effect of each method are proven. A missing or ambiguous lookup is not permission to guess a handle.
7. Do not claim that map/blip/GPS circular clipping is solved by the D3D11 meter overlay. The original map renderer and all its content remain a separate integration task.

## Current acceptance boundary

A green GitHub Action proves compilation and automated tests only. A successful sampler or `visible=1` log proves published state only. The next in-game validation must establish that the ring and all three directional segments actually render and update, while the original radar remains intact. Original horizontal meters stay visible until the radial replacement is visually correct; they are not acceptable as the final HUD.
