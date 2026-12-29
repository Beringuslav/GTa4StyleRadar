# Standalone GTA V Legacy radar runtime-hook research

Status: research only. No hook described here is approved for installation. The current GTa4StyleRadar ASI remains bootstrap-only.

## Required result

The ASI must make the gameplay HUD radar circular in behavior, not merely place a circular texture over a rectangular radar. Original game-managed blips, off-screen indicators, waypoint markers and GPS route geometry must stay inside the circular gameplay-HUD viewport. This must not change the pause-menu map.

The implementation must preserve the game's own blip registry, filtering, priority, sprite, color, alpha/fade, scale, mission semantics, world-coordinate projection, GPS destination and route generation. Do not enumerate a hand-picked set of blips and reposition them from script.

## Rendering ownership

Public GTA V Legacy research separates the live radar into at least two responsibilities:

- The game renderer produces map content and the world-dependent radar elements, including blips and GPS route geometry.
- The `minimap` Scaleform movie presents HUD controls and meters around the radar.

A Scaleform method or a texture mask cannot be assumed to clip engine-rendered blips or route lines. The current `CircularClipGeometry` module is only a tested mathematical helper; it is not connected to the game.

References:
- https://fivem-minimaps.com/guides/fivem-minimap-scaleform-health-armour
- https://github.com/Goodvibes74/gta5-under-the-hood/blob/main/docs/ui/hud-colours-blips.md

## A useful Legacy ASI hook example — and why it is not our solution

The public `Splatcrafter/worldTravelASI` source contains a `Minimap_Hooks()` implementation for GTA V Legacy. It scans for and hooks:

- `CMiniMap_RenderThread::RenderBitmaps`
- `CSupertiles::Render`

The source uses MinHook and logs the number of pattern matches before installing either hook. Its stated purpose is suppressing selected map bitmap/supertile rendering while changing world/level context.

This is useful evidence that a standalone Legacy ASI can use build-sensitive pattern scanning and MinHook to intercept minimap-related engine functions. It does **not** establish a hook for blip projection, off-screen blip clamping, GPS route submission, or the complete live radar draw pass. The source also discusses effects on both the live HUD minimap and pause map, so these hooks cannot be adopted for GTa4StyleRadar under the strict pause-map exclusion.

Do not copy its signatures, addresses, callbacks or suppression behavior into this project. They are specific to another mod, another purpose and a particular Legacy build line.

Source:
- https://github.com/Splatcrafter/worldTravelASI/blob/main/WorldTravel/src/Minimap.cpp
- https://github.com/Splatcrafter/worldTravelASI

## Required engine paths to identify

The next reverse-engineering task is to identify, in the exact target Legacy executable, the functions or render submissions that perform these operations:

1. World-coordinate to radar-coordinate projection, including player-relative origin, heading rotation, zoom and contextual radar state.
2. Blip perimeter handling and sprite submission, including built-in mission/world blips and off-screen direction indicators.
3. GPS route polyline generation/submission. Treat this as a separate path until the executable proves it shares the blip projection or a common radar draw pass.
4. The boundary of the small gameplay-HUD radar render pass, and the separate expanded-gameplay-HUD state.
5. The call/state boundary that distinguishes gameplay HUD rendering from pause-menu map rendering.

The preferred point-level approach is to apply the already-tested radial projection to engine-produced blip screen/radar coordinates after the original world transform, and to clip the engine-produced GPS line segments to the same circle. This must happen before the original draw submission and must retain the original sprite/line metadata. The existing helper functions are candidates for this integration, not proof that the hook exists.

A render-pass mask/stencil approach may be evaluated only if disassembly proves that all in-scope radar content is rendered within a uniquely identifiable gameplay-HUD pass and that the pause map is outside it. A rectangular scissor rectangle is not a circular clip. A final overlay drawn over the radar is not sufficient because it cannot remove pixels already drawn outside the circle without a verified mask/compositing stage.

## Mask and asset boundaries

The user's confirmed original game textures are `radarmasksm` and `radarmasklg`, located in `update/update.rpf/x64/textures/graphics.ytd`. They remain untouched. They are not replaced by `radardisc.png`.

The external `radardisc.png` is a separate, ASI-owned visual ring asset. It may use a higher resolution than Rockstar's original textures; its resolution is not constrained to match the original mask dimensions. It does not replace the game's map mask and cannot solve blip/GPS clipping by itself.

## Evidence required before a runtime hook is accepted

For every candidate hook, record:

- exact executable product/build version and PE timestamp;
- unique signature match count for that build, plus surrounding disassembly;
- function purpose established from callers/callees and runtime observation;
- calling convention, argument/return types, register and stack assumptions;
- proof that it is reached for the live gameplay HUD radar;
- proof that it does not affect the pause-menu map;
- separate proof for blips, edge indicators and GPS route geometry;
- behavior through radar restart, zoom, map rotation, interiors, vehicles, aircraft, swimming, expanded HUD radar and resolution/safe-zone changes;
- safe hook installation, failure handling, logging and teardown.

If a signature is missing, ambiguous or from another build, skip the hook and log the reason. Never call a Cfx/FiveM-only native as if it were a standalone GTA V Legacy native.

## Current implementation status

- Radial blip point projection: pure geometry helper implemented and unit-tested; no runtime connection.
- GPS segment-to-circle clipping: pure geometry helper implemented and unit-tested; no runtime connection.
- Standalone Legacy blip-projection hook: not yet identified.
- Standalone Legacy GPS-route hook: not yet identified.
- Gameplay-HUD-only render-pass boundary: not yet identified.
- Pause-map non-interference: a mandatory acceptance condition, not yet runtime-verified.

No in-game test can be claimed until these engine paths are identified and the hooks are exercised in the target game.
