# Scaleform UI support-library research

## Purpose and evidence boundary

This document records the ActionScript 2.0 support classes supplied as text from the JPEXS export of the GTA V minimap Scaleform resources. It is a running research record: additional classes from the same package may be appended after they are reviewed.

The evidence is limited to the source text supplied for inspection. The original binary movie, export byte hashes, extraction metadata, and exact originating game build have not been independently verified here. Do not infer the origin or universal compatibility of supplied exports from the user's installation; each binary must be matched and validated separately.

The summaries below describe the visible ActionScript behavior. They do not prove native/game-side call sites, runtime hook availability, renderer behavior, or compatibility with every GTA V build. No Rockstar ActionScript or game assets are to be copied into or shipped with GTa4StyleRadar.

## Important project boundary: original UI versus GTa4StyleRadar additions

The following are separate layers and must not be conflated:

### Original GTA V / Scaleform layer

- Scaleform's existing UI classes and support libraries.
- Original health, armour, ability, and air presentation and their state transitions, as documented separately in [MINIMAP_GFX_FINDINGS.md](MINIMAP_GFX_FINDINGS.md).
- Existing animation/interpolation behavior exposed by the supplied TweenStar classes.
- The game's own map, blip, GPS, and mask behavior, which must be preserved and investigated independently.

### GTa4StyleRadar layer

- The three-segment circular ring is our own design, not an original GTA V Scaleform component.
- The three equal 120-degree segments represent health, armour, and a contextual third value: special ability on the surface, air/oxygen underwater.
- The animated wave fill is our own effect, not a feature found in these TweenStar classes or claimed to exist in the original GTA V HUD.
- Ring geometry, separators, outlines, wave motion, and the rendering implementation are to be developed as project-owned code.

The original Scaleform classes are being studied to understand existing data presentation and animation conventions, not as a source of a ready-made ring or wave effect.

## Package inventory reviewed so far

### `com.rockstargames.ui.game.GameInterface`

The class defines numeric interface type constants:

| Constant | Value |
|---|---:|
| `GENERIC_TYPE` | 0 |
| `SCRIPT_TYPE` | 1 |
| `HUD_TYPE` | 2 |
| `MINIMAP_TYPE` | 3 |
| `WEB_TYPE` | 4 |
| `CUTSCENE_TYPE` | 5 |
| `PAUSE_TYPE` | 6 |
| `STORE` | 7 |
| `GAMESTREAM` | 8 |
| `SF_BASE_CLASS_VIDEO_EDITOR` | 9 |
| `SF_BASE_CLASS_MOUSE` | 10 |
| `SF_BASE_CLASS_TEXT_INPUT` | 11 |

Its static `call()` method forwards its arguments to `flash.external.ExternalInterface.call.apply(null, arguments)`.

**What this establishes:** the supplied UI library exposes a generic ActionScript-to-external-environment call wrapper and identifies a minimap interface type.

**What it does not establish:** the native functions available to the minimap, the arguments passed by the game, the call sites for meter updates, or a supported native hook/API for GTa4StyleRadar. Do not infer any of those from the wrapper alone.

### `com.rockstargames.gtav.utils.ROUND_DECIMAL_PLACES`

The static `roundDecimals(numIn, decimalPlaces)` helper:

- Defaults `decimalPlaces` to 2 when omitted.
- Converts the input to a string.
- Finds the decimal point.
- Returns the parsed number unchanged when there is no decimal point.
- Otherwise takes a substring ending after the requested number of decimal places and parses that substring.

**Important naming discrepancy:** despite its name, the visible implementation truncates the decimal representation; it does not perform conventional mathematical rounding. It should not be described or reused as a rounding algorithm without correcting that distinction.

This helper has no demonstrated direct role in radar geometry, clipping, meter state, or ring rendering.

## TweenStar easing functions

The supplied classes under `com.rockstargames.ui.tweenStar.easing` provide interpolation curves. Their common arguments are:

- `t`: elapsed animation time;
- `b`: starting value;
- `c`: change from start to end;
- `d`: total duration;
- `s`: optional overshoot parameter for the Back family.

Reviewed classes:

| Class | Functions | Mathematical behavior |
|---|---|---|
| `Linear` | `easeNone`, `easeIn`, `easeOut`, `easeInOut` | Constant-rate interpolation; all four supplied functions use the same linear formula. |
| `Quad` | `easeIn`, `easeOut`, `easeInOut` | Quadratic interpolation. |
| `Cubic` | `easeIn`, `easeOut`, `easeInOut` | Cubic interpolation. |
| `Quart` | `easeIn`, `easeOut`, `easeInOut` | Fourth-degree interpolation. |
| `Sine` | `easeIn`, `easeOut`, `easeInOut` | Sine/cosine-based interpolation. |
| `Back` | `easeIn`, `easeOut`, `easeInOut` | Interpolation with an overshoot characteristic; default `s` is 1.70158. |
| `Circ` | `easeIn`, `easeOut`, `easeInOut` | Circular/square-root interpolation. |

The supplied `Ease.as` maps integer IDs 0–18 to these functions:

