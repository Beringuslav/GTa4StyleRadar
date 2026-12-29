#!/usr/bin/env python3
"""Inspect ActionScript exported from a target GTA V minimap.gfx.

This tool does not parse or patch binary .gfx files. Export the MINIMAP
ActionScript class with JPEXS first, then pass the exported .as file here.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path
from typing import Any


REQUIRED_METHODS = (
    "SETUP_HEALTH_ARMOUR",
    "SET_PLAYER_HEALTH",
    "SET_PLAYER_ARMOUR",
    "SET_ABILITY_BAR",
    "SET_AIR_BAR",
)

_POSITION_METHOD_RE = re.compile(
    r"(?:BLIP.*(?:POSITION|COORD|CLAMP|LIMIT)|(?:POSITION|COORD|CLAMP|LIMIT).*BLIP)",
    re.IGNORECASE,
)

_METHOD_RE = re.compile(
    r"\bfunction\s+(?P<name>[A-Za-z_$][\w$]*)\s*"
    r"\((?P<args>[^)]*)\)\s*\{"
)
_CLASS_RE = re.compile(
    r"\bclass\s+(?P<name>[A-Za-z0-9_$.]+)\s+extends\s+MovieClip"
)


def _matching_brace(source: str, opening_brace: int) -> int | None:
    """Return the matching closing brace, ignoring strings and comments."""
    depth = 0
    quote: str | None = None
    escaped = False
    line_comment = False
    block_comment = False
    index = opening_brace

    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""

        if line_comment:
            if char == "\n":
                line_comment = False
            index += 1
            continue

        if block_comment:
            if char == "*" and next_char == "/":
                block_comment = False
                index += 2
            else:
                index += 1
            continue

        if quote is not None:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
            index += 1
            continue

        if char in ("'", '"'):
            quote = char
            index += 1
            continue

        if char == "/" and next_char == "/":
            line_comment = True
            index += 2
            continue

        if char == "/" and next_char == "*":
            block_comment = True
            index += 2
            continue

        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return index

        index += 1

    return None


def extract_methods(source: str) -> dict[str, dict[str, Any]]:
    """Extract method argument names and bodies from exported AS2 source."""
    methods: dict[str, dict[str, Any]] = {}

    for match in _METHOD_RE.finditer(source):
        name = match.group("name")
        opening_brace = match.end() - 1
        closing_brace = _matching_brace(source, opening_brace)
        if closing_brace is None:
            continue

        raw_args = match.group("args").strip()
        args = [part.strip() for part in raw_args.split(",") if part.strip()]
        methods.setdefault(
            name,
            {
                "arguments": args,
                "argument_count": len(args),
                "body": source[opening_brace + 1 : closing_brace],
            },
        )

    return methods


def analyze_source(source: str, source_path: str = "<memory>") -> dict[str, Any]:
    """Return a build-specific report without assuming fixed signatures."""
    methods = extract_methods(source)
    class_match = _CLASS_RE.search(source)
    setup_body = methods.get("SETUP_HEALTH_ARMOUR", {}).get("body", "")
    initialise_body = methods.get("INITIALISE", {}).get("body", "")

    features = {
        "small_status_layout": "HEALTH_ARMOUR_ABILITY_SMALL" in setup_body,
        "big_status_layout": "HEALTH_ARMOUR_ABILITY_BIG" in setup_body,
        "golf_layout_branch": bool(re.search(r"\bGOLF\b", setup_body)),
        "satnav_reattached": bool(
            re.search(
                r"""attachMovie\s*\(\s*['"]satnav['"]""",
                setup_body,
                re.IGNORECASE,
            )
        ),
        "status_container_referenced": "HEALTH_ARMOUR_ABILITY" in setup_body,
        "air_meter_method": "SET_AIR_BAR" in methods,
        "map_content_mask_applied": bool(
            re.search(r"CONTENT\s*\.\s*setMask\s*\(", initialise_body, re.IGNORECASE)
        ),
        "mask_method_present": "SET_MASK" in methods,
    }

    missing = [name for name in REQUIRED_METHODS if name not in methods]
    blip_methods = sorted(name for name in methods if "BLIP" in name.upper())
    blip_position_candidates = sorted(
        name for name in methods if _POSITION_METHOD_RE.search(name)
    )
    mask_methods = sorted(name for name in methods if "MASK" in name.upper())
    method_report = {
        name: {
            "present": name in methods,
            "arguments": methods.get(name, {}).get("arguments", []),
            "argument_count": methods.get(name, {}).get("argument_count", 0),
        }
        for name in REQUIRED_METHODS
    }

    return {
        "source": source_path,
        "class": class_match.group("name") if class_match else None,
        "methods": method_report,
        "features": features,
        "blip_presentation_methods": blip_methods,
        "blip_position_method_candidates": blip_position_candidates,
        "mask_methods": mask_methods,
        "missing_required_methods": missing,
        "ready_for_manual_review": not missing and class_match is not None,
        "limitations": [
            "The input must be ActionScript exported from the target build's minimap.gfx.",
            "This tool reports structure and signatures; it does not patch the GFX.",
            "A successful report does not prove runtime compatibility or correct visual behavior.",
        ],
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Inspect the MINIMAP ActionScript class exported from minimap.gfx."
    )
    parser.add_argument("source", type=Path, help="Exported MINIMAP ActionScript .as file")
    args = parser.parse_args(argv)

    if args.source.suffix.lower() == ".gfx":
        parser.error("binary .gfx is not supported; export the MINIMAP ActionScript with JPEXS first")

    try:
        source_bytes = args.source.read_bytes()
        source = source_bytes.decode("utf-8-sig", errors="replace")
    except OSError as error:
        print(f"Could not read {args.source}: {error}", file=sys.stderr)
        return 2

    report = analyze_source(source, str(args.source))
    report["source_sha256"] = hashlib.sha256(source_bytes).hexdigest()
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0 if report["ready_for_manual_review"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
