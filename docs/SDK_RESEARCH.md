# GTA V Legacy SDK and rendering research

> **Research status clarification (29 December 2026):** This document contains research leads, not proof of a standalone renderer integration point. Cfx/FiveM material is comparative only; Cfx natives, runtime APIs, Scaleform contracts, and clipping behavior must not be treated as available to a standalone GTA V Legacy ASI. No renderer hook, shared map/blip/GPS clip, or gameplay-only call site is currently verified. The independent analysis and evidence gates in [INDEPENDENT_RADAR_RENDERING_ANALYSIS.md](INDEPENDENT_RADAR_RENDERING_ANALYSIS.md) take precedence wherever earlier wording sounds conclusive.

## Project design requirement: preserve the original meter system

The health, armor, special-ability, and underwater oxygen indicators are intended to use GTA V's original minimap/HUD meter mechanisms wherever those mechanisms can provide the required behavior. This is a core design requirement, not an optional optimization.

The preferred path is to preserve the game's own meter lifecycle and data flow: the original game supplies live values, capacities, state changes, transitions, warning behavior, colors, and timing; GTa4StyleRadar changes only the visual presentation needed to achieve the circular three-segment design. In particular, investigate whether the original minimap Scaleform meter methods and their existing update calls can be adapted or extended without replacing their underlying behavior.

Do not assume that reading values through natives and drawing replacement arcs is equivalent to preserving the original system. A custom renderer is a fallback only for presentation work that cannot be achieved through a verified original mechanism, and it must not become the default architecture merely because a standalone geometry test works. Any such fallback must be justified by a documented limitation of the original path and must preserve the original game's values and state transitions.

The repository's D3D11 triangle renderer is currently invoked from an optional Script Hook V Present callback to attempt an ASI-owned status-ring overlay. WARP-backed tests validate renderer behavior and geometry, but they do not prove that the callback runs at the correct point in GTA V's HUD composition or that the overlay is visually correct in game.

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

The same public research identifies SETUP_HEALTH_ARMOUR as the Scaleform method selecting the health/armor/ability presentation and reports that the game supplies live health/armor values. Its community description of the golf layout (argument 3) claims that normal bars are removed and satnav behavior can be disturbed. That claim is not sufficient for the user's target movie: the supplied target MINIMAP.as follows the big status-container path for type 3 and additionally attaches GOLF, while the user's symbol inspection found the same major health/armor/ability/air groups inside GOLF. Therefore, type 3 is not an established bar-suppression method and must not be used as one.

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

### ScriptHookVDotNet special-ability memory reference (31 December 2026)

With the user's approval, the public [ScriptHookVDotNet repository](https://github.com/scripthookvdotnet/scripthookvdotnet) is an explicitly acknowledged research reference for the read-only special-ability meter resolver in this project. The inspected source revision is [2627b0ed87a18f35dbe216e890eafcd178e74642](https://github.com/scripthookvdotnet/scripthookvdotnet/tree/2627b0ed87a18f35dbe216e890eafcd178e74642).

Relevant source files:

- [NativeMemory.cs](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/2627b0ed87a18f35dbe216e890eafcd178e74642/source/core/Game/NativeMemory.cs) resolves the player-ped accessor and the primary special-ability structure. Its inspected implementation uses the signature `8B C2 B2 01 8B C8 E8 ?? ?? ?? ?? 48 85 C0 74 53 8A 88 ?? ?? ?? ?? F6 C1 01 75 05 F6 C1 02 75 43 48` for the player-ped accessor. For the special-ability structure it has two layout paths: a relative-call signature `0F 84 49 01 00 00 33 D2 E8` for the two-slot layout, and `0F 84 46 01 00 00 48 8B 9B` followed by a 32-bit pointer offset for the older single-slot layout.
- [Player.cs](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/2627b0ed87a18f35dbe216e890eafcd178e74642/source/scripting_v3/GTA/Player.cs) reads the remaining meter as a float at structure offset `0x34` and the maximum meter as a float at `0x3C`.

