# Expanded gameplay radar

The expanded HUD radar is selected from the game's live expanded-radar state,
not from keyboard input. GTa4StyleRadar resolves the same internal
`expandedRadar` flag read by Cfx's `IS_BIGMAP_ACTIVE` implementation. The
resolver uses the published Cfx x64 signature and a RIP-relative data reference.
It accepts only one signature match, a target inside the main executable's
writable `.data` section, and a readable boolean value. If any check fails,
the reader reports the failure and the renderer stays on the small-radar layout.

The small gameplay radar keeps its existing `minimap_mask` geometry. The
expanded gameplay radar artwork is anchored to the complete `bigmap`
rectangle (`x=-.003975, y=.022, w=.364, h=.460416666`), rather than the
narrower and right-shifted `bigmap_mask` rectangle. Its circular artwork
diameter is fitted to the shorter of the `bigmap` bounds' pixel width and
pixel height. The disc is anchored by its leftmost edge to the left edge of the visible
viewport (x=0), so no uncovered strip remains between the circular artwork
and the visible bigmap edge. Its vertical alignment is adjusted down by
0.012 of the viewport height. The artwork remains circular;
the small-radar geometry is unchanged. These frontend coordinates are the
user-provided reference values and remain subject to verification against
the exact installed game build.

Only the live gameplay HUD radar changes. The pause-menu `pausemap` and
`pausemap_mask` entries are not read or modified. Existing small and large
game mask texture assets remain in the game's texture dictionary; this
runtime change does not replace them or draw a second blip layer. Blip
enumeration, updates, ordering, and rotation remain outside this change.

The signature comes from Cfx's extra-native implementation of
`IS_BIGMAP_ACTIVE`. It is not a native hash callable through Script Hook V.
Because the standalone GTA V executable may differ from the Cfx-supported
builds, the memory resolver is deliberately fail-closed and must be confirmed
in the user's in-game log and test.


## Native bigmap component adjustment

The expanded gameplay map is adjusted by the ASI itself, without ScriptHookVDotNet,
FiveM, or another runtime dependency. It resolves the game's frontend minimap
component array using a bounded x64 signature scan, validates the .data target
and expected component names, then updates only the bigmap entry while the
expanded-radar state exposed by IS_BIGMAP_ACTIVE is true. The bigmap map
rectangle is uniformly reduced in pixel space so its diagonal fits the unchanged
circular disc, preserving its physical aspect ratio and centering it on the disc.

The controller reads and records bigmap_mask and bigmap_blur for runtime
diagnostics but does not modify either entry. It also never modifies minimap,
minimap_mask, minimap_blur, or pausemap. When the expanded state ends, the
original bigmap position and size are restored. If the signature, memory range,
or component validation fails, the controller makes no changes. The signature
and component-array layout are adapted from the public Cfx implementation and
must still be verified against the installed GTA V Legacy executable.