| ID | Constant | Function |
|---:|---|---|
| 0 | `LINEAR` | `Linear.easeNone` |
| 1–3 | `QUADRATIC_IN/OUT/INOUT` | `Quad.easeIn/Out/InOut` |
| 4–6 | `CUBIC_IN/OUT/INOUT` | `Cubic.easeIn/Out/InOut` |
| 7–9 | `QUARTIC_IN/OUT/INOUT` | `Quart.easeIn/Out/InOut` |
| 10–12 | `SINE_IN/OUT/INOUT` | `Sine.easeIn/Out/InOut` |
| 13–15 | `BACK_IN/OUT/INOUT` | `Back.easeIn/Out/InOut` |
| 16–18 | `CIRCULAR_IN/OUT/INOUT` | `Circ.easeIn/Out/InOut` |

**Project relevance:** these curves are useful reference mathematics for smooth transitions. They do not constitute a radial meter, a wave generator, or the GTa4StyleRadar wave effect. If similar interpolation is useful, implement the required behavior independently in project-owned C++ code; do not port the ActionScript library wholesale.

## TweenStarLite animation controller

The supplied `com.rockstargames.ui.tweenStar.TweenStarLite` class is a lightweight MovieClip property tween controller.

### Construction and update flow

The visible constructor:

1. Stores the target MovieClip and the supplied variables.
2. Converts duration from seconds to milliseconds.
3. Computes a start time using `getTimer()` and an optional delay.
4. Defaults to the linear easing function.
5. When constructed as a tween, collects supported target properties and their start/end values.
6. Selects a numeric easing ID from `Ease.EaseTable` when `vars.ease` is supplied.
7. Creates an update MovieClip at the configured high depth.
8. Uses `onEnterFrame` to call `updateAll()`.
9. Stores a `TweenStarLiteRef` on the target.

The collected properties are limited to the following names in the supplied code:

- `_x`, `_y`, `_alpha`;
- `_xscale`, `_yscale`;
- `_width`, `_height`;
- `_rotation`, `_xrotation`, `_yrotation`, `_zscale`.

Each update calculates elapsed time, clamps normalized progress to 1, evaluates the selected easing function, and writes interpolated values back to the target. At completion, the class writes the exact final values, removes its frame callback and update MovieClip, and optionally invokes `onComplete` with the supplied scope and arguments.

### Public/static operations visible in the supplied source

| Operation | Visible behavior |
|---|---|
| `to(target, duration, vars)` | Removes the target's previous tween reference, then creates a property tween. |
| `delayCall(target, duration, vars)` | Creates a controller without collecting tween properties; completion can still invoke `onComplete`. |
| `setDelay(target, duration)` | Directly changes the referenced tween's start-time/duration fields using the supplied frame-rate constant. |
| `removeTweenOf(target)` | Deletes the update callback and removes the update MovieClip when a reference is present. |
| `endTweenOf(target, forceComplete)` | Writes all recorded end values immediately, optionally calls completion, then removes the updater. |
| `linearEase(t, b, c, d)` | Exposes a linear interpolation formula. |
| `removeAllTweens()` | Empty function body in the supplied source. |
| `endAllTweens(forceComplete)` | Empty function body in the supplied source. |

### Implementation details and cautions

- The update loop is driven by ActionScript's MovieClip `onEnterFrame`, not by a native C++ render/update callback.
- The controller uses `getTimer()` and millisecond duration values in its main constructor/update path.
- The supplied source declares `frameRate = 30`; `setDelay()` uses that constant when assigning a duration. Its exact intended timing semantics should not be assumed without examining its callers.
- The supplied `removeTweenOf()` and `setDelay()` bodies access the stored reference before fully validating that it exists. Do not assume every call is safe for an arbitrary target.
- The source contains empty `removeAllTweens()` and `endAllTweens()` methods. Do not document them as implemented global operations.
- The code creates a MovieClip child named `TSLContainerMC` at a fixed depth. This is a Scaleform/ActionScript implementation detail, not a design to transplant into the ASI.

**What this establishes:** the supplied Scaleform library has a reusable property-animation mechanism with easing selection, per-target update state, completion callbacks, and cancellation/forced-completion operations.

**What it does not establish:** that the GTA V native engine uses this class for every HUD transition, that all meter transitions are driven by TweenStarLite, or that its timing maps directly to a native game frame loop.

## TweenStarLiteRef

The supplied `TweenStarLiteRef` class is a small state holder. It stores:

- the update MovieClip;
- the list of animated properties;
- the original variables/options object.

It is not a separate animation engine.

## Design guidance for GTa4StyleRadar

1. Keep the ring renderer and wave effect project-owned.
2. Treat the Scaleform easing functions as reference mathematics, not as source code to copy.
3. Use a project-owned C++ animation/update model appropriate to the actual runtime and rendering path once that path is verified.
4. Keep meter-value transitions separate from the continuous wave phase. The wave is our own visual effect and must not be confused with original Scaleform tweening.
5. Do not assume the original TweenStarLite controls the health/armour/ability/air methods merely because those methods also animate some MovieClip properties. Confirm actual call sites before making that claim.
6. Preserve original game state and presentation semantics: health, armour, surface ability, and underwater air remain sourced from verified game behavior. The ring only presents those values.
7. Avoid adding these ActionScript classes or Rockstar assets to the distributed ASI/package.


