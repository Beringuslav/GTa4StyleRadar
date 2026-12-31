# GTA IV Data Files — Radar and HUD Reference

## Purpose and scope

This document records observations from the user-supplied `gta4 common data.zip` and explains how those observations may inform **GTa4StyleRadar for GTA V Legacy**.

The archive is from the user's original **Grand Theft Auto IV: Complete Edition, Steam version 1.2.0.59, before downgrade**. Keep this provenance explicit: do not silently mix these values with files from the user's downgraded GTA IV installation or another platform/release.

The archive contains 3,046 entries, including 83 `.dat` files. The files discussed here are configuration/reference data, not GTA V runtime assets.

This is a research reference, not a port of GTA IV's HUD implementation. GTA V remains authoritative for GTA V radar rendering, map projection, blips, GPS, colors, gameplay state, and Scaleform behavior.

## Source files inspected

| File in archive | Relevant contents | Intended use in this project |
|---|---|---|
| `data/hud.dat` | HUD item positions, dimensions, color identifiers and alpha values; separate `[HD]` and `[CRT]` sections | Reference for radar layout, normalized coordinates, size relationships and opacity |
| `data/frontend.dat` | Frontend map bounds, zoom range, labels, legend and cursor parameters | Reference for how a game data file exposes map/frontend layout parameters |
| `data/frontend_pc.dat` | PC-specific frontend parameters, including map settings | Compare PC-specific presentation values; not a GTA V configuration source |
| `data/hudColor.dat` | RGB definitions for GTA IV HUD color identifiers, with HD and CRT variants | Reference only for understanding GTA IV's named-color organization |
| `data/fonts.dat` | Font mapping and a dedicated radar-blip font-size entry | Reference for the relationship between radar blip presentation and font configuration |

## 1. Radar layout in `hud.dat`

The file explicitly separates HD and CRT layouts. Its header says the correct section must be used for the relevant display type and that positions should remain within safe areas.

### HD section

The relevant entries are:

```ini
HUD_RADAR             0.064,0.745  0.161,0.211  HUD_COLOUR_WHITE 150
HUD_RADAR_BLIP_SIZE   0.0,0.0     0.060,0.041  HUD_COLOUR_WHITE 255
HUD_MAP_BLIP_SIZE     0.0,0.0     0.016,0.009  HUD_COLOUR_WHITE 255
```

Recorded values:
- Radar position: `0.064, 0.745`.
- Radar size: `0.161, 0.211`.
- Radar color identifier: `HUD_COLOUR_WHITE`.
- Radar alpha: `150/255` (approximately 58.8%).
- Radar blip size: `0.060, 0.041`.
- Map blip size: `0.016, 0.009`.

### CRT section

The corresponding entries are:

```ini
HUD_RADAR             0.089,0.720  0.150,0.197  HUD_COLOUR_WHITE 150
HUD_RADAR_BLIP_SIZE   0.0,0.0     0.084,0.056  HUD_COLOUR_WHITE 255
HUD_MAP_BLIP_SIZE     0.0,0.0     0.016,0.013  HUD_COLOUR_WHITE 255
```

The CRT section changes the radar position and size and also changes the radar-blip dimensions. This is direct evidence that the GTA IV data format treats radar placement and blip sizing as display-profile-dependent parameters.

### Interpretation and limits

These are GTA IV HUD configuration values. The file header explicitly warns that positions must remain inside safe areas and that the correct HD/CRT profile must be selected. The coordinate system's exact runtime transform is not specified in this text file, so the values must **not** be copied as literal GTA V coordinates or assumed to share GTA V's origin, safe-area calculation, aspect-ratio correction, or render transform.

A useful geometric clue appears when the horizontal size is evaluated on a 4:3 logical-width basis: `0.161 × 4/3 = 0.2147`, close to the HD vertical size `0.211`; the CRT values similarly give `0.150 × 4/3 = 0.200`, close to `0.197`. This is consistent with (but does not by itself prove) a 4:3-normalized horizontal coordinate basis that keeps the radar item approximately square on a 16:9 display. Treat this as an evidence-based interpretation, not a documented engine guarantee.

The alpha value of 150 belongs to the GTA IV radar HUD item in this data file. It is not proof of the alpha used by `radarringback.png`, and it is not a target opacity for the GTa4StyleRadar artwork.

The values describe configured item dimensions; they do not establish the exact visible circular radius or the dimensions of the map's clipping mask.

## 2. Frontend map parameters

