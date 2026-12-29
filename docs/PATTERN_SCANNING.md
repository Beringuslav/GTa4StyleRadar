# Runtime signature scanning

## Safety contract

GTA V Legacy internal functions are not a stable public ABI. A byte signature is valid only for the executable build from which it was independently verified. The ASI must identify the main executable first, scan only an explicitly bounded executable code section, and refuse to install a hook unless the expected signature is found exactly once.

Signatures must be derived and validated independently against the intended GTA V Legacy executable. Do not import byte patterns, offsets, symbols, or implementation details from another mod's work.

## Scanner behavior

The PatternScan helper supports exact bytes and wildcard bytes. The mask is length-bounded with string_view and must contain exactly one character per pattern byte:

- x requires an exact byte match;
- ? accepts any byte.

The generic scanner returns whether the pattern description was valid, the total number of matches, and the first match offset (or NoMatch). A signature with zero matches or more than one match is not hookable. Never silently take the first result from an ambiguous scan.

The loaded-module helper can read a named PE section from the main executable. The runtime pattern scanner deliberately accepts only the .text section; it refuses .rdata and other non-code sections. Before exposing the section to the scanner, the PE section header must include IMAGE_SCN_MEM_EXECUTE and the mapped memory must be both readable and executable. `VirtualQuery` must also report committed `MEM_IMAGE` pages whose `AllocationBase` is the loaded main module. Guarded, non-executable, unreadable, non-image, foreign-allocation, or multi-region sections are refused.

## Required hook-validation record

For each future radar hook, record:

1. executable PE fingerprint (machine, PE32+ magic, timestamp and image size);
2. section scanned and section bounds;
3. pattern bytes/mask and exact match count;
4. surrounding disassembly and function boundary;
5. whether the match is a function entry or a mid-function anchor;
6. calling convention, register/stack contract and thread affinity;
7. proof of gameplay-HUD-only behavior and pause-map non-interference;
8. safe failure and teardown behavior.

A unique byte match alone is not proof of function purpose, ABI, or safe hook placement.

## Microsoft API references

- [PE format — section flags](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format): defines `IMAGE_SCN_MEM_EXECUTE` (`0x20000000`) in the PE section `Characteristics` field.
- [IMAGE_SECTION_HEADER](https://learn.microsoft.com/en-us/windows/desktop/api/winnt/ns-winnt-image_section_header): documents the section-header layout and characteristics.
- [VirtualQuery](https://learn.microsoft.com/en-us/windows/desktop/api/memoryapi/nf-memoryapi-virtualquery): reports the state, protection, and size of a contiguous region of pages.
- [MEMORY_BASIC_INFORMATION](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-memory_basic_information): documents `AllocationBase`, `State`, `Protect`, and `MEM_IMAGE`.
- [Memory protection constants](https://learn.microsoft.com/en-us/windows/win32/memory/memory-protection-constants): defines readable and executable page-protection values.

## Current status

The generic scanner can inspect the loaded main executable's .text section and has unit tests for exact, wildcard, missing, duplicate and malformed signatures. It is not yet invoked by runtime initialization, and no game-specific pattern is installed or used to patch code. Runtime hook installation remains disabled until target-build signatures and state guards are independently verified.