## HUD colour utilities

### `com.rockstargames.ui.utils.Colour`

The supplied class contains several distinct colour operations:

- `Colourise(movieClip, r, g, b, a)` creates a `flash.geom.Transform` and applies a `ColorTransform` with RGB offsets derived from the supplied channels, then assigns the MovieClip alpha.
- `setHudColour(hudColourEnum, hudColourObject)` calls `GET_HUD_COLOUR` through `GameInterface.call`, passing `GENERIC_TYPE`, the requested colour ID, and an output object.
- `ColouriseB(my_mc, r, g, b, a)` uses the legacy `Color` transform API with channel multipliers and offsets. In the supplied body, the `a` argument is not applied.
- `RGBToHex(r, g, b)` converts channel values to a numeric hexadecimal colour.
- `HexToRGB(hex)` extracts red, green, and blue channels from a packed value.
- `ApplyHudColour(mc, colourId)` creates a `HudColour` object, requests the selected HUD colour, and applies its RGBA values to a MovieClip.
- `ApplyHudColourToTF(tf, colourId)` requests a HUD colour and assigns the resulting RGB value to a text field's `textColor`.

**Important evidence:** this is a concrete ActionScript example of the Scaleform-to-game colour query named `GET_HUD_COLOUR`. It demonstrates how this Scaleform code requests a colour. It does not by itself establish that the same call can be invoked directly from the ASI, identify the native implementation or ABI, or prove that a particular C++ hook/API is available. Those require separate verification.

### `com.rockstargames.ui.utils.HudColour`

The supplied class extends `HudColourLite`, initializes its RGBA members to white with alpha 100, and defines colour IDs from 0 through 234.

Relevant IDs visible in the supplied source include:

| Constant | ID |
|---|---:|
| `HUD_COLOUR_WHITE` | 1 |
| `HUD_COLOUR_BLACK` | 2 |
| `HUD_COLOUR_RED` | 6 |
| `HUD_COLOUR_BLUE` | 9 |
| `HUD_COLOUR_BLUELIGHT` | 10 |
| `HUD_COLOUR_YELLOW` | 12 |
| `HUD_COLOUR_GREEN` | 18 |
| `HUD_COLOUR_RADAR_HEALTH` | 25 |
| `HUD_COLOUR_RADAR_ARMOUR` | 26 |
| `HUD_COLOUR_RADAR_DAMAGE` | 27 |
| `HUD_COLOUR_NET_PLAYER1` | 28 |
| `HUD_COLOUR_FREEMODE` | 116 |
| `HUD_COLOUR_WAYPOINT` | 142 |
| `HUD_COLOUR_WAYPOINTLIGHT` | 150 |
| `HUD_COLOUR_WAYPOINTDARK` | 151 |

The full supplied class contains additional IDs for player colours, menus, activities, characters, map/waypoint elements, multiplayer, and other UI systems. The numeric identifiers are an inventory from this export, not proof that every ID has identical meaning or availability in every GTA V build.

The class also defines `getGlobeColID(rankNum)`, which selects FreeMode, Bronze, Silver, or Gold IDs according to the supplied rank ranges. This helper is unrelated to the three gameplay meter segments.

### `com.rockstargames.ui.utils.HudColourLite`

The lightweight class defines only a small subset of colour IDs (including Pure White, White, Black, FreeMode, Pause Background, Blue, Red, and North Blue) and initializes RGBA to white with alpha 100. It is a reduced helper, not the complete palette represented by `HudColour`.

### Relationship to the minimap meter controller

The previously reviewed `MINIMAP.as` assigns these original Scaleform colour IDs to its meter elements:

- Health: `HUD_COLOUR_GREEN` (18).
- Armour: `HUD_COLOUR_BLUE` (9).
- Ability: `HUD_COLOUR_YELLOW` (12).
- Air: `HUD_COLOUR_BLUELIGHT` (10).
- Red warning state: `HUD_COLOUR_RED` (6).

Do not silently substitute `HUD_COLOUR_RADAR_HEALTH` (25) or `HUD_COLOUR_RADAR_ARMOUR` (26) for the IDs actually assigned by the supplied `MINIMAP.as`. The existence of those separate palette entries does not establish that they are the colours used by those meter fills.

### Design guidance for GTa4StyleRadar

1. Preserve the original gameplay meter colour semantics as the reference: green health, blue armour, yellow surface ability, light-blue underwater air, and the original red warning behavior.
2. Prefer obtaining live game HUD colour values through a verified supported route where feasible, rather than hardcoding assumed RGB values. The Scaleform `GET_HUD_COLOUR` call is evidence of an existing query path inside Scaleform, not yet an approved direct C++ interface.
3. Keep the project's ring geometry, segment outlines, separators, and wave effect independent of the original colour utility classes.
4. Do not assume the numeric colour table is stable across all supported game builds without build-specific verification.
5. The supplied `ColouriseB` body does not use its alpha parameter; do not rely on it for alpha handling without an explicit separate alpha assignment.


## ActionScript delegate utility

### `mx.utils.Delegate`

