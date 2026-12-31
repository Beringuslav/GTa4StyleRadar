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

VISIBILITY_METHODS = (
    "SHOW_HEALTH_ARMOUR",
    "HIDE_HEALTH_ARMOUR",
    "SET_HEALTH_ARMOUR_BAR_VISIBLE",
    "SET_ABILITY_BAR_VISIBLE",
    "HIDE_AIR_BAR",
)

_VISIBILITY_ASSIGNMENT_RE = re.compile(
    r"\b(?P<clip>HEALTH_ARMOUR_BAR_MC|ABILITY_BAR_MC|AIR_BAR_MC|"
    r"HEALTH_ARMOUR_ABILITY|GOLF)\s*\.\s*_visible\s*=\s*"
    r"(?P<expression>[^;]+);",
    re.IGNORECASE,
)

_POSITION_METHOD_RE = re.compile(
    r"(?:BLIP.*(?:POSITION|COORD|CLAMP|LIMIT)|(?:POSITION|COORD|CLAMP|LIMIT).*BLIP)",
    re.IGNORECASE,
)

_METHOD_RE = re.compile(
    r"\bfunction\s+(?P<name>[A-Za-z_$][\w$]*)\s*"
    r"\((?P<args>[^)]*)\)\s*\{"
)

_WIDTH_ASSIGNMENT_RE = re.compile(
    r"\b[A-Za-z_$][\w$]*\s*\.\s*_width\s*=\s*(?P<expression>[^;]+);",
    re.IGNORECASE,
)
_TRAILING_MULTIPLIER_RE = re.compile(
    r"\*\s*(?P<factor>(?:\d+\.?\d*|\.\d+))\s*$"
)


_ATTACH_MOVIE_CALL_RE = re.compile(
    r"""(?:(?P<target>(?:this\s*\.\s*)?[A-Za-z_$][\w$]*(?:\s*\.\s*[A-Za-z_$][\w$]*)*)\s*\.\s*)?\battachMovie\s*\(""",
    re.IGNORECASE,
)

