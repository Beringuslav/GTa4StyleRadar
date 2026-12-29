# Build compatibility identity

## Purpose

Runtime hooks for GTA V Legacy are executable-build-specific. The ASI must identify the loaded main executable before selecting any signature set or installing any hook. An unknown or malformed image must remain untouched.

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
- The loaded-module reader uses GetModuleHandleW(nullptr) and VirtualQuery; it does not run from DllMain and should be called from normal runtime initialization.
- If the PE headers cannot be read or the image is not x64 PE32+, return failure and do not install game hooks.

## Current status

The pure PE parser is unit-tested with valid AMD64 and x86 images, malformed signatures, truncated headers and invalid image sizes. The main-module reader is compiled into the ASI but is not yet called by runtime initialization. No GTA V hook is installed.
