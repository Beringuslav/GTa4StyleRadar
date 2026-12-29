# Gameplay radar clipping policy

This file defines a conservative policy model only. It does not describe an existing GTA V engine switch, renderer hierarchy, or runtime hook.

The runtime adapter must classify context using target-build-verified state. Circular clipping is permitted only for the small gameplay HUD radar and expanded gameplay-HUD radar. Unknown, pause-map, custom-map, and hidden contexts must preserve the game's original behavior.

## Context precedence

1. If the runtime adapter cannot establish the radar context, use `Unknown` and do not apply clipping.
2. If the radar is not being rendered, classify it as `Hidden`.
3. Pause-map state takes precedence over an expanded-map flag.
4. Custom-map state takes precedence over an expanded-map flag.
5. Otherwise, classify the visible gameplay radar as small or expanded.

These are policy inputs, not claims about the target executable's internal state fields.

## Content policy

- `MapContent`: may receive gameplay circular clipping only after the target adapter proves the clip affects the intended map pixels and no out-of-scope map.
- `BlipContent`: may receive gameplay circular clipping only after the target adapter proves that all required game-managed blips and edge indicators are covered.
- `GpsContent`: may receive gameplay circular clipping only after its own target-build route submission path and full route geometry are independently verified. It is not assumed to share the map or blip clip.
- `StatusContent`: do not clip; the ring and status visuals are handled separately.
- `Other`: preserve original behavior.

The model intentionally does not assume that map, blips, and GPS share a single render layer. Each category receives the same gameplay-only context gate, but each requires independent proof of clipping coverage.

## Runtime safety

If context or content ownership is unknown, do not apply the gameplay circle. Never infer pause-map state from an unverified offset, a generic pause-menu-active flag, a third-party source mirror, or a generated WebAssembly function index.
