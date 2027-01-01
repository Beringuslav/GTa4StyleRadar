# GTA V radar rendering model — research boundaries

Research status: public API and Scaleform references only; not verified against the user's installed GTA V Legacy executable.

## 0. Strict frontend.xml scope boundary

The user's modified `frontend.xml` has a single `<minimap v="1.0">` block containing both gameplay radar entries and pause-menu map entries. Therefore, the XML block itself is not a modification target. Every `<data name="...">` entry must be classified independently.

| Entry | Project scope |
|---|---|
| `minimap`, `minimap_mask`, `minimap_blur` | Small gameplay HUD radar: in scope |
| `bigmap`, `bigmap_mask`, `bigmap_blur` | Expanded gameplay HUD radar: in scope, preserve its original behavior |
| `pausemap`, `pausemap_mask` | Pause-menu map: explicitly out of scope; do not modify |
| `gallery`, `gallery_mask` | Pause/menu gallery layout: out of scope; do not modify |
| `golf_courses` | Preserve as-is; not a radar target |

The `<PauseMenu>` section and all other frontend components are also out of scope. In particular, do not change the pause map's alignment, position, dimensions, mask, or rendering. The gameplay radar work must not alter the map shown beside the pause-menu settings.

The read-only inventory tool `tools/inspect_frontend_minimap.py` reports these entries separately. Its test fixture includes the user's supplied values for the gameplay radar, expanded radar, and pause map, and verifies that `pausemap` / `pausemap_mask` remain classified as out of scope. This is a scope guard, not an XML patcher.

## 1. Separate map rendering and HUD presentation

The radar path is split between native game state and the minimap Scaleform movie. Script Hook V exposes live blip handles, sprite IDs, colours, alpha, rotation, display/type and world coordinates. The modified `minimap.gfx` also contains the ordered `Blips` symbol list and exported `blipContainer` / `blipLayer` clips. This establishes that the original radar uses both native state and Scaleform assets, but the exact component that rasterizes each final icon has not been fully established from public interfaces alone. GTa4StyleRadar therefore preserves the original native/Scaleform path and does not draw duplicate icons. The exact clipping/placement interaction still needs validation against the user's standalone GTA V Legacy executable; do not treat FiveM/Cfx documentation as proof of a standalone runtime interface.

### Game-rendered map content

The original radar content includes map tiles, roads, sea and terrain, player arrow, blips/markers, GPS route and interior floor-plan presentation. The game exposes the active blip state through natives, while the modified movie retains the `Blips` array and blip display clips. The precise native-versus-Scaleform draw boundary is still being investigated.

This is the content GTa4StyleRadar must preserve. Replacing it with a separately drawn map or a manually maintained icon layer would risk losing original behavior and is not an acceptable shortcut.

### Original GTA V blip texture atlases

The user identified the original blip texture resources inside:

`update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf/minimap.ytd`

or the modded archive at:

`mods/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf/minimap.ytd`

The three texture entries containing the original GTA V blip artwork are:

- `blips_texturesheet_ng`
- `blips_texturesheet_ng_2`
- `blips_texturesheet_ng_3`

These are texture sheets in the game's `minimap.ytd` dictionary, not separate per-icon image files. GTa4StyleRadar must use the original GTA V sheets; it must not substitute GTA IV/SA/VC artwork, create replacement icons, or split the sheets into a collection of hand-maintained individual icon assets.

All three original DDS files are tracked under `assets/gta5_blips/` as analysis references only. They are not copied into the CI/release package and are not runtime dependencies. Their DDS headers identify DXT5-compressed textures (the checked-in sheets are 1024×1024, 1024×1024, and 1024×512 respectively). This validates container metadata, not visual contents or sprite layout. The ASI does not load static copies of these atlases. The original game/Scaleform path must continue to resolve the current build's texture dictionary. A separate atlas-memory reader or manual UV renderer is not part of the current design.

