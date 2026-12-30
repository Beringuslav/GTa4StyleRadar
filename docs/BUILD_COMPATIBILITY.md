# Build compatibility identity

## Purpose

Runtime hooks for GTA V Legacy are executable-build-specific. The ASI must identify the loaded main executable before selecting any independently verified signature set or installing any hook. An unknown or malformed image must remain untouched.

## Identity fields

The PeImageIdentity helper reads the in-memory PE headers and records:

- COFF machine type;
- PE optional-header magic;
- PE TimeDateStamp;
- optional-header SizeOfImage.

The current target must be AMD64 (0x8664) and PE32+ (0x020B). The timestamp and image size form a useful build fingerprint, but are not by themselves a complete compatibility guarantee. A hook signature must still be unique and validated in the target executable.

## Safety behavior

- No executable file is opened or modified.
- No code bytes are patched by the identity reader.
- The parser bounds-checks all header offsets before reading.
- The main-module identity reader uses GetModuleHandleW(nullptr) and VirtualQuery. It is called by the read-only diagnostics worker after DllMain has returned; it does not run under the loader lock. The separate section-view reader is not currently called at runtime.
- If the PE headers cannot be read or the image is not x64 PE32+, return failure and do not install game hooks.

## Current status

The pure PE parser is unit-tested with valid AMD64 and x86 images, malformed signatures, truncated headers and invalid image sizes. RuntimeDiagnostics calls `ReadMainModuleIdentity` at startup and records the loaded main executable's PE fingerprint in the log. The bounded executable-section reader and generic pattern scanner are compiled and tested but are not called by runtime initialization; no `.text` bytes are scanned and no GTA V hook is installed.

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

## First reference executable and validation matrix

The first reference installation is **GTA V Legacy file version 1.0.3725.0**. The last supplied runtime log also reports 1.0.3725.0 and captures the PE identity shown in the matrix. This confirms the executable identity fields for that logged session, not the current installation after any later update and not the validity of any hook, Scaleform method, or renderer behavior.

| Build/version | Role | Executable fingerprint captured | Scaleform/HUD contract verified | Runtime hooks approved |
|---|---|---:|---:|---:|
| 1.0.3725.0 | First reference target; last version observed in the supplied runtime log | Yes — PE machine 0x8664, PE32+ 0x020B, timestamp 0x69406196, image size 0x4002E00 | No | No |
| Other GTA V Legacy versions | Multi-version compatibility targets | No | No | No |

For the reference installation, capture the runtime PE identity and compare the logged file version with the user's reported value when the ASI is eventually run in-game. Then inspect the exact installed `minimap.gfx` and independently validate each required HUD/Scaleform behavior. The version string alone must never select a hook profile.

Newer and older Legacy releases remain in scope. Each additional executable must be independently fingerprinted and validated; a result from 1.0.3725.0 must not be silently generalized to another build. Until a row has evidence for its executable fingerprint, Scaleform/HUD contract, and required runtime behavior, its game-specific radar/map hooks remain disabled. The optional frame-level Present overlay is a separate capability and does not imply that any map-renderer hook is approved.

The PE identity reader and section scanner are groundwork for building and validating this multi-build profile matrix; they do not themselves provide cross-build runtime compatibility.


The user has clarified that they do not have GTA V Legacy game build **1.0.3889.0**; do not treat it as an available test target. The last supplied runtime log instead reports game file version **1.0.3725.0** and a separate Script Hook V DLL file version **3889.0.1158.13**. These are different version fields: the Script Hook V DLL's 3889.0 version does not mean the installed game executable is GTA V 1.0.3889.0. The runtime log captures the PE identity shown in the table, but it does not verify the Scaleform/HUD contract or approve any game-specific radar hook.
## Version-independent runtime probing

There is no hardcoded allowlist of GTA V Legacy executable versions, Script Hook V versions, or version pairs. File versions are logged for diagnosis only. Every x64 Legacy / Script Hook V combination is eligible for a runtime attempt. The ASI checks whether `ScriptHookV.dll` is present, whether the required exports resolve, whether the script callback enters, and whether the optional Present callback registration API is available. The current runtime does not request a Scaleform movie. A missing or incompatible capability disables only the dependent feature and is logged as such; it does not reject the combination by version number. This policy permits attempts, not a guarantee that every release has a compatible API or HUD contract. Gameplay hooks remain separately gated by verified executable-specific signatures and state/ABI evidence.
