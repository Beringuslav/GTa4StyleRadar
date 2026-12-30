# GTA V Legacy SDK and rendering research

> **Research status clarification (29 December 2026):** This document contains research leads, not proof of a standalone renderer integration point. Cfx/FiveM material is comparative only; Cfx natives, runtime APIs, Scaleform contracts, and clipping behavior must not be treated as available to a standalone GTA V Legacy ASI. No renderer hook, shared map/blip/GPS clip, or gameplay-only call site is currently verified. The independent analysis and evidence gates in [INDEPENDENT_RADAR_RENDERING_ANALYSIS.md](INDEPENDENT_RADAR_RENDERING_ANALYSIS.md) take precedence wherever earlier wording sounds conclusive.

## Project design requirement: preserve the original meter system

The health, armor, special-ability, and underwater oxygen indicators are intended to use GTA V's original minimap/HUD meter mechanisms wherever those mechanisms can provide the required behavior. This is a core design requirement, not an optional optimization.

The preferred path is to preserve the game's own meter lifecycle and data flow: the original game supplies live values, capacities, state changes, transitions, warning behavior, colors, and timing; GTa4StyleRadar changes only the visual presentation needed to achieve the circular three-segment design. In particular, investigate whether the original minimap Scaleform meter methods and their existing update calls can be adapted or extended without replacing their underlying behavior.

Do not assume that reading values through natives and drawing replacement arcs is equivalent to preserving the original system. A custom renderer is a fallback only for presentation work that cannot be achieved through a verified original mechanism, and it must not become the default architecture merely because a standalone geometry test works. Any such fallback must be justified by a documented limitation of the original path and must preserve the original game's values and state transitions.

The D3D11/WARP triangle renderer currently in the repository is a test-only experiment for validating geometry and pixel output. It is not the selected in-game meter renderer and is not evidence that the final HUD should be built from custom triangles.

## Questions that must be answered

1. Which GTA V Legacy game builds are in scope, and how can the runtime build be identified reliably?
2. Which supported interface can provide player health, armor, active character, and special-ability charge/state?
3. How is the minimap/radar composed in the target Legacy build?
4. Is the map viewport rendered through Scaleform/GFx, native rendering calls, or a combination of systems?
5. Can the map viewport be retained while changing its clipping shape and adding a ring overlay?
6. Which radar states are used for interiors, vehicles, aircraft, water, and scripted missions?

## Public references

- Script Hook V: https://www.dev-c.com/gtav/scripthookv/
  - Candidate interface for native/game-state access.
  - Its existence does not establish access to the internal radar renderer.
  - Supported game versions must be checked against the actual installed build.

- ScriptHookVDotNet HUD API: https://nitanmarcel.github.io/scripthookvdotnet/scripting_v3/GTA.UI.Hud.html
  - Documents HUD visibility, radar visibility, zoom, and radar direction/position controls.
  - Does not document a general API for replacing the original radar renderer or changing its clipping mask.

- FiveM Scaleform documentation: https://docs.fivem.net/docs/scripting-manual/using-scaleform/
  - Useful background on Scaleform movie invocation and rendering.
  - FiveM documentation is not proof that the same movie contract or integration point is available to an external ASI in every GTA V Legacy build.

- ScriptHookVDotNet: https://github.com/scripthookvdotnet/scripthookvdotnet
  - Secondary reference for the Script Hook V ecosystem, not a selected core dependency for this native C++ project.

## Findings from public-source research (29 December 2026)

### Distinct radar layers

Public minimap research identifies a split between the game-rendered map layer and the minimap Scaleform movie. The game layer draws map tiles, roads, water, player arrow, blips, GPS line and interior floor plans. The Scaleform movie draws UI elements such as health/armor/ability bars, satnav, air meter and aircraft indicators.

This separation is a useful research hypothesis, not a standalone-build proof. Keep the original map renderer and do not edit or replace the original masks, layout assets, or Scaleform movie. Any runtime-only change must be tied to a target-build-verified gameplay-HUD path. Do not create a replacement map.

Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

### Existing live status values