Both `data/frontend.dat` and `data/frontend_pc.dat` contain a map-parameter block. The principal entries are:

```ini
MAP_map_border_init       800.00000 0.00000
MAP_map_border_length     1600.00000 0.00000
MAP_map_scroll_zoom       2.00000 4.00000
MAP_map_WestNorth_limit   2950.00000 2275.00000
MAP_map_EastSouth_limit   2330.00000 1150.00000
```

These entries show that GTA IV stores map border initialization/length, a zoom interval, and world/map bounds in frontend data. The same core values appear in both the general frontend data and the PC-specific file.

The files also contain presentation parameters for:
- area-name position and text size;
- blip-name position and text size;
- legend position, text size, blip size and spacing;
- cursor fade;
- blip hover alpha.

Examples from the first PC map block:

```ini
MAP_area_name_position  0.91000 0.22100
MAP_area_name_size      0.19200 0.29250
MAP_blip_name_position  0.02100 0.01600
MAP_blip_name_size      0.25350 0.32200
MAP_legend_position     0.08800 0.18400
MAP_legend_text_size    0.24400 0.38550
MAP_legend_blip_size    0.01800 0.02475
MAP_legend_spacing      0.00800 0.03300
MAP_cursor_fade         0.28000 0.50400
MAP_blip_hover_alpha    200.00000 0.00000
```

The PC file contains a second map block later in the file, with some presentation values changed. Therefore, a value must be identified together with its section/block and platform context; do not treat every repeated key as one universal setting.

### Relevance to GTA V

The useful design lesson is the separation of:
1. map/world bounds and zoom behavior;
2. map viewport/layout;
3. blip and label presentation;
4. cursor/legend presentation.

This supports keeping the GTA V map projection and gameplay radar pipeline intact while treating the ring artwork as a separate presentation layer.

These GTA IV values do not reveal GTA V's minimap transform, mask binding, texture dictionary lookup, or clipping implementation. They must not be used to calculate or override GTA V map coordinates.

## 3. HUD colors in `hudColor.dat`

The file defines named RGB values and provides separate HD and CRT sections. Examples from the HD section:

| GTA IV color identifier | RGB |
|---|---:|
| `HUD_COLOUR_PURE_WHITE` | 255, 255, 255 |
| `HUD_COLOUR_WHITE` | 225, 225, 225 |
| `HUD_COLOUR_BLACK` | 0, 0, 0 |
| `HUD_COLOUR_RED` | 153, 69, 69 |
| `HUD_COLOUR_BLUE` | 74, 148, 160 |
| `HUD_COLOUR_GREEN` | 87, 124, 88 |
| `HUD_COLOUR_SIMPLEBLIP_DEFAULT` | 159, 201, 166 |

The CRT section changes some neutral and display-related values, while many named colors remain the same.

**Do not copy these RGB values into GTa4StyleRadar.** They describe GTA IV's palette. GTA V's native HUD colors and warning/flash behavior remain authoritative for the GTA V health, armor, ability and oxygen meters, as well as GTA V map blips.

The useful reference is organizational: named semantic color identifiers are preferable to scattering unexplained RGB constants through rendering code.

## 4. Radar blip font entry in `fonts.dat`

The archive contains this dedicated section:

```ini
# Radar blip size (based on 32 width)
[RADAR_BLIP]
29 # SIZE_FOR_BLIPS_IN_FONT_STRINGS
```

This confirms that GTA IV's data set includes a specific font-string sizing parameter for radar blips. It is not a direct measurement of the rendered map icon size and must not be confused with the `HUD_RADAR_BLIP_SIZE` or `HUD_MAP_BLIP_SIZE` entries in `hud.dat`.

For GTA V, blip rendering remains owned by the game. This value is reference material only and is not a replacement for GTA V blip scale or Scaleform settings.

## 5.1 Applying the GTA IV HD radar scale to GTA V

For the PC-oriented reference, use the [HD] HUD_RADAR entry from the supplied GTA IV Complete Edition archive. The configured item size is `0.161 × 0.211`. The near-square relationship after applying a 4:3 logical-width basis (`0.161 × 4/3 ≈ 0.2147`, versus `0.211` vertically) supports using `0.211` as a practical estimate of the item's circular outer diameter relative to viewport height. The matching CRT comparison (`0.150 × 4/3 = 0.200`, versus `0.197`) supports the same interpretation, although the exact engine transform is not documented in the file. GTa4StyleRadar currently uses the HD vertical value as that scale reference:

- Artwork diameter in pixels = viewport height × 0.211.
- The measured outer alpha contour of radardisc.png is compensated so that the visible outer contour reaches that target diameter.
- Both artwork layers, the meter band and separators share the same circular scale.

This preserves a true circle on 16:9, 21:9, 32:9 and other aspect ratios; viewport width must not independently enlarge the circle.

The center starts from the GTA V gameplay minimap mask bounds and applies a small normalized rightward correction (`0.008 × viewport width`), refining the initial #503 alignment correction after the user observed a remaining sliver of empty space below the disc. A further 0.001 × viewport-width shift (0.1 percentage point) was applied after the user's latest alignment request; it changes position only, not diameter. This changes position only, not diameter. GTA IV's `0.064,0.745` position is not copied into GTA V because the two games' HUD coordinate origins, safe-area rules and radar transforms have not been proven equivalent. GTA V continues to own map projection, blips, icons and GPS.

The HD radar-blip and map-blip dimensions are recorded separately above as reference data; they are not used to resize GTA V's native blips. Their rendering remains under GTA V control.

## 5. What this research changes in GTa4StyleRadar

The GTA IV data supports the following design and investigation principles:

- Treat radar position, viewport dimensions, alpha, blip sizing and map/frontend parameters as distinct concepts.
- Keep display scaling and safe-area behavior in mind; do not assume one fixed pixel size is correct for every aspect ratio.
- Keep map projection, zoom, blip placement and GPS behavior in the original GTA V pipeline.
- Render the project's radar-disc artwork as an overlay aligned to the actual GTA V gameplay radar viewport, not as an independently projected map.
- Preserve GTA V's native color system and native meter state/animation behavior.
- Do not use GTA IV frontend bounds, zoom values, font sizes or HUD coordinates as GTA V runtime constants.

This reference does **not** authorize or justify:
- replacing GTA V's minimap with a separately drawn map;
- changing GTA V's map/world projection or vehicle perspective based on GTA IV values;
- replacing GTA V's native blip/GPS rendering;
- suppressing original GTA V HUD elements before their replacements are validated;
- patching or redistributing GTA IV or GTA V game data.

## 6. Relationship to the project's radar artwork and GTA V masks

The GTA IV research is complementary to, not a replacement for, the project's asset contract:

- `radardisc/radardisc.png` is the front artwork layer.
- `radardisc/radarringback.png` is the semi-transparent backing layer drawn behind the front artwork. Its actual alpha and appearance must be taken from the supplied image; do not infer them from GTA IV's `hud.dat` alpha value.
- `radarmasksm` and `radarmasklg` are texture entries inside GTA V's `graphics.ytd`. The project supplies corresponding reference PNGs under `assets/`; the user manually replaces the matching entries in `graphics.ytd` as described by the project installation instructions. They are not loose runtime PNGs loaded from the mod directory.

The two artwork layers do not themselves clip the game's map. The GTA V gameplay masks and the game's own radar rendering path must continue to control the circular map/blip/GPS clipping. Do not confuse GTA IV's HUD layout data with GTA V's texture-dictionary mask workflow.

## 7. Evidence classification

| Statement | Status |
|---|---|
| The supplied archive has 3,046 entries and 83 `.dat` files | Verified by archive inspection |
| `hud.dat` has distinct HD and CRT sections with different radar layout and blip-size values | Verified directly in the supplied file |
| `frontend.dat` and `frontend_pc.dat` contain map bounds, zoom and frontend presentation settings | Verified directly in the supplied files |
| `hudColor.dat` defines named RGB colors in HD and CRT sections | Verified directly in the supplied file |
| `fonts.dat` defines a radar-blip font-string size entry of 29 | Verified directly in the supplied file |
| These GTA IV values describe GTA V's runtime radar implementation | **Not established; do not assume** |
| GTA IV's alpha value of 150 is the correct alpha for `radarringback.png` | **Not established; do not assume** |
| GTA IV map bounds or zoom values can be reused as GTA V world/map coordinates | **Not established; do not assume** |

## Source provenance

- User-supplied archive: `gta4 common data.zip`.
- Game version associated with the user's reference files: **GTA IV Complete Edition, Steam 1.2.0.59, before downgrade**.
- Inspected archive paths: `data/hud.dat`, `data/frontend.dat`, `data/frontend_pc.dat`, `data/hudColor.dat`, `data/fonts.dat`.
- No Rockstar game binaries or executable code are included in this document. The document records configuration observations and project-specific conclusions only.