The current GTa4StyleRadar reader already contains these public signature families, relative-call resolution, the legacy pointer-offset extraction, and the two float offsets. This comparison therefore does **not** justify changing the offsets blindly. The unresolved failure is why the project's scanner/resolver does not successfully recognize and validate the expected path in the observed runtime. That must be diagnosed independently (including executable section bounds, match counts, resolved target addresses, calling convention, pointer validity, and live structure values).

**Important difference in compatibility policy:** ScriptHookVDotNet selects the two-slot or single-slot path using its own game-version check. GTa4StyleRadar must not copy that version-number gate. It must select only from uniquely matched, validated runtime capabilities; zero, ambiguous, conflicting, or structurally invalid matches remain unsupported and must fail safely.

ScriptHookVDotNet is a public source-code research reference only. It is not a project dependency, does not supply a guaranteed ABI for every GTA V Legacy build, and does not prove that the inspected signatures or offsets are valid in the user's installed executable. No ScriptHookVDotNet binaries or runtime components are required or to be bundled.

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

The page lists a current Script Hook V release and supported GTA V patches (checked 29 December 2026). This is a compatibility statement for that release, not proof that GTa4StyleRadar's internal hooks work across supported Legacy executables.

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

The original HUD native catalogue also contains `SET_HUD_COMPONENT_POSITION(int id, float x, float y)` and `GET_HUD_COMPONENT_POSITION(int id)`. These are general HUD-component APIs; their public declarations do not identify a minimap component ID. The documented HUD component list for the per-frame hide/show API enumerates wanted stars, weapon icon, cash, area/street names, reticle, subtitles, radio stations, weapon wheel, and related HUD components, but does not identify the minimap as one of them. No public source maps an ID accepted by SET_HUD_COMPONENT_POSITION to the complete gameplay radar. Do not guess an ID or assume this native moves map tiles, blips, GPS and meter clips together. GET_HUD_COMPONENT_POSITION could support a future read-only diagnostic, but it does not establish a safe setter target.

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


### Script Hook V SDK texture and presentation APIs (30 December 2026)

The public Script Hook V SDK header declares:

- `PresentCallback` as `void(*)(void*)`;
- `presentCallbackRegister` and `presentCallbackUnregister`;
- `createTexture` and `drawTexture`;
- script registration, wait, native invocation, and unregistration functions.

The public Script Hook V implementation clarifies the callback contract. Its D3D11 hook detours `IDXGISwapChain::Present`. In the detour, it calls its drawing routine before invoking the original Present function. The drawing routine renders Script Hook V's own queued textures, then invokes each registered Present callback with the swap-chain pointer. It saves and restores the D3D11 context state around each callback. The callback therefore runs at a frame-level presentation boundary; it is not called from the game's radar projection or map/blip/GPS renderer.

**What this establishes:** the callback is a supported candidate for an ASI-owned overlay on the game's swap-chain backbuffer. The callback does not receive radar objects, world-to-radar transforms, clip geometry, or a gameplay-radar render-pass identifier. It cannot retroactively reposition or circularly clip original map tiles, blips, off-screen indicators, or GPS geometry that the game has already submitted. It must not be presented as a solution for the whole-radar `Position` feature.

The current project resolves the six required script/native exports dynamically and the two Present callback exports as optional capabilities. The diagnostics worker waits for Script Hook V and performs registration after `DllMain` has returned. The script thread samples game state; the Present callback consumes the published snapshot and attempts to draw the status ring. No native calls are made from the Present callback. The runtime callback and its exact timing/visual behavior have not yet been verified in game.

The current project does **not** use Script Hook V's `createTexture`/`drawTexture` API. It uses its own D3D11 triangle renderer. The diagnostics worker decodes `radardisc/radardisc.png` through WIC before enabling the script thread. The renderer binds the decoded RGBA texture as a shader resource and multiplies ring-pixel alpha by the sampled texture alpha. The same shader mask is used for wave and static fill, so `EnableWaveEffect` remains independent of alpha masking.

Sources:
- Script Hook V SDK header: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/inc/main.h
- Script Hook V D3D11 Present detour and callback dispatch: https://github.com/Give-Two/ScriptHookV/blob/master/ScriptHookV/DirectX/D3d11Hook.cpp
- Script Hook V callback registration implementation: https://github.com/Give-Two/ScriptHookV/blob/master/ScriptHookV/Scripting/ScriptManager.cpp
- Microsoft `IDXGISwapChain::Present`: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present
- Microsoft D3D11 pixel-shader resource binding: https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-pssetshaderresources