The supplied `Delegate` class is a small ActionScript 2.0 callback helper:

- Its constructor stores a function in the `func` member.
- `Delegate.create(obj, func)` returns a closure that retains `obj) as the callback's `this) value and invokes the stored function with the original arguments using `apply()`.
- `createDelegate(obj)` is an instance convenience method that creates a delegate for the function stored by that instance.

**What this establishes:** the supplied UI support code includes a way to preserve callback context when passing functions to other code.

**What it does not establish:** which minimap events use this helper, which callbacks are registered through it, or that it participates in radar rendering or meter-value calculation. It is a general callback utility and is not, by itself, a feature that needs to be ported into the ASI.

## Timeline actions observed in the minimap movie

The following findings come from user-supplied ActionScript frame-action text. Sprite identifiers are retained as export identifiers; where no symbol/name mapping was supplied, no visual role is inferred from the numeric identifier alone.

### Root timeline

The root timeline's first-frame action constructs the minimap controller with the current timeline object and then stops that timeline:

```actionscript
var TIMELINE = new com.rockstargames.gtav.minimap.MINIMAP(this);
stop();
```

This connects the root movie timeline to the previously reviewed `com.rockstargames.gtav.minimap.MINIMAP` class. The `stop()` call stops root-timeline playback at that frame; it does not establish that the minimap controller or the game HUD stops updating.

### Sprite playback and looping

| Sprite | Frame | Action | Directly visible behavior |
|---|---:|---|---|
| `DefineSprite_40` | 1 | `stop();` | Stops this sprite timeline on its first frame. |
| `DefineSprite_314` | 1 | `stop();` | Stops this sprite timeline on its first frame. |
| `DefineSprite_334` | 1 | `stop();` | Initially stops this sprite timeline. |
| `DefineSprite_334` | 13 | `gotoAndPlay(2);` | Jumps to frame 2 and resumes playback, forming a frame 2–13 loop when that frame is reached. |
| `DefineSprite_340` | 1 | `play();` | Starts playback of this sprite timeline. |
| `DefineSprite_340` | 15 | `gotoAndPlay(1);` | Jumps to frame 1 and resumes playback, forming a frame 1–15 loop when that frame is reached. |
| `DefineSprite_682_radar_level` | 1 | `stop();` | Stops this sprite timeline on its first frame. |

These actions establish timeline playback behavior only. Without the corresponding symbol contents and call sites, they do not identify what is animated or why a particular sprite is started.

### Main blip visibility controlled by radar-level sprites

Two named sprites contain matching frame actions:

| Sprite | Frame | Action | Directly visible behavior |
|---|---:|---|---|
| `DefineSprite_677_radar_lower` | 1 | `_parent.main_blip._visible = false;` | Hides the parent's `main_blip) MovieClip. |
| `DefineSprite_677_radar_lower` | 16 | `_parent.main_blip._visible = true;` | Makes the parent's `main_blip) MovieClip visible again. |
| `DefineSprite_687_radar_higher` | 1 | `_parent.main_blip._visible = false;` | Hides the parent's `main_blip) MovieClip. |
| `DefineSprite_687_radar_higher` | 16 | `_parent.main_blip._visible = true;` | Makes the parent's `main_blip) MovieClip visible again. |

**Project relevance:** the supplied code confirms that these two radar-level sprites directly change the visibility of a parent-owned `main_blip) clip. Any future attempt to hide or reconfigure the original gameplay radar must account for this existing visibility control and avoid accidentally leaving the main blip hidden.

**Evidence limits:** the frame actions do not show what starts or stops either sprite, the conditions under which the lower/higher states are selected, the contents of the clips, or whether `main_blip) is the only blip-related element affected. Do not infer those details until the relevant symbol mapping and controlling call sites are inspected.


## Review status and continuation

Reviewed from user-supplied source text:

- `com.rockstargames.ui.game.GameInterface`
- `com.rockstargames.gtav.utils.ROUND_DECIMAL_PLACES`
- `com.rockstargames.ui.tweenStar.Ease`
- `com.rockstargames.ui.tweenStar.TweenStarLite`
- `com.rockstargames.ui.tweenStar.TweenStarLiteRef`
- `com.rockstargames.ui.tweenStar.easing.Back`
- `com.rockstargames.ui.tweenStar.easing.Circ`
- `com.rockstargames.ui.tweenStar.easing.Cubic`
- `com.rockstargames.ui.tweenStar.easing.Linear`
- `com.rockstargames.ui.tweenStar.easing.Quad`
- `com.rockstargames.ui.tweenStar.easing.Quart`
- `com.rockstargames.ui.tweenStar.easing.Sine`

This is not yet a claim that every class in the wider UI library has been inspected. Append new findings to this document only when additional relevant source is supplied and reviewed. Keep the evidence boundary and original-versus-project-owned distinction explicit in every update.


## Additional minimap movie findings

The following findings are based only on ActionScript text supplied for review. They describe Scaleform-side behavior; they do not establish native call sites, texture contents, world-coordinate conventions, or runtime compatibility.

### Minimap symbol-to-class registrations

The supplied `Object.registerClass` actions establish these symbol/class mappings:

