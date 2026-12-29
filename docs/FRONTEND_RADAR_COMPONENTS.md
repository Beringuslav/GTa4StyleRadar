# Gameplay HUD radar components and pause-map exclusion

## Purpose

This note records the component boundary in `frontend.xml` so that a circular-radar change cannot accidentally alter the pause-menu map.

## Component groups

Publicly reproduced GTA V `frontend.xml` data identifies these separate entries:

| Component | Role | Project scope |
|---|---|---|
| `minimap` | Small gameplay HUD radar feed | In scope |
| `minimap_mask` | Small gameplay HUD radar mask/layout | In scope |
| `minimap_blur` | Small gameplay HUD radar blur/layout | In scope |
| `bigmap` | Expanded gameplay HUD radar feed | In scope only while used as the live gameplay HUD state |
| `bigmap_mask` | Expanded gameplay HUD radar mask/layout | Same conditional scope |
| `bigmap_blur` | Expanded gameplay HUD radar blur/layout | Same conditional scope |
| `pausemap` | Full-screen pause-menu map component | Explicitly out of scope |
| `pausemap_mask` | Pause-menu map mask/layout | Explicitly out of scope |
| `golf_courses` | Golf-course map presentation | Not a radar implementation target; preserve |

The entries are distinct names in the `<minimap>` block of `frontend.xml`. A public Cfx discussion reproduces the entries and their layout values; the exact values are build-dependent and must not be copied as target-build values. The same source identifies the file as `common.rpf/data/ui/frontend.xml`. Another build-labelled reverse-engineering project identifies the same HUD component file and notes that component placement uses screen-relative coordinates.

References:
- https://forum.cfx.re/t/get-and-or-configure-minimap-data/2650210
- https://github.com/Goodvibes74/gta5-under-the-hood/blob/main/docs/ui/hud-colours-blips.md

## Hard implementation boundary

Changes may target only the gameplay HUD entries `minimap`, `minimap_mask`, `minimap_blur` and, if required for the in-game expanded HUD state, `bigmap`, `bigmap_mask`, `bigmap_blur`.

Never edit, move, resize, replace, hook, or otherwise alter `pausemap` or `pausemap_mask`. Do not change the pause-menu map page, its layout, its textures, its Scaleform, its markers, or its behavior.

Do not rewrite the whole `frontend.xml` from a public sample. When target files become available, make a minimal, name-scoped change to only the verified gameplay-HUD component entries and preserve every other entry byte-for-byte where practical.

## Shared-asset hazard: `minimap_main_map.gfx`

The name `minimap_main_map.gfx` must not be interpreted as proof that the file belongs only to the pause map. Public modding material shows this movie/assets being used by map content visible on both the radar and pause map. Therefore it is a shared-context asset candidate, not an approved HUD-only patch target.

GTa4StyleRadar must not modify or replace `minimap_main_map.gfx` unless a build-matched investigation proves that the specific edit affects only the gameplay HUD and leaves the pause-menu map unchanged. Until that isolation is demonstrated, treat the entire file as read-only/out of scope.

The presence of symbols named `blipLayer`, `blipContainer`, or `mapMaskSquarePause` is not sufficient evidence for a safe runtime hook. Symbol names and IDs vary by build, and the exported ActionScript does not by itself establish which active display context owns a given instance.

## Target-build verification checklist

When the target game's files are available:

1. Extract the exact installed `frontend.xml` and record all `<data name="...">` entries.
2. Confirm that the live small radar uses the `minimap` group and identify how the active expanded gameplay HUD state uses `bigmap`.
3. Trace the pause menu independently and record its `pausemap` / `pausemap_mask` consumers without changing them.
4. Identify which texture dictionaries and Scaleform movies are shared between the two contexts.
5. Reject any asset-level modification that changes both contexts unless a runtime-only HUD override can be demonstrated and tested.
6. Verify in-game that the pause-menu map is visually and functionally unchanged after every HUD change.

Status: component boundary established from public references; target-build file-level verification remains pending.