The same public research identifies SETUP_HEALTH_ARMOUR as the Scaleform method selecting the health/armor/ability presentation. It reports that the game supplies the live health and armor values. The method's golf layout (argument 3) removes normal bars and can disturb satnav behavior; it is not suitable as our implementation.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://blog.jgscripts.com/hiding-health-armour-bars-minimap-gfx

### Original radar mask assets — read-only

The user has confirmed that the target GTA V Legacy installation uses `radarmasksm` for the small gameplay radar and `radarmasklg` for the expanded gameplay radar in `update/update.rpf/x64/textures/graphics.ytd`. This archive is a read-only reference, **not a replacement target**. GTa4StyleRadar must not edit, replace, or package modified versions of either texture or the containing dictionary.

Some Enhanced/FiveM community material discusses other names such as `radarmaskm` or reports different mask behavior in other branches. Those observations do not override the user's confirmed Legacy assets and do not authorize any texture change. If another Legacy build must be compared, inspect its own dictionary read-only; do not select a replacement texture based on another branch.

Community mask-pack discussions about luminance, alpha channels, formats, and mipmaps are research context only. They do not change the two-entry-only manual replacement rule. Replacing the two named masks is an installation prerequisite, not proof of the runtime clipping path; the ASI must never edit archives.

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md) for the read-only asset identity and verification checklist.



Public modding material identifies radarmasksm and radarmasklg as the normal/expanded radar mask textures. Cfx documents a rounded blip clip mode and runtime texture replacement for FiveM. These are useful clues, but the Cfx-specific APIs cannot be assumed to exist for a single-player ASI.

References:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://forum.cfx.re/t/release-forza-horizon-4-minimap/1283766/38

### Standalone rounded blip clipping compatibility

The rounded clipping function commonly shown in FiveM examples is documented by Cfx as a CFX client native (`SET_MINIMAP_CLIP_TYPE`, hash `0xB8B4490C`). It is not currently verified as a native callable by a standalone GTA V Legacy ASI. The GTA native catalog separately lists `DONT_TILT_MINIMAP_THIS_FRAME` at `0x6D14BFDC33B34F55`; this is a different function and must not be mistaken for rounded clipping.

A search of the queried public standalone native catalog did not find `SET_MINIMAP_CLIP_TYPE`. Treat the function as Cfx-only for project implementation purposes unless direct Legacy evidence proves otherwise. No call to hash `0xB8B4490C` should be added to the plugin based only on FiveM documentation.

References:
- https://cfxnatives.dev/natives/SET_MINIMAP_CLIP_TYPE
- https://lsmp.gg/docs/natives/hud
- https://nativedb.scheenen.dev/secure

### Layout metadata

Community research identifies separate minimap, minimap_mask, and minimap_blur entries in frontend.xml. This indicates that component layout and mask geometry need to be considered together, especially for widescreen and safe-zone settings.

Reference: https://forum.cfx.re/t/get-and-or-configure-minimap-data/2650210

### Minimap Scaleform value-update methods

