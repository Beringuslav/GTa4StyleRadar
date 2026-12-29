# Standalone GTA V Legacy minimap clipping — compatibility note

Research status: public-source investigation only. Not verified against the user's installed Legacy executable or assets.

## Finding

FiveM documents `SET_MINIMAP_CLIP_TYPE(int type)` as a **Cfx client native**, hash `0xB8B4490C`. It selects rectangular or rounded clipping for the minimap blip clipping object.

That documentation establishes a FiveM capability. It does not establish that the same native is implemented by the standalone GTA V Legacy executable, exported to Script Hook V plugins, or callable from an external ASI.

The public GTA native catalog queried during this research did not return a standalone `SET_MINIMAP_CLIP_TYPE` entry. This is not an exhaustive binary audit, so the correct conclusion is **unverified / do not use**, not a universal proof of absence.

## Hash collision / naming hazard

The standalone GTA native catalog separately lists:

- `DONT_TILT_MINIMAP_THIS_FRAME`
- Hash: `0x6D14BFDC33B34F55`

This is not the Cfx rounded-clip function. Never infer a native's identity from a partial hash, a similar name, or a FiveM declaration.

## Consequences for GTa4StyleRadar

1. Do not call `0xB8B4490C` from the ASI unless standalone Legacy support is independently demonstrated.
2. Do not treat replacing `radarmasksm` / `radarmasklg` as proof that blips are clipped; map pixels and blips may use separate clipping paths.
3. Continue investigating the build-matched `minimap.gfx`, radar textures, `frontend.xml`, and the standalone renderer's clipping state.
4. Keep the original game map renderer. Do not replace it with a hand-drawn or separately reconstructed map.
5. Before selecting a runtime hook, require an exact game build, verified signature/offset or native hash, parameter types, and a reproducible test in Story Mode.

## Sources

- Cfx native reference: https://cfxnatives.dev/natives/SET_MINIMAP_CLIP_TYPE
- GTA V native catalog: https://lsmp.gg/docs/natives/hud
- GTA V NativeDB: https://nativedb.scheenen.dev/secure
- Community mask and clipping explanation: https://fam-tools.com/guides/fivem-round-minimap

## Next gate

When the target game files become available, inspect the exact Legacy build's minimap assets and executable behavior. Until then, retain this as a compatibility constraint and do not implement a speculative native call.
