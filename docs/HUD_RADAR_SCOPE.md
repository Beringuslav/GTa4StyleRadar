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

The component boundary is recorded in [FRONTEND_RADAR_COMPONENTS.md](FRONTEND_RADAR_COMPONENTS.md):
- `minimap`, `minimap_mask`, and `minimap_blur` are the small gameplay HUD group;
- `bigmap`, `bigmap_mask`, and `bigmap_blur` are relevant only when used for the expanded gameplay HUD state;
- `pausemap` and `pausemap_mask` belong to the pause-menu map and are never implementation targets.

`minimap_main_map.gfx` is not approved for modification. Public material indicates that it may contribute shared map content used in both radar and pause-map contexts. It must remain read-only unless a target-build-specific technique is proven to affect only the gameplay HUD and leave the pause map unchanged.

## Runtime-only ASI rule

The ASI must not patch GFX files at runtime. The user supplied original and modified `MINIMAP.as` ActionScript source text for research, not a confirmed modified gameplay `minimap.gfx` binary. Those source exports help identify the original mask call and meter visibility behavior, but they are not ready-to-install movie assets. Do not describe a source export as a modified GFX binary or recommend installing one. `minimap_main_map.gfx` and all pause-menu map resources remain read-only and out of scope. At runtime, the ASI must eventually suppress only the original HUD visuals that the verified replacement actually replaces. It must not disable the whole minimap movie or interfere with map rendering, blip updates, GPS, satnav, air meter, aircraft indicators, or interior behavior. The exact per-element suppression mechanism remains a separate research gate. The current compile-time gameplay-overlay gate is false, so no Scaleform movie is requested, no meter visibility method is submitted, and all original horizontal meters remain visible and untouched.

## Research and implementation rule

Trace the live gameplay HUD radar independently. Identify the exact runtime movie, map mask, blip projection/clipping path, and GPS route path used while playing. Keep those separate from pause-menu map resources.

If a candidate hook or asset cannot be shown to affect only the gameplay HUD radar, it is not acceptable for implementation.

## Acceptance check

- The gameplay HUD radar becomes circular and retains its original functions.
- Its built-in blips and GPS route follow the circular gameplay-HUD perimeter correctly.
- The three live status segments occupy equal 120-degree portions of the ring.
- The pause-menu map remains unchanged.
- Every other HUD component and game mechanic remains unchanged.
