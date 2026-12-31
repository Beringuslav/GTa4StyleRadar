# Minimap Scaleform class research

> **Status note:** this document contains historical research snapshots. The current runtime implementation and its verification boundary are recorded in the final section; that section supersedes earlier statements that the request/visibility path was disabled.

Research status: based on two public extracted GTA V Scaleform ActionScript samples. The older Local9 sample's exact originating build is not established. A second decompile is identified by its publisher as a separate reference build. Neither replaces inspection of the actual gameplay movie and its file hash.

## Public sample examined

Repository: https://github.com/Local9/Scaleform

Extracted ActionScript file:
`Found - Downloaded/minimap/Action/sprite706.as`

The file defines `com.rockstargames.gtav.minimap.MINIMAP`, an ActionScript 2 class extending `MovieClip`. It exposes the original health, armor, ability, air, satnav, and several blip-presentation methods.

## Structure observed

- `REGISTER_HEALTH_ARMOUR(_healthContainer)` receives the health-container movie clip.
- `INITIALISE()` attaches the map `CONTENT` movie clip and applies `TIMELINE.mapMask`.
- `SETUP_HEALTH_ARMOUR(healthType)` selects the status-bar clip:
  - type 1: `HEALTH_ARMOUR_ABILITY_SMALL`
  - type 2: `HEALTH_ARMOUR_ABILITY_BIG`
  - type 3: `GOLF` (this public sample's layout label; it does not establish that the target Legacy golf clip hides the normal bars).
- The normal layout resolves child clips for health, armor, ability, and air.
- The method assigns original HUD palette colors: green for health, blue for armor, yellow for ability, and light blue for air.
- The target code separately attaches the `satnav` clip at `x=10, y=103`. That behavior must remain intact.
- The user-provided target code shows type 3 still uses the big status-bar container and additionally attaches `GOLF`; inspect the actual `GOLF` symbol before inferring that type 3 removes the standard bars.
- `SET_AIR_BAR` / `HIDE_AIR_BAR` manage the underwater meter and interact with ability-bar visibility. This interaction must be preserved or explicitly redesigned and tested.



## User-reported target symbol inventory (not a complete ActionScript export)

The user reported that JPEXS/Gemini identified `HEALTH_ARMOUR_ABILITY_SMALL`, `HEALTH_ARMOUR_ABILITY_BIG`, and `GOLF` in the target `minimap.gfx`. The reported symbol hierarchy includes `healthArmourMC`, `abilityMC`, and `airMC`, plus warning/flash clips and nested fill/trough symbols.

A complete target `MINIMAP.as` export containing the `SETUP_HEALTH_ARMOUR` branch and meter-update method bodies was not present in the project materials reviewed. Consequently, the exact `healthType` attach/remove sequence, satnav placement in that method, visibility assignments, numeric transforms, and symbol bounds remain unknown. Do not infer them from public decompiles. The reported `GOLF` child groups also mean it must not be assumed to be a meter-free replacement.

## Value update methods observed

In this extracted sample:

| Method | Signature in this sample | Behavior |
|---|---|---|
| Health | `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity)` | Normalizes values against capacity, updates health fill, damage flash, and low-health color state |
| Armor | `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)` | Normalizes against capacity and updates armor fill |
| Ability | `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` | Normalizes against capacity, updates ability fill and glow state |
| Air | `SET_AIR_BAR(newAirValue)` | Updates underwater air meter and its warning/fade behavior |

The health method's signature differs from a newer community guide that documents an additional `showDamage` argument. This is a concrete warning that Scaleform method signatures can differ between game builds. Never hard-code a method signature from an unrelated build.

## Blip-presentation methods observed

The same class exposes these methods that receive a blip `MovieClip` reference:

- `TOGGLE_BLIP_LABEL(mc, str)` and `SET_BLIP_LABEL(mc, str)` attach or remove the text label.
- `SET_BLIP_DEATH(mc, isDead)` adds/fades a death overlay.
- `START_BLIP_FLASHING(mc, blinkSpeed)` and `STOP_BLIP_FLASHING(mc)` control flashing.
- `REMOVE_BLIP(mc)` stops associated tweens and removes the clip.
- `SET_BLIP_LABEL` counter-rotates the label by `-mc._rotation`, so the text remains upright when the referenced clip is rotated.

This is important, but it does **not** expose a blip world-to-radar transform or a method that clamps a blip to the minimap perimeter. The class receives an already-existing clip reference for these presentation operations. The exact code that assigns the clip's radar position is not identified by this sample; it may be handled by the engine/native caller or another part of the movie/runtime.

Therefore:
- Do not confuse counter-rotation of a label with the rectangular edge behavior reported by the user.
- Do not try to solve the perimeter problem by changing label rotation or by enumerating selected blip clips.
- Continue looking for the position/clamp operation below or around the Scaleform method interface, using the exact target-build GFX and executable.
- Treat this public sample as structural evidence only; do not assume the target Legacy build has identical methods or symbols.

Reference for the public class/method inventory: https://tomgrobbe.com/fivem/scaleform/

## Cross-check against a second public decompile

A second public decompile contains the same `com.rockstargames.gtav.minimap.MINIMAP` class. It provides a separate comparison point to the older Local9 sample, though it still does not replace inspection of the supplied gameplay movie.

The newer class retains:
- `INITIALISE()` attaching `CONTENT` and applying `TIMELINE.mapMask` to it;
- `SET_MASK(maskMC)`, which stores a mask MovieClip reference;
- `MOVE_MAPMASKSQUARE(isVisible)`, present but empty in this decompile;
- `SET_COLOUR` and `SET_RADIUS_BLIP_COLOUR` for styling supplied MovieClips;
- blip presentation methods for labels, death overlays, flashing, and removal.

Its `SET_BLIP_LABEL(mc, str, labelScale)` additionally adjusts label scale and counter-rotates the label against `mc._rotation`. The class still exposes no method that accepts world coordinates, computes radar coordinates, or clamps a blip to a circular perimeter. This strengthens the current conclusion: the Scaleform class is responsible for important clip presentation, but the actual position/perimeter operation has not been located in its public ActionScript interface.

Do not infer from the empty `MOVE_MAPMASKSQUARE` method that the game has no minimap-square behavior; it only means this method body is empty in this particular decompile. The game may control map/blip positions through native code, timeline objects, or another runtime path.

Source: https://github.com/floppystudiodev/GTAV-Scaleforms-Decompiled/blob/main/minimap.gfx/scripts/__Packages/com/rockstargames/gtav/minimap/MINIMAP.as

### Underwater air / ability handoff in the public reference

The publisher identifies the second decompile as a separate game reference. Its `MINIMAP.as` contains the following behavior (observed directly in the public ActionScript; this is a behavioral summary, not copied implementation code):

- `SET_AIR_BAR(newAirValue)` accepts values in the inclusive range 0–100. It updates the air fill, makes `AIR_BAR_MC` visible, and hides `ABILITY_BAR_MC`.
- Values below 33 activate the red air warning animation. Values at or above 33 stop/hide that warning.
- At exactly zero, the air clip starts a fade with a 20-second delay before `HIDE_AIR_BAR` is called. The air segment therefore has a distinct exhausted-state fade; it is not simply removed on the first zero update.
- An out-of-range air value calls `HIDE_AIR_BAR`.
- `HIDE_AIR_BAR` hides the air clip, stops its warning animation and tween, restores its alpha, and calls `rescaleAllBars()`.
- In the single-player / ability-enabled path, `rescaleAllBars()` makes the ability clip visible again when the air clip is hidden.
- `SET_ABILITY_BAR` first calls `HIDE_AIR_BAR` if the air clip is still visible, then updates the ability fill and glow.

This confirms the contextual third-slot handoff in the public reference decompile: Air replaces Ability while the air clip is active; hiding Air restores the Ability presentation. It also exposes timing and warning behavior that a replacement must preserve or deliberately reproduce.

The method's `newAirValue` is already a 0–100 presentation value. The decompile does **not** show how the game computes that value from the player's breath timer, nor does it establish how the original game decides every transition. Do not infer the missing native-side calculation from this ActionScript alone.

Source: [GTAV-Scaleforms-Decompiled public reference](https://github.com/floppystudiodev/GTAV-Scaleforms-Decompiled/blob/4a4cb80d73170b2c60c3605ac1b4d7ccd5b41586/minimap.gfx/scripts/__Packages/com/rockstargames/gtav/minimap/MINIMAP.as). Treat it as read-only structural/behavioral evidence; do not copy the ActionScript into this project or ship Rockstar assets.
### Original meter visibility controls in the public reference decompile

The same public reference `MINIMAP.as` exposes separate methods for changing meter visibility without replacing the value-update methods:

- `SET_HEALTH_ARMOUR_BAR_VISIBLE(_vis)` sets `HEALTH_ARMOUR_BAR_MC._visible`. When called with false, it hides the health/armour group; its ability-group branch only explicitly makes the ability group visible when the argument is true.
- `HIDE_HEALTH_ARMOUR()` and `SHOW_HEALTH_ARMOUR()` directly hide or show the health/armour group.
- `SET_ABILITY_BAR_VISIBLE(isVisible)` controls the ability group separately. During an ability flash it queues the requested visibility; otherwise, hiding fades the group's alpha to zero over 0.5 seconds, while showing makes it visible and restores alpha if needed.
- `HIDE_AIR_BAR()` hides the air group, stops its red warning animation, removes its tween, restores alpha, and calls `rescaleAllBars()`. In the single-player / ability-enabled path, that existing rescale logic restores the ability group when air is no longer visible.

These are presentation-visibility controls, separate from `SET_PLAYER_HEALTH`, `SET_PLAYER_ARMOUR`, `SET_ABILITY_BAR`, and `SET_AIR_BAR`, which continue to own the meter value and state updates. This is a promising route for selectively suppressing original artwork while preserving the original controller logic; it does not itself turn the linear meter artwork into circular segments.

**Cross-source boundary:** the public reference decompile attaches the golf clip as a hidden replacement for the standard meter group when `healthType == 3`, and skips the normal meter-setup block for that branch. The user-supplied modified `MINIMAP.as` text is separately documented in the project source notes and shows its own type-3 attach/remove path; do not assume the public reference branch matches it. The user supplied original and modified `MINIMAP.as` ActionScript source text, but no target-matched modified gameplay `minimap.gfx` binary is confirmed available. The source pair can be compared as text; do not describe it as a binary GFX comparison or a ready-to-install movie. Do not use the public reference branch as a substitute for the user's supplied source or call `SETUP_HEALTH_ARMOUR(3)` as a universal hiding method.

The ordinary Scaleform native sequence (`REQUEST_SCALEFORM_MOVIE`, `HAS_SCALEFORM_MOVIE_LOADED`, `BEGIN_SCALEFORM_MOVIE_METHOD`, parameter push, `END_SCALEFORM_MOVIE_METHOD`) is a candidate for invoking movie methods. A public FiveM guide states that requesting `"minimap"` returns a handle to the running HUD movie, but this handle-sharing behavior is only comparative evidence. The source contains candidate visibility-call code, but `kGameplayOverlayEnabled=false` prevents the current runtime from requesting the movie or submitting any visibility method. Do not treat method names or a compiled call path as proof that the original artwork is hidden.

The read-only inspector now reports these visibility methods, their argument lists, and direct `_visible` assignments so the target build can be checked without assuming that a public decompile matches it.

### `minimap_main_map.gfx`: shared-context asset warning

Earlier public-source research recorded symbol names such as `blipLayer`, `blipContainer`, and square-mask variants in `minimap_main_map.gfx`. Symbol IDs vary between extracted builds, and the exported `MINIMAP_MAIN_MAP` ActionScript does not itself establish a live gameplay-HUD blip transform or clamp.

Do not assume this file belongs exclusively to the pause menu. Public modding references indicate that map content associated with this movie/assets can be visible in both the gameplay radar and pause map. Consequently, it is a **shared-context asset and is not an implementation target** unless a build-matched, runtime-only change is demonstrated to affect the gameplay HUD while leaving the pause-menu map completely unchanged.

Do not patch this movie, its timeline symbols, masks, or containers based on names alone. The presence of `mapMaskSquarePause` does not prove that the entire movie is pause-only; likewise, `blipLayer` does not prove that it owns the small HUD's live blips. Keep the movie read-only and continue tracing the live gameplay HUD radar independently.

The exact component boundary is documented in [FRONTEND_RADAR_COMPONENTS.md](FRONTEND_RADAR_COMPONENTS.md).

## Design implications

1. Preserve the existing Scaleform movie and its original value/update methods. First determine whether the target movie already contains a suitable circular layout or an original runtime-supported transformation for the meter clips.
2. Keep the original value/capacity inputs and state transitions. Do not assume that linear fill clips can be converted into circular segments without changing their artwork or using a separate presentation path; do not replace original updates with guessed native polling.
3. Preserve the health damage flash, low-health behavior, armor visibility, ability glow, and all setup/restart behavior unless a deliberate visual replacement is tested.
4. Preserve satnav attachment and updates.
5. Preserve the underwater air meter and understand its interaction with the ability segment before changing visibility rules.
6. Keep the original aircraft warning/yoke and any other non-ring minimap movie methods intact.
7. Do not copy this extracted sample into the project or ship Rockstar assets. Use it only to understand the class structure; any runtime adapter must be based on the user's own target Legacy findings. Do not patch or replace `minimap.gfx`.

## Main-map inspector

The repository also includes `tools/inspect_minimap_main_map.py`. Export the target build's `MINIMAP_MAIN_MAP.as` and `minimap_main_map.gfx/symbolClass/symbols.csv` with JPEXS, then run:

```powershell
python tools/inspect_minimap_main_map.py MINIMAP_MAIN_MAP.as symbols.csv
```

It reports map/roads registration methods, component visibility methods, and whether the target symbol table contains `blipLayer`, `blipContainer`, and the square-mask symbols. It also reports direct ActionScript display-list attachment and mutation calls, including each receiver and raw argument expression, so `attachMovie`, `addChild`, `setMask`, and removal paths can be reviewed together. These records are call-site evidence only: they do not infer timeline hierarchy, inherited masks, or engine-side display-list wiring, and the tool does not patch the movie.

## Read-only inspector

The repository includes `tools/inspect_minimap_scaleform.py`. Export the target build's `com.rockstargames.gtav.minimap.MINIMAP` ActionScript from JPEXS and pass the resulting `.as` file to the tool. It reports method argument lists, meter visibility assignments, and operations in the `healthType == 3` branch, including whether the status container is removed or hidden when `GOLF` is attached. It also inventories direct display-list mutation calls (`setMask`, `addChild`, `addChildAt`, `removeChild`, `removeMovieClip`, `swapDepths`, and `createEmptyMovieClip`), preserving each call's receiver and raw arguments, and checks key layout, satnav, and air-meter elements. These are source-level call-site records only; the inspector does not infer inherited masks, full timeline ancestry, or engine-side display-list wiring. The JSON report includes `source_sha256`, calculated from the exact input `.as` bytes, so two exported source files can be distinguished and the report can be tied to a specific export. This is **not** the hash of the original binary `minimap.gfx`; record that binary's hash separately before export. Neither hash alone proves that the export came from a particular game build. The inspector does not inspect the `GOLF` symbol's timeline artwork or rendered appearance, and it does not patch `minimap.gfx`.

## Target-build verification checklist

When the target `minimap.gfx` is available:

- Confirm the exact game build and file hash.
- Confirm the class path and method names.
- Confirm each method signature and argument types.
- Confirm which game events invoke each method.
- Confirm the clip names and nesting for normal, expanded, and golf layouts.
- Confirm satnav, air, aircraft, and interior behavior before and after the patch.
- Build a patch from that exact file; never ship a stale public sample.


## Scaleform method call path and golf-layout warning

The public GTA V Scaleform native sequence can request a movie and invoke a method by name:

1. `REQUEST_SCALEFORM_MOVIE("minimap")` — `0x11FE353CF9733E6F`.
2. Wait until `HAS_SCALEFORM_MOVIE_LOADED(handle)` — `0x85F01B8D5B90570E`.
3. `BEGIN_SCALEFORM_MOVIE_METHOD(handle, "SETUP_HEALTH_ARMOUR")` — `0xF6E48914C7A8694E`.
4. Push an integer using `SCALEFORM_MOVIE_METHOD_ADD_PARAM_INT` — `0xC3D0841A0CC546A6`.
5. Finish with `END_SCALEFORM_MOVIE_METHOD` — `0xC6796A8FFA375E53`.

These are ordinary GTA V Scaleform natives. The separate `CALL_MINIMAP_SCALEFORM_FUNCTION` helper documented by Cfx is a Cfx minimap-overlay API and is not established as a standalone native.

**Do not use `SETUP_HEALTH_ARMOUR(3)` as a bar-hiding mechanism at this stage.** The target ActionScript supplied by the user shows that type 3 still follows the `HEALTH_ARMOUR_ABILITY_BIG` container path and additionally attaches `GOLF`. The user also identified the same major meter/indicator groups inside `GOLF`. It separately attaches satnav. This conflicts with a FiveM-oriented community description that presents the golf layout as removing standard bars. The actual target `GOLF` symbol/timeline must be inspected before any conclusion about visibility or side effects.

The public examples showing `REQUEST_SCALEFORM_MOVIE("minimap")` returning a handle to the already-running gameplay HUD movie are FiveM examples. The target standalone Legacy build must also verify whether this handle addresses the live gameplay HUD movie rather than a separate instance. Do not treat FiveM behavior as proof of standalone behavior.

The current runtime does not call `HIDE_HEALTH_ARMOUR()`, `SHOW_HEALTH_ARMOUR()`, or `SETUP_HEALTH_ARMOUR()`. The source also contains candidate calls for `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`, `HIDE_AIR_BAR()` and `SET_ABILITY_BAR_VISIBLE(false)`, but the compile-time `kGameplayOverlayEnabled=false` gate prevents the Scaleform movie request and all visibility submissions. The asynchronous Boolean-return handling is therefore dormant and no `ability_visibility_method_return` result is expected in the current runtime log. The game's `minimap.gfx` remains read-only; active movie identity and visual effect remain unverified.

References:
- GTA V `REQUEST_SCALEFORM_MOVIE`: https://lsmp.gg/docs/natives/graphics/request-scaleform-movie
- GTA V `BEGIN_SCALEFORM_MOVIE_METHOD`: https://lsmp.gg/docs/natives/graphics/begin-scaleform-movie-method
- GTA V graphics native list: https://lsmp.gg/docs/natives/graphics
- FiveM comparative description only: https://fam-tools.com/guides/fivem-minimap-scaleform-health-armour
- Cfx-only `CALL_MINIMAP_SCALEFORM_FUNCTION`: https://github.com/citizenfx/fivem/blob/master/ext/native-decls/CallMinimapScaleformFunction.md


## Typed Scaleform parameter dispatch

The native-call adapter supports ordered Boolean, Integer, and Float parameters using the public GTA V graphics native catalogue:

- `SCALEFORM_MOVIE_METHOD_ADD_PARAM_BOOL` — `0xC58424BA936EB458`;
- `SCALEFORM_MOVIE_METHOD_ADD_PARAM_INT` — `0xC3D0841A0CC546A6`;
- `SCALEFORM_MOVIE_METHOD_ADD_PARAM_FLOAT` — `0xD69736AAE04DB51A`.

The adapter validates the full argument list before beginning a Scaleform method, preserves the 32-bit IEEE-754 representation for floats and the 32-bit representation for signed integers, then emits the matching parameter native in order and ends the method. Unit tests cover no-argument, Boolean, mixed-type, rejected-BEGIN, invalid-handle, null-name, and invalid-parameter cases.

The runtime source contains an adapter path for original meter visibility methods; it does not call original meter-value update methods or write values into the Scaleform movie. The compile-time gameplay-overlay gate currently prevents the adapter from being used. Health and armour are sampled from their live game natives, land ability from the guarded read-only structure resolver, and underwater oxygen from the per-dive remaining-time estimate. The dormant `SET_ABILITY_BAR_VISIBLE(false)` path includes asynchronous ActionScript Boolean-return handling, but no such request or return is produced while the gate is false. Neither a successful BEGIN nor a returned Boolean would prove that the handle identifies the active game-owned gameplay HUD movie or that the artwork was visibly suppressed; those remain separate verification gates.

References:
- https://lsmp.gg/docs/natives/graphics/scaleform-movie-method-add-param-bool
- https://lsmp.gg/docs/natives/graphics/scaleform-movie-method-add-param-int
- https://lsmp.gg/docs/natives/graphics/scaleform-movie-method-add-param-float
- https://lsmp.gg/docs/natives/graphics

## Asynchronous Scaleform method return values

The user-supplied modified `MINIMAP.as` declares `SET_ABILITY_BAR_VISIBLE(isVisible)` with a Boolean success result. The dormant runtime call path is structured to capture that result instead of treating a successful `BEGIN_SCALEFORM_MOVIE_METHOD` as proof that the ActionScript method completed. The compile-time gate currently prevents this sequence from running:

1. Queue the Boolean argument with `SCALEFORM_MOVIE_METHOD_ADD_PARAM_BOOL`.
2. Finish with `END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE` (`0xC50AA39A577AF886`) to obtain the asynchronous return handle.
3. Poll `IS_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_READY` (`0x768FF8961BA904D6`).
4. Once ready, read the Boolean using `GET_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_BOOL` (`0xD80A80346A45D761`).

The probe logs `ability_visibility_method_return=ready` with the returned value, or `ability_visibility_method_return=timeout` if the result does not become ready within two seconds. A returned `true` or `false` is the ActionScript method's own result. It does not identify which movie instance is being called and does not prove a visible change on screen. The log therefore continues to mark `active_game_movie_identity=unverified`.

ScriptHookVDotNet's `Scaleform.CallFunctionReturn` uses `END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE`, and its `RequestMovie` wrapper documents a one-instance-per-movie limitation. This is useful comparative evidence for the native sequence, but it is not proof that a standalone GTA V Legacy handle is the active gameplay HUD movie. Do not remove the identity/visual verification boundary on that basis.

References:
- https://lsmp.gg/docs/natives/graphics/end-scaleform-movie-method-return-value
- https://lsmp.gg/docs/natives/graphics/is-scaleform-movie-method-return-value-ready
- https://lsmp.gg/docs/natives/graphics/get-scaleform-movie-method-return-value-bool
- https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Scaleform.cs

## `RequestMovie` handle-sharing evidence and identity boundary

ScriptHookVDotNet's public `Scaleform.RequestMovie` documentation states that only one instance of a given movie can be active at a time. It also documents `REQUEST_SCALEFORM_MOVIE_INSTANCE` as an alias of `REQUEST_SCALEFORM_MOVIE` that uses the same handler and behaves the same way. This is evidence against assuming that every request for `"minimap"` necessarily creates a second independent movie instance.

This does **not** prove that a handle obtained by the standalone ASI is the exact movie instance currently drawn by the gameplay HUD. The wrapper's `FromHandle` validation also uses ScriptHookVDotNet-specific native validation and script-resource management; those checks are not an ASI identity mechanism. The runtime must continue to log `active_game_movie_identity=unverified` until the target Legacy build provides direct evidence tying the returned handle to the live gameplay HUD movie and a controlled visual change confirms the effect.

Reference: [ScriptHookVDotNet `Scaleform.cs`](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Scaleform.cs) (`RequestMovie` and `FromHandle`).


## Runtime native-hash audit — Scaleform loaded-state check (2026-12-31)

A source audit found that the current src/scaleform_runtime_probe.cpp assigns 0xDF6E5987D2B4D140 to kHasScaleformMovieLoaded and passes it a Scaleform movie handle. This is the wrong native for that argument: public GTA V native catalogs identify this hash as HAS_SCALEFORM_SCRIPT_HUD_MOVIE_LOADED(int hudComponent), which takes a scripted HUD component ID.

The correct standalone GTA V native for checking a requested Scaleform movie handle is HAS_SCALEFORM_MOVIE_LOADED(int scaleformHandle), hash 0x85F01B8D5B90570E. The two functions are distinct and must not be interchanged. The current wrong call could therefore produce a false loaded-state result or otherwise invalidate the probe's handle lifecycle checks when the gated path is enabled.

This finding is a static native-contract correction, not proof that the returned REQUEST_SCALEFORM_MOVIE("minimap") handle is the game-owned gameplay HUD movie. Active movie identity remains unverified, and kGameplayOverlayEnabled=false must remain in place.

References:
- GTA V native catalogue listing the handle-based HAS_SCALEFORM_MOVIE_LOADED as 0x85F01B8D5B90570E: https://pyloaderv.readthedocs.io/en/latest/reference/natives/graphics.html
- GTA V native catalogue listing HAS_SCALEFORM_SCRIPT_HUD_MOVIE_LOADED(int hudComponent) as 0xDF6E5987D2B4D140: https://lsmp.gg/docs/natives/graphics/has-scaleform-script-hud-movie-loaded
- Independent build-native listing distinguishing both functions: https://gist.github.com/fingaweg/1d41ef267fe8a72eafe1de29e971e0ac

The follow-up code change corrected the hash in commit `20b5fde` and added a regression test for the exact native hash and forwarded movie handle. The gameplay overlay remains disabled; this correction does not authorize visibility calls.


## Runtime native-call contract audit — Scaleform invocation (2026-12-31)

After correcting the loaded-state native, the complete low-level invocation sequence in `src/scaleform_native_calls.cpp` was cross-checked against public GTA V native references:

| Operation | Native | Hash |
| --- | --- | --- |
| Request movie | `REQUEST_SCALEFORM_MOVIE(const char* scaleformName)` | `0x11FE353CF9733E6F` |
| Check requested handle | `HAS_SCALEFORM_MOVIE_LOADED(int scaleformHandle)` | `0x85F01B8D5B90570E` |
| Begin method | `BEGIN_SCALEFORM_MOVIE_METHOD(int scaleform, const char* methodName)` | `0xF6E48914C7A8694E` |
| Push Boolean | `SCALEFORM_MOVIE_METHOD_ADD_PARAM_BOOL(BOOL value)` | `0xC58424BA936EB458` |
| Push Float | `SCALEFORM_MOVIE_METHOD_ADD_PARAM_FLOAT(float value)` | `0xD69736AAE04DB51A` |
| Push Integer | `SCALEFORM_MOVIE_METHOD_ADD_PARAM_INT(int value)` | `0xC3D0841A0CC546A6` |
| End without result | `END_SCALEFORM_MOVIE_METHOD()` | `0xC6796A8FFA375E53` |
| End with result handle | `END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE()` | `0xC50AA39A577AF886` |
| Poll result | `IS_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_READY(int methodReturn)` | `0x768FF8961BA904D6` |
| Read Boolean result | `GET_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_BOOL(int methodReturn)` | `0xD80A80346A45D761` |

The hashes and native argument/return contracts above are consistent with the public LS:MP GRAPHICS native catalogue and the Cfx Scaleform invocation guide. The repository's unit tests exercise the begin → typed parameter(s) → end sequence, the asynchronous return-handle path, and the handle-based loaded-state check. This audit confirms the public native contract; it does not prove that the target GTA V Legacy build's active gameplay minimap movie is the handle returned to this ASI.

**Runtime safety boundary remains unchanged:** `kGameplayOverlayEnabled=false`. Do not issue any minimap/health/armour/ability/air visibility changes or draw the replacement until the live movie identity and controlled in-game behavior have been verified on the target build.

References:
- LS:MP GRAPHICS native catalogue: https://lsmp.gg/docs/natives/graphics
- LS:MP `BEGIN_SCALEFORM_MOVIE_METHOD`: https://lsmp.gg/docs/natives/graphics/begin-scaleform-movie-method
- LS:MP `REQUEST_SCALEFORM_MOVIE`: https://lsmp.gg/docs/natives/graphics/request-scaleform-movie
- Cfx “Using Scaleform”: https://docs.fivem.net/docs/scripting-manual/using-scaleform/
- Public ScriptHookVDotNet Scaleform wrapper (comparative API reference only): https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Scaleform.cs


## Direct HUD-component Scaleform route — research boundary (2026-12-31)

Public NativeDB documentation also exposes a separate route for invoking methods on a scripted HUD-component movie:

- `BEGIN_SCALEFORM_SCRIPT_HUD_MOVIE_METHOD(int hudComponent, const char* methodName)` — `0x98C494FD5BDFBFD5`.
- `HAS_SCALEFORM_SCRIPT_HUD_MOVIE_LOADED(int hudComponent)` — `0xDF6E5987D2B4D140`.

These functions take a **HUD component ID**, not a Scaleform movie handle. The documented examples identify components 19 (`MP_RANK_BAR`) and 20 (`HUD_DIRECTOR_MODE`), and explicitly state that the component mapping requires further research. The public references inspected do not establish a minimap/radar component ID for this route.

This is a potentially relevant alternative to requesting `REQUEST_SCALEFORM_MOVIE("minimap")`, because it addresses a HUD-component movie rather than a separately requested movie handle. However, the available documentation does not justify guessing an ID or assuming the minimap is exposed through this native. No code change is made from this finding. The runtime must continue to use the correctly typed handle-based native for its requested handle and keep the gameplay overlay fail-closed until a valid game-owned movie identity is established.

References:
- CitizenFX NativeDB `BEGIN_SCALEFORM_SCRIPT_HUD_MOVIE_METHOD`: https://github.com/citizenfx/natives/blob/master/GRAPHICS/BeginScaleformScriptHudMovieMethod.md
- Cfx native reference `BEGIN_SCALEFORM_SCRIPT_HUD_MOVIE_METHOD`: https://docs.fivem.net/natives/?_0x056A8A219B8E829F=
- LS:MP `HAS_SCALEFORM_SCRIPT_HUD_MOVIE_LOADED`: https://lsmp.gg/docs/natives/graphics/has-scaleform-script-hud-movie-loaded


## Candidate lookup for an already-loaded named Scaleform (2026-12-31)

A newer public native reference documents `_HAS_SCALEFORM_MOVIE_NAMED_LOADED` (`0x9743BCCF7CD6E1F6`) with this native signature:

```cpp
BOOL _HAS_SCALEFORM_MOVIE_NAMED_LOADED(int* scaleformHandle, const char* scaleformName);
```

It returns a Boolean and writes a Scaleform handle through the first, output-pointer argument. The reference marks it as introduced in GTA V legacy build 3407. The project's user-confirmed target build is 3889.0, so this native is a credible candidate to probe on the target build. LS:MP marks it unavailable in its own older game build; that coverage note does not establish that it is unavailable in build 3889.0.

This is materially different from `HAS_SCALEFORM_MOVIE_FILENAME_LOADED`, which only returns a Boolean, and from `REQUEST_SCALEFORM_MOVIE`, which requests a movie. The runtime now calls this native through `ScaleformNativeCalls::TryGetLoadedMovieHandleByName("minimap", ...)`, receives the output handle, and independently validates it with `HAS_SCALEFORM_MOVIE_LOADED`. It no longer requests a separate `"minimap"` movie for this probe.

**Implementation and verification boundary:** the isolated wrapper, output-pointer mock test, second handle-loaded validation, and non-destructive runtime diagnostic are implemented. The lookup is sampled while the gameplay radar context is active and logs the discovered handle (or not-found state). CI validates the native-call contract and the build, but no runtime evidence yet proves that this native is present and returns the live gameplay minimap handle on GTA V Legacy 1.0.3889.0. It does not issue Scaleform visibility methods, release the returned handle, or enable the replacement overlay. A successful lookup alone is not sufficient proof of the visible game's active movie; that still requires controlled in-game confirmation.

References:
- LS:MP native signature, output value, and introduced-build metadata: https://lsmp.gg/docs/natives/graphics/has-scaleform-movie-named-loaded
- LS:MP GRAPHICS native catalogue: https://lsmp.gg/docs/natives/graphics
- Independent public native hash listing for build 3407: https://gist.github.com/fingaweg/1d41ef267fe8a72eafe1de29e971e0ac


## Current runtime implementation — 2026-12-31

The runtime resolves the minimap Scaleform handle non-destructively, preferring an already-loaded named movie:

1. Try `_HAS_SCALEFORM_MOVIE_NAMED_LOADED("minimap")` (`0x9743BCCF7CD6E1F6`) and independently validate the returned handle with `HAS_SCALEFORM_MOVIE_LOADED` (`0x85F01B8D5B90570E`). If found, use that existing named handle.
2. If the named lookup finds no loaded minimap, request `"minimap"` through `REQUEST_SCALEFORM_MOVIE` (`0x11FE353CF9733E6F`) and validate the returned handle with `HAS_SCALEFORM_MOVIE_LOADED`.
3. Cache the selected handle across pause/menu transitions. If a previously loaded handle becomes invalid, discard it and retry the lookup/request lifecycle.
4. Submit the selective methods from the user-reviewed `MINIMAP.as` interface: `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`; for the third slot, `HIDE_AIR_BAR()` followed by `SET_ABILITY_BAR_VISIBLE(false)`.
5. Track whether the named lookup found a handle, whether it matched the cached request handle, the selected handle source, request attempt/acceptance, loaded state, method-dispatch acceptance and asynchronous result availability separately.

The original-meter suppression path is independent of radial renderer readiness. It must not be gated on the radial ring's visible state, alpha geometry, palette or meter samples. Diagnostics must never report `original_meter_visibility=suppressed` merely because a request was made or a method dispatch was accepted; until visible effect is confirmed, use `original_meter_visibility=not_verified`.

The D3D11 path now exposes separate runtime status for renderer initialization, annular geometry validation, render-plan construction and the boolean result returned by `D3D11RingRenderer::Render`. A failed renderer initialization is retried on the same device after a two-second delay instead of permanently disabling further attempts after the first failure. These statuses indicate that the renderer accepted its work, not that the pixels were visibly correct in the target game.

**Verification boundary:** even if the named lookup returns the same handle as the cached request, that does not by itself prove the handle is the exact movie instance rendered by the gameplay HUD. The runtime continues to report `active_game_movie_identity=unverified` and `active_movie_visual_effect=unverified` until the target Legacy build provides controlled in-game confirmation.

Actions #481 and #483 passed their complete Windows x64 workflows, including Release build, C++ tests, Scaleform inspector tests, radar-artwork package validation and artifact upload. Action #482 failed at compilation because the first implementation omitted local declarations for the new lookup diagnostics; #483 added the declarations, updated stale source-inspector expectations, and passed all workflow steps. CI verifies the code and package, not the visible result in GTA V Legacy.

References:
- ScriptHookVDotNet Scaleform request and one-active-instance contract: https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Scaleform.cs
- `_HAS_SCALEFORM_MOVIE_NAMED_LOADED` signature, output handle and introduced build: https://lsmp.gg/docs/natives/graphics/has-scaleform-movie-named-loaded
- `REQUEST_SCALEFORM_MOVIE` native signature/hash: https://lsmp.gg/docs/natives/graphics/request-scaleform-movie
- `HAS_SCALEFORM_MOVIE_LOADED` native signature/hash: https://lsmp.gg/docs/natives/graphics/has-scaleform-movie-loaded
