# Standalone GTA V Legacy minimap clipping — compatibility note

Research status: public-source investigation only. Not verified against the user's installed Legacy executable or the exact user-provided mask files.

## Finding

FiveM documents `SET_MINIMAP_CLIP_TYPE(int type)` as a **Cfx client native**, hash `0xB8B4490C`. It selects rectangular or rounded clipping for the minimap blip clipping object.

That documentation establishes a FiveM capability. It does not establish that the same native is implemented by the standalone GTA V Legacy executable, exported to Script Hook V plugins, or callable from an external ASI.

The public GTA native catalog queried during this research did not return a standalone `SET_MINIMAP_CLIP_TYPE` entry. This is not an exhaustive binary audit, so the correct conclusion is **unverified / do not use**, not a universal proof of absence.

## Additional public reverse-engineering evidence

A separate public reverse-engineering project documents an extracted decompile and game-data inventory. Its HUD/blip inventory identifies the radar as the engine-loaded `minimap` Scaleform movie and records the HUD blip native surface. The decompiled scripts use the normal blip API extensively, including `ADD_BLIP_FOR_COORD`, `ADD_BLIP_FOR_ENTITY`, `SET_BLIP_SPRITE`, `SET_BLIP_ROUTE`, `SET_BLIP_PRIORITY`, `SET_BLIP_AS_SHORT_RANGE`, `DOES_BLIP_EXIST`, and `REMOVE_BLIP`.

The same inventory records `SET_RADAR_AS_INTERIOR_THIS_FRAME` and `SET_RADAR_AS_EXTERIOR_THIS_FRAME` for switching between the exterior radar and interior map movies. It lists 283 interior map movies in the `scaleform_minimap` archive. These are useful facts about the game's public script-facing architecture; they do **not** reveal the native renderer's internal blip clamp routine or prove that every supported executable has identical internals.

This reinforces an important implementation constraint: the project must preserve the engine-managed blip lifecycle and interior/exterior radar switching. A loop that recreates or repositions a selected list of visible blips would not cover the full built-in mission/world marker system.

Source: https://github.com/Goodvibes74/gta5-under-the-hood/blob/main/docs/ui/hud-colours-blips.md

## Hash collision / naming hazard

The standalone GTA native catalog separately lists:

- `DONT_TILT_MINIMAP_THIS_FRAME`
- Hash: `0x6D14BFDC33B34F55`

This is not the Cfx rounded-clip function. Never infer a native's identity from a partial hash, a similar name, or a FiveM declaration.

## Consequences for GTa4StyleRadar

1. Do not call `0xB8B4490C` from the ASI unless standalone Legacy support is independently demonstrated.
2. Treat the user's circular `radarmasksm` / `radarmasklg` files as the starting mask references, not as proof that blips or GPS are clipped. Map pixels, blips and GPS may use separate clipping paths; do not replace or edit the supplied references.
3. Preserve the game's native blip lifecycle, route handling, and interior/exterior radar switching.
4. Continue investigating the build-matched `minimap.gfx`, radar textures, `frontend.xml`, and the standalone renderer's clipping state.
5. Keep the original game map renderer. Do not replace it with a hand-drawn or separately reconstructed map.
6. Before selecting a runtime hook, require an independently validated compatibility profile for the executable under test, a verified signature/offset or native hash, parameter types, and a reproducible Story Mode test.

## Sources

- Cfx native reference: https://cfxnatives.dev/natives/SET_MINIMAP_CLIP_TYPE
- GTA V native catalog: https://lsmp.gg/docs/natives/hud
- GTA V NativeDB: https://nativedb.scheenen.dev/secure
- Community mask and clipping explanation: https://fam-tools.com/guides/fivem-round-minimap
- Public HUD/blip research: https://github.com/Goodvibes74/gta5-under-the-hood/blob/main/docs/ui/hud-colours-blips.md

## Next gate

When the target game files become available, inspect the exact Legacy build's minimap assets and executable behavior. Until then, retain this as a compatibility constraint and do not implement a speculative native call.
