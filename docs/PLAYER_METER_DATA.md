# Player meter data sources

Research status: public native references and user-supplied target ActionScript findings. The runtime reads health/armor through natives, samples the land-based special-ability fill from the original Scaleform image, and normalizes underwater remaining breath against a per-dive start baseline. Both third-segment paths remain unverified in-game. No placeholder, fixed maximum breath duration, or undocumented memory read is permitted.

## Health

| Native | Hash | Return type | Use |
|---|---|---|---|
| `GET_ENTITY_HEALTH(entity)` | `0xEEF059FAD016D209` | int | Current ped/entity health |
| `GET_ENTITY_MAX_HEALTH(entity)` | `0x15D757606D170C3C` | int | Maximum ped/entity health |

The documented current-health native returns an integer. Public documentation notes that health is internally floating point and that the native casts it to int. If the ring must match the original HUD exactly, the existing minimap Scaleform's own live value-update path should be preferred over a competing polling path unless testing proves otherwise.

## Armor

| Native | Hash | Return type | Use |
|---|---|---|---|
| `GET_PED_ARMOUR(ped)` | `0x9483AF821605B1D8` | int | Current armor |
| `GET_PLAYER_MAX_ARMOUR(player)` | `0x92659B4CE1863CB3` | int | Maximum player armor |

The maximum should be read rather than hard-coded, because the ring's normalization must follow the actual configured player maximum.

## Special ability

The public native references examined identify these state checks:

| Native | Hash | Return type |
|---|---|---|
| `IS_SPECIAL_ABILITY_ACTIVE(player, p1)` | `0x3E5F7FC85D854E15` | BOOL |
| `IS_SPECIAL_ABILITY_ENABLED(player, p1)` | `0xB1D200FE26AEF3CB` | BOOL |
| `IS_SPECIAL_ABILITY_METER_FULL(player, p1)` | `0x05A1FE504B7F2587` | BOOL |
| `IS_SPECIAL_ABILITY_UNLOCKED(playerModel)` | `0xC6017F6A6CDFA694` | BOOL |

These functions expose state, not the current meter percentage. In particular:

- ScriptHookVDotNet currently exposes `RemainingSpecialAbilityMeter` and `MaxSpecialAbilityMeter`, but its implementation reads floats from the reverse-engineered primary special-ability structure (fields at structure-relative offsets `0x34` and `0x3C`) through `NativeMemory.GetPrimarySpecialAbilityStructAddress`. That is not a public GTA native getter. GTa4StyleRadar does **not** adopt this route: it depends on internal memory layout/address resolution and violates the project's no-undocumented-offset runtime rule. Treat it as a research lead only, not a supported implementation path. Source: https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Player.cs and https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/core/Game/NativeMemory.cs.

- A full/not-full boolean cannot represent a continuous charge level.
- `SPECIAL_ABILITY_CHARGE_NORMALIZED` (`0xA0696A65F009EE18`) changes the charge meter; it is not a getter.
- Fill, deplete, and charge natives must not be used to try to read the meter.

The user's original target `MINIMAP.as` confirms `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` as the ability update method. It normalizes the incoming value against capacity to a 0–100 presentation value and updates the nested ability fill using `abilityBar._width = value * 0.43`. The ability clip is under the ability group (the target hierarchy includes `HEALTH_ARMOUR_ABILITY.abilityMC` / `ABILITY_BAR_MC` and its `abilityBar`, `barGlowMC`, and `abilityBarGlowPointMC` children). The method also preserves the original change feedback: decreases move the glow point to the new endpoint; increases resize and flash the glow. This is the game's own live-value path, not a native getter and not a value the mod should synthesize.

The user's target `SET_AIR_BAR(newAirValue)` updates the air fill using the same `0.43` width scale, shows the air clip, and hides the ability clip. `HIDE_AIR_BAR()` hides air and runs the original rescale/handoff logic so the ability clip returns when the player is no longer underwater. Thus the original movie already owns the exact ability/air context switch. The current ASI must preserve these methods and their game-fed values.

