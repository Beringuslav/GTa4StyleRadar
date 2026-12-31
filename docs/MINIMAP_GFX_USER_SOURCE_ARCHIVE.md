# Modified gameplay minimap.gfx — research inventory

## Purpose and provenance

This document preserves the project-relevant findings from the user's JPEXS inspection of the **modified gameplay `minimap.gfx`**. The user explicitly confirmed that the supplied script exports came from that modified movie. They are not to be described as exports from the unmodified GTA V movie.

This is an independently written technical inventory, **not a verbatim source archive**. It intentionally does not reproduce Rockstar ActionScript implementations. It retains class/symbol identifiers, relevant numeric identifiers, observed relationships, and behavioral findings needed for future analysis and implementation.

No personal storage locations or local file paths are recorded. The large modified `MINIMAP.as` findings are maintained separately in [MINIMAP_AS_MODIFIED_SOURCE_NOTES.md](MINIMAP_AS_MODIFIED_SOURCE_NOTES.md). Symbol and timeline inventory is maintained in [MINIMAP_GFX_FINDINGS.md](MINIMAP_GFX_FINDINGS.md).

The conversation record available to this project does not contain a complete, independently verifiable Part 2 export. Do not invent its contents or claim that this inventory is a complete export of the scripts directory.

## Part 1 — minimap package

The supplied classes included:

- `AltimeterColour`: applies a HUD-derived purple tint with reduced alpha and supports recolouring through the HUD colour mechanism.
- `AP_ICON`: a colour-aware blip using a white inner element and pink outer element.
- `ColourMeBlip`: shared base behavior for applying HUD colour identifiers to inner and outer blip artwork.
- `GREEN_AND_FRIENDLY`: uses HUD colour identifiers 18 and 118.
- `GREEN_AND_NET_PLAYER1`: uses HUD colour identifiers 18 and 28.

These class relationships and identifiers are observations from the modified movie's exported scripts, not a claim about every GTA V build.

## Part 3 — minimap package

- `GREEN_AND_NET_PLAYER2`: uses HUD colour identifiers 18 and 29.
- `GREEN_AND_NET_PLAYER3`: uses HUD colour identifiers 18 and 30.
- `InvertedBlip`: applies an RGB-inverting colour transform to its display object.

## Part 4 — minimap package

- `NET_PLAYER1_AND_NET_PLAYER2`: uses HUD colour identifiers 28 and 29.
- `NET_PLAYER1_AND_NET_PLAYER3`: the class name indicates player 1 + player 3, but the supplied modified source also uses identifiers 28 and 29. Preserve this discrepancy as an observed source fact; do not silently reinterpret it as 28 and 30.
- `RP_ICON`: uses HUD colour identifiers WHITE (1) and FREEMODE (116).
- `StealthBlip`: checks its timeline on each frame and removes itself after reaching its final frame.
- `WantedRadiusBlip`: alternates red and blue child visibility using a 500 ms interval.

## Part 5 — utility and game-interface packages

- `ROUND_DECIMAL_PLACES.roundDecimals`: defaults to two decimal places and truncates the string representation at the requested decimal position. Despite its name, the observed implementation does not perform conventional numeric rounding.
- `GameInterface`: defines interface-type identifiers from GENERIC_TYPE (0) through SF_BASE_CLASS_TEXT_INPUT (11), including SCRIPT_TYPE (1), HUD_TYPE (2), MINIMAP_TYPE (3), PAUSE_TYPE (6), and related UI categories. Its call helper forwards arguments to the Scaleform external interface.
- The interface-type values are source observations. They are not, by themselves, proof of any native bridge argument contract.

## Part 6 — tweenStar and UI utility packages

### Easing

The modified source contains the easing families Back, Circ, Cubic, Linear, Quad, Quart, and Sine, each with the observed in/out/in-out variants where applicable. Back easing uses the conventional default overshoot parameter 1.70158 and the in-out multiplier 1.525.

The `Ease` index table maps:
- 0: linear
- 1–3: quadratic in/out/in-out
- 4–6: cubic in/out/in-out
- 7–9: quartic in/out/in-out
- 10–12: sine in/out/in-out
- 13–15: back in/out/in-out
- 16–18: circular in/out/in-out

### TweenStarLite

The custom tween helper:
- measures duration in milliseconds and uses `getTimer()` for elapsed time;
- supports a delay before the tween starts;
- defaults to linear easing and selects an easing function by numeric index;
- interpolates a defined set of MovieClip transform/display properties, including position, alpha, scale, dimensions and rotation;
- creates an update MovieClip at depth 99999 and updates the target from its `onEnterFrame` callback;
- applies final values, removes its update clip, and invokes an optional completion callback at completion;
- exposes `to`, `delayCall`, `setDelay`, `removeTweenOf`, and `endTweenOf`;
- contains empty `removeAllTweens` and `endAllTweens` implementations in the supplied export.

