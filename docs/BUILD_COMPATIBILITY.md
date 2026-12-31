# Build compatibility identity

## Purpose

Runtime hooks for GTA V Legacy are executable-build-specific. The ASI must identify the loaded main executable before selecting any independently verified signature set or installing any hook. An unknown or malformed image must remain untouched.

## Identity fields

The PeImageIdentity helper reads the in-memory PE headers and records:

- COFF machine type;
- PE optional-header magic;
- PE TimeDateStamp;
- optional-header SizeOfImage.

This x64 ASI requires an AMD64 (0x8664), PE32+ (0x020B) executable. The timestamp and image size form a useful build fingerprint, but are not by themselves a complete compatibility guarantee. A hook signature must still be unique and validated in the target executable.

## Safety behavior

- No executable file is opened or modified.
- No code bytes are patched by the identity reader.
- The parser bounds-checks all header offsets before reading.
- The main-module identity reader uses GetModuleHandleW(nullptr) and VirtualQuery. It is called by the read-only diagnostics worker after DllMain has returned; it does not run under the loader lock. The separate section-view reader is not currently called at runtime.
- If the PE headers cannot be read or the image is not x64 PE32+, return failure and do not install game hooks.

## Current status

The pure PE parser is unit-tested with valid AMD64 and x86 images, malformed signatures, truncated headers and invalid image sizes. RuntimeDiagnostics calls `ReadMainModuleIdentity` at startup and records the loaded main executable's PE identity in the log. The bounded executable-section reader and generic pattern scanner are compiled and tested but are not called by runtime initialization; no `.text` bytes are scanned and no GTA V hook is installed.

## Multi-build GTA V Legacy target

The compatibility target is GTA V Legacy across its supported executable builds, not only the newest release. The test matrix must include older Legacy builds needed by Liberty City Preservation Project as well as newer builds.

Do not use one timestamp, one image size or one signature as a universal gameplay-hook compatibility rule. Maintain a build profile for each verified executable fingerprint, with its own independently validated signature set and state/ABI notes. Where a signature is shared by multiple builds, record the builds in which it was independently verified. These profiles govern future gameplay hooks only; they must not become a version allowlist that blocks ASI initialization or the read-only Script Hook V / Scaleform capability probe.

For any future build profile, including an unrecognized build being evaluated for support:

- identify the PE architecture and fingerprint;
- if signature research is later approved, scan only a bounded executable `.text` section from the same `MEM_IMAGE` allocation;
- accept a candidate only when its independently derived signature has exactly one match;
- still require disassembly and function/state verification for that build;
- skip hook installation if any required proof is missing or ambiguous.

This is a future validation procedure, not current runtime behavior. Executable version strings are never used as an allowlist. Unknown builds still receive runtime diagnostics and may attempt the Script Hook V / Scaleform capability probe when the required API is present. No signature scan or gameplay hook installation occurs until that hook's own build-specific evidence is complete.

## Validation matrix

No particular GTA V Legacy executable is designated as the project's reference version. The compatibility goal is multi-build support. Each executable profile is added only after its PE identity, required signatures, calling conventions, state layout, and relevant HUD/Scaleform behavior have been independently validated. The special-ability reader additionally selects between its known single-slot and dual-slot layouts by unique signatures; this selection is not based on a version label.

| Executable family | PE architecture | Signature profile | Scaleform/HUD contract | Runtime hooks approved |
|---|---|---|---|---|
| GTA V Legacy builds | AMD64 / PE32+ required by this x64 ASI | Per-build evidence required; not yet generally approved | Must be independently verified | Only individually validated hooks |

Do not infer compatibility with one executable from another executable's fingerprint or test result. The PE identity is diagnostic input for selecting a separately validated profile; it is not a product version target or a universal allowlist.

## Version-independent runtime probing

There is no hardcoded allowlist of GTA V Legacy executable versions, Script Hook V versions, or version pairs. Compatibility is determined by runtime capability checks and independently validated profiles for executable-specific hooks, not by a user's installed version. Every x64 Legacy / Script Hook V combination is eligible for a runtime capability attempt. The ASI checks whether `ScriptHookV.dll` is present, whether the required exports resolve, whether the script callback enters, and whether the optional Present callback registration API is available. The current runtime does not request a Scaleform movie. A missing or incompatible capability disables only the dependent feature and is logged as such; it does not reject the combination by version number. This policy permits attempts, not a guarantee that every release has a compatible API or HUD contract. Gameplay hooks remain separately gated by verified executable-specific signatures and state/ABI evidence.
