# Minimap Scaleform findings

## Scope and evidence status

### Explicit provenance correction — current JPEXS batches

The user explicitly confirmed on 2026-12-31 that **all source files supplied in the current JPEXS batches are extracted from the modified `minimap.gfx`**, not the original movie. This applies to Part 1 and Part 2 recorded below and to subsequent parts in this same sequence unless the user explicitly identifies a different origin. Do not mix these findings with original-GFX evidence or describe their origin as unknown.

The user retains the exported source files locally. The repository stores this technical inventory and analysis only; do not copy the exported `.as` files themselves into the repository. Record each source's exact JPEXS path and preserve the distinction between source inventory, observed behavior, and deductions.


This document combines the user's JPEXS symbol-inventory findings, the complete modified `MINIMAP.as` class text supplied in the project conversation (preserved in [MINIMAP_AS_MODIFIED_SOURCE_NOTES.md](MINIMAP_AS_MODIFIED_SOURCE_NOTES.md)), and public cross-build ActionScript research. The supplied ActionScript text is a source-level reference; it has not yet been tied to a verified `.gfx` byte hash and extraction record. The modified gameplay movie remains a candidate manual integration asset pending direct binary comparison with the original.

The symbol and child-group names below are user-reported JPEXS findings. The supplied modified `MINIMAP.as` text provides the method bodies and visibility distinctions recorded in the source notes, but its correspondence to a particular binary movie is not independently verified. Exact timeline transforms, bounds, and binary provenance still require direct JPEXS/GFX inspection. Public decompiles are comparative evidence only. None of this establishes native-side call sites, runtime hook addresses, or renderer behavior not present in the inspected source.

## User-supplied modified `MINIMAP.as` meter-controller findings

The public decompiles examined identify `com.rockstargames.gtav.minimap.MINIMAP` as a Scaleform-side controller for health, armour, ability, and air indicators. The user has supplied complete original and modified `MINIMAP.as` source texts in the project conversation; the latest modified source is preserved in `MINIMAP_AS_MODIFIED_SOURCE_NOTES.md`. Treat those pasted texts as primary user-supplied source evidence. Their exact correspondence to a particular binary `minimap.gfx` remains unverified because a matching binary hash/build extraction record is not established; that provenance boundary must not be confused with the source texts being absent.

### Health

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)` accepts a health value and can normalize it against a supplied capacity (when capacity is at most 100).
- The displayed bar width follows the normalized value.
- At health values of 25 or lower, the health bar and trough use the red low-health state; above 25, the normal health colour is restored, subject to the existing flash state.

The D3D11 ring adapts this confirmed normalized 0–100 threshold to its normalized 0–1 health ratio: `h <= 0.25` selects `HUD_COLOUR_RED` (palette index 6), otherwise `HUD_COLOUR_GREEN` (index 18). This reproduces the threshold, not the original Scaleform flash/damage animations. The source does not establish that the engine's original method input is identical to the runtime's `GET_ENTITY_HEALTH`-derived ratio; that mapping remains unverified.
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
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` hides the air bar first if it is still visible, then updates the ability bar and its existing glow behavior.
- In the single-player / ability-enabled path, `rescaleAllBars()` restores ability-bar visibility when the air bar is hidden.

**Implication:** the original Scaleform controller already implements the contextual third indicator: special ability on land, air while the air display is active. GTa4StyleRadar should preserve this handoff and the game's existing timing/warning behavior rather than inventing a separate underwater toggle.

**Still unknown:** this class does not reveal who calls `SET_AIR_BAR`, where its 0–100 value comes from, how the game decides when to show/hide air, or how raw underwater-breath time is converted to the Scaleform percentage. The runtime now uses a per-dive remaining-time baseline rather than a guessed fixed maximum; its match to the Scaleform value still requires in-game verification.

### ActionScript signatures are not native argument contracts