The runtime samples the land-based ability fill from the original rendered HUD without invoking a getter or changing the game's meter. Its D3D11 readback crop is a square sized from the estimated small-gameplay-mask bounds; it is not the exact Scaleform stage rectangle. The horizontal-run heuristic scales the target ActionScript's 0.43 width factor against a nominal 142-pixel reference crop and accepts a colour run only after its start column and row remain stable across three completed samples. No fixed ability clip rectangle or percentage is asserted. The exact clip transforms remain unextracted from the GFX timeline, so this whole-crop scan remains diagnostic and can still match unrelated map/HUD colours. Underwater oxygen is acquired separately from `GET_PLAYER_UNDERWATER_TIME_REMAINING`: the first valid remaining-time sample after entering the underwater state becomes the per-dive baseline, and subsequent samples are normalized as `remaining / diveStartBaseline`, clamped to 0–1. This avoids a fixed breath-duration assumption and adapts to the player's current breath capacity; it still requires comparison with the target movie's displayed 0–100 air value in game.

The preferred path is to preserve the game's own minimap Scaleform update flow for the ability bar, then change only its presentation into the yellow third of the ring. If that path does not expose enough information, the exact Legacy build's internal state must be researched before any custom read is implemented.

## Underwater context: air meter versus Lung Capacity

These are separate pieces of game state and must not be conflated:

- **Lung Capacity** is a persistent, developable character skill. Rockstar's manual says that a higher Lung Capacity lets the character remain underwater longer and that the stat increases with underwater time.
- **Air remaining** is the current, depleting underwater resource. It is the value that should drive the third ring segment while the character is underwater.
- **Special Ability** remains the third segment's value while the character is not underwater.

The intended presentation is therefore contextual, not four meters: Health + Armor + Special Ability on the surface; Health + Armor + Air underwater; then Special Ability returns after surfacing.

### Publicly documented native candidates

| Native | Hash | Return type | What it provides |
|---|---|---|---|
| `IS_PED_SWIMMING_UNDER_WATER(ped)` | `0xC024869A53992F34` | BOOL | Whether the ped is swimming underwater; a possible context signal |
| `GET_PLAYER_UNDERWATER_TIME_REMAINING(player)` | `0xA1FCF8E6AF40B731` | float | Remaining underwater time in seconds |

Important limitations:

- `GET_PLAYER_UNDERWATER_TIME_REMAINING` returns **seconds**, not a normalized 0–100 meter percentage. The runtime captures the first valid remaining-time sample of each dive as a baseline and normalizes subsequent samples against it; raw seconds are never treated as a percentage.
- Lung Capacity changes how long the character can stay submerged. The per-dive baseline adapts to the current starting duration without a fixed divisor, but its correspondence to the target Scaleform's 0–100 display still requires in-game validation.
- The setter `SET_PLAYER_UNDERWATER_BREATH_PERCENT_REMAINING` changes the breath resource; it is not a read operation and must not be used to obtain the current value.
- The underwater-swimming native can identify a swimming-underwater state, but it does not itself provide the air percentage or prove that it reproduces every transition used by the original HUD.

### Original minimap Scaleform evidence

A publicly available extracted ActionScript sample of Rockstar's `com.rockstargames.gtav.minimap.MINIMAP` class contains both `SET_AIR_BAR(newAirValue)` and `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`. In that sample:

- `SET_AIR_BAR` accepts values from 0 to 100, updates the air fill, makes the air clip visible, and hides the ability clip.
- A zero air value starts the sample's fade-out path; an out-of-range value calls `HIDE_AIR_BAR`.
- `HIDE_AIR_BAR` hides the air clip and runs the bar-rescaling logic. In the sample's single-player path, the ability clip becomes visible again when the air clip is hidden.
- `SET_ABILITY_BAR` hides the air clip first if it is still visible, then updates the ability fill.