Evidence status: the callback signature and dispatch ordering are documented by the public SDK header/source. This is not a guarantee that every installed ScriptHookV.dll build has identical implementation details, and it does not identify a GTA V radar render hook.

### Script Hook V release notes and multi-build compatibility policy

The official Script Hook V product page lists a current release and associated GTA V patch support. That compatibility statement does not prove that GTa4StyleRadar's internal hooks work on every Legacy executable. Historical runtime logs are observations of past test environments only; they must not designate a reference game version or be used to infer the user's current installation. Do not ask the user to change or downgrade the game. Establish compatibility through version-independent capability detection, validated signatures, and controlled in-game tests.

The official page's current support list does not establish compatibility of every older Legacy build with the current Script Hook V release. The project's runtime policy is version-agnostic capability detection rather than a hardcoded version-pair allowlist: it resolves the required exports and attempts registration when the module/API is present. This does not guarantee that every combination works. Any unsupported or missing capability must remain inactive and be reported without rejecting a build solely because its version string is unfamiliar.

The official Script Hook V SDK download link was inspected previously, but the archive was not obtained in this research environment. The project therefore resolves the minimal public SDK API exports dynamically and does not link against an unverified import library. The export names and signatures are covered by a local fixture test; the installed runtime's exact behavior still requires in-game verification.

References:
- Official Script Hook V product page and supported-patch statement: https://www.dev-c.com/gtav/scripthookv/
- Script Hook V SDK header: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/inc/main.h

Evidence status: official product-page support statement and public SDK declarations; no claim that the current installed game build or callback behavior has been verified after the last supplied runtime log.

### Current GTa4StyleRadar Script Hook V integration

The current runtime resolves these six required Script Hook V exports: `scriptWait`, `scriptRegister`, `scriptUnregister`, `nativeInit`, `nativePush64`, and `nativeCall`. The two Present callback exports, `presentCallbackRegister` and `presentCallbackUnregister`, are optional. If the required exports are missing, the script thread is not registered. If the optional Present pair is missing, the overlay callback is not registered.

The diagnostics worker waits briefly for `ScriptHookV.dll`, resolves the exports, registers the Present callback when available, and registers the script thread after `DllMain` has returned. The script thread samples health, armour, HUD palette colours and underwater context. On land it uses a read-only special-ability structure reader based on public ScriptHookVDotNet research approved by the user; underwater it samples remaining breath time and normalizes it against the first valid sample of the current dive. This underwater baseline is a prototype estimate, not a verified target-HUD percentage. The reader reports detailed resolution and read status and contains structured exceptions from its build-sensitive accessor calls.

The Present callback can be registered and invoked, but the compile-time `kGameplayOverlayEnabled=false` safety gate keeps the published gameplay-visible state false. It therefore does not draw the ASI-owned ring. The same gate prevents the Scaleform movie request and all meter-visibility method submissions. Original HUD meters remain untouched.

Current limitations:
- The callback's invocation and gameplay-only timing have not been visually verified in game.
- The visibility predicate is not a complete classifier for every frontend, expanded-radar, interior or pause-map state.
- The dormant ring geometry is based on the supplied small-radar mask layout; expanded-radar positioning and verified alignment with the original map are not implemented.
- Health and armour samples are read-only native values. The renderer's colour/fill treatment has not been validated against the original GTA V meter artwork.
- The special-ability reader is build-sensitive. Signature uniqueness, executable target checks and SEH fault containment do not prove compatibility with every Legacy executable.
- The underwater baseline is not a verified maximum breath capacity and must not be presented as an exact original air-meter value.
- The decoded `radardisc.png` alpha and runtime-measured white meter-field radius are inputs to the dormant ASI renderer only. They do not clip the original map, blips, labels or GPS.
- The Present callback is an overlay path, not a hook into the original radar renderer. It does not reposition or clip the original radar.
- The current gameplay overlay remains fail-closed. No original minimap Scaleform movie is requested and no original meter visibility method is called while the gate is false.

