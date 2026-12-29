# Radar mask texture research

Status: the asset location and a likely texture identifier are supported by public modding references, but the user's two linked reference images could not be loaded by the current browser tool. Their exact appearance and relationship to each other are not yet visually verified.

## Target asset path

The project target is GTA V Legacy. The user has identified the relevant archive path:

`update/update.rpf/x64/textures/graphics.ytd`

This is the path to investigate first. Do not edit the installed archive directly; use a copy in the OpenIV mods folder and preserve the original for rollback.

## Texture identifier: build-specific

Public modding notes for post-Casino-Heist GTA V builds identify `radarmaskm` inside `graphics.ytd` as the active minimap mask texture, and report that the older `radarmasksm` / `radarmasklg` route is no longer the active path in those builds. A separate 2026 FiveM Legacy discussion still refers to `radarmasksm`, so naming must be verified against the actual target Legacy build rather than inferred from a different branch or build.

Practical rule:

1. Open the target build's own `update/update.rpf/x64/textures/graphics.ytd`.
2. Record every radar-related texture name, dimensions, format, mip count, and preview.
3. Identify which texture the target build actually samples for the small radar and expanded map.
4. Replace only the confirmed mask texture(s), retaining all unrelated dictionary entries.
5. Compare the original and modified result in-game before deciding whether more than one texture needs changing.

## Important mask encoding caveat

A community texture pack reports that its newer mask variants use color values rather than alpha transparency and that the texture is expected under the name `radarmaskm`. Treat this as a testable lead, not a universal specification. Inspect the target texture's pixel values and sampling behavior before generating a replacement.

Do not assume that a transparent PNG converted to DDS/YTD will work. The mask shader may interpret luminance or color channels rather than alpha. A mask that appears circular in an image editor can still render incorrectly if its channel values, filtering, dimensions, or viewport aspect ratio are wrong.

## What a mask replacement does not prove

A correct texture mask may shape the map viewport, but it does not by itself prove that separately rendered blips, markers, route lines, or expanded-map elements are clipped to the same circle. Verify all of these in the actual game.

The mask must also be tested with:
- normal radar and expanded map;
- map rotation, zoom, GPS route and blips near the perimeter;
- interiors and floor plans;
- safe-zone and widescreen aspect ratios;
- vehicles, aircraft, and swimming;
- radar restart and pause/menu transitions.

## Relationship to the ring UI

The texture mask controls the visible map shape. The three health/armor/ability arcs remain a separate presentation task in the minimap Scaleform layer. Keep these concerns separate: a circular mask does not implement the three status arcs, and a Scaleform edit does not automatically make the map itself circular.

## Public references

- https://www.9mods.net/mod/enhanced-radar-masks-for-minimap — describes `update/update.rpf/x64/textures/graphics.ytd`, `radarmaskm`, and color-channel mask variants.
- https://forum.cfx.re/t/cant-remove-the-blurry-edge-fade-on-the-native-minimap-via-stream-override-fivem-legacy/5426564 — discussion of `radarmasksm` in a FiveM Legacy context; not proof of standalone Legacy behavior.
- https://www.gta5-mods.com/misc/sharp-radar-minimap-mask-no-blurry-edges-enhanced — recent Enhanced-specific mask replacement instructions; not a Legacy compatibility guarantee.
