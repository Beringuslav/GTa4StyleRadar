#!/usr/bin/env python3
"""Inspect ActionScript and symbol names exported from minimap_main_map.gfx.

This tool does not parse or patch binary .gfx files. Export the
MINIMAP_MAIN_MAP ActionScript class and symbols.csv with JPEXS first.
"""

from __future__ import annotations

import argparse
import csv
import io
import json
import hashlib
import re
import sys
from pathlib import Path
from typing import Any

from inspect_minimap_scaleform import (
    extract_display_list_attachments,
    extract_display_list_operations,
    extract_methods,
)

_REQUIRED_METHODS = (
    "REGISTER_MAP_LAYER",
    "REGISTER_ROADS_LAYER",
    "TOGGLE_COMPONENT",
)

_EXPECTED_SYMBOLS = (
    "blipLayer",
    "blipContainer",
    "mapMaskSquare",
    "mapMaskSquareBig",
    "mapMaskSquarePause",
)

_POSITION_METHOD_RE = re.compile(
    r"(?:BLIP|RADAR|MAP).*(?:POSITION|COORD|CLAMP|LIMIT)|"
    r"(?:POSITION|COORD|CLAMP|LIMIT).*(?:BLIP|RADAR|MAP)",
    re.IGNORECASE,
)
_CLASS_RE = re.compile(
    r"\bclass\s+(?P<name>[A-Za-z0-9_$.]+)\s+extends\s+MovieClip"
)


def parse_symbol_table(source: str) -> dict[str, list[int]]:
    """Parse JPEXS symbols.csv in either quoted or unquoted semicolon format."""
    symbols: dict[str, list[int]] = {}
    reader = csv.reader(io.StringIO(source.lstrip("\ufeff")), delimiter=";")
    for row in reader:
        if len(row) < 2:
            continue
        raw_id, raw_name = row[0].strip(), row[1].strip()
        try:
            symbol_id = int(raw_id.strip('"'))
        except ValueError:
            continue
        name = raw_name.strip('"').strip()
        if name:
            symbols.setdefault(name, []).append(symbol_id)
    return {name: sorted(set(ids)) for name, ids in symbols.items()}


def analyze_main_map(source: str, symbols_source: str = "") -> dict[str, Any]:
    """Report the map movie's exposed methods and relevant timeline symbols."""
    methods = extract_methods(source)
    display_list_attachments = extract_display_list_attachments(methods)
    display_list_operations = extract_display_list_operations(methods)
    class_match = _CLASS_RE.search(source)
    symbols = parse_symbol_table(symbols_source)

    missing_methods = [name for name in _REQUIRED_METHODS if name not in methods]
    missing_symbols = [name for name in _EXPECTED_SYMBOLS if name not in symbols]
    position_candidates = sorted(
        name for name in methods if _POSITION_METHOD_RE.search(name)
    )
    mask_methods = sorted(name for name in methods if "MASK" in name.upper() or "CLIP" in name.upper())

    return {
        "class": class_match.group("name") if class_match else None,
        "methods": {
            name: {
                "arguments": methods[name]["arguments"],
                "argument_count": methods[name]["argument_count"],
            }
            for name in sorted(methods)
        },
        "features": {
            "map_layer_registration": "REGISTER_MAP_LAYER" in methods,
            "roads_layer_registration": "REGISTER_ROADS_LAYER" in methods,
            "component_visibility_control": "TOGGLE_COMPONENT" in methods,
            "aircraft_component_control": "SHOW_AIRCRAFT_COMPONENTS" in methods,
            "bitmap_map_helpers": "SET_BITMAP_MAP_ON" in methods and "SET_BITMAP_MAP_OFF" in methods,
        },
        "symbols": {
            name: symbols.get(name, [])
            for name in _EXPECTED_SYMBOLS
        },
        "mask_or_clip_methods": mask_methods,
        "display_list_attachments": display_list_attachments,
        "display_list_operations": display_list_operations,
        "blip_position_method_candidates": position_candidates,
        "missing_required_methods": missing_methods,
        "missing_expected_symbols": missing_symbols,
        "ready_for_manual_review": (
            class_match is not None
            and not missing_methods
        ),
        "limitations": [
            "The inputs must be exported from the target build's minimap_main_map.gfx.",
            "A symbol table proves symbol names exist, not their parent/child hierarchy.",
            "Display-list records preserve direct ActionScript call receivers and arguments only; they do not infer parent/child ancestry or inherited masks.",
            "This tool does not reveal the engine's per-frame update order or blip clamp algorithm.",
            "This tool reports structure only; it does not patch GFX or prove runtime compatibility.",
        ],
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Inspect MINIMAP_MAIN_MAP ActionScript and symbols.csv."
    )
    parser.add_argument("source", type=Path, help="Exported MINIMAP_MAIN_MAP ActionScript .as file")
    parser.add_argument("symbols", type=Path, help="Exported minimap_main_map.gfx symbols.csv")
    args = parser.parse_args(argv)

    try:
        source_bytes = args.source.read_bytes()
        symbols_bytes = args.symbols.read_bytes()
    except OSError as error:
        print(f"Could not read input: {error}", file=sys.stderr)
        return 2

    source = source_bytes.decode("utf-8-sig", errors="replace")
    symbols = symbols_bytes.decode("utf-8-sig", errors="replace")
    report = analyze_main_map(source, symbols)
    report["source_sha256"] = hashlib.sha256(source_bytes).hexdigest()
    report["symbols_sha256"] = hashlib.sha256(symbols_bytes).hexdigest()
    report["hash_scope"] = (
        "Hashes identify the exact exported input bytes, including any BOM. "
        "They are not hashes of the original minimap_main_map.gfx binary and "
        "do not prove which game build the exports came from."
    )
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0 if report["ready_for_manual_review"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