| Registered symbol | ActionScript class |
|---|---|
| `altimeter_colour` | `com.rockstargames.gtav.minimap.AltimeterColour` |
| `radar_ap` | `com.rockstargames.gtav.minimap.AP_ICON` |
| `radar_business_inverted`, `radar_dock_inverted`, `radar_garage_inverted`, `radar_hanger_inverted`, `radar_helipad_inverted`, `radar_safehouse_inverted` | `com.rockstargames.gtav.minimap.InvertedBlip` |
| `radar_green_and_friendly` | `com.rockstargames.gtav.minimap.GREEN_AND_FRIENDLY` |
| `radar_green_and_net_player1` | `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER1` |
| `radar_green_and_net_player2` | `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER2` |
| `radar_green_and_net_player3` | `com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER3` |
| `radar_net_player1_and_net_player2` | `com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER2` |
| `radar_net_player1_and_net_player3` | `com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER3` |
| `radar_rp` | `com.rockstargames.gtav.minimap.RP_ICON` |
| `radar_wanted_radius` | `com.rockstargames.gtav.minimap.WantedRadiusBlip` |
| `stealth_blip_sonar`, `stealth_blip_sonar_fill` | `com.rockstargames.gtav.minimap.StealthBlip` |

Several different symbols therefore share one behavior class. In particular, the inverted location symbols share `InvertedBlip`, and both sonar symbols share `StealthBlip`. This is evidence of symbol registration only; it does not establish when each symbol is instantiated or displayed.

### Main map controller and layer handling

The supplied root-frame action for this movie constructs `com.rockstargames.gtav.minimap.MINIMAP_MAIN_MAP(this)` as `TIMELINE` and then stops the root timeline.

The controller's `mapComponents` array has 23 positions, of which 18 contain component names:

- indices 0–4 map to `component_0`–`component_4`;
- index 5 is undefined;
- indices 6–15 map to `component_5`–`component_14`;
- indices 16–19 are undefined;
- indices 20–22 map to `component_15`–`component_17`.

The class exposes these relevant operations:

- `REGISTER_MAP_LAYER(_MAP)` attaches a `TXD_MC` movie clip and stores it as `TXDLAYER`.
- `REGISTER_ROADS_LAYER(_ROADS)` stores a roads-layer reference.
- `TOGGLE_COMPONENT(component, visible, hudColour)` toggles a selected map component. Index 4 is a special roads-overlay path, using the registered roads layer when available or the freeway layer otherwise. An optional HUD colour is applied through `Colour.ApplyHudColour`.
- `SHOW_AIRCRAFT_COMPONENTS(shouldBeVisible)` toggles component indices 0–3 together.
- `SET_BITMAP_MAP_ON(txd, xpos, ypos)` replaces an existing named texture clip, attaches a new `TXD_MC` at the supplied outer position, and calls its loader method.
- `SET_BITMAP_MAP_OFF(txd)` removes the named texture clip.
- `hideALlComponents()` iterates the component list and hides the corresponding clips. Some array positions are undefined, so the supplied code alone does not establish that every iteration resolves to a valid clip.

The supplied `debug()` method duplicates the component-toggle logic; it does not establish a separate rendering path.

**Project relevance:** this documents that the original Scaleform map movie can independently toggle map layers, apply game HUD colours, group some components for aircraft presentation, and attach/remove named texture layers. It does not identify the visual contents of the component slots, the map's world transform, or how the native game invokes these methods.

### Map texture loader

The registered symbol `TXD_MC` maps to `com.rockstargames.gtav.minimap.minimap_txd_loader`.

Its `SET_BITMAP_MAP_ON(txd, xpos, ypos)` creates an inner clip at (0,0) and loads `img://<textureDict>/<textureDict>` using `MovieClipLoader`. On load completion, the inner texture clip is set to 3834 × 3834. The outer `MINIMAP_MAIN_MAP` attachment receives the supplied x/y position; the inner loader's own implementation does not use its xpos/ypos parameters to position the loaded image.

### Fog-of-war texture loader

The registered symbol `FOG_MC` maps to `com.rockstargames.gtav.minimap.minimap_fogOfWar_txd_loader`.

Its `SET_BITMAP_FOG_ON(txd, xpos, ypos, xsize, ysize)` creates a named clip at (0,0), stores the requested dimensions, and loads `img://<textureDict>/<textureDict>`. On load completion, it sets the loaded clip to the stored width and height. The xpos/ypos arguments are not used in the shown loader implementation.

**Evidence limit:** these classes establish texture-loading and clip-sizing behavior, not the actual contents or semantics of the texture dictionaries. The reviewed map movie contains resources described as belonging to an Online map release; those visual resources are not assumed to be assets for GTa4StyleRadar. The loader behavior remains useful as architectural reference only.

## HUD-side component positioning and inline icon evidence

The supplied `HUD_FLOATING_HELP_TEXT` ActionScript contains two potentially useful integration observations. This class is not a radar renderer, so these findings must not be treated as proof of the radar's own implementation.

### Inline icon composition