The user-supplied `MINIMAP.as` declares these ActionScript method parameter lists:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)` — four ActionScript parameters;
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)` — three;
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` — three;
- `SET_AIR_BAR(newAirValue)` — one.

The same source contains an internal ActionScript call, `this.SET_PLAYER_ARMOUR(this.currentArmourValue);`, from inside `SET_AIR_BAR`. This is a call within the movie's own ActionScript class; it is not evidence of the engine-side native caller.

No external native call sites or native parameter type/order evidence for these four methods has been supplied or verified. ActionScript parameter counts do not establish whether the native bridge uses INT, FLOAT, BOOL, or another type for each argument. The typed native-call adapter must not be used to invoke these meter methods until the engine-side argument sequence is independently established.

## Mask assignment visible in `MINIMAP.as`

- During `INITIALISE()`, the script attaches `CONTENT` and calls `CONTENT.setMask(TIMELINE.mapMask)`.
- This confirms that the content clip receives a mask object named `mapMask` from the timeline.
- `SET_MASK(maskMC)` in this class only stores the supplied clip in `MINIMAP_MASK`; the pasted code does not establish how that value is used.
- The class does not establish the mask's geometry, how the timeline creates it, or whether map imagery, blips, labels, and GPS all pass through the same clipping path.

**Implication:** retain the game's own Scaleform mask mechanism. Do not replace it with a black overlay or assume this one assignment proves that all radar elements are clipped identically.

## Modified GFX JPEXS export — Parts 1 and 2 (2026-12-31)

All entries in this section were supplied by the user from the **modified** gameplay `minimap.gfx`.

### Part 1 — constants package

JPEXS path:
`jpexs\minimap.gfx wyłaczone elementy minimapy radaru\scripts\__Packages\com\rockstargames\gtav\constants`

#### `Blips.as`

Class: `com.rockstargames.gtav.constants.Blips`.

- `getListOfBlips()` constructs and returns an ordered Array of radar symbol-name strings.
- The supplied list spans the standard radar symbol families: vertical-level indicators, police/wanted markers, area/radius markers, waypoint/centre/north, numbered and red-numbered markers, player/friend/crew markers, mission and activity markers, shops/services, weapons and pickups, gang/faction and player-state markers, race/adversary/arena/casino/business icons, aircraft/vehicle/boat markers, and later content-specific markers.
- The list deliberately contains repeated `radar_empty` placeholders and at least one repeated `radar_mp_crew` entry. Preserve array order and duplicates: this is an indexed lookup inventory, not a set to deduplicate.
- Names in this list are identifiers, not proof that every corresponding symbol is present on a particular frame, visible in the current mode, or routed through a specific clipping mask.
- The method contains no world-coordinate conversion, blip placement, map rotation, perimeter clipping, or native update logic. It is a symbol-name lookup source only.

#### `SatNavIconsLUT.as`

Class: `com.rockstargames.gtav.constants.SatNavIconsLUT`.

- Defines a lazily created singleton lookup table with prefix `sn`.
- Maps integer values 0–11 to named states:
  - 0 `BLANK`
  - 1 `FORWARD`
  - 2 `BACK`
  - 3 `LEFT`
  - 4 `RIGHT`
  - 5 `SLIPROAD_LEFT`
  - 6 `SLIPROAD_RIGHT`
  - 7 `DIAGONAL_LEFT`
  - 8 `DIAGONAL_RIGHT`
  - 9 `MERGE_LEFT`
  - 10 `MERGE_RIGHT`
  - 11 `U_TURN`
- The actual hash keys are `sn0` through `sn11`; `lookUp(i)` returns the matching two-element array or an undefined lookup result when absent.
- This is a presentation-state lookup. It does not calculate navigation directions, route geometry, distance, or map placement.

### Modified GFX JPEXS export — Parts 3 and 4 (2026-12-31)

All classes in these two parts were supplied from the same **modified** gameplay `minimap.gfx` and the same JPEXS package path:

`jpexs\\minimap. gfx wyłaczone elementy minimapy radaru\\scripts\\__Packages\\com\\rockstargames\\gtav\\minimap`

No exported `.as` files are copied into the repository. The entries below preserve the source-level behavior and distinguish it from conclusions that would require timeline or runtime evidence.

### Part 3

#### `GREEN_AND_NET_PLAYER2.as`

Class: `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER2`, extends `ColourMeBlip`.

- Constructor calls `super.addColour(18, 29)`.
- Inner layer uses HUD colour ID 18; outer layer uses HUD colour ID 29.

#### `GREEN_AND_NET_PLAYER3.as`

Class: `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER3`, extends `ColourMeBlip`.

- Constructor calls `super.addColour(18, 30)`.
- Inner layer uses HUD colour ID 18; outer layer uses HUD colour ID 30.

#### `InvertedBlip.as`

Class: `com.rockstargames.gtav.minimap.InvertedBlip`, extends `MovieClip`.

- Constructor creates a `flash.geom.Transform` for the current clip.
- Applies a `flash.geom.ColorTransform(-1, -1, -1, 1, 255, 255, 255, 0)`.
- This inverts the RGB channels while leaving the alpha multiplier at 1 and alpha offset at 0. The RGB offsets are 255.
- This is a clip-level colour-transform effect. It does not establish a separate blip asset, its placement, or its clipping ancestry.

#### Part 3 interpretation

- The two additional green/network-player classes confirm that the shared `ColourMeBlip` helper is parameterized by independent inner/outer HUD colour IDs. The Player2 and Player3 variants differ in their outer colour ID (29 versus 30).
- `InvertedBlip` uses a full RGB inversion transform rather than the two-child `ColourMeBlip` colourisation path.
- These classes describe appearance only; they do not supply player identity resolution, network state, blip positioning, map projection, or mask membership.

### Part 4

#### `NET_PLAYER1_AND_NET_PLAYER2.as`

Class: `com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER2`, extends `ColourMeBlip`.

- Constructor calls `super.addColour(28, 29)`.
- Inner layer uses HUD colour ID 28; outer layer uses HUD colour ID 29.

#### `NET_PLAYER1_AND_NET_PLAYER3.as`

Class: `com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER3`, extends `ColourMeBlip`.

- Constructor also calls `super.addColour(28, 29)`.
- Inner layer uses HUD colour ID 28; outer layer uses HUD colour ID 29.
- Although the class names describe different player combinations, the supplied constructors use the same colour pair. Do not infer different visual output from the names alone.

#### `RP_ICON.as`

Class: `com.rockstargames.gtav.minimap.RP_ICON`, extends `ColourMeBlip`.

- Constructor calls `super.addColour(HUD_COLOUR_WHITE, HUD_COLOUR_FREEMODE)`.
- The inner layer uses the white HUD colour; the outer layer uses the freemode HUD colour.
- This confirms that `ColourMeBlip.addColour` accepts named `HudColour` constants as well as numeric IDs.

#### `StealthBlip.as`

Class: `com.rockstargames.gtav.minimap.StealthBlip`, extends `MovieClip`.

- Declares `onEnterFrame` and assigns it in the constructor using `mx.utils.Delegate.create(this, this.mainLoop)`.
- `mainLoop()` checks whether `_currentframe >= _totalframes`.
- Once the final frame is reached, it calls `killSelf()`; `killSelf()` removes the clip with `removeMovieClip()`.
- This is a self-removing timeline-animation lifecycle. It does not establish how the clip is created, positioned, or masked.

#### `WantedRadiusBlip.as`

Class: `com.rockstargames.gtav.minimap.WantedRadiusBlip`, extends `MovieClip`.

- Declares child clips `wantedBlue` and `wantedRed`, interval handle `wantedRadiusInterval`, and initializes `redVis = true`.
- Constructor hides `wantedBlue` and starts `setInterval(this, "wantedColour", 500)`.
- Each `wantedColour()` call alternates `redVis` and sets the red and blue child visibility to opposite values.
- The result is a red/blue alternating wanted-radius presentation with a 500 ms interval.
- The supplied class does not show interval cancellation or teardown handling. Do not assume cleanup behavior that is not present in this source.
- This is separate from health-bar flashing, low-air warning animation, and radar mask/clipping logic.

### Parts 3–4 combined findings and evidence limits

- The supplied classes expand the `ColourMeBlip` palette inventory and confirm several exact inner/outer colour pairs. Keep these pairs as distinct class-specific data; do not normalize classes solely from their names.
- `StealthBlip` and `WantedRadiusBlip` demonstrate two different animation lifecycles: frame-completion self-removal and interval-driven alternating child visibility.
- The source confirms the 500 ms wanted-radius toggle interval, but does not establish whether the interval is cleared elsewhere by the owning timeline or movie.
- None of these classes provides the map's world-to-screen projection, the blip's screen-space transform, parent-chain membership, or proof that the relevant clip is covered by `TIMELINE.mapMask`.
- These findings supplement the existing symbol inventory; they do not justify replacing the game's blip update/rendering system with manually recreated icons.

## Modified GFX JPEXS export — Part 5 (2026-12-31)

The user supplied these ActionScript classes from the same modified gameplay `minimap.gfx` export discussed in the preceding parts. This record captures technical findings only; it deliberately does not repeat the user's local export-directory paths or copy raw `.as` files into the repository.

### `ROUND_DECIMAL_PLACES.as`

Class: `com.rockstargames.gtav.utils.ROUND_DECIMAL_PLACES`.

- Static method `roundDecimals(numIn, decimalPlaces)` defaults `decimalPlaces` to 2 when omitted.
- Converts the input to a string, finds the final decimal point, and if one exists returns `parseFloat` of the substring ending after the requested number of fractional digits.
- Despite its method name, this is truncation of the decimal string, not mathematical rounding. For example, a decimal representation such as `12.349` with two places is reduced to `12.34`, not rounded to `12.35`.
- If no decimal point is present, it returns `parseFloat` of the original string.
- Because the implementation operates on `Number.toString()` output and searches for a literal period, it is not a general-purpose decimal quantizer. Scientific notation and unusual numeric inputs are not explicitly handled.
- No supplied call site establishes which minimap values use this helper; do not assume it participates in meter normalization or radar geometry.

### `GameInterface.as`

Class: `com.rockstargames.ui.game.GameInterface`.

- Defines interface type constants: `GENERIC_TYPE=0`, `SCRIPT_TYPE=1`, `HUD_TYPE=2`, `MINIMAP_TYPE=3`, `WEB_TYPE=4`, `CUTSCENE_TYPE=5`, `PAUSE_TYPE=6`, `STORE=7`, `GAMESTREAM=8`, `SF_BASE_CLASS_VIDEO_EDITOR=9`, `SF_BASE_CLASS_MOUSE=10`, and `SF_BASE_CLASS_TEXT_INPUT=11`.
- Static `call()` forwards its complete argument list through `flash.external.ExternalInterface.call.apply(null, arguments)`.
- This establishes a generic ActionScript-to-external-interface forwarding wrapper and the numeric interface-type identifiers.
- It does not expose the external/native function names, caller sites, parameter types, parameter ordering, or the native implementation behind any minimap meter method. In particular, the presence of `MINIMAP_TYPE=3` does not prove that a given `ExternalInterface.call` targets a particular active minimap instance.

### TweenStar easing classes

The supplied package includes these classes:

- `Back`: `easeIn`, `easeOut`, and `easeInOut`, with optional overshoot parameter `s` defaulting to `1.70158`.
- `Circ`: circular easing variants based on square-root curves.
- `Cubic`: cubic easing variants.
- `Linear`: `easeNone`, `easeIn`, `easeOut`, and `easeInOut`; all use linear interpolation.
- `Quad`: quadratic easing variants.
- `Quart`: quartic easing variants.
- `Sine`: sinusoidal easing variants.

These are generic interpolation functions taking the usual elapsed-time, start-value, change, and duration arguments (with the Back variants also accepting the optional overshoot parameter). Their presence confirms that the package contains a reusable easing library. It does not establish that a specific minimap, health, armour, ability, or air animation calls any particular easing function; that requires tracing actual tween construction and call sites.

### Part 5 interpretation boundaries

- The decimal helper's name is misleading: its implementation truncates a textual decimal representation rather than rounding.
- `GameInterface` confirms a generic external-call forwarding point, not the native ABI contract. Do not infer native parameter types or order from ActionScript signatures or argument counts alone.
- The easing classes are available utility functions, not evidence of which easing curve is used by a particular HUD animation.
- These files do not resolve map/blip/GPS mask ancestry, engine-side meter state sources, or native call sites.

## Part 2 — minimap package

JPEXS path:
`jpexs\minimap.gfx wyłaczone elementy minimapy radaru\scripts\__Packages\com\rockstargames\gtav\minimap`

#### `AltimeterColour.as`

Class: `com.rockstargames.gtav.minimap.AltimeterColour`, extends `MovieClip`.

- Constructor obtains the HUD purple colour (`HUD_COLOUR_PURPLE`) and colourises `colour_panel` with alpha 35.
- `Recolor(colour)` repeats the operation using the requested HUD colour identifier, still with alpha 35.
- This is an aircraft-altimeter panel colour helper; it is not the health/armour/ability/air meter controller.

#### `AP_ICON.as`

Class: `com.rockstargames.gtav.minimap.AP_ICON`, extends `ColourMeBlip`.

- Constructor calls `addColour(HUD_COLOUR_WHITE, HUD_COLOUR_PINK)`.
- The two colours apply to the inherited inner and outer icon layers through `ColourMeBlip`.

#### `ColourMeBlip.as`

Class: `com.rockstargames.gtav.minimap.ColourMeBlip`, extends `MovieClip`.

- Exposes `innerMC` and `outerMC`.
- `addColour(innerColour, outerColour)` resolves each HUD colour using `HudColour` / `Colour.setHudColour`, then calls `Colour.Colourise` separately on the inner and outer child clips.
- This establishes a reusable two-layer colourisation mechanism for blip artwork. It does not establish icon coordinates, map projection, clipping, or native blip updates.

#### `GREEN_AND_FRIENDLY.as`

Class: `com.rockstargames.gtav.minimap.GREEN_AND_FRIENDLY`, extends `ColourMeBlip`.

- Calls `addColour(18, 118)`: inner HUD colour ID 18, outer HUD colour ID 118.

#### `GREEN_AND_NET_PLAYER1.as`

Class: `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER1`, extends `ColourMeBlip`.

- Calls `addColour(18, 28)`: inner HUD colour ID 18, outer HUD colour ID 28.

### Part 1–2 interpretation boundaries

- These classes document symbol identifiers, satnav state names, and HUD-colour application to blip child layers.
- They do not expose the active timeline parent chain, the runtime mask ancestry, map/blip renderer ownership, native method callers, or screen-space transforms.
- The `Blips.as` array is useful as a compatibility inventory: a future implementation must not replace the original blip system with a hand-maintained subset of icons.
- The satnav LUT confirms the twelve named turn states that the Scaleform side can display, but does not tell us how the game selects or positions them.
- No raw exported source files were added to the repository; only these findings and their JPEXS provenance are recorded.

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
6. Whether the pasted source text exactly matches the supplied modified gameplay GFX binary.

## Existing source material to continue analyzing

The user has already supplied source text outside the `gtav/minimap` package. This includes `MINIMAP_MAIN_MAP.as`, `frame_1/DoAction.as`, `FOG_MC.as` / `TXD_MC.as` registration material, `minimap_fogOfWar_txd_loader.as`, and `minimap_txd_loader.as`. Continue analysis from the existing conversation material and repository notes; do not ask the user to resend these sources.

The user also supplied the December 29 JPEXS symbol inventory (Parts B–F and follow-up observations), already consolidated below, and the `radarmasksm` / `radarmasklg` previews, whose tracked repository copies are in `assets/`. Do not request these materials again.

The remaining technical questions are not a request for more user files: identify the engine-side/native update path and argument contracts, resolve runtime ownership/ancestry and clipping of map/blip/GPS content, and validate the target-build relationship between source text and binary movie. Continue by extracting every usable fact from the supplied source and inventory before treating any evidence as unavailable.

Do not spend time collecting more one-off blip colour classes unless a later finding specifically requires them.

## Implementation constraints for GTa4StyleRadar

- Keep the original GTA V map, blip, GPS, and Scaleform behavior as the foundation.
- Preserve the original health/armour presentation and contextual ability/air handoff.
- Keep the original low-health and low-air warning behavior unless later verified evidence requires a build-specific adaptation.
- Treat the user-supplied modified gameplay `minimap.gfx` as a core candidate integration asset. Inspect and compare it with the original before packaging; if its mask/layout changes are validated, manual installation may be required. Do not patch GFX at runtime, and keep `minimap_main_map.gfx` plus pause-menu map assets untouched.
- Do not modify pause-menu maps; the project scope remains the gameplay HUD radar only.
- Treat this document as analysis evidence, not approval for runtime hooks. Any runtime integration still requires build-matched verification and fail-safe handling for unknown builds.

## Target original-versus-modified ActionScript comparison: evidence unavailable

The user supplied complete original and modified `MINIMAP.as` source texts, and their source-level differences are recorded in `MINIMAP_AS_MODIFIED_SOURCE_NOTES.md`. The unresolved point is not whether the source texts were supplied: it is whether those pasted texts are tied to a specific target `minimap.gfx` binary hash and exact Legacy build. Do not state that the source pair is missing. Runtime Scaleform calls remain experimental, and their effect on the active Legacy gameplay HUD has not been established.

A public reference decompile contains separate visibility methods; those are comparative examples only. Do not treat their presence or behavior as proof that the user's target build exposes the same methods.

## External Scaleform visibility references (cross-build evidence)

Community references corroborate that the `minimap` Scaleform owns status UI while the radar engine owns map content, blips, player arrow and GPS. They document two common health/armour suppression approaches:

- CritteR's Cfx Forum guide (April 13, 2024) demonstrates replacing `SETUP_HEALTH_ARMOUR` with a golf-clip attachment and, separately, repeatedly calling `SETUP_HEALTH_ARMOUR(3)` through a requested `minimap` handle. A January 2026 follow-up reports that the first approach can remove the distance indicator; it recommends hiding `HEALTH_ARMOUR_BAR_MC` explicitly to preserve it. Reference: https://forum.cfx.re/t/how-to-remove-the-health-and-armour-bars-from-the-minimap-both-gfx-edit-and-lua-code-methods/5226665
- JG Scripts' September 2, 2025 guide keeps the satnav attachment when replacing `SETUP_HEALTH_ARMOUR`, but still requires a modified `minimap.gfx`. Reference: https://blog.jgscripts.com/hiding-health-armour-bars-minimap-gfx
- A September 2026 FiveM Scaleform guide describes `REQUEST_SCALEFORM_MOVIE("minimap")` as returning a handle to the running HUD movie, and explains that `SETUP_HEALTH_ARMOUR(3)` switches to the golf layout. It also notes that the game may rebuild the movie and reapply its own layout. Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

These are cross-build references, not proof of identical behavior across GTA V Legacy builds. The user's supplied modified source is the primary source for the visibility-method distinctions: it exposes separate health/armour, ability, and air controls, while the class also retains distinct map, blip, satnav and GPS-related methods. This supports selective clip handling, but does not establish native-side callers or prove that a particular GFX binary has the same hierarchy. Do not blindly replace the layout with `SETUP_HEALTH_ARMOUR(3)`; doing so may change satnav or attach a different status layout.

The current ASI submits `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` during gameplay. On the initial land/underwater handoff it calls `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`. Underwater it repeats that pair to suppress the original air update; on land it reasserts `SET_ABILITY_BAR_VISIBLE(false)` during gameplay. The land ability value comes from the guarded read-only single-slot/dual-slot structure resolver. Underwater air is obtained separately from the native remaining-time value normalized against a per-dive baseline. Acceptance of any Scaleform call is not proof that the visible HUD clip is hidden; visual confirmation remains outstanding.

## Empty-meter colour evidence boundary

The supplied source material identifies the trough symbols `healthTrough`, `armourTrough`, `abilityTrough` and `airTrough`, but the available text does not include their timeline fill records or numeric colour transforms. The numeric empty-state colours therefore remain unresolved. The renderer now has separate per-meter trough layers, but production alpha stays zero until those exact values are extracted from the target GFX; no guessed or synthesized trough colours are permitted.

## Consolidated JPEXS symbol and asset inventory supplied by the user

This section consolidates the user's December 29 JPEXS inspection notes (Parts B–F and follow-up observations). These findings were already supplied in the project conversation and must be treated as existing research; do not ask the user to repeat the symbol search or resend the same inventory.

### Status-meter symbols and hierarchy

The movie contains the status-layout symbols:

- `HEALTH_ARMOUR_ABILITY_SMALL`
- `HEALTH_ARMOUR_ABILITY_BIG`
- `GOLF`

They are exported timeline/character symbols, not ActionScript classes. JPEXS lists scripts as separate `.as` files (for example `altimeter_colour.as`); the absence of a script named after a status symbol is expected and does not mean the symbol is missing.

The reported common status layout contains:

- `bar_bg`
- `healthArmourMC`
  - `healthTrough`
  - `armourTrough`
  - `healthBarRed`
  - `healthBar`
  - `armourBar`
- `abilityMC`
  - `abilityTrough`
  - `abilityBar`
  - `barGlowMC`
  - `abilityBarGlowPointMC`
- `airMC`
  - `airTrough`
  - `airBar`
  - `airBarRed`
- `wantedOverlaySP`
- `healthHitMC`
- `minimapFlashMC`

The user reported the same major health/armour/ability/air indicator groups in the `GOLF` symbol. Therefore, `GOLF` must not be assumed to be a meter-free replacement. The target `MINIMAP.as` setup branch and the symbol contents must be considered together: type 3 follows the big status-container path and additionally attaches `GOLF` in the user's target source. This is not equivalent to proof that the standard meter artwork is hidden.

### Other minimap symbols and components recorded

The user's inventory also included the following elements:

- **Masks:** `mapMaskSquare`, `mapMaskSquareBig`, `mapMaskSquarePause`, `mapMaskGolf`, and `mapMaskGallery`. These names identify distinct mask symbols; names alone do not prove which runtime display instances consume them.
- **Blip/map structure:** `blipLayer`, `blipContainer`, crosshair, and `blipLabel`. This is symbol/hierarchy evidence, not proof of the complete engine-side world-to-radar projection or perimeter clamp.
- **Satnav:** a navigation clip with frame labels `BLANK`, `FORWARD`, `BACK`, `LEFT`, `RIGHT`, `SLIPROAD_LEFT`, `SLIPROAD_RIGHT`, `DIAGONAL_LEFT`, `DIAGONAL_RIGHT`, `MERGE_LEFT`, `MERGE_RIGHT`, and `U_TURN`, plus `distanceTF`.
- **Depth / underwater-related display:** `depth_bar` with `distanceToFloorTF` and `distanceToSurfaceTF`, and `depthIndicator`.
- **Aircraft instruments:** `altimeterVertical`, `altimeterHorizontal`, `altimeterIndicator`, `altimeterTicks`, `altimeterWarning`, `stallwarning`, and `stallTF`.
- **Other contextual indicators:** `sonar`, `stealth_blip_sonar`, `stealth_blip_sonar_fill`, and `gang_area_1` through `gang_area_41`.
- **Icon/texture inventory:** radar and blip symbol families (`radar_*` and `blip_*`), including the reported pickup, weapon, navigation, player-position, police-chase, and scuba-gear icon families, plus related DDS texture entries.

The user separately recorded five vector-mask names in both `minimap.gfx` and `minimap_main_map.gfx`. The latter movie is a shared-context asset and remains read-only under the project boundary; do not infer that the presence of similarly named masks makes it safe to modify.

### Additional file-format and export observations

- The inspected GFX files were identified in the user's JPEXS notes as SWF8 / Scaleform GFx 4.x with ActionScript 2.0.
- The relevant inspection model is therefore the exported symbol/character table, MovieClip hierarchy, timeline frames/actions, and AS2 method declarations—not guessed executable offsets.
- The user's initial symbol inventory was a textual/visual JPEXS inspection, not a byte-for-byte binary extraction manifest. The exact `minimap.gfx` file hash and originating game build were not recorded in the retained evidence. Do not claim build-matched binary provenance.
- The initial broad symbol dump was truncated before the complete `DoInitAction` / `DoAction` material. Later separately supplied `MINIMAP.as` fragments provide the method-level facts recorded earlier in this document; the truncated dump itself must not be treated as a complete script export.

### What remains genuinely unresolved

The existing inventory is useful and should not be recollected. Remaining gaps are narrower:

1. Exact numeric root transforms, registration points, bounds, and nested transforms for each small, big, and golf status instance.
2. Frame-by-frame visibility and layering behavior of the status symbols, especially the `GOLF` symbol in the type-3 layout.
3. Exact mapping from the named mask symbols to active gameplay HUD instances and whether all live blip/GPS layers share the same clipping path.
4. Engine-side call sites and native argument types/order for the meter methods.

Do not ask the user to find the three symbol names again. Work from this recorded inventory and the already supplied source fragments; only request genuinely missing evidence if it becomes essential after the repository-side analysis is exhausted.

## Meter symbol placement: evidence still missing

The additional user-supplied JPEXS snippets narrow the timeline evidence but do not provide the meter transforms:

- `GameInterface.as` defines interface-type constants (including `HUD_TYPE=2` and `MINIMAP_TYPE=3`) and forwards calls through `ExternalInterface.call.apply(null, arguments)`. It contains no minimap meter clip paths, parent placement, or numeric transforms.
- The minimap root timeline action constructs `TIMELINE = new com.rockstargames.gtav.minimap.MINIMAP(this)` and stops the timeline.
- `DefineSprite_677_radar_lower` and `DefineSprite_687_radar_higher` toggle `_parent.main_blip._visible` off at frame 1 and on at frame 16.
- `DefineSprite_682_radar_level` only stops its timeline.

These actions concern the `main_blip` visibility and radar-level timeline. They do not establish the position or transform of the health, armour, ability, or air meter clips.

The ActionScript controller identifies the small and expanded meter symbol names and their child clip hierarchy, but the exact screen-space placement still comes from the relevant GFX timeline/symbol data. The available snippets do not establish the root transforms, registration points, bounds, or nested clip transforms for `HEALTH_ARMOUR_ABILITY_SMALL`, `HEALTH_ARMOUR_ABILITY_BIG`, or the `GOLF` layout. The `frontend.xml` radar rectangles describe radar layout, not the meter clip placement, and must not be reused as guessed meter sample coordinates.

### Required evidence before pixel-sampling integration

Obtain the target-build JPEXS timeline/symbol information for the three symbols above, including:

1. root symbol bounds and registration point;
2. root clip position, scale, and rotation in its parent;
3. nested transforms for `healthArmourMC`, `abilityMC`, and `airMC`;
4. the parent placement used by the small and expanded radar modes;
5. any frame-specific transform or visibility actions affecting those clips.

Record the originating game build and the exact `minimap.gfx` identity for the export. Until this evidence is available, do not hardcode meter pixel coordinates or infer them from the radar mask rectangle.


## ASI-side selective visibility integration

The ASI does not patch or replace Scaleform movies at runtime. The user-supplied modified gameplay `minimap.gfx` remains a candidate manual integration asset pending binary comparison and validation; keep the original for rollback and leave pause-menu map assets untouched. The supplied source material establishes three separate visibility operations:

- `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` hides the health/armour bar clip.
- `HIDE_AIR_BAR()` hides the oxygen clip and runs the movie's original rescaling logic.
- `SET_ABILITY_BAR_VISIBLE(false)` hides the ability parent clip, including its glow children, after any air-bar rescaling.

The health/armour setter is submitted during gameplay. On the initial land/underwater handoff, the runtime calls `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`. Underwater it repeats that pair to suppress the original air update; on land it reasserts the ability visibility setter. The land ability value comes from the guarded read-only structure resolver, not pixel sampling. Do not claim full visual suppression is confirmed until the original clips have been checked in game.

The previous HIDE_HEALTH_ARMOUR() / SHOW_HEALTH_ARMOUR() probe is not repeated, and no unverified glow-method names are invoked. Even for the health/armour setter, a successful Scaleform BEGIN only proves that the native accepted the request; active movie identity and visible suppression require in-game confirmation. Pause-map isolation also remains unverified.


## Binary GFX audit — external blip atlas references (2027-01-01)

A read-only parser of the tracked modified `assets/minimap.gfx` confirms a GFX v10 header and enumerates its top-level Scaleform tags, exported symbols, and custom external-image records. The current file is 210,021 bytes and contains 792 `ExportAssets` entries, 881 `DefineSprite` definitions, 601 shape definitions, seven embedded bitmap definitions, and two `ImportAssets2` font imports.

Scaleform custom tag 1009 contains these three external blip texture references:

| GFX texture ID | Symbol name | External DDS filename | GFX-declared dimensions |
|---:|---|---|---:|
| 3 | `blips_texturesheet_NG_2` | `blips_texturesheet_NG_2.dds` | 1024 × 1024 |
| 4 | `blips_texturesheet_NG` | `blips_texturesheet_NG.dds` | 1024 × 1024 |
| 5 | `blips_texturesheet` | `blips_texturesheet.dds` | 512 × 256 |

The compiled shape-fill inventory confirms that **all three blip texture IDs (3, 4 and 5) are referenced by bitmap fills**, not merely declared. They are part of a larger set of eight external images used by the movie; the inspector report includes the per-image reference counts. The shape inventory also contains 279 solid fills, 5 linear gradients, 417 repeating bitmap fills and 11 clipped bitmap fills. These counts describe the current checked-in GFX asset, not a fixed limit for future game assets or add-on blips.

The repository's third extracted DDS is named `blips_texturesheet_ng_3.dds` and its DDS header is 1024 × 512. The modified GFX instead names its third external image `blips_texturesheet.dds` and declares 512 × 256. The relationship between these names/dimensions is **not established**. Do not silently rename, alias, omit, or substitute either resource. The three repository DDS files remain preserved as analysis references only; they are not included in the release package and are not runtime dependencies.

The GFX export table also contains the `radar_*` symbol inventory. Some exported radar symbols are timeline sprites with shared child symbols; for example, `radar_ap` references two child character IDs, while many ordinary radar exports reuse a shared child sprite. These character IDs are Scaleform character IDs, not native GTA V blip sprite IDs and not atlas UV coordinates.

The user's supplied `Blips.as` method returns an ordered array of symbol-name strings and preserves duplicate entries such as repeated `radar_empty` and `radar_mp_crew`. The public Cfx extraction guide explicitly identifies each array position as the Blip ID used by scripts. Therefore the zero-based array index is the native sprite ID for this ordered list; repeated names at different indices remain separate IDs. The inspector extracts the ordered array from compiled GFX ActionScript bytecode and cross-references names against exports. This establishes sprite ID → symbol name / Scaleform export mapping, but not atlas sheet and UV coordinates or the engine's rendering path.

Run it with the modified movie and the repository atlas folder:

```powershell
python tools/inspect_gfx_blip_assets.py assets/minimap.gfx --atlas-dir assets/gta5_blips --blips-as path\\to\\Blips.as --output blip-gfx-report.json
```

This audit does not decode atlas UV rectangles, prove which game-side renderer consumes each image, or implement blip rendering. It records the actual names and symbol dependencies present in the user's modified GFX without inventing a native sprite-ID mapping.


## Expanded shape/timeline inventory (2027-01-01)

The read-only inspector now snapshots the root timeline and each parsed `DefineSprite` display list at every `ShowFrame`. It records frame labels, character placements, update-only placement tags, and removals, then follows nested sprites to identify which shape definitions are reachable from the root timeline. Static and morph-shape definitions are both included. These paths preserve frame indices and display-list depths, and decode each placement's local Scaleform matrix (scale, skew/rotation terms, and translation in twips/pixels). Local matrices are now composed along each nested sprite path and from the root-timeline placement; local colour transforms are composed through nested placements. Shape fill inventories preserve solid RGBA colours and linear/radial/focal gradient matrices and stops. Bitmap fill records expose their referenced bitmap/texture IDs, bitmap matrices, and the actual straight/curved shape edges using each fill. The inspector inverts the SWF BitmapMatrix to recover texture-pixel edge paths and normalized UV bounds when external texture dimensions are known. The axis-aligned UV bounds are only a summary; the per-edge paths preserve the shape boundary. LineStyle stroke records now include width, colour/fill metadata, cap/join flags and the edges that use each stroke. Parent placement transforms are still separate from the local texture-pixel paths, and mask inheritance remains unresolved, and a placement path is not proof that a symbol is visible in every game state.

## Compiled modified-GFX blip and mask structure — binary audit

This section is based on the repository's modified \`assets/minimap.gfx\` binary, not an original unmodified movie. The read-only inspector and its tests now record these structures:

- The exported \`blipContainer\` symbol is character ID 125; its timeline contains \`blipLayer\` character ID 124.
- The exported \`blipLayer\` symbol is character ID 124; its timeline contains child character ID 123.
- The main minimap ActionScript bytecode contains references to \`CONTENT\`, \`mapMask\` and \`setMask\`.
- The movie also retains the \`SET_MASK\` and \`MINIMAP_MASK\` identifiers. The source-level \`MINIMAP.as\` notes separately describe \`SET_MASK(maskMC)\` as storing the supplied clip in \`MINIMAP_MASK\`; this does not prove how the stored value is used.
- The binary inspector verifies the above references and the \`blipContainer\` → \`blipLayer\` relationship after the release catalog patch.

**Evidence boundary:** this confirms that the modified movie retains a blip display structure and mask-related ActionScript references. It does not prove that \`blipContainer\` is a child of \`CONTENT\`, identify the runtime source or geometry of \`mapMask\`, or establish that every icon, label and GPS element is clipped by that mask. The string \`mapMask\` is not currently identified as an exported symbol in the inspected movie's ExportAssets table. Do not equate \`mapMaskSquare\` or the \`radar_mask\` blip symbol with the gameplay mask without further evidence.

The design consequence is to preserve the original blip containers, ordered \`Blips\` array, mask-related methods and external atlas references. Do not replace them with a separate D3D11 icon renderer or a guessed circular clip. The actual native-to-Scaleform handoff and active mask object remain under investigation.


## Built-in minimap symbols and icon presentation — explicit preservation requirement

The modified `minimap.gfx` is not merely a mask/controller wrapper. It also contains Scaleform symbol definitions, exported clips, classes, and timeline relationships used by the game's minimap presentation. The user's reminder explicitly identifies visible built-in marker families including police markers, weapon markers, and other item/pickup markers. The ordered `Blips.getListOfBlips()` catalogue includes these and many additional families (shops, services, missions, vehicles, player/faction/activity states, and later content).

Preserve the complete original symbol catalogue and the GFX-side presentation path. Do not reduce the work to drawing native blip handles over the radar, and do not assume every visible icon is a standalone bitmap embedded directly in the GFX. Some symbols are Scaleform exports/classes or timeline clips which resolve their artwork through the game's live `minimap.ytd` texture dictionary (including the original blip texture sheets). The exact per-symbol dependency chain—exported symbol, class/timeline clip, texture reference, and runtime caller—must be traced before changing or replacing any part of it.

In particular:
- retain police/wanted, weapon, pickup/item, mission, shop, service, vehicle, player/faction/activity and other built-in marker families;
- preserve original symbol names, array order, duplicate entries, exported character relationships, class behavior, transforms, colour/alpha effects and visibility logic;
- retain references to all original texture-sheet families and let the running game resolve its own current texture dictionary;
- do not replace these with custom-drawn approximations or a reduced hand-maintained icon set;
- distinguish the GFX's built-in symbol/timeline presentation from native blip-handle enumeration. Both are part of the full system and must be understood together.

The current native blip snapshot remains diagnostic only. It does not prove that the GFX's built-in police/weapon/item markers have been reproduced, nor that all of their timeline, texture, label, priority, or clipping behavior has been captured. This remains an explicit research and preservation task.


## Custom blip catalogue extension and GFX compatibility boundary (2027-01-01)

Public Addon-Blips examples show that a genuinely new icon can be added by exporting its Scaleform symbol and appending its name to the ordered `Blips.getListOfBlips()` array; the array index is then the sprite ID used by scripts. The runtime movie catalog therefore remains the source for sprite-ID-to-symbol mapping, but it does not limit native handle enumeration.

The existing `patch_minimap_gfx_asset_catalog.py` tool can inject the read-only `GET_ASSET_ARRAY_COUNT` helper into a target movie when it can uniquely identify that movie's `GET_ASSET_ARRAY` / `Blips.getListOfBlips` helper. It preserves the target movie's existing bytecode and array entries. It does **not** merge two independent GFX files, import third-party exports, or resolve conflicts between separate minimap replacements. A third-party GFX that adds symbols must therefore be merged into the radar's modified movie before the count helper is injected; automatic arbitrary-GFX merging is not currently implemented. If a custom sprite ID is absent from the active movie's catalog, the global native blip-info iterator still captures its handle and marks the sprite ID as outside the catalog; resolving that ID to an exported Scaleform symbol or custom texture remains a separate task.

The `Custom Blips` script-style case (creating, editing, and removing native blip handles while choosing existing sprite IDs) is distinct from adding brand-new Scaleform symbols. The global native blip-info iterator discovers active handles even when their sprite IDs are outside the current movie catalog; the catalog still only maps known IDs to exported Scaleform symbols. Neither fact proves that custom texture dictionaries or an independently replaced GFX movie are integrated. A public GTA V native example documents the `_GET_BLIP_INFO_ID_ITERATOR` → `GET_FIRST_BLIP_INFO_ID` / `GET_NEXT_BLIP_INFO_ID` sequence for all existing blips: https://forum.cfx.re/t/remove-player-blips-without-disabling-scripthook/43917. The standalone Legacy target still requires in-game confirmation.