`TweenStarLiteRef` stores the update clip, property list, and variables associated with a tween. These findings describe the observed helper's behavior; they do not imply that the project should copy or depend on Rockstar's implementation.

### Colour and HUD colour utilities

- `Colour.Colourise` applies a colour transform and sets MovieClip alpha.
- `Colour.setHudColour` requests a HUD colour through the external interface using the generic interface type.
- The utility also contains legacy colour-transform, RGB/hex conversion, MovieClip tinting, and text-colour helpers.
- `HudColourLite` defines a small subset of HUD colour identifiers, including WHITE (1), BLACK (2), BLUE (9), RED (6), FREEMODE (116), PAUSE_BG (117), and NORTH_BLUE (134). Its default colour object values are RGB 255/255/255 and alpha 100.
- The supplied `HudColour` class contains a larger HUD colour identifier inventory spanning IDs 0–223. Relevant observed identifiers include GREEN (18), RADAR_HEALTH (25), RADAR_ARMOUR (26), RADAR_DAMAGE (27), NET_PLAYER1 (28), NET_PLAYER2 (29), NET_PLAYER3 (30), FREEMODE (116), FRIENDLY (118), ENEMY (119), and WAYPOINT (142). Its colour object defaults to RGB 255/255/255 and alpha 100.
- The observed globe-rank colour selection maps ranks up to 99 to FREEMODE, 100–499 to BRONZE, 500–749 to SILVER, and 750 or higher to GOLD.
- `mx.utils.Delegate` creates a closure that invokes a function with a specified target as its receiver.

The numeric HUD colour identifiers are useful for understanding the modified movie's colour choices. Runtime colours should still be obtained from the game rather than hardcoded RGB values.

## Part 7 — timeline frame actions

The supplied timeline actions show:

- `DefineSprite_23`, frame 1: stop playback.
- `DefineSprite_261`, frame 1: stop playback.
- `DefineSprite_281`, frame 1: stop playback.
- `DefineSprite_281`, frame 13: jump to frame 2 and continue playback.

## Part 8 — timeline actions and symbol registrations

### Timeline actions

- `DefineSprite_287`, frame 1: starts playback.
- `DefineSprite_287`, frame 15: loops back to frame 1.
- `DefineSprite_601_radar_lower`, frame 1: hides the parent timeline's `main_blip`; frame 16: shows it.
- `DefineSprite_606_radar_level`, frame 1: stops playback.
- `DefineSprite_611_radar_higher`, frame 1: hides the parent timeline's `main_blip`; frame 16: shows it.
- Root frame 1 creates the `MINIMAP` controller using the root timeline and stops root playback.

### Symbol registrations

The supplied registration scripts associate:

- `altimeter_colour` → `AltimeterColour`
- `radar_ap` → `AP_ICON`
- `radar_business_inverted`, `radar_dock_inverted`, `radar_garage_inverted`, `radar_hanger_inverted`, `radar_helipad_inverted`, and `radar_safehouse_inverted` → `InvertedBlip`
- `radar_green_and_friendly` → `GREEN_AND_FRIENDLY`
- `radar_green_and_net_player1`, `radar_green_and_net_player2`, and `radar_green_and_net_player3` → their corresponding green/network-player classes
- `radar_net_player1_and_net_player2` → `NET_PLAYER1_AND_NET_PLAYER2`
- `radar_net_player1_and_net_player3` → `NET_PLAYER1_AND_NET_PLAYER3`
- `radar_rp` → `RP_ICON`
- `radar_wanted_radius` → `WantedRadiusBlip`
- `stealth_blip_sonar` and `stealth_blip_sonar_fill` → `StealthBlip`

## Implementation relevance and limits

1. Preserve the observed blip families and their HUD-colour relationships when adapting the original radar pipeline.
2. Keep the player 1 + player 3 colour-pair discrepancy visible in documentation until independently resolved.
3. Preserve the modified movie's timeline-driven visibility and animation behavior where the project relies on those symbols.
4. Treat the easing/tween observations as behavioral requirements and research clues, not as permission or a need to copy the original helper code.
5. The inventory does not establish full display-list ancestry, inherited mask behavior, native argument contracts, or the exact runtime behavior of every registered symbol.
6. All future repository updates should add independently written findings and project-owned implementation. Do not add verbatim Rockstar ActionScript source exports.