The `SET_HELP_TEXT_RAW` method calls `Text.setTextWithIcons(...)`, passing a dedicated `blipLayer` MovieClip and the help-text field. This demonstrates that the HUD's text utility can compose icon elements into a text presentation using a separate MovieClip layer.

**Project relevance:** this is a reference for how Scaleform can combine icon graphics and text. It does not prove that radar blips use this helper or that the same method is appropriate for the circular radar.

### Revised HUD component geometry

After calculating the help-text box position and dimensions, `SET_BACKGROUND_SIZE()` calls the external interface function `SET_REVISED_COMPONENT_VALUES` with `HUD_TYPE`, the component enum, and normalized x/y/width/height values (the class normalizes against 1280 × 720).

**Project relevance:** this is evidence that a Scaleform HUD component can report revised layout geometry to the game through an external-interface call. It is not evidence that this call can be invoked directly from the ASI, that it controls minimap placement, or that its native implementation is available as a supported C++ API. Any use for GTa4StyleRadar requires separate verification.

The derived class `HUD_FLOATING_HELP_TEXT_1` only assigns the corresponding component enum and help-text type in the supplied implementation; it adds no radar-specific behavior.


### Further confirmation: inline text icons are not radar blips

The supplied `HUD_HELP_TEXT` implementation independently confirms that `Text.setTextWithIcons()` is used to place inline icon graphics into a text field through a dedicated `blipLayer`. It clears and recreates that layer whenever help text is updated. This corroborates the earlier observation in `HUD_FLOATING_HELP_TEXT`; it does not identify a minimap blip-rendering API.

The supplied `HUD_RADIO_STATIONS_WHEEL` also calls `Text.setTextWithIcons()`, in this case to compose the `RADIO_SHARE` label and its icon in the radio information panel. Its `blipLayer` and `blipLayerOutline` names refer to those text-icon layers in the radio panel, not evidence of world-map blip rendering. Its circular station layout is a separate radio-selection interface and is not a radar implementation to reuse.

`HUD_FLOATING_HELP_TEXT_1` and `HUD_FLOATING_HELP_TEXT_2` inherit the shared help-text behavior and only select their respective component enum and help-text type in the supplied constructors. `HUD_MP_INVENTORY` adds no radar-relevant behavior in the reviewed excerpt.

**Implementation boundary:** treat `setTextWithIcons()` as a general Scaleform text-and-icon composition utility. Do not assume it creates, positions, clips, or updates gameplay radar blips.


### Wanted-star HUD component is independent of the radar

The supplied `HUD_WANTED_STARS` class is registered as a separate HUD component and manages the wanted-level star display independently:
- `SET_PLAYER_WANTED_LEVEL` shows the number of stars requested, supports the sixth star, and hides the remaining stars.
- `FLASH_WANTED_STARS` and its timing helpers control the flashing sequence, including the optional repeating/evasion behavior.
- `STOP_FLASHING_WANTED_STARS` stops the animation and restores the white HUD color; the flashing off-phase uses the multiplayer mid-grey HUD color.

**Implementation boundary:** preserve the game's wanted-star component and its own lifecycle. The reviewed class does not establish that wanted stars are part of the radar movie, nor does it expose a radar-specific interface. GTa4StyleRadar should not take over or rewrite this component merely because it appears near radar-related HUD material.

The supplied `HUD_SUBTITLE_TEXT` uses `Text.setTextWithIcons()` with a separate `blipLayer`, consistent with the previously documented general inline text-icon utility. This is not evidence of gameplay radar blip rendering. `HUD_WEAPON_ICON` contains weapon/ammunition presentation behavior and no radar-relevant mechanism in the reviewed excerpt.


## HUD component manager: `NEW_HUD`

The supplied `com.rockstargames.gtav.hud.NEW_HUD` class shows how the ordinary HUD component set is managed by Scaleform.

### Component lifecycle and visibility

- `setupComponent(componentID)` registers a loaded component in `loadedHudComps` (for IDs below `MAX_HUD_COMPONENTS`) and adds it to its configured display list when that list is valid.
- `SHOW(componentID)` and `HIDE(componentID)` update the component's intended visibility and, when its current state permits, change the MovieClip's `_visible` state.
- `SHOW_ALL()` and `HIDE_ALL()` apply the corresponding visibility state to the loaded HUD components and reorder their display lists.
- `REMOVE_HUD_ITEM(componentID, wasCalledFromCode)` changes the component lifecycle state. For components with a GFX resource, it removes the attached MovieClip, sanitizes the component record, clears its loaded-component entry, and calls `SET_HUD_COMPONENT_AS_NO_LONGER_NEEDED` through `GameInterface.HUD_TYPE`. For components without a GFX resource, it deactivates and hides the MovieClip before making the same external call.
- `createComponentMovieClip()` attaches the appropriate named HUD symbol for several component IDs, calls `SET_ACTIVE_STATE` through `GameInterface.HUD_TYPE`, initializes the MovieClip, initially hides it, and then registers it through `setupComponent()`.

### Separation from the gameplay minimap

The reviewed `HudComponentConstants` table assigns IDs to ordinary HUD components such as wanted stars, weapon icon, cash, help text, radio stations, and weapon wheel. The supplied `NEW_HUD.createComponentMovieClip()` switch likewise attaches those ordinary HUD symbols. It does not show a minimap/radar MovieClip being created or managed through this component table.