The two gameplay mask source PNGs are separate RGBA assets: `radarmasksm.png` is 512×256 and `radarmasklg.png` is 512×512 (both 8-bit RGBA). They are soft-edged circular masks and are installed as the matching `graphics.ytd` entries; do not substitute the disc artwork for either mask.

A binary audit of the user's modified `assets/minimap.gfx` found external-image tag 1009 references to `blips_texturesheet_NG_2.dds`, `blips_texturesheet_NG.dds`, and `blips_texturesheet.dds`. The third name differs from the repository's `blips_texturesheet_ng_3.dds`; the GFX declares 512×256 for that external image while the tracked DDS header is 1024×512. Their equivalence is unverified, so both names/assets must be preserved pending confirmation. The GFX also exports `radar_*` symbols, but SWF character IDs are not native blip sprite IDs.

The native sprite-ID mapping is now established at the Scaleform source level: the zero-based position of each name in `com.rockstargames.gtav.constants.Blips.getListOfBlips` is the blip sprite ID used by the game natives. The public extraction guide explicitly identifies the array position as the Blip ID used in scripts ([Cfx tutorial](https://forum.cfx.re/t/how-to-how-to-extract-all-blip-sprite-images-from-minimap-gfx/5372195)). Preserve duplicates and order: repeated names at different positions represent distinct IDs that resolve to the same exported artwork. The inspector now extracts the ordered array directly from the compiled `DoInitAction` / ActionScript bytecode in `minimap.gfx`; no exported `.as` files or static ID table are required. On the current project movie it reads 726 entries, including the five `radar_empty` and two `radar_mp_crew` occurrences. This establishes ID → symbol name / Scaleform export mapping. The original movie and game resolve the corresponding artwork through the installed texture dictionary; GTa4StyleRadar does not need to recreate those UVs while preserving the original draw path. For audit purposes, the inspector now also traces bitmap-fill edge paths and derives texture-pixel/normalized UV coordinates from the SWF BitmapMatrix when dimensions are known; this is structural analysis, not a second icon renderer. Do not confuse a Scaleform character ID or atlas order with the native sprite ID. UV extraction would only be needed if a separate custom icon renderer were later proven necessary.

### Native active-blip enumeration and sprite-catalog mapping

`GET_STANDARD_BLIP_ENUM_ID()` is the renamed `_GET_LEVEL_BLIP_SPRITE`; it is not a global iterator. The other special native, hash `0x186E5D252FA50E7D`, is now named `GET_WAYPOINT_BLIP_ENUM_ID()` in some databases but was formerly named `_GET_BLIP_INFO_ID_ITERATOR`. Its return value is an iterator token, not a sprite ID. Public native examples pass that token to `GET_FIRST_BLIP_INFO_ID` and repeatedly to `GET_NEXT_BLIP_INFO_ID` to enumerate all existing blips, then inspect each handle's attachment type. The collector now follows this global iterator path and checks the result against `GET_NUMBER_OF_ACTIVE_BLIPS()`; stale handles, duplicate handles and count mismatches fail closed. This removes the old assumption that every active sprite must first appear in the movie's `Blips` array.

The ordered `Blips.getListOfBlips()` array remains important for a different purpose: its index maps a native sprite ID to the Scaleform symbol name. It is not the active-handle enumerator. The snapshot records whether each returned sprite ID falls inside the current movie catalog, but it does not discard an active blip when the ID is outside that catalog. Such a handle is still enumerated and its sprite ID, native properties and world position are retained; resolving its symbol or custom texture remains a separate task. This is the required foundation for mods that use later or custom sprite IDs.

The per-sprite `GET_FIRST_BLIP_INFO_ID(spriteId)` / `GET_NEXT_BLIP_INFO_ID(spriteId)` query remains available as a focused diagnostic primitive. The runtime snapshot reads `GET_BLIP_COLOUR`, the separate `GET_BLIP_HUD_COLOUR` palette value, `GET_BLIP_ALPHA`, rotation, display mode, attachment type, attached entity handle, world coordinates, flashing state, minimap visibility, short-range state and GPS-route association. `GET_BLIP_INFO_ID_TYPE` distinguishes pickup-attached blips (type 6), but `GET_BLIP_INFO_ID_PICKUP_INDEX` is documented as hard-coded to return zero, so the snapshot deliberately does not claim to resolve a pickup handle. It does **not** call a `GET_BLIP_SCALE` native: the public HUD native catalog has no such getter (the available scale native is a setter). A separate `BlipPoolReader` prototype can read candidate scale X/Y and priority fields from guarded process memory, but it is not currently connected to this runtime snapshot or used by rendering. Its research-derived layout and version-specific offsets remain unverified in a live GTA V Legacy process; details and limits are documented below.

### Runtime sprite-catalog discovery

The Release build injects a read-only `GET_ASSET_ARRAY_COUNT` method into the packaged movie; it returns the length of that movie's own current `Blips` array while leaving the original `GET_ASSET_ARRAY` method unchanged. The runtime requests this count only after the named loaded-movie lookup finds the already-loaded `minimap` movie; a separately requested Scaleform instance is not treated as the game's active HUD movie. The count is used to annotate sprite-to-symbol coverage, not to limit or drive active-blip enumeration. The movie handle's identity as the active game-owned HUD instance is still unverified when named lookup is unavailable, so runtime diagnostics must retain that caveat.

The snapshot is diagnostic and does not render icons. The original native/Scaleform path remains responsible for preserving sprite lookup, atlas references, marker geometry, priority and GPS behavior; the exact draw boundary is not yet fully decoded. GTa4StyleRadar must not create a second icon renderer unless a specific native behavior cannot be preserved through the original path. Runtime integration and in-game validation of the pool reader, label text, custom texture-dictionary resolution, and the original gameplay blip/GPS clipping path remain outstanding. Custom Blips is a required compatibility case; global native-handle enumeration is covered by tests, but custom texture resolution and visual compatibility are not yet verified.

**All three sheets are in scope.** Do not classify any sheet or sprite as unusable merely because it is associated with GTA Online. Mods can port Online content into Story Mode / Single Player and then use those original Online blips there. The mapping and eventual runtime path must therefore retain Story Mode, Online-origin, and shared entries without a mode-based allowlist. The game/mod's actual live sprite reference and verified atlas metadata—not an assumption about the current game mode—must determine which original artwork is used.

This resource inventory does not authorize manually enumerating and repositioning blips. Preserve Rockstar's live blip lifecycle, filtering, priority, position/projection, sprite, colour, alpha, scale, rotation, off-screen indicators, and GPS behavior. The preferred solution remains a verified narrow integration with the original gameplay radar rendering and clipping path; any atlas-based rendering experiment must prove that it preserves those semantics and leaves the pause-menu map untouched.

### Minimap Scaleform presentation

The minimap Scaleform movie (`minimap.gfx`) is reported to own UI elements around the map, including health, armor and special-ability bars; satnav turn arrow and distance panel; underwater air meter; and aircraft yoke and stall warning.

The commonly documented archive location is:
`update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf/minimap.gfx`

The exact archive path and contents must be checked against each target Legacy build before any runtime interaction.

Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

## 2. Original Scaleform behavior and runtime-only presentation

The user's project-supplied modified gameplay `assets/minimap.gfx` is a required manual installation asset and is included in the release package under `game-assets/scaleform_minimap/`. It replaces only the gameplay `minimap.gfx` entry inside `scaleform_minimap.rpf` after the user backs up the original. The ASI must not patch or replace the movie at runtime, and no modified Rockstar archive is redistributed. Keep pause-menu map movies untouched.

Public research identifies original movie methods and live update paths for health, armor, ability, satnav, air meter and aircraft indicators. This is useful for understanding which original UI elements the ASI may eventually need to suppress or supplement. It does **not** authorize editing the movie or replacing its methods.

The intended integration is runtime-only:

- Preserve the original game's Scaleform movie and all of its native update paths.
- Identify the exact original health/armor/ability clips that conflict with the new ring design.
- Eventually suppress only those specific gameplay-HUD elements through runtime mechanisms validated independently for supported executable profiles. This is a design requirement, not an active behavior in the current build.
- Leave satnav, distance, aircraft indicators, unrelated UI, and pause-menu content unchanged. The third ring segment is context-sensitive: the diagnostic sampler reads a primary-ability structure on land and a per-dive remaining-time estimate underwater. Oxygen replaces ability in the same left segment; never add a fourth segment. The original ability/air artwork is not currently hidden.
- The ASI-owned ring is intended to become the circular presentation layer. The original minimap Scaleform must retain its contextual ability/air handoff and native update path; health, armour and third-segment samples are currently diagnostic only. Preserve the movie's update path and do not replace the game's map renderer.
- Do not use the golf layout as a shortcut; it removes normal bars and may disturb satnav.
- **Current safety state (2026-12-31):** the three-sector ring candidate is enabled for visual validation, but original Scaleform meter suppression remains disabled. The original horizontal meters remain visible. No Scaleform movie visibility method is submitted until the game-owned movie identity and exact effect are proven.

The visibility method names and their ActionScript-side behavior are supported by the user's supplied original/modified `MINIMAP.as` source. Those AS2 declarations do not establish native bridge argument types, engine-side call sites, or the identity of an externally requested Scaleform handle. Cross-build community references corroborate the requested `minimap` handle pattern, but do not establish target-build behavior. No visibility methods are submitted in the current build because the gameplay gate is false. If a future validated integration submits them, successful native dispatch alone will not prove visual suppression.

### Live meter methods in the minimap movie

Public Scaleform method catalogs identify methods for health, armor and ability updates, with signatures that vary between published game-build samples. These are research leads, not a target-build contract.

The diagnostic sampler obtains health and armour through natives, land ability through a read-only structure resolver, and underwater remaining time through a per-dive baseline estimate. These samples are published to the controlled D3D11 ring candidate; the original Scaleform meter visibility controls remain disabled. Do not substitute guessed percentages or write to the game's per-frame meter state. The resolver samples on the script thread and selects a structure layout from unique executable signatures. The dormant experimental geometry accepts normalized values, clips each fill to its fixed 120-degree sector, and applies the agreed directional depletion boundary.

The third segment follows the three-part design: special ability on land, underwater air in its place while swimming underwater, never a fourth segment. The two contexts currently use different value paths:

- On land, the special-ability value comes from a read-only primary-ability structure resolver. It resolves the player-ped accessor, then selects exactly one of the single-slot pointer-offset or dual-slot accessor layouts from unique executable signatures. It reads remaining/maximum fields with `ReadProcessMemory`, validates pointer arithmetic and finite values, and fails closed if signatures are missing, ambiguous, conflicting, or data is invalid. This is reverse-engineered internal state, not a documented native scalar getter, and requires validation across supported Legacy builds.
- Underwater, the runtime reads `GET_PLAYER_UNDERWATER_TIME_REMAINING` and normalizes it against the first valid remaining-time sample of the current dive. This is a per-dive ratio proxy, not a readback of `SET_AIR_BAR`'s displayed 0–100 value. It avoids a fixed breath-duration assumption but still needs in-game comparison, including the original low-air warning threshold.

The source contains code for requesting `SET_HEALTH_ARMOUR_BAR_VISIBLE(false)`, `HIDE_AIR_BAR()` and `SET_ABILITY_BAR_VISIBLE(false)`, but all such calls are inside the disabled gameplay-overlay gate. None is submitted in the current build; original horizontal meter artwork remains untouched. If these calls are enabled in a future validated integration, successful native dispatch would only confirm that the movie accepted the request; it would not prove visible suppression.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

## 3. User-provided circular mask references and the separate decorative ring asset

The user identified `radarmasksm.png` and `radarmasklg.png` as the required small and expanded gameplay radar mask assets. Both are included in the release package under `game-assets/graphics_ytd/`, with installation instructions in `game-assets/README.txt`. Their target archive location is `update/update.rpf/x64/textures/graphics.ytd`.

The user's description is that the black square/rectangular texture canvas contains a circular map region in the place where the square/rectangular map region would otherwise be; the circle is filled with map imagery. These files are **not documented here as verified, unmodified Rockstar originals**: their exact bytes, provenance and alpha-channel semantics have not been independently inspected in this environment. See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md).

The mask references establish the intended circular map shape, but they do not by themselves establish which standalone GTA V Legacy render stage loads or applies them, nor whether blips and GPS use the same clipping path. GTa4StyleRadar must preserve the game's own radar mechanisms and verify the correct mask application point for each supported executable build. Do not substitute a black overlay over a rectangular radar.

The ASI-owned `radardisc.png` is the front artwork texture. The renderer preserves its authored RGB and alpha in its own artwork-composition pass. Its alpha silhouette is measured radially to obtain the annular inner and outer radii; this geometry defines the meter band. Three equal 120-degree sectors contain health on the right, armour on the bottom, and ability/oxygen on the left. Health depletes top-to-bottom, armour right-to-left, and ability/oxygen top-to-bottom. The artwork RGB and per-pixel alpha are not sampled to clip meter fills or troughs.

### Empty/trough meter layers

The renderer has a separate full-sector trough pass for health, armour and ability/oxygen, drawn below each active fill and clipped by the same annular sector geometry as the active fills. The three `emptyMeterColors` remain alpha-zero in production until their exact original target-game values are extracted from the relevant GFX shape/timeline data. The current text fragments identify `healthTrough`, `armourTrough`, `abilityTrough` and `airTrough`, but do not expose their numeric fills or colour transforms. Do not substitute generic black, a darkened active colour, or guessed HUD palette entries.

### Liquid-wave adaptation from Bully-ish-HudUi

The optional edge animation is an adaptation of the user's `Beringuslav/Bully-ish-HudUi/source/Radar.cpp` `DrawWaveIndicator` implementation ([source](https://github.com/Beringuslav/Bully-ish-HudUi/blob/main/source/Radar.cpp)). That code subdivides the fill edge into 48 strips, evaluates two sine components (frequencies 2.2 and 3.7, time speeds 2.4 and 1.65, secondary amplitude ratio 0.28), and draws each strip with the corresponding original texture UVs. The wave phase advances independently of meter-value changes; amplitude is bounded by 1.2% of the full draw-area height and 18% of the current fill depth. Its left/right helpers use the local half-disc UV ranges (0–0.5 and 0.5–1), while the textured draw preserves the source artwork's alpha mask. The GTA V adaptation retains the same authored wave parameters and local-sector normalization, but applies the user's three 120-degree ring geometry and D3D11 mask shader rather than copying the original two-half layout. Health normalizes across the right sector's local X span, armor across the lower sector's local Y span, and ability/oxygen across the left sector's local X span. It must not normalize all three against the full disc width, which would distort the wave frequency. Geometry tests cover local 0-to-1 coordinates for all three sectors.

### Shared radar anchor adaptation

The same `Beringuslav/Bully-ish-HudUi/source/Radar.cpp` source also establishes a shared-anchor pattern, not just a wave formula. Its `mLeedsHudPos`, `LIVE_POS_X`, `LIVE_POS_Y`, `LIVE_RING`, and `LIVE_BASE` values are derived together from the radar scale. `renderHudElement` uses that anchor for the disc, while `applyHudTranslation` uses the same position and base scale for map-coordinate projection. This keeps the disc and the original map projection aligned as the HUD radar scales.

GTa4StyleRadar adapts the common-anchor principle to the supplied gameplay `minimap_mask` rectangle: the overlay centre and radius are derived from the same normalized viewport rectangle, and the disc artwork, three sector fills, and shared dividers all use that centre. The current ASI does **not** yet apply that anchor to the game's map projection, blip projection, or GPS route; those original paths remain untouched because no standalone target-build transform hook has been verified. Therefore this is an overlay-anchor adaptation, not a claim that the original map and blips are already synchronized with the ring. Do not copy the Bully/RenderWare addresses or hook calls.

Cfx/FiveM exposes framework-specific rounded clipping and texture replacement APIs. Those APIs are not automatically available to a single-player external ASI and must not be called unless an equivalent standalone path is independently verified.

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md), [RADARDISC_ASSET_CONTRACT.md](RADARDISC_ASSET_CONTRACT.md), and [LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md](LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md).

## 3A. Blip perimeter and GPS route must be verified independently

A circular map mask changes which map pixels are visible; it does not, by itself, prove that all blip sprites, edge indicators, area/radius blips or GPS route geometry are clipped.

The target-build research must independently establish:

- which renderer path submits ordinary and off-screen blips;
- whether player/heading indicators, labels, and area/radius shapes use the same clipping boundary;
- how GPS route geometry is generated and submitted;
- whether the GPS route is covered by the same verified circular clip as map pixels and blips;
- how the relevant gameplay-HUD state is distinguished from the pause-menu map.

Do not infer internal function names, layer ownership, call graphs, or state fields from unverified source mirrors or generated game translations. Do not hook a generic mask or rendering routine unless its target-build call sites prove that the change is limited to the gameplay HUD.

The runtime implementation must:
- apply the gameplay circle only after a target-build-verified gameplay-HUD state check;
- preserve original behavior for pause maps, custom maps and non-gameplay contexts;
- preserve original blip registration, filtering, priority, sprite, colour, alpha/fade, scale, mission semantics and projection;
- never reposition or clamp individual blips as a substitute for clipping; the complete original marker geometry, including edge indicators and area/radius shapes, must be clipped by the verified gameplay boundary;
- clip full area/radius shapes, not only their center points;
- preserve disconnected GPS route portions as separate paths and preserve route metadata.

The pure `CircularClipGeometry` and `RadarMaskPolicy` modules are tested but are not connected to the game's renderer.

## 4. Small HUD radar, expanded HUD radar, and pause map are distinct targets

The frontend layout contains distinct entries for the small gameplay radar, expanded gameplay radar, and pause-menu map. Their visual similarity does not make them interchangeable.

The small HUD radar is the primary target. The expanded gameplay radar is a separate state that must be preserved and tested; whether it receives a circular mask or remains rectangular must follow the agreed gameplay design and not be inferred from the pause map.

The pause-menu map is explicitly excluded from this project. Its map, mask, layout and menu behavior must remain unchanged.


## 5. Direct3D presentation is not a clipping solution

The Microsoft DXGI contract defines `IDXGISwapChain::Present` as presentation of a rendered image. It is not a radar-specific event. The public Script Hook V D3D11 hook dispatches registered callbacks from its Present detour before calling the original Present function. The current project can register this callback and record invocation, but the fail-closed gameplay gate makes it return before drawing the ASI-owned ring. Even when enabled in a future build, a Present callback is only a frame-level overlay: it cannot by itself clip already-submitted map pixels, blip sprites, or GPS geometry, and it does not identify whether the frame contains a gameplay radar or a pause-menu map.

The callback is not approved as the whole-radar implementation. Its availability, ordering, gameplay-only timing, and visual output still require in-game verification. The map/blip/GPS clipping and whole-radar positioning features require a separate target-build-verified integration point. The current overlay must continue to preserve D3D11 state and handle resize/device-reset conditions.

References:
- https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present
- https://learn.microsoft.com/en-us/windows/desktop/api/dxgi/nf-dxgi-idxgiswapchain-resizebuffers
- See [D3D_PRESENT_OVERLAY_RESEARCH.md](D3D_PRESENT_OVERLAY_RESEARCH.md).


### Binary structure retained by the modified minimap movie

The read-only GFX inspector now verifies additional original movie structures in the repository's modified \`assets/minimap.gfx\`:

- Exported \`blipContainer\` character ID 125 contains \`blipLayer\` character ID 124.
- \`blipLayer\` is itself a sprite with a child character ID 123.
- The minimap ActionScript contains references to \`CONTENT\`, \`mapMask\` and \`setMask\`, and the \`SET_MASK\` / \`MINIMAP_MASK\` hook names.
- The inspector test checks that these references and the nested blip-container relationship survive the release catalog patch.

This is evidence that the modified movie retains a blip display structure and a content-mask API/reference path. It does **not** prove that \`blipContainer\` is a child of \`CONTENT\`, identify the runtime source or geometry of \`mapMask\`, or prove that every icon, label and GPS element is clipped by the same mask. In particular, do not assume that \`mapMaskSquare\` or the \`radar_mask\` blip symbol is the gameplay mask. The exact mask object and native-to-Scaleform handoff remain open research items.


### Built-in GFX marker families must remain intact

The modified `minimap.gfx` also supplies the Scaleform-side symbol and presentation machinery for built-in minimap markers, not just the radar mask and meter controller. This includes police/wanted markers, weapon and other item/pickup markers, and the broader ordered `Blips` symbol catalogue (missions, shops/services, vehicles, player/faction/activity markers, and more). Preserve the complete catalogue, exported symbols, classes, timeline clips, transforms, colour/alpha and visibility behavior. Do not assume all artwork is a bitmap embedded in the GFX: symbols can resolve through the live game's `minimap.ytd` texture dictionary and its current atlas sheets.

Native blip-handle enumeration and GFX-side icon presentation are related but distinct responsibilities. The current snapshot is diagnostic; it does not replace or fully explain the GFX's built-in marker path. Before implementing any custom icon renderer, trace how each relevant symbol is exported, instantiated, populated with live data, textured, positioned, prioritized and clipped. Retain the game's own path wherever possible, including markers originating from Online content that mods expose in Story Mode.


## Blip pool-reader prototype and remaining validation

The current runtime snapshot obtains sprite, palette colour, HUD colour, alpha, rotation, display, attachment type, coordinates, flashing, minimap visibility, short-range state, and GPS-route association through documented natives. The public native set exposes setters for scale and priority, but no corresponding `GET_BLIP_SCALE` or `GET_BLIP_PRIORITY` getter.

As comparative reverse-engineering evidence, ScriptHookVDotNet's `Blip.cs` reads scale, priority, custom-name pointers, display-name hashes, secondary colour, and property flags from the game's internal blip object. Its `NativeMemory.GetBlipAddress` locates a blip-pool slot using the low 16 bits of the handle and validates the creation generation stored in the object. It locates the pool and capacity through code signatures rather than a hard-coded executable address; several object-field offsets change between game builds. References: [Blip.cs](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Blip/Blip.cs) and [NativeMemory.cs](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/core/Game/NativeMemory.cs).

A separate `BlipPoolReader` prototype is implemented and compiled. It scans the main executable's `.text` section for unique pool/capacity signatures, resolves their RIP-relative storage locations, checks readable memory ranges, validates the handle generation, and reads candidate scale X/Y and priority fields. Scale-Y and priority offsets are selected from the executable file version. Before build 463.1, scale Y falls back to the X field; from build 463.1 onward, a separate Y field is selected. If the executable version cannot be identified, the reader keeps the scalar-scale fallback and leaves priority unavailable.

**Important limitation:** the reader is not currently called by `CollectAllBlips` or the runtime sampler. Its values are not part of the live `blip_snapshot` log and are not used by rendering. Existing tests cover synthetic signature resolution and version-to-offset selection; they do not exercise reads from a live GTA process. The signatures and field offsets are research-derived candidates, not validated layouts for the supported GTA V Legacy builds. Keep this reader diagnostic-only until live values, handle reuse, and signature stability are independently verified in-game. Unknown or ambiguous signatures and unreadable memory must continue to fail closed.
