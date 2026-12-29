# HUD radar scope — strict exclusion of pause-menu maps

## In scope

GTa4StyleRadar changes only the circular radar/minimap displayed as part of the gameplay HUD while the player is actively playing GTA V Legacy.

The in-scope work includes:
- the normal small gameplay HUD radar;
- the expanded gameplay-HUD radar state, where it is part of the live HUD rather than a pause-menu page;
- the circular map mask and the matching gameplay-HUD blip perimeter behavior;
- the three live 120-degree health, armor, and special-ability ring segments;
- preservation of the original map renderer, blips, markers, GPS, rotation, zoom, perspective, interiors, and vehicle/aircraft/swimming behavior.

## Explicitly out of scope

**Do not modify the map displayed inside the pause menu.** This includes the map tab/page beside graphics settings, statistics, and the other pause-menu sections.

No patch, replacement, hook, texture edit, Scaleform edit, layout change, or blip-clipping change may affect that pause-menu map. Its appearance and behavior must remain exactly as provided by the game.

In particular:
- minimap_main_map.gfx and its MINIMAP_MAIN_MAP timeline are not implementation targets;
- blipLayer, blipContainer, mapMaskSquarePause, and related symbols found in public minimap_main_map.gfx extractions must not be treated as approved hooks for the gameplay HUD radar;
- the read-only tools/inspect_minimap_main_map.py utility is retained only for historical research and must not guide a pause-map modification.

## Research and implementation rule

Trace the live gameplay HUD radar independently. Identify the exact runtime movie, map mask, blip projection/clipping path, and GPS route path used while playing. Keep those separate from pause-menu map resources.

If a candidate hook or asset cannot be shown to affect only the gameplay HUD radar, it is not acceptable for implementation.

## Acceptance check

- The gameplay HUD radar becomes circular and retains its original functions.
- Its built-in blips and GPS route follow the circular gameplay-HUD perimeter correctly.
- The three live status segments occupy equal 120-degree portions of the ring.
- The pause-menu map remains unchanged.
- Every other HUD component and game mechanic remains unchanged.