**Project relevance:** this is evidence for a distinct lifecycle and visibility manager for ordinary HUD components, including external notifications for activation and release. It does not establish that `SHOW()`, `HIDE()`, or `REMOVE_HUD_ITEM()` controls the gameplay minimap. GTa4StyleRadar must continue to investigate the minimap through its separate Scaleform/native path and must not hide the entire HUD as a shortcut.

**Evidence limits:** the supplied ActionScript does not reveal the native implementation or ABI of `SET_ACTIVE_STATE` and `SET_HUD_COMPONENT_AS_NO_LONGER_NEEDED`, nor does it prove that these external calls are available as supported direct ASI interfaces. The class's component ordering and visibility state are Scaleform-side behavior; do not infer native radar control from them.

## Additional HUD support classes supplied from the `hud.gfx` export

The following findings are based on ActionScript 2.0 source text pasted for review. They describe the visible Scaleform implementation only; they do not prove native call sites, supported direct ASI interfaces, or build-independent behavior.

### `com.rockstargames.ui.hud.BaseComponentInfo`

This class is a per-component metadata/state holder. Its visible fields include the component colour, display-list index and priority, enum ID, cached functions, GFX flag, intended visibility, listener, MovieClip reference, position, size, and lifecycle status.

The constructor initializes a new MovieClip reference and default component state. `sanitise()` resets the MovieClip and clears the component metadata, cached callbacks, layout values, and status.

**Project relevance:** this describes the data record used by the ordinary HUD component framework. It is not a radar renderer and does not establish that the gameplay minimap is represented by one of these records.

### `com.rockstargames.ui.hud.BaseContainer`

The supplied class is a general MovieClip container for ordinary HUD components. Its visible behavior includes:

- Maintaining component records and lifecycle states, including not-loaded, loading, loaded, on-screen, hidden, and deactivated states.
- Buffering method calls while a component is streaming or loading, then dispatching them when its state permits.
- Activating components through `GameInterface.HUD_TYPE`.
- Receiving display configuration such as screen dimensions, safe-zone values, widescreen, and HiDef flags, then repositioning components after configuration changes.
- Applying component size, colour, depth, display-list, position, and GFX state through `SET_COMPONENT_VALUES()`.
- Computing component placement from normalized dimensions and alignment/safe-zone settings in `SET_COMPONENT_POSITION()`.
- Supporting relative ordering, front/back depth changes, pixel-position overrides, visibility changes, and component removal.
- Loading component GFX resources through `MovieClipLoader` and notifying the HUD when loading completes.

The supplied defaults include a 1280 × 720 coordinate basis and safe-zone margins. These are Scaleform-side defaults, not proof that the target game always renders at that resolution; the class also receives display configuration from the game.

**Project relevance:** the class is a useful reference for HUD layout, safe-zone-aware placement, component lifecycle, and display ordering. It does not show that the gameplay minimap is managed by this container. In particular, do not assume that `BaseContainer.HIDE()`, `SHOW()`, or `REMOVE_HUD_ITEM()` can hide or replace the radar. The separate `MINIMAP_TYPE` interface identifier and the minimap movie's own controller remain distinct evidence.

### `com.rockstargames.ui.hud.HUD_COMPONENT`

This base component creates `CONTENT` and `BOUNDING_BOX` MovieClips during `INITIALISE()`, hides the bounding box, stores its component enum in `READY(id)`, and retains a reference to the parent HUD through `SET_HUD(hud)`. Its `destroy()` method clears that HUD reference.

The default top and bottom component offsets are zero. The class also defines default pause, fade, on-screen-duration, first-run, and multiplayer-state fields.

**Project relevance:** this confirms a small base lifecycle contract for ordinary HUD MovieClips. It adds no minimap-specific rendering, positioning, or visibility API.

### HUD and minimap interface boundary

The supplied `GameInterface` defines `HUD_TYPE = 2` and `MINIMAP_TYPE = 3`. Combined with the reviewed `NEW_HUD` and `BaseContainer` code, this supports treating ordinary HUD component management and the gameplay minimap as separate Scaleform-facing paths.

This is a boundary in the supplied ActionScript, not proof of the native implementation behind either type. Do not use ordinary HUD component IDs or lifecycle methods as a substitute for locating the minimap's own runtime control path.

## Additional minimap blip styling class

### `com.rockstargames.gtav.minimap.InvertedBlip`

The supplied class constructs a `flash.geom.Transform` for its MovieClip and assigns a `ColorTransform` with RGB multipliers of -1, RGB offsets of 255, and an alpha multiplier of 1 with zero alpha offset.

**What this establishes:** this symbol class applies an RGB inversion effect to the MovieClip while leaving its alpha transformation unchanged. The supplied `Object.registerClass` actions map several inverted location symbols (business, dock, garage, and safehouse variants) to this shared class.

**What it does not establish:** blip positioning, map projection, clipping, perimeter clamping, or the conditions under which these symbols are selected. Do not generalize this behavior to every radar blip.