Public decompiled Scaleform method catalogs list:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`

A recent guide reports that the game pushes health and armor values into the minimap movie from the ped's live state. The ability bar has its own Scaleform method in the public method catalog. This gives us a more promising source for the three displayed values than a separate native polling loop.

The exact method signatures and game invocation path must be checked against the target Legacy `minimap.gfx`. Do not assume that a FiveM-compatible build's internal method wiring is identical to every standalone Legacy build.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

### Live meter acquisition: native API limits

Public GTA V native references identify the following read operations:

| Value | Native | Hash | Return |
|---|---|---|---|
| Current entity health | `GET_ENTITY_HEALTH` | `0xEEF059FAD016D209` | int |
| Maximum entity health | `GET_ENTITY_MAX_HEALTH` | `0x15D757606D170C3C` | int |
| Current ped armor | `GET_PED_ARMOUR` | `0x9483AF821605B1D8` | int |
| Maximum player armor | `GET_PLAYER_MAX_ARMOUR` | `0x92659B4CE1863CB3` | int |

The documented `GET_ENTITY_HEALTH` result is an integer cast even though the underlying health value is described as floating point. Therefore, the original minimap Scaleform's existing live update path may be preferable when exact parity with the game's own bar is required.

For special ability, the public native catalog exposes state checks such as:

- `IS_SPECIAL_ABILITY_ACTIVE` — `0x3E5F7FC85D854E15` (BOOL)
- `IS_SPECIAL_ABILITY_ENABLED` — `0xB1D200FE26AEF3CB` (BOOL)
- `IS_SPECIAL_ABILITY_METER_FULL` — `0x05A1FE504B7F2587` (BOOL)
- `IS_SPECIAL_ABILITY_UNLOCKED` — `0xC6017F6A6CDFA694` (BOOL)

The similarly named `SPECIAL_ABILITY_CHARGE_NORMALIZED` (`0xA0696A65F009EE18`) is a meter-changing operation, not a read accessor. The public references examined here did not identify a native that returns the current normalized ability charge.

Implementation rule: do not infer a percentage from the boolean "meter full" state, and never call a charge/deplete/fill native to obtain a reading. Prefer preserving the original minimap Scaleform's game-fed ability value path; if that is insufficient, investigate the exact Legacy build's internal state before implementing a read.

References:
- https://alloc8or.re/gta5/nativedb/?n=0xEEF059FAD016D209
- https://lsmp.gg/docs/natives/entity/get-entity-max-health
- https://lsmp.gg/docs/natives/player/get-player-max-armour
- https://lsmp.gg/docs/natives/player/is-special-ability-meter-full
- https://lsmp.gg/docs/natives/player

## Evidence standard

For every proposed integration point, record:

- exact source or observed behavior;
- exact game build tested;
- relevant interface, signature, or native identifier;
- calling convention and parameter/return types where applicable;
- known limitations and failure behavior;
- whether the finding is documented, experimentally verified, or still a hypothesis.

Do not turn a hypothesis into a hard-coded implementation detail.

## Next research task

Inspect the target Legacy build's own `minimap.gfx`, mask textures and `frontend.xml` read-only. We need the actual ActionScript functions, symbol names, texture identities and layout values before designing any target-specific runtime adaptation. No game asset is to be modified or replaced. The user cannot currently provide game files, so continue with public-source research and keep all game-build-specific findings explicitly marked as unverified.

See also: docs/RADAR_RENDERING_MODEL.md.


## Standalone API boundary and presentation-hook findings

The official Script Hook V page describes Script Hook V as a library for calling GTA V script native functions from custom ASI plugins. Its page does not document a general radar-renderer hook, a circular clipping API, or a supported interface for changing the game's map/blip/GPS submission pipeline. Therefore, Script Hook V is a candidate for supported native/game-state access, not a demonstrated solution to renderer clipping.

Official page: https://www.dev-c.com/gtav/scripthookv/

The page currently lists version v3889.0 / 1158.13 and supported patches 1.0.3889.0 / 1.0.1158.13 (checked 29 December 2026). This is a compatibility statement for that Script Hook V release, not proof that GTa4StyleRadar's internal hooks would work on those builds.

### Direct3D presentation callback: overlay only, not radar clipping

Microsoft documents `IDXGISwapChain::Present` as presenting a rendered image to the output. A callback at this stage is a plausible place to draw an ASI-owned overlay after the game has composed the frame, if the actual GTA V rendering backend and swap chain are independently identified.

However, `Present` is frame-level, not a gameplay-radar-specific callback. It does not identify which pixels belong to the minimap, and it cannot retroactively clip the original map, blips, or GPS route that have already been drawn. It also does not by itself distinguish gameplay HUD from pause-menu or frontend states. Therefore:

- Treat a Present hook only as a candidate for drawing the custom ring after proving the correct backbuffer, ordering, state restoration, resize handling, and gameplay-only gating.
- Do not use it as the map/blip/GPS circular-clipping implementation.
- Do not cover the square radar corners with an opaque patch as a substitute for real clipping.
- Do not hide original HUD elements with broad rectangles or masks.
- Do not add a Present hook until the actual swap-chain API, ownership, render thread, and state lifecycle are confirmed on the target build.

Microsoft also documents that a swap-chain presentation may report device-removed or device-reset errors and that size changes require swap-chain buffer resizing. Any future overlay must therefore handle device/resource recreation and resizing rather than caching graphics resources indefinitely.

References:
- https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present
- https://learn.microsoft.com/en-us/windows/desktop/api/dxgi/nf-dxgi-idxgiswapchain-resizebuffers
- https://learn.microsoft.com/en-us/windows/uwp/gaming/handling-device-lost-scenarios

### Meter data boundary

Public native references document integer-returning health and armor queries, but those values alone do not reproduce the original HUD's exact visual behavior in every state. The public native database notes that `GET_ENTITY_HEALTH` casts the underlying health value to an integer. The original HUD's live update path remains a stronger candidate for exact parity, subject to target-build verification.

No normalized special-ability charge getter has been established by the research recorded here. Boolean queries such as "meter full" are not percentages. Never call a charge/fill/deplete operation to obtain a reading. The ability meter must remain unimplemented until a read-only source for its actual value and capacity is independently proven.

References:
- https://alloc8or.re/gta5/nativedb/?n=0xEEF059FAD016D209
- https://lsmp.gg/docs/natives/entity/get-entity-health

### Standalone radar visibility and minimap-layout API boundary (29 December 2026)

The public GTA V HUD native catalogue documents:

- `DISPLAY_RADAR(BOOL toggle)`, hash `0xA0EBB943C300E693`, to show or hide the radar/minimap.
- `IS_RADAR_HIDDEN()`, hash `0x157F93B036700462`, to query whether the radar is hidden.

The ScriptHookVDotNet HUD wrapper independently maps its radar-visibility property to these two natives: its getter negates `IS_RADAR_HIDDEN`, and its setter calls `DISPLAY_RADAR`. This corroborates the public native descriptions and demonstrates that Script Hook V's native-call ecosystem can control whole-radar visibility.

**Project limitation:** `DISPLAY_RADAR(false)` hides the radar as a whole. It does not expose a documented operation for hiding only the original health/armor/ability graphics, changing the map clip to a circle, or preserving map/blip/GPS rendering while replacing only the radar presentation. It is therefore not the solution for GTa4StyleRadar's replacement-rendering goal. It may be useful for diagnostics or a controlled visibility test only, and must not be used as a broad substitute for a verified renderer integration.

The public native catalogue also documents `SET_MINIMAP_COMPONENT(int componentID, BOOL toggle, int hudColor)`. Its documented purpose is to toggle/colorize selected map components (examples include marked areas/structures); the published component-ID list is explicitly incomplete. This is not a general radar viewport positioning or clipping API.

Do not confuse the above original-game native with Cfx/FiveM's `SET_MINIMAP_COMPONENT_POSITION`. Cfx documents that function in the CFX client namespace and describes it as overriding named minimap component layout data from `frontend.xml`. Its existence in FiveM does not make it callable by a standalone GTA V Legacy ASI. No use of that CFX native is permitted in the standalone plugin without separate proof of an equivalent original-game API.

References:
- Script Hook V official page: https://www.dev-c.com/gtav/scripthookv/
- Public GTA V HUD native reference for `DISPLAY_RADAR`: https://lsmp.gg/docs/natives/hud/display-radar
- Public GTA V HUD native catalogue, including `IS_RADAR_HIDDEN` and `SET_MINIMAP_COMPONENT`: https://docs.fivem.net/natives/
- ScriptHookVDotNet HUD wrapper source: https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA.UI/Hud.cs
- Cfx-only `SET_MINIMAP_COMPONENT_POSITION` declaration: https://github.com/citizenfx/fivem/blob/master/ext/native-decls/SetMinimapComponentPosition.md

Evidence status: documented public native/API behavior; not a target-build renderer-hook verification. The exact target Legacy build must still be checked for Script Hook V compatibility before runtime use.


### Read-only radar state queries and expanded-map limitation

Public GTA V native catalogues list the following state-related operations:

| Native | Hash | Type | Project interpretation |
|---|---|---|---|
| `IS_RADAR_HIDDEN()` | `0x157F93B036700462` | Read-only query | Reports hidden state; does not identify why the radar is hidden or which presentation is active |
| `IS_MINIMAP_RENDERING()` (formerly `_IS_RADAR_ENABLED`) | `0xAF754F20EB5CD51A` | Read-only query | Reports a minimap-rendering/enabled state; does not provide viewport bounds or identify pause-map vs gameplay radar |
| `IS_PAUSE_MENU_ACTIVE()` | `0xB0034A223497FFCB` | Read-only query | Pause-menu state is broader than proof that the pause-map page is currently being drawn |
| `IS_PAUSEMAP_IN_INTERIOR_MODE()` | `0x9049FE339D5F6F6F` | Read-only query | Identifies pause-map interior mode only; false does not prove gameplay HUD radar is active |
| `SET_BIGMAP_ACTIVE(toggleBigMap, showFullMap)` | `0x231C8F89D0539D8F` | State-changing operation | Can toggle expanded radar; must not be called merely to discover current state |

The public original-game HUD native list includes `SET_BIGMAP_ACTIVE`, but the read-only `IS_BIGMAP_ACTIVE` query commonly shown in Cfx material is not established as an original standalone native. Treat it as Cfx-specific unless direct standalone evidence is found. Never use a state-changing native as a substitute for a read accessor.

No combination of the listed queries is currently accepted as a complete gameplay-radar-only context classifier. A future adapter must fail closed until it distinguishes small gameplay radar, expanded gameplay radar, pause-map page, hidden radar, interior maps and other frontend states on the exact target build.

References:
- https://lsmp.gg/docs/natives/hud/is-minimap-rendering
- https://lsmp.gg/docs/natives/hud/is-pausemap-in-interior-mode
- https://docs.mint-mp.com/api/javascript/natives/hud.html
- https://lsmp.gg/docs/natives/hud/set-bigmap-active
- https://lsmp.gg/docs/natives/hud

### Independent PC graphics study — historical clue only

Adrian Courrèges' 2015 PC DirectX 11 frame analysis describes the minimap map tiles as being rendered into the main image buffer under a scissor test restricting drawing to the bottom-left screen region; it then describes small icons and widgets being added over the map. This supports investigating map pixels separately from the overlay/icon paths.

This is historical evidence only, not proof for current GTA V Legacy. It does not identify modern executable functions, call sites, ABI, exact draw ordering, GPS path, blip path, or whether the same scissor state is used for expanded gameplay radar. No address, signature, or hook may be derived from this article. Use it solely to formulate questions for later inspection of the exact target build.

Reference: https://cgvr.cs.uni-bremen.de/teaching/vr_literatur/GTA%20V%20-%20Graphics%20Study%20-%20Adrian%20Courreges.pdf (section “UI / Mini-Map”, published 2 November 2015)


### Script Hook V SDK texture and presentation APIs (29 December 2026)

A publicly reproduced Script Hook V SDK header bearing Alexander Blade's original SDK copyright documents more than native invocation:

- `createTexture(const char* texFileName)` loads a PNG and returns an internal texture ID; the header recommends a full path and says texture deletion occurs automatically when scripts reload.
- `drawTexture(...)` draws or updates a texture instance. Its parameters include draw order, instance index, lifetime, normalized screen size/position, texture center, rotation, aspect-ratio correction and RGBA tint. The header notes up to 64 instances per texture and requires repeated calls to keep an instance visible.
- Both texture functions are documented as callable only on the same thread as native calls.
- `PresentCallback`, `presentCallbackRegister` and `presentCallbackUnregister` are also documented. The header identifies this as an `IDXGISwapChain::Present` callback immediately before the actual Present call; render-test calls do not trigger it. The callback parameter is shown as an `IDXGISwapChain*`. The header explicitly warns not to call natives inside the callback. Registration is specified for DLL attach and unregistration for DLL detach.

This corrects an earlier overly narrow description of the Script Hook V SDK as native-call-only. The SDK does expose a supported candidate path for drawing ASI-owned textures and a separate Direct3D presentation callback. Neither is a radar-specific clipping API.

**Project consequences:**
- `radardisc.png` can potentially be drawn with `createTexture` + repeated `drawTexture` calls from a registered Script Hook V script thread.
- The existing DllMain diagnostics worker is not that script thread and must not call these APIs.
- The Present callback must not call natives; any required game-state snapshot must be sampled on the script thread and transferred safely.
- These APIs cannot retroactively clip original map tiles, blips, off-screen indicators or GPS route geometry.
- Original meter art still requires a narrow runtime suppression mechanism; a texture overlay does not solve it.
- Do not add a callback or texture calls until the Script Hook V dependency, exact runtime exports, target-build compatibility, callback lifecycle and gameplay-only gate are integrated and validated.

Sources:
- Public Script Hook V SDK header reproduction, including original SDK copyright and API comments: https://github.com/DevBlocky/ScriptHookV_Template/blob/master/inc/main.h
- Matching public SDK declarations: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/inc/main.h
- Official Script Hook V page and developer SDK link: https://www.dev-c.com/gtav/scripthookv/
- Microsoft DXGI Present: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present
- Microsoft DXGI ResizeBuffers: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-resizebuffers

Evidence status: public SDK-header contract; not yet verified against the exact ScriptHookV.dll version installed with the user's target Legacy build.

### Current official Script Hook V release and SDK acquisition gate (30 December 2026)

The official Script Hook V product page currently reports version **v3889.0 / 1158.13**, released 15 July 2026, and lists supported patches **1.0.3889.0 / 1.0.1158.13**. The project's initial reference executable, **1.0.3725.0**, is not listed on that page. This does not prove that no older Script Hook V release can support 1.0.3725.0; it means the current release page does not establish that compatibility.

Implementation rule: Script Hook V must not become an assumed hard dependency for the multi-build Legacy target. Before enabling any Script Hook V-dependent feature, verify the installed runtime version against the exact game build. If the required runtime is absent or does not support that build, the adapter must remain disabled and the ASI must fail safely rather than assume native access, texture drawing, or Present callbacks are available.

The official page's **For developers / Download SDK** link was inspected. Its target URL names `ScriptHookV_SDK_1.0.617.1a.zip`; the link inspection redirected to the developer site's main page, and a direct retrieval attempt did not provide the archive. Therefore, the current official SDK package and import library have not been obtained for direct build-time linking. The present probe uses only the minimal public SDK API function signatures reproduced in the cited header, resolves their export names dynamically, and fails closed if any are absent; no SDK header/import library or third-party mod implementation code is copied into the project. This remains provisional until the exact official SDK archive or installed-runtime export table can be verified. The runtime request itself is additionally gated to the user's confirmed GTA V Legacy 1.0.3889.0 + Script Hook V 1.0.1158.13 pair.

References:
- Official Script Hook V product page and current supported-patch statement: https://www.dev-c.com/gtav/scripthookv/
- SDK download target exposed by the official page: https://www.dev-c.com/files/ScriptHookV_SDK_1.0.617.1a.zip

Evidence status: official product-page version/support statement; SDK archive availability not verified; minimal API signatures are provisionally resolved at runtime. The exact runtime compatibility with build 1.0.3725.0 remains unresolved.

### User-confirmed ASI environment: GTA V Legacy 1.0.3889.0 (30 December 2026)

The user reports that their ASI mods load and work with GTA V Legacy **1.0.3889.0**, matching the currently listed Script Hook V release **v3889.0 / 1158.13** and its supported patch **1.0.3889.0**. Treat this as user-confirmed evidence that the user's ASI mod environment is operational on that game build.

Scope limitation: this confirms the user's ASI mod setup, not every Script Hook V API, callback, rendering interface, or GTa4StyleRadar feature. The project must still verify the specific runtime/API contract before depending on it. Keep **1.0.3725.0** as the earlier reference build and retain the multi-build Legacy compatibility goal; do not infer that either build is the only supported target.



### Original minimap Scaleform meter access and visibility controls

The original minimap Scaleform is the preferred owner of health, armor, special-ability and underwater-air values, state transitions, warning behavior, colors and timing. The target ActionScript supplied by the user contains the original value-update methods. A separate public build-3889 decompile also exposes individual visibility controls, including `HIDE_HEALTH_ARMOUR`, `SHOW_HEALTH_ARMOUR`, `SET_HEALTH_ARMOUR_BAR_VISIBLE`, `SET_ABILITY_BAR_VISIBLE` and `HIDE_AIR_BAR`. The read-only inspector reports these methods, their direct clip visibility assignments, and the operations inside the `healthType == 3` branch.

The visibility methods are distinct from the original update methods: hiding a visual clip does not inherently stop `SET_PLAYER_HEALTH`, `SET_PLAYER_ARMOUR`, `SET_ABILITY_BAR` or `SET_AIR_BAR` from updating the movie's internal meter state. This is a candidate for preserving the original controller and its data flow. It does **not** by itself change the linear meter artwork into circular segments.

The public GTA V Scaleform native sequence is:

| Operation | Native | Hash |
|---|---|---|
| Request movie by name | `REQUEST_SCALEFORM_MOVIE` | `0x11FE353CF9733E6F` |
| Check load completion | `HAS_SCALEFORM_MOVIE_LOADED` | `0x85F01B8D5B90570E` |
| Begin method call | `BEGIN_SCALEFORM_MOVIE_METHOD` | `0xF6E48914C7A8694E` |
| Push boolean argument | `SCALEFORM_MOVIE_METHOD_ADD_PARAM_BOOL` | `0xC58424BA936EB458` |
| Push integer argument | `SCALEFORM_MOVIE_METHOD_ADD_PARAM_INT` | `0xC3D0841A0CC546A6` |
| Finish method call | `END_SCALEFORM_MOVIE_METHOD` | `0xC6796A8FFA375E53` |

A public FiveM guide describes requesting `"minimap"` and calling methods on the returned handle without drawing the movie separately. That handle-sharing claim is comparative FiveM evidence only. The standalone Legacy ASI must verify that a handle requested by `REQUEST_SCALEFORM_MOVIE("minimap")` addresses the active gameplay HUD movie before relying on it.

**Do not use `SETUP_HEALTH_ARMOUR(3)` as a universal hiding switch.** The user's target ActionScript description differs from the public build-3889 decompile: the public build-3889 branch attaches a hidden golf layout and skips the standard meter setup, while the user's target description shows a different type-3 sequence. The exact target export is authoritative, and the golf branch may also affect satnav or other elements.

**Rendering boundary:** these native calls can preserve and control the original Scaleform movie; they do not prove that the original movie has a circular meter layout or a public method for transforming its linear fills into radial segments. Continue investigating the original movie's existing clips, masks, transforms and layout variants. Do not select an ASI-owned meter renderer unless a specific target-build limitation of the original path is verified and documented.

The Cfx-only `CALL_MINIMAP_SCALEFORM_FUNCTION` is not an alternative: Cfx defines it as a call into a minimap overlay's timeline. It is not established as an original standalone native and must not be used.

A tested `ScaleformNativeCalls` helper now encapsulates original no-argument and boolean movie-method calls. It is not invoked by the runtime probe. Standalone verification must establish active movie identity, method acceptance, preservation of live updates, all three meter states, satnav, air behavior, aircraft indicators, restart behavior, pause-map isolation and absence of flicker before any visibility method is enabled.

References:
- https://lsmp.gg/docs/natives/graphics/request-scaleform-movie
- https://lsmp.gg/docs/natives/graphics/begin-scaleform-movie-method
- https://lsmp.gg/docs/natives/graphics/scaleform-movie-method-add-param-bool
- https://lsmp.gg/docs/natives/graphics
- https://fam-tools.com/guides/fivem-minimap-scaleform-health-armour (comparative FiveM evidence only)
- https://github.com/citizenfx/fivem/blob/master/ext/native-decls/CallMinimapScaleformFunction.md

### Script Hook V script-thread and original minimap Scaleform request probe (30 December 2026)

The runtime resolves the six required Script Hook V x64 API functions dynamically from an already loaded `ScriptHookV.dll`, using their MSVC-decorated export names rather than their undecorated C++ identifiers: `?scriptWait@@YAXK@Z`, `?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z`, `?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z`, `?nativeInit@@YAX_K@Z`, `?nativePush64@@YAX_K@Z`, and `?nativeCall@@YAPEA_KXZ`. The `scriptUnregister` entry is specifically the `HMODULE` overload. If the module or any required export is missing, no script thread is registered. When `ScriptHookV.dll` is already loaded, the ASI calls `scriptRegister` during `DLL_PROCESS_ATTACH`, matching the SDK NativeTrainer sample; if the module is not present yet, the diagnostics worker waits up to 30 seconds and retries. Because `scriptRegister` returns `void`, the log distinguishes a completed registration call from the later `ScriptMain` callback entry. No third-party mod implementation code is used. A Windows test fixture exports these exact names and exercises the production resolver through `GetProcAddress`, so CI checks the actual symbol lookup rather than only manually assigning function pointers.

The official SDK archive link remains inaccessible in this research environment. Function signatures and decorated names were cross-checked against a public reproduction of the Script Hook V SDK header, an independent export inventory, and public ScriptHookVDotNet imports. The official product page confirms Script Hook V's ASI/native role. The production resolver is tested against a fixture DLL that exports the exact expected names. This verifies our lookup strings and function-pointer ABI against the documented x64 contract; the installed runtime must still be checked in game.

The script callback waits for either user-confirmed version pair: **GTA V Legacy 1.0.3725.0 + Script Hook V 1.0.1158.13** or **GTA V Legacy 1.0.3889.0 + Script Hook V 1.0.1158.13**. Other game/runtime pairs remain inert. On the approved pair only, the thread calls `REQUEST_SCALEFORM_MOVIE("minimap")`, then polls `HAS_SCALEFORM_MOVIE_LOADED` for up to 600 frames.

This is a non-visual first probe by default. The optional `GTa4StyleRadar.ini` setting `ScaleformProbe/EnableVisibilityTest=1` enables one controlled check after the movie loads: while `IS_PAUSE_MENU_ACTIVE` is false, `IS_RADAR_HIDDEN` is false, and `IS_MINIMAP_RENDERING` is true, the script thread calls the original `HIDE_HEALTH_ARMOUR`, waits up to 60 frames, and calls `SHOW_HEALTH_ARMOUR` (with `SET_HEALTH_ARMOUR_BAR_VISIBLE(true)` as a restore fallback). The setting defaults to `0`; the check is one-shot and is not production suppression.

- Without that explicit setting, no movie methods are called and no HUD state changes.
- The optional check changes only the original health/armor clip visibility briefly; it does not write player meter values, draw a Scaleform movie, install renderer hooks, or enable radar clipping.
- It skips the check unless the gameplay radar is active and the pause menu is closed.
- It logs the returned handle and load result, but marks `active_movie_identity=unverified`; only observing the hide/restore effect in game can confirm that the handle is the active movie.

The next runtime verification must establish that the requested handle controls the active gameplay HUD movie, that the target movie accepts the exact meter visibility methods, and that original value updates, satnav, air behavior, aircraft indicators, movie restarts and pause-map isolation remain intact. No meter method may be enabled before that controlled verification.

References:
- Official Script Hook V page: https://www.dev-c.com/gtav/scripthookv/
- Public reproduction of the SDK API declarations: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/inc/main.h
- Public reproduction of the SDK's registration lifecycle sample: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/samples/NativeTrainer/main.cpp
- Original Scaleform natives: https://lsmp.gg/docs/natives/graphics/request-scaleform-movie and https://lsmp.gg/docs/natives/graphics/begin-scaleform-movie-method

Evidence status: script-thread registration and original minimap request/load probe are implemented behind a strict version gate. An opt-in, one-time HIDE/SHOW diagnostic is available but disabled by default. Installed-runtime export names and active movie identity still require in-game verification.
