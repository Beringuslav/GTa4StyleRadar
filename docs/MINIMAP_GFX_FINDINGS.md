# Minimap Scaleform findings

## Scope and evidence status

This document records findings from the user's local JPEXS ActionScript 2.0 export of `minimap.gfx`. The user supplied the source text from:

`scripts/__Packages/com/rockstargames/gtav/minimap`

The exact source `.gfx` file, its byte hash, extraction record, and originating GTA V build have not been independently verified in this development environment. The user's installed GTA V Legacy version is reported as 1.0.3725.0, but that does **not** by itself prove that this particular export came from that build.

Statements below are limited to behavior visible in the pasted ActionScript. They do not establish native-side call sites, runtime hook addresses, or renderer behavior that is not present in these scripts.

## Confirmed meter controller: `MINIMAP.as`

The class `com.rockstargames.gtav.minimap.MINIMAP` is the central Scaleform-side controller found so far for the minimap HUD's health, armour, ability, and air indicators.

### Health

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)` accepts a health value and can normalize it against a supplied capacity (when capacity is at most 100).
- The displayed bar width follows the normalized value.
- At health values of 25 or lower, the health bar and trough use the red low-health state; above 25, the normal health colour is restored, subject to the existing flash state.
- The class also contains damage visibility, flash, and red-health animation handling.

### Armour

- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)` normalizes against a supplied capacity when applicable and scales the bar.
- Zero armour hides the bar; positive armour displays it.
- Armour scaling also accounts for the controller's multiplayer scale modifier.

### Special ability and air

- The setup assigns the original HUD colour identifiers: health = `HUD_COLOUR_GREEN`, armour = `HUD_COLOUR_BLUE`, ability = `HUD_COLOUR_YELLOW`, air = `HUD_COLOUR_BLUELIGHT`, warning = `HUD_COLOUR_RED`.
- `SET_AIR_BAR(newAirValue)` accepts values from 0 to 100 and scales the air display using a width factor of 0.43.
- Showing the air bar hides `ABILITY_BAR_MC`.
- Air values below 33 activate the red warning display; values at or above 33 stop/hide that warning.
- At zero air, the script schedules a fade and calls `HIDE_AIR_BAR` after a 20-second delay.
- `HIDE_AIR_BAR()` hides the air display, stops the warning, cancels the tween, restores alpha, and calls `rescaleAllBars()`.
- `SET_ABILITY_BAR(...)` hides the air bar first if it is still visible, then updates the ability bar and its existing glow behavior.
- In the single-player / ability-enabled path, `rescaleAllBars()` restores ability-bar visibility when the air bar is hidden.

**Implication:** the original Scaleform controller already implements the contextual third indicator: special ability on land, air while the air display is active. GTa4StyleRadar should preserve this handoff and the game's existing timing/warning behavior rather than inventing a separate underwater toggle.

**Still unknown:** this class does not reveal who calls `SET_AIR_BAR`, where its 0–100 value comes from, how the game decides when to show/hide air, or how raw underwater-breath time is converted to the Scaleform percentage. Do not infer a maximum breath duration or derive a percentage from a guessed constant.

## Mask assignment visible in `MINIMAP.as`

- During `INITIALISE()`, the script attaches `CONTENT` and calls `CONTENT.setMask(TIMELINE.mapMask)`.
- This confirms that the content clip receives a mask object named `mapMask` from the timeline.
- `SET_MASK(maskMC)` in this class only stores the supplied clip in `MINIMAP_MASK`; the pasted code does not establish how that value is used.
- The class does not establish the mask's geometry, how the timeline creates it, or whether map imagery, blips, labels, and GPS all pass through the same clipping path.

**Implication:** retain the game's own Scaleform mask mechanism. Do not replace it with a black overlay or assume this one assignment proves that all radar elements are clipped identically.

## Other classes supplied from the same package

