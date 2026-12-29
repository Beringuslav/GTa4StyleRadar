# Gameplay radar circular mask policy

## Context classification

The runtime adapter must classify the minimap state using verified target-build values corresponding to:

- whether the minimap should render;
- whether the expanded gameplay radar is active;
- whether the pause-menu map is active;
- whether a custom map is active.

The policy gives hidden state first priority, then pause map, then custom map, and only then distinguishes small versus expanded gameplay HUD. This is intentionally conservative: pause/custom states must not accidentally inherit the gameplay circular mask because another state flag is also set.

## Layer policy

For small and expanded gameplay HUD only:

- MapBackground: circular mask enabled.
- Foreground3D: circular mask enabled (built-in 3D blips, GPS and foreground overlays).
- Blip2D: circular mask enabled on the targeted 2D blip child only.
- UnmaskedRoot: never mask the whole root.
- HealthStatus: never mask this container.
- Other: unchanged.

PauseMap, CustomMap and Hidden contexts receive no gameplay circular mask on any layer.

## Important limitation

This policy is pure C++ and unit-tested. It does not read the game's state, access Scaleform objects or install hooks. The runtime adapter must prove that its state values correspond to the target executable's actual small/expanded/pause/custom map modes before using the policy.


## Source-mirror context and runtime guard

The public source mirror shows that the original per-blip update path already contains circular radial edge positioning behind a `bMiniMapSquare` flag. Its round-mode development parameter is compiled only in non-final builds, so the retail ASI cannot rely on that parameter being present. A target-build-specific way to reach the existing circular branch must be found without globally changing pause/custom map behavior.

The same source mirror's `SetMaskOnLayer` routine is shared by gameplay and pause-map setup. The policy therefore gives pause-map, custom-map and hidden states precedence and only authorizes the gameplay circle for the small/expanded gameplay radar. The runtime adapter must populate the state from verified target-build data; the unit-tested booleans are not runtime evidence.
