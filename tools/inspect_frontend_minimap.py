#!/usr/bin/env python3
"""Read-only inventory of gameplay-radar and pause-map entries in frontend.xml.

The retail frontend.xml may contain malformed comments, so this intentionally
uses a narrow tag/attribute scanner instead of requiring a fully valid XML
document. It never edits the input file.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path
from typing import Dict, List

MINIMAP_BLOCK_RE = re.compile(r"<minimap\\b[^>]*>(.*?)</minimap\\s*>", re.IGNORECASE | re.DOTALL)
DATA_TAG_RE = re.compile(r"<data\\b([^>]*)/?>", re.IGNORECASE | re.DOTALL)
ATTRIBUTE_RE = re.compile(r"""([A-Za-z_][A-Za-z0-9_-]*)\\s*=\\s*(?:"([^"]*)"|'([^']*)')""")

SMALL_HUD = {"minimap", "minimap_mask", "minimap_blur"}
EXPANDED_HUD = {"bigmap", "bigmap_mask", "bigmap_blur"}
PAUSE_MAP = {"pausemap", "pausemap_mask"}
PRESERVE_ONLY = {"golf_courses"}


def classify_component(name: str) -> str:
    """Return the project's scope classification for a frontend component."""
    if name in SMALL_HUD:
        return "gameplay-hud"
    if name in EXPANDED_HUD:
        return "expanded-gameplay-hud"
    if name in PAUSE_MAP:
        return "pause-menu-out-of-scope"
    if name in PRESERVE_ONLY:
        return "preserve-not-a-radar-target"
    return "unknown"


def extract_minimap_components(source: str) -> List[Dict[str, str]]:
    """Extract data entries from the frontend.xml minimap block."""
    block_match = MINIMAP_BLOCK_RE.search(source)
    if not block_match:
        raise ValueError("No <minimap>...</minimap> block found")

    components: List[Dict[str, str]] = []
    for match in DATA_TAG_RE.finditer(block_match.group(1)):
        attributes: Dict[str, str] = {}
        for attribute in ATTRIBUTE_RE.finditer(match.group(1)):
            value = attribute.group(2) if attribute.group(2) is not None else attribute.group(3)
            attributes[attribute.group(1)] = value

        name = attributes.get("name")
        if not name:
            continue

        components.append({
            "name": name,
            "scope": classify_component(name),
            **{key: value for key, value in attributes.items() if key != "name"},
        })

    return components


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Inventory HUD radar and pause-map components in frontend.xml."
    )
    parser.add_argument("frontend_xml", type=Path, help="frontend.xml from the target GTA V Legacy build")
    args = parser.parse_args()

    try:
        components = extract_minimap_components(
            args.frontend_xml.read_text(encoding="utf-8-sig", errors="replace")
        )
    except (OSError, ValueError) as error:
        parser.error(str(error))

    print("frontend.xml minimap component inventory (read-only)")
    for item in components:
        geometry = " ".join(
            f"{key}={item[key]}" for key in ("alignX", "alignY", "posX", "posY", "sizeX", "sizeY")
            if key in item
        )
        print(f"- {item['name']}: {item['scope']}" + (f" | {geometry}" if geometry else ""))

    names = [item["name"] for item in components]
    duplicates = sorted({name for name in names if names.count(name) > 1})
    if duplicates:
        print("WARNING: duplicate component names: " + ", ".join(duplicates))

    print("Pause-menu entries are listed for verification only; this tool does not modify frontend.xml.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
