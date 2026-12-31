# User-supplied modified `MINIMAP.as` — preserved findings

**Source provenance:** Complete ActionScript 2 class text pasted by the user in the project conversation on 2026-12-30 at 23:39:52 UTC (the latest modified `MINIMAP.as` supplied in that session). Class: `com.rockstargames.gtav.minimap.MINIMAP`. Treat the pasted source as a user-supplied research reference, not as a verified binary extraction from a recorded `minimap.gfx` hash. This note records the actual method bodies and distinctions that must not be lost in later work.

This is an analysis record, not a replacement implementation of Rockstar's Scaleform movie. Do not infer native call sites, engine-side argument types, timeline transforms, or behavior outside the supplied class.

## Initialization and map masking

- The constructor stores the supplied timeline in `TIMELINE`, sets the controller's nominal screen dimensions to 142 × 142, center to (71, 71), map depth to 10, and world dimensions to 9216 × 15360.002, then calls `INITIALISE()`.
- `INITIALISE()` attaches the `CONTENT` movie clip to the timeline and immediately applies `this.CONTENT.setMask(this.TIMELINE.mapMask)`.
- It separately attaches `BOUNDING_BOX` and sets `BOUNDING_BOX._visible = false`.
- It initializes HUD colour objects and gang-colour entries before calling `READY()`.
- `SET_MASK(maskMC)` only stores the argument in `MINIMAP_MASK`; this source does not show a later use of that stored field.
- `MOVE_MAPMASKSQUARE(isVisible)` is empty in this class.

**Evidence boundary:** the `CONTENT.setMask(mapMask)` call is direct evidence that this content clip is masked by the timeline's `mapMask`. It does not by itself prove that every separately attached HUD clip, blip, label, satnav element, or other display path is a child of `CONTENT` or is clipped by the same mask. Do not assume the assignment alone explains or completely removes the whitish halo reported around the circular gameplay radar. Inspect the actual timeline hierarchy and the relevant GFX mask/shape data before choosing an implementation.

## Health / armour / ability / air layout setup

`SETUP_HEALTH_ARMOUR(healthType)` stores `mapType`, marks the controller restarted, and creates the status layout under the previously registered `healthContainer`:

- `healthType == 1`: attaches `HEALTH_ARMOUR_ABILITY_SMALL`; stall warning is made visible when present.
- `healthType == 2 || healthType == 3`: attaches `HEALTH_ARMOUR_ABILITY_BIG`; stall warning is hidden when present.
- `healthType == 3`: removes the just-attached status clip and attaches `GOLF` instead.
- For every type other than 3, the original source initializes the wanted overlay, damage visibility, HUD colours, and references to the nested health, armour, ability, and air clips.
- The original source initializes the air, health, armour, ability, trough, glow and warning clip states; sets current fill widths from the saved values; rescales the bars; and makes `HEALTH_ARMOUR_ABILITY` visible. The modified source changes that visibility assignment to `false`. Both versions attach a separate `satnav` clip at (10, 103), initially hidden.

The source's `GOLF` branch is important: it is not evidence that type 3 is a clean, meter-free replacement. The user's separate JPEXS inventory reports major health/armour/ability/air groups inside `GOLF`; keep that inventory in mind and do not claim that `SETUP_HEALTH_ARMOUR(3)` suppresses the meters.
- The original and modified source both retain the `CONTENT.setMask(TIMELINE.mapMask)` initialization and the empty `MOVE_MAPMASKSQUARE(isVisible)` method. The modified file also omits the original `SONAR` implementation and changes the two visibility behaviors described above. No complete line-by-line diff of every other method is recorded here; do not assume unchanged behavior outside the compared methods.


## Exact visibility semantics — do not conflate these methods

The pasted method bodies establish distinct behavior:

- In the original source, `HIDE_HEALTH_ARMOUR()` sets `HEALTH_ARMOUR_BAR_MC._visible = false`; `SHOW_HEALTH_ARMOUR()` restores it to `true`.
- In the modified source, `SHOW_HEALTH_ARMOUR()` also sets `HEALTH_ARMOUR_BAR_MC._visible = false`. This is a material behavioral difference, not a harmless rename: a caller expecting the method to restore the bars will keep them hidden.
- `SET_HEALTH_ARMOUR_BAR_VISIBLE(_vis)` sets `HEALTH_ARMOUR_BAR_MC._visible = Boolean(_vis)` when that clip exists. For the ability group it only sets `ABILITY_BAR_MC._visible` when `_vis == true` and the single-player / ability-enabled condition passes. Passing false does not explicitly hide the ability group in this method.
- `SET_ABILITY_BAR_VISIBLE(isVisible)` separately handles ability visibility, including tweening, queued visibility during flashing, and returning a success boolean.
- `SET_AIR_BAR(newAirValue)` shows the air group and hides the ability group; at zero it schedules a delayed fade/hide. Values below 33 activate the red air warning.
- `HIDE_AIR_BAR()` hides the air group, stops its red warning animation, restores alpha and calls `rescaleAllBars()`.
- `SET_ABILITY_BAR(...)` hides the air group if necessary and updates the ability fill and glow behavior.
- `rescaleAllBars()` restores the ability group when the air group is hidden in the single-player / ability-enabled path, while also applying the multiplayer scale rules.

Do not describe `SHOW_HEALTH_ARMOUR()` as a method that keeps the bars hidden. Do not treat `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)` as proof that the ability bar is hidden; the method's own body does not do that.

## Meter hierarchy and value presentation

The class binds these nested clips after setting up the non-GOLF layout:

- Health: `HEALTH_ARMOUR_BAR_MC.healthBar`
- Armour: `HEALTH_ARMOUR_BAR_MC.armourBar`
- Ability: `ABILITY_BAR_MC.abilityBar`
- Air: `AIR_BAR_MC.airBar`

Observed source behavior:

- Health and armour use horizontal `_xscale` values based on normalized 0–100 inputs. Health also supports a low-health red state at 25 or lower, damage flash, and health-hit feedback.
- Ability and air use `_width = value * 0.43`.
- Ability uses the yellow HUD colour; air uses light blue; health green; armour blue; warning red.
- Air is the contextual replacement for ability, not an additional fourth meter. The source hides the ability group while the air group is active and restores the ability group through the rescale/hide-air path.
- Armour scaling includes a multiplayer modifier; ability visibility has multiplayer-specific handling.

