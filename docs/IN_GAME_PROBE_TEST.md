# In-game verification gate

Status: **not yet ready for the user's in-game test**. This remains an experimental presentation prototype, not a feature-complete radar release. The latest checkpoint has Actions #471–#477 fully green, including the x64 build, C++ tests, Scaleform inspector, artwork package validation and upload. The runtime requests the ordinary `minimap` Scaleform handle, validates its loaded state, and selectively dispatches original-meter visibility methods during gameplay independently of radial-meter readiness. Actual active-movie identity and visible suppression remain unverified.

## Previous diagnostic — historical, do not repeat

An earlier opt-in diagnostic requested the `minimap` Scaleform and called `HIDE_HEALTH_ARMOUR` / `SHOW_HEALTH_ARMOUR`. The user already ran that diagnostic.

The recorded result established that Script Hook V loaded, ScriptMain was entered, and Scaleform accepted BEGIN requests. It did **not** establish that the handle controlled the active game-owned gameplay HUD movie, because no confirmed visual change was observed.

**Do not ask the user to repeat the hide/show diagnostic. Do not re-enable or reintroduce those calls as a probe.** The runtime reasserts `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` during gameplay. While underwater it calls `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`; on land and after surfacing `HIDE_AIR_BAR()` is followed by `SET_ABILITY_BAR_VISIBLE(false)`; the ability visibility setter is reasserted during gameplay. These calls remain subject to visual confirmation on the target build. This is separate from the previously tested HIDE/SHOW probe; neither HIDE_HEALTH_ARMOUR nor SHOW_HEALTH_ARMOUR is called.

## Current implementation checkpoint

- Exactly three equal 120-degree sectors, divided by three shared strokes at 0°, 120° and 240°: health right, armor bottom, special ability / oxygen left. The texture provides the disc perimeter; the renderer does not generate extra inner/outer ring contours.
- Health fills the right sector and depletes from top to bottom. The remaining colored area is below the moving horizontal boundary.
- Armor fills the bottom sector and depletes from right to left. The remaining colored area is left of the moving vertical boundary.
- Special ability and underwater oxygen share the left sector and deplete from top to bottom. Oxygen never creates a fourth sector.
- Meter colors are read from the game's HUD palette through `GET_HUD_COLOUR`: health green / low-health red, armor blue, special ability yellow, and underwater oxygen blue.
- A publicly available `MINIMAP.as` decompile from a separate, unverified reference documents `SET_ABILITY_BAR` and its fill/glow behavior. Separately, the user-supplied modified `MINIMAP.as` class text and JPEXS symbol inventory are preserved in the project source notes; their binary provenance still needs confirmation. On land the ring reads the primary special-ability structure through the signature-selected single-slot/dual-slot resolver; the rendered yellow fill is no longer sampled. The reader fails closed if signatures or meter values cannot be validated, and still needs verification across supported Legacy executable builds.
- Underwater oxygen now uses `GET_PLAYER_UNDERWATER_TIME_REMAINING` normalized against the first valid remaining-time sample at the start of the current dive. It does not use a fixed maximum breath duration. This ratio still needs in-game comparison with the target Scaleform's `SET_AIR_BAR` display. The air and ability clips are hidden underwater after the original rescale handoff.
- `EnableWaveEffect` optionally animates only the depletion boundary. It does not change the direction of depletion or disable the texture alpha mask. A full meter remains completely full.
- The `radardisc.png` texture supplies the disc artwork. Its alpha silhouette is measured to establish the annular ring geometry; the fill and divider meshes are constrained by that geometry and the fixed 120-degree sectors, independently of artwork RGB/alpha sampling. The renderer does not draw an additional ring perimeter.
- Original horizontal health/armour, ability, and oxygen artwork must be suppressed before the user's radial-HUD gameplay test; suppression is not conditional on prior visual validation of the radial meters. The reason is functional: the old horizontal bars occupy HUD space and obstruct/reduce visibility of the circular minimap. The runtime submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` and preserves the original air/ability handoff by calling `HIDE_AIR_BAR()` before `SET_ABILITY_BAR_VISIBLE(false)`, reasserting the appropriate calls during gameplay and land/underwater transitions. The current code requests and validates a `minimap` Scaleform handle, then tracks method dispatch separately from any asynchronous ActionScript return handle. If a result handle is available, the log reports `ability_visibility_method_return=ready` with `value=0|1`, or `ability_visibility_method_return=timeout`; a missing result handle does not mean the dispatch failed. None of these states proves active movie identity or visible suppression.
- The ASI does not patch GFX files at runtime. The user supplied original and modified `MINIMAP.as` ActionScript source text for research. No target-matched modified gameplay `minimap.gfx` binary is confirmed. Do not describe the source export as an installable GFX file. No pause-menu map asset may be modified.
- The Present callback and script-thread pause/freshness gate are in place, but the latest visual result still requires an in-game check.

