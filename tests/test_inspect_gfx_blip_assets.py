import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from inspect_gfx_blip_assets import GfxParseError, inspect_gfx_bytes


def tag(code, payload):
    if len(payload) < 63:
        return struct.pack("<H", (code << 6) | len(payload)) + payload
    return struct.pack("<HI", (code << 6) | 63, len(payload)) + payload


def external_image(image_id, name, filename, width=1024, height=1024):
    name, filename = name.encode("latin-1"), filename.encode("latin-1")
    return (
        struct.pack("<IHHH", image_id, 14, width, height)
        + bytes([len(name)]) + name + bytes([len(filename)]) + filename + b"\0"
    )


def gfx(tags):
    body = b"\0" + struct.pack("<HH", 12 * 256, 1) + b"".join(tags)
    return b"GFX" + bytes([10]) + struct.pack("<I", 8 + len(body)) + body


class GfxBlipAssetInspectorTests(unittest.TestCase):
    def test_external_atlas_names_and_third_atlas_mismatch_are_reported(self):
        report = inspect_gfx_bytes(gfx([
            tag(1009, external_image(3, "blips_texturesheet_NG_2", "blips_texturesheet_NG_2.dds")),
            tag(1009, external_image(4, "blips_texturesheet_NG", "blips_texturesheet_NG.dds")),
            tag(1009, external_image(5, "blips_texturesheet", "blips_texturesheet.dds", 512, 256)),
            tag(0, b""),
        ]), atlas_files=[
            "blips_texturesheet_ng.dds",
            "blips_texturesheet_ng_2.dds",
            "blips_texturesheet_ng_3.dds",
        ])
        self.assertEqual(
            [x["file_name"] for x in report["blip_atlas_references"]],
            ["blips_texturesheet_NG_2.dds", "blips_texturesheet_NG.dds", "blips_texturesheet.dds"],
        )
        self.assertEqual(report["unmatched_gfx_atlas_references"], ["blips_texturesheet.dds"])
        self.assertIn("blips_texturesheet_ng_3.dds", report["unreferenced_repository_atlas_files"])
        self.assertFalse(report["native_sprite_id_mapping_established"])
        self.assertFalse(report["uv_mapping_extracted"])

    def test_radar_exports_link_to_scaleform_character_ids_only(self):
        place = bytes([0x06]) + struct.pack("<HH", 1, 20)
        sprite = struct.pack("<HH", 10, 1) + tag(26, place) + tag(1, b"") + tag(0, b"")
        exports = struct.pack("<H", 1) + struct.pack("<H", 10) + b"radar_test\0"
        report = inspect_gfx_bytes(gfx([
            tag(2, struct.pack("<H", 20) + b"\0" * 8),
            tag(39, sprite),
            tag(56, exports),
            tag(0, b""),
        ]))
        self.assertEqual(report["radar_symbol_count"], 1)
        self.assertEqual(report["radar_symbols"][0]["kind"], "sprite")
        self.assertEqual(report["radar_symbols"][0]["children"], [{"depth": 1, "character_id": 20}])
        self.assertFalse(report["native_sprite_id_mapping_established"])

    def test_blips_as_order_and_duplicates_are_preserved(self):
        source = '''
            _loc1_.push("radar_higher");
            _loc1_.push("radar_empty");
            _loc1_.push("radar_empty");
            _loc1_.push("radar_mp_crew");
            _loc1_.push("radar_empty");
        '''
        exports = struct.pack("<H", 2) + struct.pack("<H", 10) + b"radar_higher\0" + struct.pack("<H", 11) + b"radar_empty\0"
        report = inspect_gfx_bytes(gfx([tag(56, exports), tag(0, b"")]), blips_as_source=source)
        rows = report["blips_as_array"]
        self.assertEqual([x["symbol_name"] for x in rows], [
            "radar_higher", "radar_empty", "radar_empty", "radar_mp_crew", "radar_empty"
        ])
        self.assertEqual([x["array_index"] for x in rows], [0, 1, 2, 3, 4])
        self.assertEqual([x["native_sprite_id"] for x in rows], [0, 1, 2, 3, 4])
        self.assertEqual([x["occurrence"] for x in rows], [1, 1, 2, 1, 3])
        self.assertEqual(rows[0]["export_character_ids"], [10])
        self.assertEqual(rows[1]["export_character_ids"], [11])
        self.assertEqual(rows[3]["export_character_ids"], [])
        self.assertTrue(report["native_sprite_id_mapping_established"])
        self.assertTrue(report["native_sprite_id_mapping_source"].startswith("https://"))

    def test_malformed_tag_length_is_rejected(self):
        malformed = b"GFX" + bytes([10]) + struct.pack("<I", 15) + b"\0" + struct.pack("<HH", 0, 1) + struct.pack("<HI", (1009 << 6) | 63, 100)
        with self.assertRaises(GfxParseError):
            inspect_gfx_bytes(malformed)


if __name__ == "__main__":
    unittest.main()