This is strong structural evidence for the original game's contextual third meter and, importantly, shows an already-normalized air value entering the original Scaleform presentation. It is **not** proof that the user's installed Legacy build has identical ActionScript, method signatures, or transition timing: the sample's exact game build is not established.

Accordingly, the extracted ActionScript is read-only research evidence only. Do not copy it into the project, ship Rockstar assets, or assume its exact implementation is present in the target build. The target Legacy `minimap.gfx` must be checked before using these method details as runtime contracts.

### Implementation decision

The current experimental runtime calls `GET_PLAYER_UNDERWATER_TIME_REMAINING` while `IS_PED_SWIMMING_UNDER_WATER` is true. The first valid remaining-time sample after entering the underwater state becomes the dive baseline; subsequent samples are divided by that baseline and clamped to 0–1. This avoids a fixed maximum-time assumption and adapts to the player's current breath capacity. On land, the special-ability value is still acquired through the read-only rendered-fill sampler. The target ActionScript source establishes that `SET_AIR_BAR` receives a normalized 0–100 display value, but the baseline ratio must still be compared with that value in the target Legacy build.

The land ability path is a visual readback, not a native scalar getter. If the original ability clip is absent, occluded, or the sample is low-confidence, the ability segment remains empty rather than synthesizing a percentage. Underwater oxygen uses the separate per-dive native remaining-time ratio. Both paths remain experimental and require validation in the target Legacy game.

## HUD palette colour retrieval — candidate, not yet verified

The public GTA V native catalog lists the read operation:

| Native | Hash | Signature | Purpose |
|---|---|---|---|
| `GET_HUD_COLOUR` | `0x7C9C91AB74A0360F` | `void GET_HUD_COLOUR(int hudColorIndex, int* r, int* g, int* b, int* a)` | Reads RGBA channels for a HUD palette index |

Public HUD palette references identify these potentially relevant entries:

| Index | Palette name | Publicly documented meaning |
|---:|---|---|
| 12 | `HUD_COLOUR_YELLOW` | Yellow; possible ability-bar colour candidate |
| 25 | `HUD_COLOUR_RADAR_HEALTH` | Radar health |
| 26 | `HUD_COLOUR_RADAR_ARMOUR` | Radar armor; public palette aliases the standard blue |
| 27 | `HUD_COLOUR_RADAR_DAMAGE` | Radar damage / red warning candidate |

These indices are research leads, not approved hard-coded runtime values. The public palette table is associated with Cfx/FiveM documentation and does not prove that every standalone Legacy build uses the same mapping or that the minimap movie reads these exact entries. The actual target `minimap.gfx` and the standalone native behavior must be checked before using any index.

Potential read-only approach: call `GET_HUD_COLOUR` for the verified index and use the returned RGBA values for the ring. This may also respect palette replacements, but that behavior must be tested. For low health, verify whether the original movie switches to `HUD_COLOUR_RADAR_DAMAGE` or uses another colour path. For the ability segment, verify the exact yellow index from the target movie rather than assuming index 12.

Do not call `REPLACE_HUD_COLOUR` or `REPLACE_HUD_COLOUR_WITH_RGBA` to obtain colours; those operations change the game's HUD palette and are not read operations. Do not hard-code the published RGB values into the ASI.

## Scaleform value methods

