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

Do not use one timestamp, one image size or one signature as a universal compatibility rule. Maintain a build profile for each verified executable fingerprint, with its own independently validated signature set and state/ABI notes. Where a signature is shared by multiple builds, record the builds in which it was independently verified.

For any future build profile, including an unrecognized build being evaluated for support:

- identify the PE architecture and fingerprint;
- if signature research is later approved, scan only a bounded executable `.text` section from the same `MEM_IMAGE` allocation;
- accept a candidate only when its independently derived signature has exactly one match;
- still require disassembly and function/state verification for that build;
- skip hook installation if any required proof is missing or ambiguous.

This is a future validation procedure, not current runtime behavior. Unknown builds currently receive read-only fingerprint logging only; no signature scan or hook installation occurs.

No specific GTA5.exe file version has been supplied yet, so no exact installed build is claimed as tested. The PE identity reader and section scanner are groundwork for building and validating the multi-build profile matrix; they do not themselves provide cross-build runtime compatibility.
