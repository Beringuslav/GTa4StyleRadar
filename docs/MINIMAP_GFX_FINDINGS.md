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

**Still unknown:** this class does not reveal who calls `SET_AIR_BAR`, where its 0–100 value comes from, how the game decides when to show/hide air, or how raw underwater-breath time is converted to the Scaleform percentage. Do not infer a maximum breath duration or derive a percentage from a guessed constant.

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

## Original vs modified `MINIMAP.as`: meter visibility comparison

The user supplied the original `MINIMAP.as` first and then the modified version. The relevant comparison concerns visibility control for the original meter artwork; it does not imply that the minimap content, blips, or GPS are disabled.

### Confirmed method-level difference

- In the original class, `SHOW_HEALTH_ARMOUR()` restores the health/armour bar clip by setting `HEALTH_ARMOUR_BAR_MC._visible = true` when it is hidden.
- In the modified class, the same method instead assigns `HEALTH_ARMOUR_BAR_MC._visible = false`. Consequently, a normal call intended to show the health/armour bars keeps that clip hidden.
- `HIDE_HEALTH_ARMOUR()` hides the same clip in both versions.

This is a deliberate-looking visibility override in the modified source and is the clearest confirmed difference relevant to suppressing the original health/armour artwork.

### Original update methods versus visual visibility

The user-provided comparison demonstrates that meter value updates and meter artwork visibility are separate concerns. The original `SHOW_HEALTH_ARMOUR()` makes the health/armour clip visible; the modified version changes that assignment to false, while the update methods remain present. Hiding a clip therefore does not, by itself, remove the game's value-update logic.

A separate public build-3889 decompile exposes `SET_HEALTH_ARMOUR_BAR_VISIBLE`, `SET_ABILITY_BAR_VISIBLE`, `HIDE_HEALTH_ARMOUR`, `SHOW_HEALTH_ARMOUR`, and `HIDE_AIR_BAR`. These methods provide useful examples of original Scaleform visibility control, but their exact presence and behavior must be confirmed in the user's target export before use. The ability visibility method also participates in the original flash/queued-visibility behavior, and the air hide method calls the original rescaling logic; do not replace these with a generic parent-clip hide.

### Other meter visibility paths in the modified source

The modified class still contains separate display clips for:

- `HEALTH_ARMOUR_BAR_MC` — health and armour bars/troughs.
- `ABILITY_BAR_MC` — special-ability bar and glow effects.
- `AIR_BAR_MC` — air/oxygen bar and warning animation.
- `HEALTH_ARMOUR_ABILITY` — parent layout clip containing these elements.

The modified source retains the existing methods that update these clips, including `SET_HEALTH_ARMOUR_BAR_VISIBLE`, `SET_ABILITY_BAR_VISIBLE`, `SET_AIR_BAR`, and `HIDE_AIR_BAR`. Their presence means the value-update and contextual ability/air logic remains in the Scaleform controller; hiding a visual clip is not equivalent to disabling its data source.

The modified `SETUP_HEALTH_ARMOUR` initially sets `HEALTH_ARMOUR_ABILITY._visible = false`. This is an observation in the supplied modified source. Do not treat it as a confirmed difference from the original unless a same-build source comparison establishes that the original assignment differs.

### Implications for GTa4StyleRadar

1. Preserve the original map content and navigation flow. Do not hide `CONTENT`, alter `mapMask`, remove the health container, or disable the whole radar to suppress meter artwork.
2. Treat meter visibility as a separate concern from meter value updates. The game's Scaleform calls may continue updating health, armour, ability, and air values while their visual clips are hidden.
3. The modified `SHOW_HEALTH_ARMOUR()` behavior is a useful reference for the desired selective suppression result. The ASI should reproduce that outcome without requiring users to install a modified `minimap.gfx`.
4. The modified ActionScript is evidence of Scaleform-side behavior only. It does not establish a native standalone API or prove that native code can safely invoke these methods.
5. The reported preservation of map, blips, and GPS is user-observed behavior of the modified movie; it is not a binary diff or proof that every map element shares one clipping path.




## External Scaleform visibility references (cross-build evidence)

Community references corroborate that the `minimap` Scaleform owns status UI while the radar engine owns map content, blips, player arrow and GPS. They document two common health/armour suppression approaches:

- CritteR's Cfx Forum guide (April 13, 2024) demonstrates replacing `SETUP_HEALTH_ARMOUR` with a golf-clip attachment and, separately, repeatedly calling `SETUP_HEALTH_ARMOUR(3)` through a requested `minimap` handle. A January 2026 follow-up reports that the first approach can remove the distance indicator; it recommends hiding `HEALTH_ARMOUR_BAR_MC` explicitly to preserve it. Reference: https://forum.cfx.re/t/how-to-remove-the-health-and-armour-bars-from-the-minimap-both-gfx-edit-and-lua-code-methods/5226665
- JG Scripts' September 2, 2025 guide keeps the satnav attachment when replacing `SETUP_HEALTH_ARMOUR`, but still requires a modified `minimap.gfx`. Reference: https://blog.jgscripts.com/hiding-health-armour-bars-minimap-gfx
- A September 2026 FiveM Scaleform guide describes `REQUEST_SCALEFORM_MOVIE("minimap")` as returning a handle to the running HUD movie, and explains that `SETUP_HEALTH_ARMOUR(3)` switches to the golf layout. It also notes that the game may rebuild the movie and reapply its own layout. Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

These are cross-build references, not proof of identical behavior in the target GTA V Legacy build. The user's supplied target-specific source remains authoritative: its `GOLF` symbol contains status-meter groups, and the modified source hides the relevant clips while preserving map, blips and GPS. Do not blindly replace the target layout with `SETUP_HEALTH_ARMOUR(3)`; doing so may change the satnav or attach a different status layout.

The current ASI submits only `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` from the script thread while gameplay radar is active. It deliberately leaves the ability and air clips visible because their rendered fills are the current read-only source for the third ring segment. `HIDE_AIR_BAR()` and `SET_ABILITY_BAR_VISIBLE(false)` are confirmed methods in the supplied source material, but they are not currently invoked by the runtime. Acceptance of the health/armour Scaleform call is not proof that the visible HUD clip is hidden; visual confirmation in the target game remains outstanding.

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

The ASI does not copy or modify the movie. The supplied source material establishes three separate visibility operations:

- `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` hides the health/armour bar clip.
- `HIDE_AIR_BAR()` hides the oxygen clip and runs the movie's original rescaling logic.
- `SET_ABILITY_BAR_VISIBLE(false)` hides the ability parent clip, including its glow children, after any air-bar rescaling.

Only the health/armour setter is currently integrated. It is submitted from the script thread while gameplay radar is active. The ability and air methods are intentionally not called yet: the current third-meter sampler needs their original rendered fills to remain visible, and no continuous value-acquisition mechanism independent of those clips has been implemented. Do not describe the original ability/oxygen artwork as hidden or claim full original-meter suppression.

The previous HIDE_HEALTH_ARMOUR() / SHOW_HEALTH_ARMOUR() probe is not repeated, and no unverified glow-method names are invoked. Even for the health/armour setter, a successful Scaleform BEGIN only proves that the native accepted the request; active movie identity and visible suppression require in-game confirmation. Pause-map isolation also remains unverified.