The ActionScript method signatures in this source are:
- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`
- `SET_AIR_BAR(newAirValue)`

These are AS2 method declarations, not proof of the native bridge's argument types, order, or caller. In particular, the internal call `this.SET_PLAYER_ARMOUR(this.currentArmourValue)` from `SET_AIR_BAR` is an ActionScript-to-ActionScript call, not evidence about the native engine caller.

## Other original HUD behavior that must be preserved

The same class contains methods for:

- satnav attachment, direction icon lookup, distance formatting, and visibility;
- depth gauge and underwater distance text;
- sonar sweep in the original source; the modified source omits the `SONAR` implementation;
- wanted-level radius drawing and wanted overlay flashing;
- blip labels, death blips, flashing, removal, and radius-blip colouring;
- crosshair visibility;
- aircraft stall warning and yoke indicator;
- gang territory layer registration and property-owner colour cycling;
- minimap flash feedback.

The modified radar must not replace the original map controller or unnecessarily disable these unrelated behaviors. Keep the gameplay radar's existing map, blips, labels, GPS/satnav, sonar/depth and contextual UI behavior intact unless a specific, verified change requires otherwise. The pause-menu map remains outside this project's modification scope.

## Display-list attachment facts visible in the supplied source

The ActionScript shows these explicit attachment targets:

- `INITIALISE()` attaches `CONTENT` to `TIMELINE`, then calls `CONTENT.setMask(TIMELINE.mapMask)`. It separately attaches `BOUNDING_BOX` to `TIMELINE`.
- `SETUP_HEALTH_ARMOUR()` attaches the selected `HEALTH_ARMOUR_ABILITY_SMALL` or `HEALTH_ARMOUR_ABILITY_BIG` clip to the registered `healthContainer`; the health, armour, ability and air clips are descendants of that status clip.
- The class attaches `satnav`, `depth_bar`, `sonar` (in the original source only), `stallwarning` and `yoke_icon` to `healthContainer` in their respective setup methods. The recorded depths include satnav at depth 2, depth gauge at depth 3 and sonar at depth 4.
- `SET_BLIP_LABEL` attaches `blipLabel` to the blip clip passed in as `mc`. `SET_BLIP_DEATH` attaches `blip_mp_death` to that passed-in `mc`. Radius-blip colour and wanted-level drawing also operate on caller-supplied display objects.
- `REGISTER_TERRITORY(mc)` attaches `gang_areas` to its supplied `mc`.

These calls establish attachment targets, not the complete runtime parent chain. In particular, the supplied class does not show that the blip `mc` objects are children of `CONTENT`, nor that the separately attached `healthContainer` clips are children of the masked `CONTENT`. The source also does not by itself establish the engine-side parent/transform of the GPS route display. Therefore, do not claim that `CONTENT.setMask(mapMask)` clips every blip, label, GPS path, satnav, depth or status element. The actual timeline ancestry and engine-side display-list wiring still need target-matched evidence.

## Other user-supplied Scaleform source material already in the project history

The project conversation also contains source text from the user's JPEXS inspection of `minimap_main_map.gfx`, including `frame_1/DoAction.as` and the `FOG_MC.as` / `TXD_MC.as` registration material. The user also supplied the contents of `minimap_fogOfWar_txd_loader.as`, `MINIMAP_MAIN_MAP.as`, and `minimap_txd_loader.as` for analysis. These are existing conversation research inputs; do not ask the user to paste or upload them again. Their presence does not authorize modifying `minimap_main_map.gfx`, which remains a shared-context/read-only asset.

The user also supplied the `radarmasklg` and `radarmasksm` mask previews through Postimages links. The previews were deliberately colour-inverted to make the mask regions visible: the original mask background is black, not white. The corresponding mask assets are tracked in the repository as `assets/radarmasklg.png` and `assets/radarmasksm.png`. Do not misread the inverted preview background as the original texture colour.

The December 29 JPEXS symbol inventory (Parts B–F and follow-up observations) is already consolidated in `docs/MINIMAP_GFX_FINDINGS.md`. It includes the status-layout symbols and child groups, mask names, blip/map components, satnav states, depth/sonar elements, aircraft instruments, and radar/blip symbol families. This inventory is existing evidence and must be reused rather than recollected.

## Inspector coverage and interpretation

The read-only `tools/inspect_minimap_scaleform.py` inspector now reports direct display-list mutation calls found in each exported ActionScript method. Supported call names include `setMask`, `addChild`, `addChildAt`, `removeChild`, `removeMovieClip`, `swapDepths` and `createEmptyMovieClip`. Each record preserves the method name, source line within that method body, direct receiver expression (when present), operation name and raw argument expressions.

For the supplied source, the inspector reports `CONTENT.setMask(TIMELINE.mapMask)` as a direct call with receiver `CONTENT` and argument `TIMELINE.mapMask`. In the type-3 sample it also reports the direct `HEALTH_ARMOUR_ABILITY.removeMovieClip()` call. This makes the explicit call sites easier to compare with attachment records without treating method names or clip symbols as proof of the complete display-list tree.

The report is intentionally conservative: it does not resolve variables or aliases, infer inherited mask behavior, reconstruct timeline ancestry, or observe display-list operations performed by the native engine. A direct `setMask` call proves only that the exported ActionScript invokes that method on the reported receiver with the reported expression. It does not prove which map, blip, GPS, satnav or status objects are descendants of that receiver at runtime.

## Relevance to the reported white halo

The source gives a concrete masking lead: the timeline's `mapMask` is applied to `CONTENT` during initialization. It also distinguishes that masked content from clips attached to `healthContainer` and from the separately attached satnav/status elements. The white/whitish halo observed around the circular radar when using the unmodified movie may therefore require investigation of the Scaleform timeline/mask/display hierarchy, not simply another overlay drawn over the edge.

This is a research hypothesis, not a proven root cause. Confirm which display objects are inside `CONTENT`, which are outside it, and how the actual target GFX defines and composites `mapMask` before changing runtime behavior or packaging a modified `minimap.gfx`.

## Recorded original-versus-modified source comparison

The user supplied both complete source versions in the same project discussion. The comparison recorded at that time found these confirmed behavioral differences:

- In `SETUP_HEALTH_ARMOUR`, the original source makes `HEALTH_ARMOUR_ABILITY._visible = true`; the modified source changes this to `false`. Because this is the parent status container for the nested health, armour, ability and air clips, that assignment hides the complete status group in the non-GOLF setup path.
- In `SHOW_HEALTH_ARMOUR()`, the original source restores `HEALTH_ARMOUR_BAR_MC._visible = true`; the modified source instead sets it to `false`. A caller expecting the original "show" behavior therefore continues to hide the health/armour clip even if the parent container is made visible elsewhere.
- The modified source removes the `SONAR` declaration and `SHOW_SONAR_SWEEP` method. Do not treat sonar behavior as preserved by that modified file.

These edits are not a complete working replacement HUD: they suppress the original status group but do not, by themselves, provide radial meters or replace the original map renderer. Do not treat the modified ActionScript as a validated installable fix.

Other differences recorded in the comparison were local-variable renumbering/renaming across health, armour, ability, blip-label/death-blip, wanted-level, size, visibility, satnav, yoke, territory/property and colour methods, plus syntactic increment rewrites such as `_loc = _loc + 1` to `_loc += 1`. These were assessed as naming or syntax changes in the reviewed passages, not confirmed behavioral changes. The satnav, distance formatting, depth, GPS and blip logic was not identified as behaviorally changed in that comparison.

Both versions retain `CONTENT.setMask(TIMELINE.mapMask)`; `MOVE_MAPMASKSQUARE(isVisible)` remains empty. No changed map-mask assignment or confirmed map/blip/GPS clipping change was identified. This does not prove that every unreviewed line is equivalent: a fresh exhaustive source diff is still required before treating the modified file as behaviorally identical outside the explicit changes above.

## Implementation guardrails

1. Preserve the original Scaleform map and blip pipeline; adapt its mechanisms rather than replacing the minimap.
2. Keep the contextual ability/air handoff in one left-side meter segment; never create a fourth segment.
3. Preserve health on the right and armour at the bottom in the GTa4StyleRadar ring.
4. Treat `CONTENT.setMask(TIMELINE.mapMask)` as a confirmed source fact, but do not overstate what it clips.
5. Keep the distinction between `HIDE_HEALTH_ARMOUR`, `SHOW_HEALTH_ARMOUR`, `SET_HEALTH_ARMOUR_BAR_VISIBLE`, and `SET_ABILITY_BAR_VISIBLE`.
6. Do not infer native argument contracts from AS2 parameter lists.
7. Do not claim that `GOLF` or `SETUP_HEALTH_ARMOUR(3)` removes the original meter artwork.
8. Keep this source as a reference for future comparison and implementation; do not make unverified runtime hooks or binary patches solely from this class.

## Remaining evidence needed

- A complete method-by-method diff of the already user-supplied original and modified `MINIMAP.as` sources. The confirmed differences currently recorded are the hidden `HEALTH_ARMOUR_ABILITY` setup state, the inverted `SHOW_HEALTH_ARMOUR()` behavior, and omission of the original `SONAR` implementation; the rest must not be presumed identical.
- Target-matched `minimap.gfx` and relevant timeline/symbol export to verify `mapMask` shape, bounds, parentage, and alpha/compositing.
- Exact display-list ancestry for `CONTENT`, map imagery, blip layers, labels, satnav, and status clips.
- Target-build evidence for native-side Scaleform method calls and argument contracts, if the implementation needs to invoke those methods directly.

Until those items are verified, do not claim that the white halo is solved or ask for an in-game acceptance test.
