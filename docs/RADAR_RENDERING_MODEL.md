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

## 2. Important Scaleform behavior

The existing movie exposes SETUP_HEALTH_ARMOUR(healthType). Public reverse-engineering notes report that the game selects a clip/layout through this method and updates the actual health/armor values from live player state.

This gives us a promising route: modify the existing movie's presentation while preserving its existing value-update path. We should not replace live values with values guessed or polled from a second, competing source unless testing proves it necessary.

Do not use the commonly copied layout value 3 as the solution. It selects a golf layout without the normal bars and can also remove or disturb satnav elements. That is useful evidence about the movie's structure, not an implementation for this project.

Preserve the existing satnav, air meter, aircraft indicators, restart behavior, and every other movie method that the game uses.

### Extracted Scaleform class structure

A public GTA V Scaleform extraction contains the ActionScript 2 class `com.rockstargames.gtav.minimap.MINIMAP` and confirms the existence of the health, armor, ability, air, and satnav presentation path. In that sample, `SETUP_HEALTH_ARMOUR` selects small/big/golf clips, resolves the health/armor/ability/air child clips, applies green/blue/yellow colors, and reattaches satnav. The golf layout (type 3) removes the normal bars and is not a solution for this project.

The sample's normal setup and update methods are documented in [SCALEFORM_CLASS_RESEARCH.md](SCALEFORM_CLASS_RESEARCH.md). Its exact game build is unknown, so it is structural evidence only.

### Live meter methods in the minimap movie

Public Scaleform method catalogs identify these methods in the `minimap` movie:

- `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity, showDamage)`
- `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)`
- `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)`

A recent Scaleform guide reports that the game pushes the health and armor values from the ped's live state. The ability method is present in public decompiled Scaleform method catalogs, but its exact invocation and data path must still be verified in the target Legacy build.

This is the preferred integration direction: preserve the original method inputs and their game-driven update path, and adapt the visual clips that those methods update. Do not substitute guessed percentages or fight the game's per-frame updates with external polling. The ring geometry module accepts the method's value/capacity pair and converts it to a 0–120 degree fill.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://tomgrobbe.com/fivem/scaleform/

## 3. Circular clipping and mask textures

### Updated texture route from the user's reference

The user has identified the archive `update/update.rpf/x64/textures/graphics.ytd` as the place where the circular-radar mask textures are used and replaced. This is now the first asset path to inspect for the target GTA V Legacy build.

Public modding notes for post-Casino-Heist builds identify `radarmaskm` as the active mask name in that dictionary and say the older `radarmasksm` / `radarmasklg` textures are no longer the active route in those builds. Other FiveM Legacy material still mentions `radarmasksm`, so this must be verified in the target Legacy archive; do not hard-code either naming scheme yet.

Some community mask variants reportedly encode the mask through color/luminance values rather than alpha transparency. We must inspect the target texture's channels and sampling behavior before creating a replacement.

See [RADAR_MASK_TEXTURES.md](RADAR_MASK_TEXTURES.md) for the exact inspection procedure and caveats.

Community research and existing circle-minimap mods identify radar mask textures named radarmasksm and radarmasklg in the graphics texture dictionary. The small and expanded map use different mask dimensions/layouts. The visible map shape is therefore not necessarily controlled by drawing a circular border over the rectangular radar.

Cfx/FiveM also exposes a framework-specific rounded clip selection and texture replacement workflow. Those APIs are not automatically available to a single-player external ASI. We must verify whether the target Legacy build offers an equivalent native path, or whether the asset override route is the viable solution.

A texture mask alone is not sufficient proof of a correct circular radar. The final result must clip blips and map content consistently, avoid rectangular leftovers, and keep the expanded map behavior correct.

References:
- https://fivem-minimaps.com/guides/fivem-round-minimap
- https://forum.cfx.re/t/release-forza-horizon-4-minimap/1283766/38
- https://www.gta5-mods.com/misc/circle-map-mod

### Rounded blip clipping: Cfx-only until proven otherwise

A critical compatibility check was completed against public native references.

- Cfx documents `SET_MINIMAP_CLIP_TYPE(int type)` with hash `0xB8B4490C` as a CFX client native. Its documented purpose is to switch the blip clipping object between rectangular and rounded.
- This is not evidence that the same callable native exists in the standalone GTA V Legacy executable or is exposed by Script Hook V.
- A separate GTA V native catalog identifies `DONT_TILT_MINIMAP_THIS_FRAME` as `0x6D14BFDC33B34F55`. Do not confuse that 64-bit GTA native hash with the Cfx clip native.
- Public standalone native references checked so far do not establish an equivalent general-purpose rounded blip-clipping native for GTA V Legacy.

Until a target-build implementation is verified, do not call the Cfx native from the ASI, do not invent a hash or address, and do not enumerate and manually reposition individual blips. Locate and verify the actual standalone radar projection/clamping path first.

The clipping work must preserve blip priority, visibility/fade, scale, sprite, color, mission semantics, player arrow, off-screen indicators, and interior-map behavior. GPS route clipping may be a separate path and must be investigated independently.

See [MINIMAP_CLIP_COMPATIBILITY.md](MINIMAP_CLIP_COMPATIBILITY.md) for the standalone-vs-Cfx compatibility findings.

## 3A. Blip perimeter is separate from the map mask

A circular mask changes which map pixels are visible; it does not, by itself, prove that the engine changes the rectangular edge/clamp used to position off-screen blips.

The required behavior is radial edge limiting: a blip outside the circular viewport should retain its direction from the radar center and be placed at the circle boundary, with enough inset that its rendered sprite remains fully visible. This must be applied at the actual engine-managed projection/submission point, not by manually moving a hard-coded list of known mission/shop blips.

The current `CircularClipGeometry` helper implements only the mathematical projection and is covered by unit tests. It is not connected to the game renderer yet.

## 4. Small HUD radar, expanded HUD radar, and pause map are distinct targets

The frontend layout contains distinct entries for the small gameplay radar, expanded gameplay radar, and pause-menu map. Their visual similarity does not make them interchangeable.

The small HUD radar is the primary target. The expanded gameplay radar is a separate state that must be preserved and tested; whether it receives a circular mask or remains rectangular must follow the agreed gameplay design and not be inferred from the pause map.

The pause-menu map is explicitly excluded from this project. Its map, mask, layout and menu behavior must remain unchanged.