This remains a diagnostics prototype, not a game-test-ready radar replacement. Do not prepare a test package until the original-map clipping path is established, the radial meter sources and rendering are complete, the replacement matches original GTA V visual quality at actual display scale, and original horizontal meters can be suppressed without breaking unrelated HUD behavior.

### Underwater air meter native evidence

The runtime currently calls GET_PLAYER_UNDERWATER_TIME_REMAINING(Player), hash 0xA1FCF8E6AF40B731, for remaining seconds and IS_PED_SWIMMING_UNDER_WATER(Ped), hash 0xC024869A53992F34, as the underwater-context signal. It records the first valid remaining-time sample of each dive as a temporary baseline and normalizes subsequent samples against it.

This is not a verified maximum breath capacity or a proven match for the original HUD's normalized air value. No public getter for the player's maximum underwater time has been established. The original target `MINIMAP.as` contains `SET_AIR_BAR(newAirValue)`, but its engine-side caller and normalized argument source remain unverified. The current fail-closed gate means this sample is diagnostic only; the original Scaleform air clip is not hidden and the replacement oxygen segment is not drawn.

References:
- GET_PLAYER_UNDERWATER_TIME_REMAINING: https://lsmp.gg/docs/natives/player/get-player-underwater-time-remaining
- _SET_PLAYER_UNDERWATER_TIME_REMAINING (PLAYER reference used only to confirm the getter's time scale; the mod does not call this setter): https://cfxnatives.dev/natives/_SET_PLAYER_UNDERWATER_TIME_REMAINING
- PLAYER native catalogue entry: https://appi-rp.com/natives/player
- IS_PED_SWIMMING_UNDER_WATER native list: https://runtime.fivem.net/doc/natives/?n_PED=

### Original minimap Scaleform research boundary

The user supplied complete original and modified `MINIMAP.as` sources in the project conversation. The modified source shows `CONTENT.setMask(TIMELINE.mapMask)` during initialization, but does not establish that separately attached blips, labels, satnav or status clips are descendants of `CONTENT` or receive the same mask. The source pair should be compared directly; the modified-source findings are preserved in `docs/MINIMAP_AS_MODIFIED_SOURCE_NOTES.md`.

Public ScriptHookVDotNet research indicates that `REQUEST_SCALEFORM_MOVIE_INSTANCE` is an alias of `REQUEST_SCALEFORM_MOVIE` and that the library documents one active instance of a movie at a time. This weakens the assumption that requesting `minimap` necessarily creates a duplicate movie, but does not prove that an external ASI's handle is the exact active game-owned HUD movie. The SHVDN validity checks also depend on SHVDN's own runtime and script-resource tracking and cannot be copied as an ASI identity check.

The current runtime's Scaleform request and visibility-method code is guarded by `kGameplayOverlayEnabled=false`; none of those calls is active. Before enabling any runtime Scaleform interaction, establish the exact target-build movie identity and prove that the intended method affects only the desired gameplay-HUD elements while preserving satnav, air behavior, aircraft indicators, movie restarts and the pause-menu map.



### Special-ability reader diagnostics

The runtime log now records `ability_reader_status` separately from the selected layout and the Boolean read result. This distinguishes failure to obtain the executable section, missing or ambiguous player-ped/layout signatures, conflicting layout families, invalid relative-call targets or pointer offsets, and live player/meter pointer or value failures. A `ready` status means one read returned a structurally valid meter sample; it does not prove that the visual replacement or original HUD suppression is correct. The resolver remains read-only and fail-closed. It does not substitute zero as a valid sample, select a layout by game version, or enable the gameplay overlay.


### Guarding build-sensitive accessor calls

A unique signature and an executable target are necessary checks, not proof that calling a build-sensitive internal function is safe. The player-ped and dual-slot special-ability accessors are now invoked behind narrow Windows structured-exception boundaries. An access violation or other structured exception is reported as `player_ped_accessor_fault` or `ability_accessor_fault`; it does not terminate the reader's script loop or turn an invalid sample into zero-as-valid. This is defensive fault containment, not a substitute for matching and validating each supported executable build.
