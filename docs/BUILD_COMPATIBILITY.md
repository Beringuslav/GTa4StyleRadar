# Universal GTA V Legacy build compatibility

## Project target

GTa4StyleRadar is intended to work across older and newer 64-bit GTA V Legacy executable builds. It is not a mod for one specific GTA V release, and it must not be pinned to `1.0.3725.0`, `1.0.3889.0`, or any other single game version.

The GTA V executable version, PE timestamp, image size, and Script Hook V file version are diagnostic facts. They are not a product-version allowlist, a minimum-version gate, or a reason to reject an otherwise usable runtime. In particular, the Script Hook V version must never be treated as the GTA V executable version.

## Architecture boundary

This project currently builds an x64 ASI for x64 GTA V Legacy. The runtime must verify that the loaded main module is a valid AMD64 (0x8664), PE32+ (0x020B) image before using x64-specific logic. This is an architecture and memory-safety requirement, not a restriction to a particular GTA V release.

## Version-independent compatibility policy

- Do not gate ASI initialization, the HUD, or general feature availability on a hardcoded GTA V version string, PE timestamp, image size, or Script Hook V version.
- Do not maintain a closed allowlist of GTA V / Script Hook V version pairs.
- Detect the runtime capabilities, relevant interfaces, data layouts, and available engine behavior directly.
- Treat executable identity values as diagnostic metadata and as evidence labels for test records only.
- Where builds differ internally, resolve the difference through verified runtime signatures, structural checks, calling-convention checks, and feature-specific capability probes. Do not assume one address, signature, data layout, or ABI applies to every build.
- A signature must be validated in the loaded executable's bounded executable image section, must resolve unambiguously, and must be corroborated by the expected surrounding code, ABI, and runtime state. A version label alone cannot validate a signature.
- Keep alternate signature/layout variants attached to the feature they identify, not behind a hardcoded game-version allowlist. Evaluate the available variants on the running executable and accept only a uniquely and independently validated result.
- If one feature cannot be validated on a particular runtime, disable only that dependent feature and log the precise reason. Do not disable unrelated HUD features or reject the entire game / Script Hook V combination merely because one probe failed.
- Never install a hook or call a native with guessed addresses, guessed arguments, or an unverified movie/structure identity.

This is how the mod can adapt to internal changes in older and newer builds without pretending that internal engine code is identical everywhere. It does not mean blindly applying one unsafe hook to every build.

## Runtime identity and diagnostics

The PE identity reader records:

- COFF machine type;
- PE optional-header magic;
- PE TimeDateStamp;
- optional-header SizeOfImage.

The diagnostics worker also records the GTA V executable file version as `main_file_version` and the loaded Script Hook V file version separately as `scripthookv_file_version`. These fields must remain clearly distinguished.

The timestamp and image size are useful for comparing logs and identifying test environments. They are not a complete compatibility guarantee and must not be used by themselves to block an older or newer executable.

## Script Hook V and Scaleform

Script Hook V is probed independently of the GTA V executable version:

- check whether `ScriptHookV.dll` is loaded;
- resolve the required exports;
- register the script callback only when the required API is available;
- record whether the script callback enters;
- probe optional Present callback support separately.

Do not reject a runtime because its Script Hook V file version differs from a previously tested one. Probe the actual exports and callback behavior. A missing capability disables only the feature that depends on it.

Scaleform movie identity and native-call contracts must be established at runtime before any operation that changes visibility or rendering. A failed or ambiguous lookup is not permission to guess a handle or suppress the game's original HUD.

## Signature and layout validation across builds

When executable-specific integration is necessary:

1. Inspect the currently loaded executable's in-memory PE headers and bounded executable sections. Do not modify or open the executable on disk for runtime patching.
2. Evaluate the feature's independently researched signature variants against the current executable, without using the executable version as an allow/deny condition.
3. Require exactly one valid candidate for the selected variant.
4. Verify the surrounding instructions, call sites, calling convention, pointer ownership, state layout, and expected runtime values before using the candidate.
5. Where multiple internal layouts exist, resolve them from validated structural/signature evidence rather than a version string.
6. If the evidence is missing, ambiguous, or inconsistent, leave that feature inactive and continue unrelated functionality.

Signature variants may be documented with the builds on which they have been tested. Those build labels are evidence records, not a list that limits which versions the mod may run on.

## Current implementation status

The pure PE parser is unit-tested with valid AMD64 and x86 images, malformed signatures, truncated headers, and invalid image sizes. Runtime diagnostics read the loaded main executable's PE identity and record its file version separately from Script Hook V's version.

The bounded executable-section reader and generic pattern scanner are compiled and tested. Their use for a gameplay hook must still be individually justified by runtime evidence; compiling a scanner does not establish that a GTA V hook is safe or implemented.

The special-ability reader resolves its supported internal layouts through signature evidence rather than a GTA V version label. Its ability to resolve and read the current runtime must be judged from its detailed diagnostic status, not inferred from the executable's displayed version.

## Validation matrix

The compatibility test matrix must grow across older and newer GTA V Legacy executable builds and across separately installed Script Hook V releases. It is a record of what has actually been tested, not a whitelist enforced by the ASI.

For each tested environment, record the executable identity, Script Hook V identity, successful runtime capabilities, feature-specific signature/layout resolution, and HUD/Scaleform behavior. A green build or a successful test on one executable does not prove runtime compatibility with every other executable.

No single GTA V executable version is the project's reference version. The goal is broad cross-build compatibility through runtime detection and independently validated feature paths.
