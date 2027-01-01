# Expanded gameplay radar

The expanded HUD radar is selected from the game's live expanded-radar state,
not from keyboard input. GTa4StyleRadar resolves the same internal
`expandedRadar` flag read by Cfx's `IS_BIGMAP_ACTIVE` implementation. The
resolver uses the published Cfx x64 signature and a RIP-relative data reference.
It accepts only one signature match, a target inside the main executable's
writable `.data` section, and a readable boolean value. If any check fails,
the reader reports the failure and the renderer stays on the small-radar layout.

The small gameplay radar keeps its existing `minimap_mask` geometry. The
expanded gameplay radar uses the separately supplied `bigmap_mask` bounds
(`x=.145, y=.015, w=.176, h=.395`). Its circular artwork diameter is fitted
to the shorter of the bounds' pixel width and pixel height. This keeps the
disc round on standard and ultrawide displays rather than stretching it to
the tall rectangle.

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
