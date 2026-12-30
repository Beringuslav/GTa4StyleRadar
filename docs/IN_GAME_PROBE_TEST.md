# In-game verification gate

Status: **ready for a controlled visual test of the radial three-sector overlay**. This is not a feature-complete radar release. The current checkpoint validates the ring's geometry, wave profile, texture masking, palette strength, gameplay-only presentation gate, and small-radar placement. Special-ability and underwater-air values are still unresolved; the third segment is deliberately left empty rather than populated with guessed data.

## Previous diagnostic — historical, do not repeat

An earlier opt-in diagnostic requested the `minimap` Scaleform and called `HIDE_HEALTH_ARMOUR` / `SHOW_HEALTH_ARMOUR`. The user already ran that diagnostic.

The recorded result established that Script Hook V loaded, ScriptMain was entered, and Scaleform accepted BEGIN requests. It did **not** establish that the handle controlled the active game-owned gameplay HUD movie, because no confirmed visual change was observed.

**Do not ask the user to repeat the hide/show diagnostic. Do not re-enable or reintroduce those calls as a probe.** The runtime must not use `HIDE_HEALTH_ARMOUR`, `SHOW_HEALTH_ARMOUR`, or `SETUP_HEALTH_ARMOUR(3)` as a generic visibility test.

## Current implementation checkpoint

- Three equal 120-degree sectors: health left (240°–360°), armor bottom (120°–240°), special ability right (0°–120°). Underwater air is intended to replace ability in the same right-hand sector; there is never a fourth sector.
- Meter fill is radial within each fixed sector. A zero value produces no fill geometry.
- The liquid edge adapts the user's `Bully-ish-HudUi/source/Radar.cpp` mechanic: 48 angular columns, the two original sine components, source timing/frequency values, phase offsets, and fill-limited amplitude. The lower armor sector reverses its local horizontal coordinate so the wave travels left-to-right.
- The wave is constrained to the ring band and sector. The `radardisc.png` alpha silhouette masks fills regardless of `EnableWaveEffect`.
- Meter-fill alpha is normalized independently from the translucent black-disc opacity so the source artwork's partially translucent alpha does not wash out the health/armor/ability colours.
- The disc/ring scale is currently 1.25 relative to the smaller gameplay minimap-mask dimension, increased after the previous in-game review found it too small.
- The original game meters remain unchanged. No original Scaleform visibility method is called.
- The third segment is intentionally empty because the public native catalogues do not expose a continuous special-ability getter and the target Scaleform method's engine-side call path/types have not been verified. Underwater remaining seconds are not a normalized air percentage; no guessed maximum-time divisor is used.
- The original `minimap.gfx` remains read-only. No pause-menu map asset is patched.
- The Present callback and script-thread pause/freshness gate are in place, but the latest visual result still requires an in-game check.

## What this test must verify

Use GTA V Legacy Story Mode/offline only.

1. Install the latest `GTa4StyleRadar-x64` artifact from the linked Actions run. Keep the existing user-provided `radardisc/radardisc.png` in place; do not replace or edit game archives.
2. Start Story Mode and observe the **small gameplay radar**.
3. Check that health is on the left, armor on the bottom, and the empty special-ability sector is on the right.
4. With the wave enabled, check that the armor wave visibly travels left-to-right, remains inside the disc/sector, and does not spill beyond the ring.
5. Check that health/armor colours are strong and clearly visible, and that the ring is larger relative to the minimap than in the previous test.
6. Let armor reach exactly zero and check that no tiny residual fill remains.
7. Open the pause-menu map and verify that the ring is absent there.
8. If practical, repeat once with `EnableWaveEffect=0`: the wave should disappear, but the alpha mask and disc should remain.

The empty right-hand sector and the original rectangular meters remaining visible are expected at this checkpoint. This test is **not** a validation of special-ability percentage, underwater-air percentage, original meter suppression, expanded-radar layout, whole-radar positioning, circular map/blip/GPS clipping, or the original Scaleform health flash/damage animations. Do not describe a successful visual test as completion of those features.

## What to send back

Send the resulting `GTa4StyleRadar.log` and one clear gameplay screenshot showing the small radar. If the pause-map check differs, include a screenshot of that too. The log should contain:

- `present_callback_invoked=1`;
- `gameplay_ring_overlay=radial_three_segment_visual_test_candidate`;
- `segment_layout=health_right_armor_bottom_ability_left`;
- `armor_wave_direction=left_to_right`;
- `special_ability_source=unresolved` and `underwater_air_source=unresolved`.

The health input still uses the player-ped health normalization `(health - 100) / (maxHealth - 100)`; armor uses the live player armor/max-armor ratio. These require visual comparison with the original horizontal meters.

## Automated verification

The current source checkpoint is commit `72585e5481578a38f54767b1bd153712a7d83453` on `main`. GitHub Actions run **#247** completed successfully: x64 Release build, CTest/unit tests, Scaleform inspector tests, and artifact upload all passed. Artifact name: `GTa4StyleRadar-x64`.

Do not request a gameplay test while any workflow is pending or failing.

## Test environment

Use GTA V Legacy Story Mode/offline only. Do not use GTA Online. Keep the pause-menu map unchanged. The user should not need to modify or replace `minimap.gfx`; the ASI must not edit game archives at runtime.