| Class | Confirmed behavior | Relevance |
|---|---|---|
| `ColourMeBlip` | Applies separate HUD colours to `innerMC` and `outerMC`. | Shared blip icon colour helper. |
| `AP_ICON` | Uses white and pink for its two blip layers. | Icon styling only. |
| `GREEN_AND_FRIENDLY`, `GREEN_AND_NET_PLAYER1/2/3` | Select pairs of HUD colour identifiers for blip layers. | Icon styling only. |
| `NET_PLAYER1_AND_NET_PLAYER2`, `NET_PLAYER1_AND_NET_PLAYER3` | Call `addColour(28,29)`. | Icon styling only; no player-position logic. |
| `RP_ICON` | Uses white and `HUD_COLOUR_FREEMODE`. | Icon styling only. |
| `AltimeterColour` | Colours its panel purple by default and exposes `Recolor(colour)`. | Altimeter helper, not a player meter. |
| `InvertedBlip` | Applies an RGB-inverting `ColorTransform` to its clip. | Visual effect only. |
| `StealthBlip` | Removes its clip after its timeline animation reaches the final frame. | Blip animation lifecycle only. |
| `WantedRadiusBlip` | Alternates red and blue radius clips every 500 ms. | Wanted-radius animation only. |
| `Blips` | Returns a list of supported blip symbol identifiers, including `radar_scuba_gear`. | Symbol inventory only; does not establish underwater meter behavior. |
| `SatNavIconsLUT` | Maps numeric satnav icon values to named `sn0`–`sn11` timeline states. | Icon lookup only; not route calculation or positioning. |
| `radar_ap` registration | Registers the `radar_ap` symbol to the `AP_ICON` class. | Symbol/class binding only. |

These helper classes do not provide the missing native-side state source, map projection, blip positioning, or GPS geometry.

## What this evidence does not establish

The supplied `MINIMAP` package does not yet establish:

1. The native/game-side caller of `SET_AIR_BAR`, `SET_ABILITY_BAR`, `SET_PLAYER_HEALTH`, or `SET_PLAYER_ARMOUR`.
2. The exact source and normalization of the air value, including the effect of Lung Capacity.
3. The full map controller: map coordinates, zoom, rotation, normal/expanded modes, and layer updates.
4. Whether blips, labels, and GPS share the `CONTENT` mask or use additional display/render paths.
5. The runtime method by which the target GTA V Legacy build applies the mask to the gameplay radar.
6. Whether the pasted export exactly matches GTA V Legacy 1.0.3725.0.

## Next evidence to inspect

The next high-value material is outside the `gtav/minimap` package:

- `com/rockstargames/gtav/MINIMAP_MAIN_MAP.as` or the corresponding class wherever JPEXS lists it.
- Other scripts or symbol/timeline actions that reference `SET_AIR_BAR`, `SET_ABILITY_BAR`, `SET_PLAYER_HEALTH`, `SET_PLAYER_ARMOUR`, or `mapMask`.
- The game-side/Scaleform bridge evidence that identifies who supplies these values and when.

Do not spend time collecting more one-off blip colour classes unless a later finding specifically requires them.

## Implementation constraints for GTa4StyleRadar

- Keep the original GTA V map, blip, GPS, and Scaleform behavior as the foundation.
- Preserve the original health/armour presentation and contextual ability/air handoff.
- Keep the original low-health and low-air warning behavior unless later verified evidence requires a build-specific adaptation.
- Do not modify or replace `minimap.gfx` as a project installation requirement.
- Do not modify pause-menu maps; the project scope remains the gameplay HUD radar only.
- Treat this document as analysis evidence, not approval for runtime hooks. Any runtime integration still requires build-matched verification and fail-safe handling for unknown builds.

## User-provided modified MINIMAP.as: original meter suppression

The user has now supplied the MINIMAP.as class from a modified minimap.gfx. The user reports that this modified movie is the only changed game file and that the gameplay map, blips, and GPS remain visible while the original radar presentation—including health, armour, special-ability, and air indicators—is hidden.

This is evidence about the reported behavior of that modified movie, not yet a binary diff against the matching original movie. The exact changed lines and the complete suppression mechanism therefore remain to be isolated.

### Directly visible suppression logic