_DISPLAY_LIST_OPERATION_RE = re.compile(
    r"""(?:(?P<receiver>(?:this\\s*\\.\\s*)?[A-Za-z_$][\\w$]*(?:\\s*\\.\\s*[A-Za-z_$][\\w$]*)*)\\s*\\.\\s*)?(?P<operation>setMask|addChildAt|addChild|removeChild|removeMovieClip|swapDepths|createEmptyMovieClip)\\s*\\(""",
    re.IGNORECASE,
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


def _extract_visibility_assignments(body: str) -> list[dict[str, str]]:
    """Report direct visibility assignments for the original meter clips."""
    return [
        {
            "clip": match.group("clip"),
            "expression": match.group("expression").strip(),
        }
        for match in _VISIBILITY_ASSIGNMENT_RE.finditer(body)
    ]


def _extract_meter_fill_contract(
    body: str,
    arguments: list[str],
    value_argument: str,
    capacity_argument: str | None = None,
) -> dict[str, Any]:
    """Describe the original meter's value inputs and horizontal fill scaling."""
    assignments = [
        match.group("expression").strip()
        for match in _WIDTH_ASSIGNMENT_RE.finditer(body)
    ]
    width_expression = assignments[-1] if assignments else None
    scale_match = (
        _TRAILING_MULTIPLIER_RE.search(width_expression)
        if width_expression is not None
        else None
    )
    glow_methods = sorted(set(re.findall(
        r"\b(SET_ABILITY_BAR_GLOW(?:_POINT)?)\s*\(",
        body,
        re.IGNORECASE,
    )))
    uses_capacity = (
        capacity_argument is not None
        and capacity_argument in arguments
        and re.search(rf"\b{re.escape(capacity_argument)}\b", body) is not None
    )
    normalizes_against_capacity = (
        uses_capacity
        and re.search(
            rf"\b{re.escape(value_argument)}\b[^;]*/[^;]*"
            rf"\b{re.escape(capacity_argument)}\b",
            body,
            re.IGNORECASE,
        ) is not None
    )
    return {
        "value_argument": value_argument if value_argument in arguments else None,
        "capacity_argument": capacity_argument if capacity_argument in arguments else None,
        "uses_capacity_in_body": uses_capacity,
        "normalizes_against_capacity": normalizes_against_capacity,
        "width_expression": width_expression,
        "width_scale": float(scale_match.group("factor")) if scale_match else None,
        "glow_feedback_methods": glow_methods,
    }


def _extract_health_type_three_layout(setup_body: str) -> dict[str, Any]:
    """Report healthType == 3 layout operations without inferring artwork."""
    match = re.search(
        r"\bif\s*\(\s*healthType\s*==\s*3\s*\)\s*\{",
        setup_body,
        re.IGNORECASE,
    )
    normalized_setup = re.sub(r"\s+", "", setup_body).lower()
    standard_guard = "if(healthtype!=3)" in normalized_setup
    if match is None:
        return {
            "branch_present": False,
            "golf_attached": False,
            "status_container_removed": False,
            "status_container_visibility_assignments": [],
            "golf_visibility_assignments": [],
            "standard_setup_guarded_from_type3": standard_guard,
        }

    opening_brace = setup_body.find("{", match.start())
    closing_brace = _matching_brace(setup_body, opening_brace)
    branch_body = (
        setup_body[opening_brace + 1 : closing_brace]
        if closing_brace is not None
        else ""
    )
    normalized_branch = re.sub(r"\s+", "", branch_body).lower()
    assignments = _extract_visibility_assignments(branch_body)
    golf_attached = (
        'attachmovie("golf"' in normalized_branch
        or "attachmovie('golf'" in normalized_branch
    )
    status_removed = "health_armour_ability.removemovieclip(" in normalized_branch
    return {
        "branch_present": True,
        "golf_attached": golf_attached,
        "status_container_removed": status_removed,
        "status_container_visibility_assignments": [
            item for item in assignments
            if item["clip"].upper() == "HEALTH_ARMOUR_ABILITY"
        ],
        "golf_visibility_assignments": [
            item for item in assignments if item["clip"].upper() == "GOLF"
        ],
        "standard_setup_guarded_from_type3": standard_guard,
    }



def _extract_mask_contract(
    initialise_body: str,
    methods: dict[str, dict[str, Any]],
) -> dict[str, Any]:
    """Report the exact mask target and the separate SET_MASK storage method."""
    direct_assignments = [
        {
            "target": match.group("target"),
            "mask": match.group("mask").strip(),
        }
        for match in re.finditer(
            r"\b(?P<target>[A-Za-z_$][\w$]*)\s*\.\s*setMask\s*"
            r"\(\s*(?P<mask>[^)]+?)\s*\)",
            initialise_body,
            re.IGNORECASE,
        )
    ]
    set_mask_body = methods.get("SET_MASK", {}).get("body", "")
    stores_argument = bool(re.search(
        r"\b(?:this\s*\.\s*)?MINIMAP_MASK\s*=\s*maskMC\s*;",
        set_mask_body,
        re.IGNORECASE,
    ))
    move_mask_body = methods.get("MOVE_MAPMASKSQUARE", {}).get("body", "")
    move_mask_empty = not bool(re.sub(r"[\s;]+", "", move_mask_body))
    return {
        "direct_set_mask_assignments": direct_assignments,
        "set_mask_stores_argument": stores_argument,
        "move_map_mask_square_present": "MOVE_MAPMASKSQUARE" in methods,
        "move_map_mask_square_empty": move_mask_empty,
    }


def _code_mask(source: str) -> str:
    """Replace strings and comments with spaces while preserving source offsets."""
    masked = list(source)
    index = 0
    quote: str | None = None
    escaped = False
    line_comment = False
    block_comment = False

    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""

        if line_comment:
            if char == "\n":
                line_comment = False
            elif char != "\r":
                masked[index] = " "
            index += 1
            continue

        if block_comment:
            if char == "*" and next_char == "/":
                masked[index] = masked[index + 1] = " "
                block_comment = False
                index += 2
            else:
                if char not in "\r\n":
                    masked[index] = " "
                index += 1
            continue

        if quote is not None:
            if char not in "\r\n":
                masked[index] = " "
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
            masked[index] = " "
            index += 1
            continue
        if char == "/" and next_char == "/":
            masked[index] = masked[index + 1] = " "
            line_comment = True
            index += 2
            continue
        if char == "/" and next_char == "*":
            masked[index] = masked[index + 1] = " "
            block_comment = True
            index += 2
            continue
        index += 1

    return "".join(masked)


def _matching_parenthesis(source: str, opening: int) -> int | None:
    """Return a call's closing parenthesis, ignoring strings and comments."""
    masked = _code_mask(source)
    depth = 0
    for index in range(opening, len(source)):
        if masked[index] == "(":
            depth += 1
        elif masked[index] == ")":
            depth -= 1
            if depth == 0:
                return index
    return None


def _split_call_arguments(argument_source: str) -> list[str]:
    """Split call arguments at commas outside nested expressions and strings."""
    masked = _code_mask(argument_source)
    parts: list[str] = []
    start = 0
    paren_depth = bracket_depth = brace_depth = 0
    for index, char in enumerate(masked):
        if char == "(":
            paren_depth += 1
        elif char == ")":
            paren_depth = max(0, paren_depth - 1)
        elif char == "[":
            bracket_depth += 1
        elif char == "]":
            bracket_depth = max(0, bracket_depth - 1)
        elif char == "{":
            brace_depth += 1
        elif char == "}":
            brace_depth = max(0, brace_depth - 1)
        elif char == "," and not (paren_depth or bracket_depth or brace_depth):
            parts.append(argument_source[start:index].strip())
            start = index + 1
    tail = argument_source[start:].strip()
    if tail or parts:
        parts.append(tail)
    return parts


def _string_literal_value(expression: str) -> str | None:
    match = re.fullmatch(r"""\s*(['"])(.*?)\1\s*""", expression, re.DOTALL)
    return match.group(2) if match else None


def _extract_display_list_attachments(
    methods: dict[str, dict[str, Any]],
) -> list[dict[str, Any]]:
    """Report explicit attachMovie calls without inferring their parent chains."""
    attachments: list[dict[str, Any]] = []
    for method_name, method in methods.items():
        body = method.get("body", "")
        code = _code_mask(body)
        for match in _ATTACH_MOVIE_CALL_RE.finditer(code):
            opening = match.end() - 1
            closing = _matching_parenthesis(body, opening)
            if closing is None:
                continue
            arguments = _split_call_arguments(body[opening + 1 : closing])
            if not arguments:
                continue
            # AS2 permits an assignment and its attachMovie call to span
            # multiple physical lines; only statement/block delimiters bound
            # the left-hand side, not a newline.
            statement_start = max(
                code.rfind(";", 0, match.start()),
                code.rfind("{", 0, match.start()),
                code.rfind("}", 0, match.start()),
            ) + 1
            statement_prefix = code[statement_start:match.start()]
            assignment_match = re.search(
                r"(?P<lhs>(?:this\s*\.\s*)?[A-Za-z_$][\w$]*"
                r"(?:\s*\.\s*[A-Za-z_$][\w$]*)*)\s*=\s*$",
                statement_prefix,
            )
            instance_expression = arguments[1] if len(arguments) > 1 else None
            attachments.append(
                {
                    "method": method_name,
                    "line": body.count("\n", 0, match.start()) + 1,
                    "assignment_target": (
                        re.sub(r"\s+", "", assignment_match.group("lhs"))
                        if assignment_match
                        else None
                    ),
                    "target": (
                        re.sub(r"\s+", "", match.group("target"))
                        if match.group("target")
                        else "this"
                    ),
                    "symbol": _string_literal_value(arguments[0]) or arguments[0],
                    "instance": (
                        _string_literal_value(instance_expression)
                        if instance_expression is not None
                        else None
                    ),
                    "instance_expression": instance_expression,
                    "depth": arguments[2] if len(arguments) > 2 else None,
                    "argument_count": len(arguments),
                }
            )
    return attachments


def _extract_display_list_operations(
    methods: dict[str, dict[str, Any]],
) -> list[dict[str, Any]]:
    """Report direct display-list mutation calls without inferring ancestry."""
    operations: list[dict[str, Any]] = []
    for method_name, method in methods.items():
        body = method.get("body", "")
        code = _code_mask(body)
        for match in _DISPLAY_LIST_OPERATION_RE.finditer(code):
            opening = match.end() - 1
            closing = _matching_parenthesis(body, opening)
            if closing is None:
                continue
            arguments = _split_call_arguments(body[opening + 1 : closing])
            operations.append(
                {
                    "method": method_name,
                    "line": body.count("\\n", 0, match.start()) + 1,
                    "receiver": (
                        re.sub(r"\\s+", "", match.group("receiver"))
                        if match.group("receiver")
                        else None
                    ),
                    "operation": match.group("operation"),
                    "arguments": arguments,
                    "argument_count": len(arguments),
                }
            )
    return operations


def analyze_source(source: str, source_path: str = "<memory>") -> dict[str, Any]:
    """Return a build-specific report without assuming fixed signatures."""
    methods = extract_methods(source)
    class_match = _CLASS_RE.search(source)
    setup_body = methods.get("SETUP_HEALTH_ARMOUR", {}).get("body", "")
    initialise_body = methods.get("INITIALISE", {}).get("body", "")
    type_three_layout = _extract_health_type_three_layout(setup_body)
    mask_contract = _extract_mask_contract(initialise_body, methods)
    display_list_attachments = _extract_display_list_attachments(methods)
    display_list_operations = _extract_display_list_operations(methods)
    setup_visibility_assignments = _extract_visibility_assignments(setup_body)

    features = {
        "small_status_layout": "HEALTH_ARMOUR_ABILITY_SMALL" in setup_body,
        "big_status_layout": "HEALTH_ARMOUR_ABILITY_BIG" in setup_body,
        "golf_layout_branch": bool(re.search(r"\bGOLF\b", setup_body)),
        "health_type_3_branch_present": type_three_layout["branch_present"],
        "golf_attached_in_type3": type_three_layout["golf_attached"],
        "status_container_removed_in_type3": type_three_layout["status_container_removed"],
        "status_container_hidden_in_type3": any(
            item["expression"].lower() == "false"
            for item in type_three_layout["status_container_visibility_assignments"]
        ),
        "standard_setup_guarded_from_type3": type_three_layout["standard_setup_guarded_from_type3"],
        "satnav_reattached": bool(
            re.search(
                r"""attachMovie\s*\(\s*['"]satnav['"]""",
                setup_body,
                re.IGNORECASE,
            )
        ),
        "status_container_referenced": "HEALTH_ARMOUR_ABILITY" in setup_body,
        "air_meter_method": "SET_AIR_BAR" in methods,
        "health_armour_show_method": "SHOW_HEALTH_ARMOUR" in methods,
        "health_armour_hide_method": "HIDE_HEALTH_ARMOUR" in methods,
        "health_armour_visibility_method": "SET_HEALTH_ARMOUR_BAR_VISIBLE" in methods,
        "ability_visibility_method": "SET_ABILITY_BAR_VISIBLE" in methods,
        "air_hide_method": "HIDE_AIR_BAR" in methods,
        "ability_hides_air_on_update": bool(re.search(
            r"ABILITY_BAR_MC\s*\.\s*_visible\s*=\s*false",
            methods.get("SET_AIR_BAR", {}).get("body", ""),
            re.IGNORECASE,
        )),
        "air_hide_restores_layout": "rescaleAllBars" in methods.get("HIDE_AIR_BAR", {}).get("body", ""),
        "sonar_sweep_method_present": "SHOW_SONAR_SWEEP" in methods,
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
    method_report["SET_ABILITY_BAR"]["fill_contract"] = _extract_meter_fill_contract(
        methods.get("SET_ABILITY_BAR", {}).get("body", ""),
        methods.get("SET_ABILITY_BAR", {}).get("arguments", []),
        "newAbilityValue",
        "capacity",
    )
    method_report["SET_AIR_BAR"]["fill_contract"] = _extract_meter_fill_contract(
        methods.get("SET_AIR_BAR", {}).get("body", ""),
        methods.get("SET_AIR_BAR", {}).get("arguments", []),
        "newAirValue",
    )
    visibility_method_report = {
        name: {
            "present": name in methods,
            "arguments": methods.get(name, {}).get("arguments", []),
            "visibility_assignments": _extract_visibility_assignments(
                methods.get(name, {}).get("body", "")
            ),
        }
        for name in VISIBILITY_METHODS
    }

    return {
        "source": source_path,
        "class": class_match.group("name") if class_match else None,
        "methods": method_report,
        "visibility_methods": visibility_method_report,
        "health_type_3_layout": type_three_layout,
        "mask_contract": mask_contract,
        "setup_visibility_assignments": setup_visibility_assignments,
        "display_list_attachments": display_list_attachments,
        "display_list_operations": display_list_operations,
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
            "The type-3 report inspects ActionScript operations only; it does not inspect the GOLF symbol timeline artwork, bounds, or rendered appearance.",
            "Display-list attachment results report explicit attachMovie call targets only; they do not infer runtime parent chains or prove which clips are descendants of CONTENT or share its mask.",
            "Display-list mutation results report direct call receivers and raw arguments only; they do not infer inherited masks, timeline ancestry, or engine-side display-list operations.",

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
