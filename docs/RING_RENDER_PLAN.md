# Ring render plan

## Purpose

The ring geometry module exposes a renderer-independent `RingRenderPlan`. It describes the primitives a future graphics backend must draw, without selecting a graphics API or touching game rendering state.

## Contents and ordering

- The complete ring band geometry: inner radius, outer radius, and radial thickness.
- Three meter fill arcs in the fixed order **Health, Armor, Special Ability**.
- Three radial separators at 0, 120, and 240 degrees, spanning the ring band.
- Two circular contours: inner radius first, outer radius second.

Angles are measured clockwise from 12 o'clock. Each fill starts at its segment's fixed boundary and grows clockwise within its 120-degree segment.

## Inputs and validation

The caller supplies the validated ring band, three meter values and maxima, separator stroke width, and contour stroke width. All dimensions use the same ring-local units. No pixel sizes, colors, alpha values, or palette entries are hardcoded.

A non-finite meter value, non-finite or non-positive maximum, invalid or internally inconsistent band, or invalid stroke width rejects the entire plan. The output is reset on failure so a caller cannot accidentally draw a partially populated plan.

## Renderer boundary

The plan is data only. It does not rasterize arcs, choose black outline colors, load `radardisc.png`, upload textures, access a Direct3D device, register a Present callback, or change the game's radar. The public Script Hook V SDK documents `createTexture` / `drawTexture` for script-thread texture overlays and a separate Present callback for custom graphics work. These are candidate backends only; neither has been integrated. The eventual renderer must separately prove its target, draw order, state restoration, resize/device-reset handling, threading contract, and gameplay-only gating. See [D3D_PRESENT_OVERLAY_RESEARCH.md](D3D_PRESENT_OVERLAY_RESEARCH.md).

The original `radarmasksm` and `radarmasklg` assets, `minimap.gfx`, and pause-map presentation remain outside this feature's modification scope.