The supplied class contains:

- HIDE_HEALTH_ARMOUR(), which sets HEALTH_ARMOUR_BAR_MC._visible = false.
- SHOW_HEALTH_ARMOUR(), which also sets HEALTH_ARMOUR_BAR_MC._visible = false when the clip is currently hidden.

The second method is especially significant: despite its name, it does not restore the health/armour clip. This is a plausible deliberate modification that prevents the normal health/armour bar group from reappearing when the game's normal Scaleform flow requests it. It is not yet proven to be the only edit or the complete explanation for all four hidden indicators.

### Separate meter clips must not be conflated

The class exposes distinct display objects:

- HEALTH_ARMOUR_BAR_MC — health and armour bars/troughs.
- ABILITY_BAR_MC — special-ability bar and its glow effects.
- AIR_BAR_MC — air/oxygen bar and its warning animation.
- HEALTH_ARMOUR_ABILITY — their containing layout clip.

The supplied setup code assigns these references from the selected HEALTH_ARMOUR_ABILITY_SMALL or HEALTH_ARMOUR_ABILITY_BIG symbol. It initially sets the layout clip's _visible to false. Subsequent methods can change child visibility independently, so that initial assignment alone does not explain the persistent hidden state.

Relevant control paths include:

- SET_ABILITY_BAR_VISIBLE(isVisible) changes ABILITY_BAR_MC visibility, subject to ability-flashing state.
- SET_ABILITY_BAR(...) updates the ability fill and can show the ability child.
- SET_AIR_BAR(...) shows AIR_BAR_MC and hides ABILITY_BAR_MC.
- HIDE_AIR_BAR() hides AIR_BAR_MC and restores the normal rescaling logic.
- SET_HEALTH_ARMOUR_BAR_VISIBLE(_vis) directly controls HEALTH_ARMOUR_BAR_MC; its ability branch only explicitly sets the ability clip visible when _vis is true.
- HEALTH_ARMOUR_ABILITY._visible = false hides the containing layout clip at setup time, but the pasted methods do not establish every later parent-visibility transition.

The code therefore proves that health/armour, ability, and air have independently addressable display clips. It does not yet prove which exact edits or call-order changes in the modified movie keep all of them hidden.

### Implications for GTa4StyleRadar

This is a valuable new lead for the project's non-destructive runtime goal:

1. The original map and navigation elements can reportedly remain visible while the original meter artwork is hidden using changes confined to the minimap movie.
2. The ASI should aim to reproduce the specific meter-visibility result at runtime, without requiring users to install a modified minimap.gfx.
3. Do not hide the CONTENT clip, alter mapMask, remove the healthContainer, or disable the entire radar as a substitute. Those actions could affect map imagery, blips, GPS, satnav, or other gameplay indicators.
4. Preserve the game's existing live value-update calls. Suppressing a display clip is not the same as disabling its value source; the original Scaleform controller may still receive valid health, armour, ability, and air values.
5. The modified movie's reported behavior is not yet a verified standalone runtime API. Do not assume the ASI can safely call these ActionScript methods from native code until the Scaleform invocation path and target-build compatibility are established.

### Remaining evidence needed to isolate the exact modification

The highest-value next step is a line-level comparison of the modified MINIMAP.as against the original MINIMAP.as from the same game build. In particular, compare all writes to:

- HEALTH_ARMOUR_BAR_MC._visible
- ABILITY_BAR_MC._visible
- AIR_BAR_MC._visible
- HEALTH_ARMOUR_ABILITY._visible

Also compare the method bodies for HIDE_HEALTH_ARMOUR, SHOW_HEALTH_ARMOUR, SET_HEALTH_ARMOUR_BAR_VISIBLE, SET_ABILITY_BAR_VISIBLE, SET_AIR_BAR, HIDE_AIR_BAR, and SETUP_HEALTH_ARMOUR.

Until that comparison exists, record the dual-false SHOW_HEALTH_ARMOUR() behavior as a confirmed observation in the supplied modified source and a likely suppression mechanism—not as a proven complete patch.

