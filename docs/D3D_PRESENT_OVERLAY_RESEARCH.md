# Direct3D presentation overlay research

Status: candidate-only investigation. No Present hook is implemented, enabled, or approved. No assumption is made here about the exact rendering backend used by the target Legacy build until it is observed directly.

## 1. What the public API establishes

The official Script Hook V page describes the library as a way to call GTA V script native functions from custom ASI plugins. It does not document a general radar-renderer callback, a circular clip API, or a way to intercept the game's map/blip/GPS submissions.

Microsoft documents `IDXGISwapChain::Present` as presenting a rendered image to the output. This makes a Present-stage callback a plausible location for an ASI-owned overlay, but only after the actual game backend and swap chain have been identified.

Sources:
- Script Hook V: https://www.dev-c.com/gtav/scripthookv/
- DXGI Present: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present

## 2. What Present cannot prove or solve

Present is a frame-level presentation boundary. It is not a callback for the radar, Scaleform, or HUD. It does not expose a semantic list of radar pixels, blips, or GPS segments.

Consequences:
- It cannot retroactively apply a true circular clip to the original map, blips, and GPS geometry after those elements have already been drawn.
- It does not, by itself, distinguish small gameplay radar, expanded gameplay radar, pause map, frontend map, or hidden-radar states.
- It cannot prove that the original health/armor/ability visuals can be suppressed selectively.
- A full-frame overlay that paints over the square corners would be a cosmetic cover-up, not the required renderer-side clipping. That approach is rejected.

Therefore Present is not the core radar solution. At most, it may become the final drawing point for the independent ring artwork and meter arcs, after separate proof of correct timing and scope.

## 3. Preconditions before a Present-stage overlay is considered

All of these must be established on the exact supported GTA V Legacy build:

1. Identify the actual graphics API and swap-chain implementation; do not infer it from a mod, a setting, or a generic GTA V assumption.
2. Identify which swap chain belongs to the game window and whether more than one relevant chain exists.
3. Establish callback order relative to the game's complete HUD composition.
4. Establish the correct backbuffer, viewport, dimensions, format, aspect ratio, and safe-zone behavior.
5. Establish a reliable gameplay-HUD state signal that excludes pause maps, other frontend screens, loading screens, and hidden radar.
6. Save and restore every graphics state changed by the overlay.
7. Handle resize, fullscreen transitions, device removal/reset, and resource recreation.
8. Keep rendering work bounded and avoid allocations, file I/O, logging storms, or blocking waits inside the presentation callback.
9. Verify that missing textures or unsupported devices disable the overlay safely without affecting the game's own Present call.

Microsoft documents device-removed/device-reset handling and swap-chain buffer resizing as required lifecycle concerns:
- https://learn.microsoft.com/en-us/windows/desktop/api/dxgi/nf-dxgi-idxgiswapchain-resizebuffers
- https://learn.microsoft.com/en-us/windows/uwp/gaming/handling-device-lost-scenarios

## 4. Separate the ring from the clipping problem

The project has three independent visual/data tasks:

| Task | Potential location | Current status |
|---|---|---|
| Clip original map imagery | Original radar render pass or shared renderer clip | Unknown; no hook |
| Clip original blips and off-screen indicators | Shared clip or original blip submission path | Unknown; no hook |
| Clip original GPS route | Shared clip or GPS route submission path | Unknown; no hook |
| Draw `radardisc.png` | Potentially a validated late overlay stage | Candidate only |
| Draw three meter arcs | Potentially the same late overlay stage, driven by verified live values | Candidate only |
| Hide original meter art | Narrow, verified Scaleform/HUD path | Unknown; no hook |

A late overlay can draw new artwork but cannot replace the original renderer's responsibility for the map, blips, or route. Do not let progress on the overlay be presented as progress on clipping.

## 5. Next controlled investigation

When the target game can be inspected, begin with a read-only graphics observation pass. Record:
- executable PE identity and game build;
- active graphics API;
- swap-chain count, dimensions, format, and window association;
- presentation callback timing relative to visible HUD composition;
- radar bounds in small and expanded gameplay states;
- behavior while the pause map is open;
- whether the radar is hidden or replaced by contextual HUD modes.

Do not change graphics state, draw test geometry, suppress UI, or patch render calls during this first observation pass. The purpose is to collect enough evidence to decide whether a Present-stage ring overlay is viable.

The renderer-side clipping investigation remains separate and requires earlier game-owned map/blip/GPS draw-stage evidence. No game-specific function address, signature, offset, or internal symbol is proposed by this document.