Public decompiled Scaleform method catalogs list these movie methods:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`
- `SET_AIR_BAR(newAirValue)`
- `HIDE_AIR_BAR()`

A recent minimap Scaleform guide reports that the game pushes health and armor values into the movie from the live ped state. The ability and air methods are listed in public method catalogs; their exact single-player invocation path remains to be verified against the target Legacy movie.

These are Scaleform movie methods, not gameplay natives. A public extracted ActionScript sample confirms that the ability method updates the ability fill and glow from its value/capacity inputs, while health and armor update their respective fills. The same sample shows original green/blue/yellow HUD colors and a separate air-meter path.

The sample's health signature has three parameters, while a newer community guide documents a fourth `showDamage` parameter. Therefore, signatures are build-specific and must be read from the target `minimap.gfx`. Preserve the exact input parameters and existing game-driven updates while adapting the clips that display the bars. Do not overwrite the gameplay meter using `SPECIAL_ABILITY_CHARGE_NORMALIZED`.

See [SCALEFORM_CLASS_RESEARCH.md](SCALEFORM_CLASS_RESEARCH.md) for the observed clip structure and target-build verification checklist.

## Project rule

No fabricated or approximated meter values. A segment may be implemented only when its input is a verified live game value. For the special ability, the current evidence favors adapting the original Scaleform path rather than polling a nonexistent documented scalar native. For underwater air, do not divide by a fixed or guessed maximum duration; the current runtime uses a per-dive remaining-time baseline and still requires comparison with the target Scaleform value.

## References

- Official Script Hook V: https://www.dev-c.com/gtav/scripthookv/
- GTA V NativeDB — `GET_ENTITY_HEALTH`: https://alloc8or.re/gta5/nativedb/?n=0xEEF059FAD016D209
- LS:MP — `GET_ENTITY_MAX_HEALTH`: https://lsmp.gg/docs/natives/entity/get-entity-max-health
- LS:MP — `GET_PLAYER_MAX_ARMOUR`: https://lsmp.gg/docs/natives/player/get-player-max-armour
- LS:MP — `IS_SPECIAL_ABILITY_METER_FULL`: https://lsmp.gg/docs/natives/player/is-special-ability-meter-full
- LS:MP — `IS_PED_SWIMMING_UNDER_WATER`: https://lsmp.gg/docs/natives/ped/is-ped-swimming-under-water
- LS:MP — `GET_PLAYER_UNDERWATER_TIME_REMAINING`: https://lsmp.gg/docs/natives/player/get-player-underwater-time-remaining
- Rockstar Games — GTA V Game Help / Player Stats (Lung Capacity): https://dlassets-ssl.xboxlive.com/public/content/4f0a3089-ba2c-4f3d-9e38-102a41cbd885/GameManual/bffef18e-3f19-4190-a9b1-75402359b13b/en-US/index.html
- Public extracted Scaleform sample (structural evidence only; target build unknown): https://github.com/Local9/Scaleform/blob/8465474ee82335f4f2246782116def5d21fc20e6/Found%20-%20Downloaded/minimap/Action/sprite706.as
- Scaleform health/armor/ability research: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour


## Experimental rendered-meter sampling path

The public native catalogues examined so far do not expose a continuous scalar getter for the special-ability meter. The existing Scaleform method receives the value, but there is no documented standalone getter for reading that method's current arguments. The project must not substitute undocumented third-party memory offsets or guessed game globals.

The current experimental runtime samples the original ability fill from the rendered frame on land. Underwater oxygen uses a per-dive native remaining-time ratio instead. The ability clip remains visible on land for read-only sampling; air and ability clips are suppressed underwater after the original rescale handoff:

1. Use the Script Hook V SDK's documented Present callback, which runs immediately before the swap-chain Present call, to access the completed frame.
2. Copy only the small screen region containing the original health, armor and third contextual meter into a D3D11 staging texture.
3. Use an asynchronous event query to avoid mapping the staging texture before the GPU has completed the copy. Microsoft documents `CopySubresourceRegion` as asynchronous and `D3D11_QUERY_EVENT` / `GetData` as the completion mechanism.
4. Run a CPU-side colour-run sampler over the copied pixels. Expected palette colours are supplied by the target HUD palette or inferred from the actual rendered pixels; RGB values are not hard-coded.
5. Convert the contiguous filled width to a normalized visual fill. This reproduces the visible Scaleform meter state without reading undocumented game memory.
6. On land, the third segment uses the stable read-only sample of the original ability fill. Underwater, it uses `GET_PLAYER_UNDERWATER_TIME_REMAINING` normalized against the first valid remaining-time sample of that dive. The runtime calls `HIDE_AIR_BAR()` then `SET_ABILITY_BAR_VISIBLE(false)` while submerged, and calls `HIDE_AIR_BAR()` once after surfacing. The ability clip remains visible on land for sampling, so full original-meter suppression is not yet implemented.

The CPU sampler is implemented and unit-tested in `meter_pixel_sampler.cpp`. It reports normalized visual fill, run start column and row, run height, raw run width, observed colour and confidence. It is connected to the Present callback through the three-slot asynchronous D3D11 readback helper. A synthetic WARP test covers a full 142x142 stage and verifies that a 22-pixel fill against the 43-unit maximum returns the expected normalized value and pixel bounds.

### Important limitations

- The runtime scans a square crop whose size and position are estimated from the small gameplay minimap-mask bounds; it does not yet know the exact Scaleform stage or ability/air clip transforms. The 142-pixel dimension is a nominal reference used to scale the 43-unit fill-width heuristic, not a hardcoded screen-space crop. The stable-anchor colour scan is diagnostic only and does not prove that unrelated map/HUD colours cannot collide.
- The sample measures the rendered visual fill, not the underlying raw gameplay scalar. It is suitable only if matching the visible meter is the project's intended source of truth.
- Anti-aliasing, alpha blending, post-processing, compression/format conversion and overlapping HUD elements can reduce confidence. Low-confidence samples must be rejected rather than fabricated.
- A zero-filled bar and a missing/unrendered bar are distinguishable only when the caller has independently verified that the expected movie/layout is active.
- Do not assume `SETUP_HEALTH_ARMOUR(3)` hides the original bars. The target code still attaches the big meter container and a `GOLF` clip with the same major indicator groups. Its visibility effect is unverified. The current runtime submits the health/armour setter, hides air and ability underwater, and preserves the land ability clip for sampling. If a later suppression method removes those third-meter pixels, this sampler cannot read them unless a safe pre-suppression capture path is established.
- The Present callback must not call game natives. Any state gating and palette queries must be sampled on the Script Hook V script thread and transferred to the renderer as a thread-safe snapshot.
- The pause-menu map remains excluded. No overlay or pixel patch may run while the pause menu is active or the active map context is uncertain.

The land ability read-only sampling path and underwater per-dive ratio are enabled in the experimental runtime, but neither is production-verified or validated in-game. The ASI-owned ring does not replace the game's ability/air update logic. When the contextual meter is air, the ring applies the original low-air warning threshold: below 33% it uses the HUD red warning colour, and at or above 33% it returns to light blue. This colour transition is driven by the per-dive normalized ratio, not raw underwater seconds. Microsoft documents the required readback primitives:
- `CopySubresourceRegion`: https://learn.microsoft.com/en-us/windows/desktop/api/d3d11/nf-d3d11-id3d11devicecontext-copysubresourceregion
- Staging resources: https://learn.microsoft.com/en-us/windows/desktop/api/d3d11/ne-d3d11-d3d11_usage
- Event queries and completion: https://learn.microsoft.com/en-us/windows/win32/direct3d11/how-to--use-dynamic-resources
- `GetData`: https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-getdata


### Target ActionScript clip hierarchy and layout-3 warning

The user-provided target `MINIMAP.as` identifies the original meter clips:

- `HEALTH_ARMOUR_ABILITY_SMALL` for `healthType == 1`.
- `HEALTH_ARMOUR_ABILITY_BIG` for `healthType == 2` and `healthType == 3`.
- The nested paths are `healthArmourMC.healthBar`, `healthArmourMC.armourBar`, `abilityMC.abilityBar`, and `airMC.airBar`.
- Health and armor fills use `_xscale`; ability and air fills use `_width = value * 0.43`.
- The setup method also attaches the separate `GOLF` clip for type 3 and separately attaches `satnav` at `x=10, y=103`. The user's JPEXS inspection already established that `GOLF` contains the same major health/armor/ability/air indicator groups as the other status layouts. The user also supplied the wider symbol inventory; this is existing evidence, not a task to repeat.

Therefore, do **not** assume that `SETUP_HEALTH_ARMOUR(3)` hides the normal bars. The target method follows the big-container path for type 3 and additionally attaches the golf clip. The presence of those meter groups inside `GOLF` means type 3 is not a proven bar-suppression mechanism. What remains unresolved is the exact frame-level visibility, layering, bounds, and transforms—not whether the symbol contains those major groups. The FiveM community description of a golf layout without bars is not sufficient evidence for this target Legacy movie.

The target movie's palette IDs observed in the user's `HudColour` material are: green 18, blue 9, yellow 12, light blue 10, and red 6. These are ActionScript palette identifiers, not hard-coded RGB values. A future sampler may obtain the actual RGBA palette values on the Script Hook V script thread and use them as colour candidates. Confirm that the standalone native palette query returns the same colours before enabling it.


The D3D11 helper `D3D11PixelReadback` is connected to the Script Hook V Present callback. It uses three asynchronous slots, supports the common 8-bit RGBA/BGRA UNORM and SRGB backbuffer formats, handles multisample resolve, and copies the full minimap-stage crop into a caller-provided buffer. The Present callback makes no game-native calls; it consumes the palette colour and visibility snapshot published by the script thread.


## Additional ability-bar HUD native — setter, not a getter

The public HUD native catalogue also lists:

| Native | Hash | Signature | Meaning |
|---|---|---|---|
| `SET_ABILITY_BAR_VALUE` | `0x9969599CCFF5D85E` | `void SET_ABILITY_BAR_VALUE(float value, float maxValue)` | Writes the ability-bar presentation value |
| `SET_ABILITY_BAR_VISIBILITY` | `0x1DFEDD15019315A9` | `void SET_ABILITY_BAR_VISIBILITY(BOOL visible)` | Changes ability-bar visibility |

These are setters. They do not return the current special-ability charge and must not be used as read operations. The public native catalogues examined do not document a corresponding `GET_ABILITY_BAR_VALUE` scalar getter. This is a statement about the available public references, not proof that no undocumented internal read path exists.

Do not call `SET_ABILITY_BAR_VALUE` to try to sample the meter: it changes presentation state. Likewise, `SPECIAL_ABILITY_CHARGE_NORMALIZED` is a gameplay meter mutator, not a getter. The preferred source remains the game's original Scaleform update flow or a validated read-only observation of its rendered meter.

References:
- https://lsmp.gg/docs/natives/hud/set-ability-bar-value
- https://lsmp.gg/docs/natives/hud


### Player health native normalization correction

The runtime health ratio accounts for the player-ped 100-point base. The documented GET_ENTITY_HEALTH native reports player values in a 0-200 range, while ordinary peds use 100-200. The ring therefore uses (health - 100) / (maxHealth - 100) for the player ped, clamped to 0-1. Dividing raw health by max health would leave a half-full meter at the player's 100-point death boundary. This normalization remains subject to visual comparison with the original HUD bar in-game.


## Empty meter troughs — what the ActionScript establishes

The extracted minimap ActionScript sample used for structural comparison applies the same live HUD colour to each active fill and its corresponding trough: health/healthTrough, armour/armourTrough, ability/abilityTrough, and air/airTrough. The low-health branch switches both the health fill and health trough to the red health-warning colour. This means the empty track is not established as a separate darker HUD palette index by the ActionScript.

The darker appearance of an empty trough is therefore likely supplied by the vector symbol's own fill/alpha or display transform, which is stored in the GFX shape data rather than in the ActionScript call. The exact base alpha and compositing of the target Legacy symbols have not yet been extracted. Do not invent separate dark RGB values or apply an arbitrary percentage to the active colour. A matching empty track can be implemented only after the target symbol's vector alpha/transform is measured or the rendered trough is sampled with a verified target-layout capture.