**Project relevance:** it is a confirmed example of programmatic blip appearance styling inside Scaleform. It is not a replacement for the game's blip system and does not justify enumerating or rewriting individual blips in GTa4StyleRadar.

## Additional utility observation: segmented-fill mathematics

The supplied `GTAVUIUtils.getAdjustedSegmentPct(pct, segmentW, gapW, numSegments)` helper calculates a normalized fill percentage while accounting for gaps between repeated segments.

This is a potentially relevant mathematical reference for segmented meter fills. It is not a radial renderer and does not establish that the original GTA V radar uses this helper. GTa4StyleRadar's three equal 120-degree ring segments remain project-owned geometry and should use independently implemented, tested calculations.

## HUD colour palette and Scaleform colour application

### `com.rockstargames.ui.utils.HudColour` and `HudColourLite`

The supplied `HudColour` class extends `HudColourLite` and exposes the HUD palette identifiers. The constructor initializes its returned colour fields to white (RGB 255, 255, 255) with alpha 100; this is only the object's default state, not the actual value of every palette entry.

The following identifiers are directly relevant to the gameplay radar and navigation presentation:

| Palette identifier | ID | Supplied meaning |
|---|---:|---|
| `HUD_COLOUR_RADAR_HEALTH` | 25 | Radar health |
| `HUD_COLOUR_RADAR_ARMOUR` | 26 | Radar armour |
| `HUD_COLOUR_RADAR_DAMAGE` | 27 | Radar damage |
| `HUD_COLOUR_WAYPOINT` | 142 | Waypoint |
| `HUD_COLOUR_WAYPOINTLIGHT` | 150 | Light waypoint variant |
| `HUD_COLOUR_WAYPOINTDARK` | 151 | Dark waypoint variant |
| `HUD_COLOUR_OBJECTIVE_ROUTE` | 156 | Objective route |

The class also defines general palette entries such as red (6), blue (9), light blue (10), yellow (12), and green (18). The supplied source establishes the identifiers and labels, but does not provide the actual runtime RGB values for those entries.

### `com.rockstargames.ui.utils.Colour`

The supplied `Colour.setHudColour()` calls `GET_HUD_COLOUR` through `GameInterface.GENERIC_TYPE`, passing the requested palette ID and a colour object for the game to populate.

`ApplyHudColour()` obtains that colour and applies it to a MovieClip using a `flash.geom.ColorTransform`; `ApplyHudColourToTF()` converts the returned RGB values to a hexadecimal number and assigns the result to a text field's `textColor`. `Colourise()` applies RGB offsets and sets the MovieClip alpha separately.

**Project relevance:** GTA V exposes a named HUD palette through its Scaleform-to-game interface. This is a useful reference for matching the game's runtime colours rather than guessing fixed RGB values. The pasted ActionScript does not establish a direct native ASI call for `GET_HUD_COLOUR`; GTa4StyleRadar must independently establish a supported native route or use a documented, validated fallback.

The project’s visual specification remains authoritative: the health, armour, and special-ability ring segments are green, blue, and yellow respectively. The existence of radar palette IDs 25–27 does not by itself prove that their runtime RGB values match those exact design choices, nor does it establish a special-ability palette entry.

### Other utility classes reviewed in the same package

- `HudColourLite` provides a reduced set of palette constants; it adds no radar-specific behavior beyond the shared colour identifiers.
- `Text` and `Localisation` expose generic formatted-text, inline-icon, and translation calls. These are not radar/blip rendering APIs.
- `textfieldAutoScroll` scrolls overflowing text horizontally and has no project-relevant radar behavior.
- `Debug` exposes Scaleform diagnostic calls, but does not provide a runtime radar control mechanism.

## Additional HUD movie registration and inverted-blip symbol mappings

The supplied `hud.gfx` root-frame action constructs `com.rockstargames.gtav.hud.NEW_HUD`, assigns it to the root `HUD` variable, and calls `HUD.INITIALISE(this)`. This confirms the root movie's initialization entry point for the ordinary HUD manager. It does not show that the gameplay minimap is owned by `NEW_HUD`; the previously documented `HUD_TYPE` / `MINIMAP_TYPE` distinction remains important.

The supplied symbol-registration actions map the following additional inverted radar symbols to the shared class `com.rockstargames.gtav.minimap.InvertedBlip`:

| Registered symbol | ActionScript class |
|---|---|
| `radar_hanger_inverted` | `com.rockstargames.gtav.minimap.InvertedBlip` |
| `radar_helipad_inverted` | `com.rockstargames.gtav.minimap.InvertedBlip` |

Together with the previously reviewed business, dock, garage, and safehouse registrations, this confirms that multiple location-symbol variants share the same RGB-inversion styling class. The mapping establishes class registration only; it does not establish when the symbols are instantiated, their selection conditions, or their positioning/rendering behavior.

The other supplied `Object.registerClass` actions register ordinary HUD components (including wanted stars, help text, subtitles, weapon UI, inventory, and radio wheel) or text-scrolling helpers. They add no demonstrated gameplay-radar rendering or control path and are not expanded here.

The supplied sprite-frame actions containing only `stop();` merely stop their respective timelines at the current frame. They provide no additional radar behavior and are not treated as implementation evidence.