## What this test must verify

Use GTA V Legacy Story Mode/offline only.

1. Install the `GTa4StyleRadar-x64` artifact from the latest successful GitHub Actions run. Keep the existing user-provided `radardisc/radardisc.png` in place; do not replace or edit game archives.
2. Start Story Mode and observe the **small gameplay radar**. Confirm the original horizontal health, armour, ability, and oxygen bars are hidden; they must not obstruct the circular minimap.
3. Confirm the minimap itself remains visible with its map content, blips, GPS, and unrelated HUD elements intact. The pause-menu map must remain unchanged.
4. Confirm health is on the right, armor at the bottom, and special ability on the left. Confirm there are exactly three equal sectors and three divider strokes, with no extra generated inner/outer ring contours.
5. Take health damage and check that the colored health area disappears from the top downward, leaving the remaining fill at the bottom of the right sector.
6. Reduce armor and check that the colored armor area disappears from the right toward the left, leaving the remaining fill on the left side of the bottom sector.
7. On land, verify the third sector follows the live special-ability meter while the original yellow ability bar is hidden. The native reader resolves a unique player-ped accessor and selects exactly one of the single-slot pointer or dual-slot accessor signatures; it validates pointers and meter values. If it cannot resolve the layout, the sector safely reports zero rather than falling back to screen pixels. Underwater, verify that the oxygen sector drains against the per-dive remaining-time baseline and switches to the red warning colour below 33%. Compare it with the original Scaleform air value; do not assume the ratio is exact until this comparison is complete.
8. With `EnableWaveEffect=1`, check that the optional wave animates the depletion edge without changing the direction of fill or crossing the sector boundaries. Repeat with `EnableWaveEffect=0`: the edge should become static, while the texture alpha mask and sector layout remain unchanged.
9. Open the pause-menu map and verify that the overlay is absent there.

This is not yet the final acceptance test for the agreed HUD. The current source revision enables suppression of all original horizontal health, armour, ability, and oxygen artwork before radial-meter validation. The current #477 package has passed the full workflow; in-game visual confirmation remains pending and must not be inferred from CI. The user controls when the in-game test stage begins. The native special-ability reader has automated normalization tests, but its runtime signature resolution still requires validation across supported Legacy builds. The in-game test must verify that the old bars no longer obstruct the circular minimap while map content, blips, GPS, unrelated HUD elements, and the pause-menu map remain intact. Do not treat successful native dispatch or CI as proof of visible suppression.

## What to send back

Send the resulting `GTa4StyleRadar.log` and one clear gameplay screenshot showing the small radar. If the pause-map check differs, include a screenshot of that too. The log should contain:

- `present_callback_invoked=1`;
- `gameplay_ring_overlay=directional_three_segment_visual_test_candidate`;
- `segment_layout=health_right_armor_bottom_ability_left`;
- `health_fill=top_to_bottom`, `armor_fill=right_to_left`, and `ability_and_oxygen_fill=top_to_bottom`;
- `color_source=GET_HUD_COLOUR`;
- `special_ability_source=native_primary_special_ability_structure_reader_on_land`;
- `underwater_air_source=GET_PLAYER_UNDERWATER_TIME_REMAINING_over_dive_start_baseline`;
- periodic `meter_snapshot` lines showing health, armor, third-segment source/value, selected ability-reader layout (`single_slot`, `dual_slot`, or `unsupported`), reader validity, underwater state, and player-ped availability.
- `ability_visibility_method_return=ready` with its Boolean `value`, or `ability_visibility_method_return=timeout`; neither result proves active HUD movie identity or visual suppression.

The health input still uses the player-ped health normalization `(health - 100) / (maxHealth - 100)`; armor uses the live player armor/max-armor ratio. These still require visual comparison with the original horizontal meters.

## Automated verification

The latest successful GitHub Actions run on `main` must be used for the test package. The artifact name is `GTa4StyleRadar-x64`. It contains the x64 ASI and default INI.

Do not request a gameplay test while any workflow is pending or failing.

## Test environment

Use GTA V Legacy Story Mode/offline only. Do not use GTA Online. Keep the pause-menu map unchanged. The ASI must not edit game archives or patch GFX at runtime. A manually installed modified gameplay `minimap.gfx` may be required if its mask/layout changes pass comparison and validation; the original must be backed up, and pause-menu map assets must remain untouched.
