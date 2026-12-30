# In-game verification gate

Status: **not yet ready for the user's in-game test**. This remains an experimental presentation prototype, not a feature-complete radar release. The latest checkpoint has a successful x64 build, all automated tests passing, and a packaged ASI. Actual appearance and live native behavior still require the user's in-game verification.

## Previous diagnostic — historical, do not repeat

An earlier opt-in diagnostic requested the `minimap` Scaleform and called `HIDE_HEALTH_ARMOUR` / `SHOW_HEALTH_ARMOUR`. The user already ran that diagnostic.

The recorded result established that Script Hook V loaded, ScriptMain was entered, and Scaleform accepted BEGIN requests. It did **not** establish that the handle controlled the active game-owned gameplay HUD movie, because no confirmed visual change was observed.

**Do not ask the user to repeat the hide/show diagnostic. Do not re-enable or reintroduce those calls as a probe.** The runtime now requests only `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`. It deliberately does not call `HIDE_AIR_BAR()` or `SET_ABILITY_BAR_VISIBLE(false)`, because those are the original game-fed third-meter clips that must remain visible until their real fills can be sampled. This is separate from the previously tested HIDE/SHOW probe; neither HIDE_HEALTH_ARMOUR nor SHOW_HEALTH_ARMOUR is called.

## Current implementation checkpoint

- Exactly three equal 120-degree sectors, divided by three shared strokes at 0°, 120° and 240°: health right, armor bottom, special ability / oxygen left. The texture provides the disc perimeter; the renderer does not generate extra inner/outer ring contours.
- Health fills the right sector and depletes from top to bottom. The remaining colored area is below the moving horizontal boundary.
- Armor fills the bottom sector and depletes from right to left. The remaining colored area is left of the moving vertical boundary.
- Special ability and underwater oxygen share the left sector and deplete from top to bottom. Oxygen never creates a fourth sector.
- Meter colors are read from the game's HUD palette through `GET_HUD_COLOUR`: health green / low-health red, armor blue, special ability yellow, and underwater oxygen blue.
- The user's target `MINIMAP.as` confirms the original `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` method and its live fill/glow behavior. The ring does not yet consume that value: no placeholder is drawn, and the original ability clip is preserved for read-only sampling.
- The target Scaleform's `SET_AIR_BAR(newAirValue)` already receives the game's normalized underwater-air value and performs the ability/air handoff. The ring does not yet consume that value; no seconds-based estimate is drawn, and the original air clip is preserved for read-only sampling.
- `EnableWaveEffect` optionally animates only the depletion boundary. It does not change the direction of depletion or disable the texture alpha mask. A full meter remains completely full.
- The `radardisc.png` texture supplies the disc artwork and its alpha masks the fills and divider strokes. The renderer does not draw an additional ring perimeter.
- The original health/armour artwork is currently hidden through `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`. Original ability and air clips remain visible intentionally; their suppression is not enabled until the real meter fills can be sampled.
- The original `minimap.gfx` remains read-only. No pause-menu map asset is patched.
- The Present callback and script-thread pause/freshness gate are in place, but the latest visual result still requires an in-game check.

## What this test must verify

Use GTA V Legacy Story Mode/offline only.

1. Install the `GTa4StyleRadar-x64` artifact from the latest successful GitHub Actions run. Keep the existing user-provided `radardisc/radardisc.png` in place; do not replace or edit game archives.
2. Start Story Mode and observe the **small gameplay radar**.
3. Confirm health is on the right, armor at the bottom, and special ability on the left. Confirm there are exactly three equal sectors and three divider strokes, with no extra generated inner/outer ring contours.
4. Take health damage and check that the colored health area disappears from the top downward, leaving the remaining fill at the bottom of the right sector.
5. Reduce armor and check that the colored armor area disappears from the right toward the left, leaving the remaining fill on the left side of the bottom sector.
6. Do not treat the third sector as implemented yet. It remains empty until the original `SET_ABILITY_BAR` / `SET_AIR_BAR` fills are read from the rendered Scaleform output. The original ability/air clips remain visible in this interim build.
8. With `EnableWaveEffect=1`, check that the optional wave animates the depletion edge without changing the direction of fill or crossing the sector boundaries. Repeat with `EnableWaveEffect=0`: the edge should become static, while the texture alpha mask and sector layout remain unchanged.
9. Open the pause-menu map and verify that the overlay is absent there.

This is not yet the final acceptance test for the agreed HUD. The current runtime only submits the health/armour visibility setter; the original ability and air clips intentionally remain visible while their rendered fills are sampled. Do not claim that all four original rectangular meters are hidden, that the third sector has a verified live value, or that the expanded-radar layout and whole-radar integration are complete. A later acceptance build must hide all original health, armour, ability and oxygen artwork while preserving the original game's live meter updates, map, blips, GPS and pause-menu map.

## What to send back

Send the resulting `GTa4StyleRadar.log` and one clear gameplay screenshot showing the small radar. If the pause-map check differs, include a screenshot of that too. The log should contain:

- `present_callback_invoked=1`;
- `gameplay_ring_overlay=directional_three_segment_visual_test_candidate`;
- `segment_layout=health_right_armor_bottom_ability_left`;
- `health_fill=top_to_bottom`, `armor_fill=right_to_left`, and `ability_and_oxygen_fill=top_to_bottom`;
- `color_source=GET_HUD_COLOUR`;
- `special_ability_source=original_SET_ABILITY_BAR_pending_read_only_frame_sample`;
- `underwater_air_source=original_SET_AIR_BAR_pending_read_only_frame_sample`.

The health input still uses the player-ped health normalization `(health - 100) / (maxHealth - 100)`; armor uses the live player armor/max-armor ratio. These still require visual comparison with the original horizontal meters.

## Automated verification

The latest successful GitHub Actions run on `main` must be used for the test package. The artifact name is `GTa4StyleRadar-x64`. It contains the x64 ASI and default INI.

Do not request a gameplay test while any workflow is pending or failing.

## Test environment

Use GTA V Legacy Story Mode/offline only. Do not use GTA Online. Keep the pause-menu map unchanged. The user should not need to modify or replace `minimap.gfx`; the ASI must not edit game archives at runtime.
