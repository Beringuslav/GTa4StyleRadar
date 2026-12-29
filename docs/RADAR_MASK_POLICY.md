# Radar mask and native blip-edge policy

The runtime policy has two separate decisions:

1. `ShouldApplyCircularMask` selects which gameplay-HUD render layers may receive the circular Scaleform mask.
2. `ShouldEnableNativeCircularBlipEdgeMode` selects when a verified adapter may activate the game's existing radial edge-positioning behavior for ordinary blips.

Both decisions are limited to `GameplaySmall` and `GameplayExpanded`. Hidden, pause-map and custom-map contexts must retain the original game behavior.

The public source mirror shows an existing `bMiniMapSquare` switch that selects radial rather than rectangular edge positioning inside `UpdateIndividualBlip`. The development parameter that enables it is compiled only in non-final builds. This policy helper does not read or write that global and does not install a hook; it only centralizes the required context decision for a future target-build-verified adapter.

## Layer policy

- `MapBackground`: circular mask allowed in gameplay.
- `Foreground3D`: circular mask allowed in gameplay; verify that GPS route layers are actually children of this masked layer in the target build.
- `Blip2D`: a targeted child mask is allowed in gameplay, but never mask the whole unmasked root.
- `UnmaskedRoot`, `HealthStatus`, `Other`: never apply the gameplay circle.

Pause-map, custom-map and hidden contexts never receive the gameplay circle or native circular edge mode.

## Runtime safety

The adapter must classify context from target-build-verified render state. Do not infer the context from an unverified offset, a generic pause-menu-active flag, or a WebAssembly function index. If state is unknown, preserve the original game behavior.
