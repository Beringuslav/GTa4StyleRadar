# Scaleform UI support-library research

## Purpose and evidence boundary

This document records the ActionScript 2.0 support classes supplied as text from the JPEXS export of the GTA V minimap Scaleform resources. It is a running research record: additional classes from the same package may be appended after they are reviewed.

The evidence is limited to the source text supplied for inspection. The original binary movie, export byte hashes, extraction metadata, and exact originating game build have not been independently verified here. The user's installed GTA V Legacy version is reported as 1.0.3725.0; that fact alone does not prove that every supplied export came from that build.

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
