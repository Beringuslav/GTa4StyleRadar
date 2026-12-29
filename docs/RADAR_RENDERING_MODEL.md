# GTA V radar rendering model — research findings

Research status: public-source findings, not yet verified against the user's installed GTA V Legacy build.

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

## 1. The radar is not one monolithic HUD widget

The strongest current technical lead is a separation between the game-rendered map layer and the minimap Scaleform layer.

### Game-rendered map layer

Public minimap research identifies the game renderer as responsible for map tiles, roads, sea and terrain, player arrow, blips and markers, GPS route line, and interior floor-plan presentation.

This is the layer we must preserve. Replacing it with a separately drawn map would risk losing original behavior and is not an acceptable shortcut.

### Minimap Scaleform layer

The minimap Scaleform movie (minimap.gfx) is reported to own UI elements around the map, including health, armor and special-ability bars; satnav turn arrow and distance panel; underwater air meter; and aircraft yoke and stall warning.

The commonly documented archive location is:
update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf/minimap.gfx

The exact archive path and contents must be checked against each target Legacy build before modifying or packaging assets.

Reference: https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour

## 2. Original Scaleform behavior and runtime-only presentation

The original `minimap.gfx` remains part of the game and must not be edited, patched, replaced or redistributed in modified form by GTa4StyleRadar.

Public research identifies the original movie methods and live update path for health, armor, ability, satnav, air meter and aircraft indicators. This is useful for understanding which original UI elements the ASI may eventually need to suppress or supplement. It does **not** authorize editing the movie or replacing its methods.

The intended integration is runtime-only:

- Preserve the original game's Scaleform movie and all of its native update paths.
- Identify the exact original health/armor/ability clips that conflict with the new ring design.
- Suppress only those specific gameplay-HUD elements through a target-build-verified runtime mechanism.
- Leave satnav, distance, air meter, aircraft indicators, unrelated UI, and pause-menu content unchanged.
- Add the three live ring segments as a separate ASI-owned overlay, driven by verified game values and colours.
- Do not use the golf layout (type 3) as a shortcut; it removes normal bars and may disturb satnav.

The public sample class and method catalogs are structural research only. Their exact signatures and behavior must be checked against the installed GTA V Legacy build before any runtime interaction. The ASI must not call an unverified Scaleform method or assume a method signature from another build.

### Extracted Scaleform class structure

A public GTA V Scaleform extraction contains the ActionScript 2 class `com.rockstargames.gtav.minimap.MINIMAP` and confirms the existence of health, armor, ability, air and satnav presentation paths. In that sample, `SETUP_HEALTH_ARMOUR` selects small/big/golf clips, resolves child clips, applies presentation colours and reattaches satnav. The golf layout is not a solution for this project.

### Live meter methods in the minimap movie

Public Scaleform method catalogs identify methods for health, armor and ability updates, with signatures that vary between published game-build samples. These are research leads, not a target-build contract.

The preferred direction is to preserve the original game-driven value/update path and read the actual live state or original method inputs through a verified runtime adapter. Do not substitute guessed percentages or fight the game's per-frame updates with external polling. The ring geometry module accepts value/capacity pairs and converts them to a 0–120 degree fill.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

## 3. Original radar masks and the separate ring overlay

The user has confirmed that the target GTA V Legacy installation uses the original textures:

- `radarmasksm.png` — small gameplay radar mask.
- `radarmasklg.png` — expanded gameplay radar mask.

They are located in `update/update.rpf/x64/textures/graphics.ytd`. Both original textures and the containing dictionary must remain untouched. Do not edit `graphics.ytd`, replace either mask, or ship modified copies.

The ASI-owned `radardisc/radardisc.png` is a separate visual ring overlay. It may use a higher resolution than Rockstar's original assets and must preserve its transparent background. It does not replace either mask, does not render the map, and does not provide circular clipping of map tiles, blips or GPS.

A texture mask and a visual ring are separate responsibilities. The final result must clip all relevant gameplay-radar content consistently, including engine-managed blips and the GPS route, without leaving rectangular remnants. The exact runtime clipping path must be verified in the target Legacy executable.

Cfx/FiveM exposes framework-specific rounded clipping and texture replacement APIs. Those APIs are not automatically available to a single-player external ASI and must not be called unless an equivalent standalone path is independently verified.

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md), [RADARDISC_ASSET_CONTRACT.md](RADARDISC_ASSET_CONTRACT.md), and [LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md](LEGACY_RADAR_RUNTIME_HOOK_RESEARCH.md).

## 3A. Blip perimeter and GPS route are distinct runtime paths

A circular map mask changes which map pixels are visible; it does not, by itself, prove that all blip sprites, edge indicators, area/radius blips or GPS route geometry are clipped.

The current public research identifies a render-thread GPS path named `CMiniMap_RenderThread::RenderNavPath`, called from the ActionScript update path. It must be tracked separately from mask creation. The same public WebAssembly call graph shows mask setup being used from both gameplay and pause-menu setup, so a generic hook on the shared mask routine must not blindly impose a circle.

The runtime implementation must:
- apply the gameplay circle only after a target-build-verified gameplay-HUD state check;
- preserve original mask behavior for pause maps, custom maps and non-gameplay contexts;
- prove whether the GPS route is inside the foreground mask; if not, clip the ordered route polyline before its Scaleform submission;
- preserve original blip registration, filtering, priority, sprite, colour, alpha/fade, scale, mission semantics and projection;
- use radial point clamping only as a verified fallback for icons not covered by the mask, with full sprite bounds kept inside the circle;
- clip full area/radius shapes, not only their center points.

The pure `CircularClipGeometry` and `RadarMaskPolicy` modules are tested but are not connected to the game's renderer.

## 4. Small HUD radar, expanded HUD radar, and pause map are distinct targets

The frontend layout contains distinct entries for the small gameplay radar, expanded gameplay radar, and pause-menu map. Their visual similarity does not make them interchangeable.

The small HUD radar is the primary target. The expanded gameplay radar is a separate state that must be preserved and tested; whether it receives a circular mask or remains rectangular must follow the agreed gameplay design and not be inferred from the pause map.

The pause-menu map is explicitly excluded from this project. Its map, mask, layout and menu behavior must remain unchanged.

