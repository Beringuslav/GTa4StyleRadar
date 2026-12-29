# Original radar mask texture research

## User-confirmed original assets

The user has confirmed that the target GTA V Legacy installation uses these original radar mask textures:

- `radarmasksm.png` — small gameplay HUD radar mask.
- `radarmasklg.png` — expanded gameplay radar mask.

Archive location:

`update/update.rpf/x64/textures/graphics.ytd`

These are original game resources. **GTa4StyleRadar must leave both textures and the containing `graphics.ytd` dictionary untouched.** Do not replace them with `radardisc.png`, do not edit the archive, and do not package modified copies.

## Separate responsibilities

1. `radarmasksm` and `radarmasklg` remain the game's original map-mask resources.
2. `radardisc.png` is a separate, ASI-owned visual ring overlay. It may have a higher resolution than Rockstar's original assets and must preserve its transparent background.
3. Runtime circular clipping of map content, blips and GPS is a separate renderer/Scaleform task. Neither the ring texture nor the original map masks alone prove that all rendered elements are clipped to a circle.

## Build-specific research rule

Some community references discuss other mask names, including `radarmaskm`, or describe different behavior in Enhanced/FiveM branches. Those references do not override the user's confirmed Legacy assets. If another Legacy build is encountered, inspect its own texture dictionary read-only and record the result; do not mutate any game assets.

## Verification requirements

The eventual ASI must be tested with the original masks untouched:

- small and expanded gameplay radar;
- map rotation, zoom, GPS route and blips near the perimeter;
- interiors and floor plans;
- safe-zone and widescreen aspect ratios;
- vehicles, aircraft and swimming;
- radar restart and pause/menu transitions.

The pause-menu map remains completely out of scope and must not be modified.
