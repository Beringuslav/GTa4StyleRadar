import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from inspect_gfx_blip_assets import (
    GfxParseError,
    _bitmap_pixel_point,
    _quadratic_curve_extrema_points,
    inspect_gfx_bytes,
)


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


def action(code, payload=b""):
    if len(payload) < 0xFFFF:
        return bytes([code]) + struct.pack("<H", len(payload)) + payload
    raise ValueError("test action too large")


def pack_bits(bit_string):
    """Pack an MSB-first bit string into bytes, padding the final byte."""
    padded = bit_string + "0" * ((8 - len(bit_string) % 8) % 8)
    return bytes(
        int(padded[index:index + 8], 2)
        for index in range(0, len(padded), 8)
    )


def do_init_action(actions, sprite_id=1503):
    return tag(59, struct.pack("<H", sprite_id) + actions)


def blips_bytecode(names):
    constants = ["_global", "com", "Object", "rockstargames", "gtav",
                 "constants", "Blips", "prototype", "getListOfBlips",
                 "Array", "push"]
    for name in names:
        if name not in constants:
            constants.append(name)
    pool = struct.pack("<H", len(constants)) + b"".join(
        name.encode("latin-1") + b"\0" for name in constants
    )
    pool_action = action(0x88, pool)
    indexes = {name: index for index, name in enumerate(constants)}
    push_values = b"".join(
        action(0x96, bytes([8, indexes[name]])) for name in names
    )
    function_header = (
        b"\0" + struct.pack("<H", 0) + bytes([1, 0, 0])
        + struct.pack("<H", len(push_values) + 1)
    )
    function_action = action(0x8E, function_header) + push_values + b"\0"
    return pool_action + function_action + b"\0"


class GfxBlipAssetInspectorTests(unittest.TestCase):
    def test_compiled_blips_array_extracts_native_ids_and_preserves_duplicates(self):
        names = ["radar_higher", "radar_empty", "radar_empty", "radar_mp_crew"]
        report = inspect_gfx_bytes(gfx([
            do_init_action(blips_bytecode(names)),
            tag(0, b""),
        ]))
        rows = report["blips_as_array"]
        self.assertEqual([x["symbol_name"] for x in rows], names)
        self.assertEqual([x["native_sprite_id"] for x in rows], [0, 1, 2, 3])
        self.assertEqual([x["occurrence"] for x in rows], [1, 1, 2, 1])
        self.assertTrue(report["native_sprite_id_mapping_established"])
        self.assertEqual(
            report["native_sprite_id_mapping_source"],
            "compiled Blips.getListOfBlips ActionScript bytecode",
        )

    def test_real_modified_minimap_gfx_has_full_compiled_blips_array(self):
        gfx_path = Path(__file__).resolve().parents[1] / "assets" / "minimap.gfx"
        report = inspect_gfx_bytes(gfx_path.read_bytes())
        rows = report["blips_as_array"]
        self.assertIsNotNone(rows)
        self.assertEqual(len(rows), 726)
        self.assertEqual(
            [x["symbol_name"] for x in rows[:3]],
            ["radar_higher", "radar_level", "radar_lower"],
        )
        self.assertEqual(rows[-1]["symbol_name"], "radar_weapon_alien")
        self.assertEqual(sum(x["symbol_name"] == "radar_empty" for x in rows), 5)
        self.assertEqual(sum(x["symbol_name"] == "radar_mp_crew" for x in rows), 2)
        self.assertTrue(report["native_sprite_id_mapping_established"])
        self.assertEqual(report["shape_definition_count"], 601)
        self.assertEqual(
            report["shape_fill_style_type_counts"],
            {0: 279, 16: 5, 64: 417, 65: 11},
        )
        external_ids = set(report["bitmap_fill_external_texture_ids"])
        self.assertTrue({3, 4, 5}.issubset(external_ids))
        external_counts = report["bitmap_fill_external_texture_reference_counts"]
        self.assertTrue(all(external_counts.get(i, 0) > 0 for i in (3, 4, 5)))
        self.assertGreater(report["bitmap_fill_uv_mapping_count"], 0)

    def test_blip_container_and_minimap_mask_path_are_reported(self):
        names = ["CONTENT", "mapMask", "setMask", "SET_MASK", "MINIMAP_MASK"]
        constants = ["MaskProbe"] + names
        pool = struct.pack("<H", len(constants)) + b"".join(
            value.encode("latin-1") + b"\0" for value in constants
        )
        def function_record(parameters, body):
            header = (
                bytes([0]) + struct.pack("<H", len(parameters))
                + b"".join(value.encode("latin-1") + bytes([0]) for value in parameters)
                + struct.pack("<H", len(body))
            )
            return action(0x9B, header) + body

        def push_string(value):
            return action(0x96, bytes([0]) + value.encode("latin-1") + bytes([0]))

        content_mask_body = (
            push_string("TIMELINE") + bytes([0x4E])
            + push_string("mapMask") + bytes([0x4E])
            + push_string("CONTENT") + bytes([0x4E])
            + push_string("setMask") + bytes([0x52, 0])
        )
        set_mask_body = push_string("MINIMAP_MASK") + bytes([0x4F, 0])
        mask_actions = (
            action(0x88, pool)
            + function_record([], content_mask_body)
            + function_record(["maskMC"], set_mask_body)
            + bytes([0])
        )

        layer_sprite = struct.pack("<HH", 10, 1) + tag(
            26, bytes([0x06]) + struct.pack("<HH", 1, 9)
        ) + tag(1, b"") + tag(0, b"")
        container_sprite = struct.pack("<HH", 11, 1) + tag(
            26, bytes([0x06]) + struct.pack("<HH", 1, 10)
        ) + tag(1, b"") + tag(0, b"")
        exports = (
            struct.pack("<H", 2)
            + struct.pack("<H", 10) + b"blipLayer" + bytes([0])
            + struct.pack("<H", 11) + b"blipContainer" + bytes([0])
        )
        report = inspect_gfx_bytes(gfx([
            tag(39, layer_sprite),
            tag(39, container_sprite),
            tag(56, exports),
            do_init_action(mask_actions, sprite_id=1488),
            tag(0, b""),
        ]))
        self.assertEqual(report["blip_layer_character_ids"], [10])
        self.assertEqual(report["blip_container_character_ids"], [11])
        self.assertTrue(report["blip_container_contains_blip_layer"])
        self.assertTrue(report["minimap_content_mask_references_present"])
        self.assertTrue(report["minimap_content_mask_assignment_present"])
        self.assertTrue(report["set_mask_parameter_assignment_present"])
        self.assertEqual(
            report["minimap_content_mask_evidence"],
            ["CONTENT", "MINIMAP_MASK", "SET_MASK", "mapMask", "setMask"],
        )

    def test_real_modified_minimap_gfx_keeps_original_blip_and_mask_pipeline(self):
        gfx_path = Path(__file__).resolve().parents[1] / "assets" / "minimap.gfx"
        report = inspect_gfx_bytes(gfx_path.read_bytes())
        self.assertEqual(report["blip_layer_character_ids"], [124])
        self.assertEqual(report["blip_container_character_ids"], [125])
        self.assertTrue(report["blip_container_contains_blip_layer"])
        self.assertTrue(report["minimap_content_mask_references_present"])
        self.assertTrue(report["minimap_content_mask_assignment_present"])
        self.assertTrue(report["set_mask_parameter_assignment_present"])
        self.assertEqual(
            report["minimap_content_mask_evidence"],
            ["CONTENT", "MINIMAP_MASK", "SET_MASK", "mapMask", "setMask"],
        )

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
        self.assertEqual(report["native_sprite_id_mapping_source"], "ordered Blips.as source array")

    def test_nested_shape_inventory_traces_sprite_ancestor_paths(self):
        def place_object2(character_id, depth, matrix=None):
            flags = 0x02 | (0x04 if matrix is not None else 0)
            payload = bytes([flags]) + struct.pack("<HH", depth, character_id)
            if matrix is not None:
                payload += matrix
            return tag(26, payload)

        def translation_matrix(tx_twips, ty_twips):
            def bits(value, count):
                return [(value >> shift) & 1 for shift in range(count - 1, -1, -1)]
            values = [0, 0] + bits(9, 5) + bits(tx_twips & 0x1FF, 9) + bits(ty_twips & 0x1FF, 9)
            values += [0] * ((8 - len(values) % 8) % 8)
            packed = bytearray()
            for offset in range(0, len(values), 8):
                byte = 0
                for bit in values[offset:offset + 8]:
                    byte = (byte << 1) | bit
                packed.append(byte)
            return bytes(packed)

        def sprite(character_id, child_id, depth, matrix=None):
            payload = struct.pack("<HH", character_id, 1)
            payload += place_object2(child_id, depth, matrix)
            payload += tag(1, b"") + tag(0, b"")
            return tag(39, payload)

        shape = tag(2, struct.pack("<H", 12) + b"\0" * 8)
        report = inspect_gfx_bytes(gfx([
            shape,
            sprite(11, 12, 4, translation_matrix(200, -100)),
            sprite(10, 11, 2, translation_matrix(100, 40)),
            place_object2(10, 1, translation_matrix(40, 20)),
            tag(1, b""),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        nested = [
            item for item in shape_entry["nested_sprite_paths"]
            if item["root_sprite_character_id"] == 10
        ]
        self.assertEqual(len(nested), 1)
        self.assertEqual(
            [step["character_id"] for step in nested[0]["placement_path"]],
            [11, 12],
        )
        self.assertEqual(
            [step["depth"] for step in nested[0]["placement_path"]],
            [2, 4],
        )
        self.assertAlmostEqual(
            nested[0]["placement_path"][-1]["matrix"]["translate_x_pixels"],
            10.0,
        )
        self.assertAlmostEqual(
            nested[0]["placement_path"][-1]["matrix"]["translate_y_pixels"],
            -5.0,
        )
        self.assertAlmostEqual(
            nested[0]["placement_path"][-1]["world_matrix"]["translate_x_pixels"],
            15.0,
        )
        self.assertAlmostEqual(
            nested[0]["placement_path"][-1]["world_matrix"]["translate_y_pixels"],
            -3.0,
        )
        root_paths = [
            item for item in shape_entry["root_timeline_nested_paths"]
            if item["root_sprite_character_id"] == 10
        ]
        self.assertEqual(len(root_paths), 1)
        self.assertEqual(root_paths[0]["root_timeline_frame_index"], 1)
        self.assertAlmostEqual(
            root_paths[0]["placement_path"][-1]["world_matrix"]["translate_x_pixels"],
            17.0,
        )
        self.assertAlmostEqual(
            root_paths[0]["placement_path"][-1]["world_matrix"]["translate_y_pixels"],
            -2.0,
        )

    def test_shape_line_style_width_colour_and_edge_usage_are_preserved(self):
        zero_rect = bytes([0x08, 0x00])
        fill_styles = bytes([0])
        line_styles = bytes([1]) + struct.pack("<H", 40) + bytes([10, 20, 30])
        # StateLineStyle=1, MoveTo(0,0), then a 20-twip horizontal edge.
        shape_records = pack_bits(
            "001001" + "00001" + "0" + "0" + "1"
            + "11" + "0100" + "1" + "010100" + "000000"
            + "000000"
        )
        payload = (
            struct.pack("<H", 31) + zero_rect + fill_styles + line_styles
            + bytes([0x01]) + shape_records
        )
        report = inspect_gfx_bytes(gfx([tag(2, payload), tag(0, b"")]))
        shape = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 31
        )
        self.assertEqual(len(shape["line_styles"]), 1)
        self.assertEqual(shape["line_styles"][0]["width_twips"], 40)
        self.assertEqual(
            shape["line_styles"][0]["color"],
            {"red": 10, "green": 20, "blue": 30, "alpha": 255},
        )
        self.assertEqual(len(shape["line_style_usage"]), 1)
        self.assertEqual(shape["line_style_usage"][0]["edge_count"], 1)
        self.assertEqual(
            shape["line_style_usage"][0]["edges"][0]["end"],
            {"x_twips": 20, "y_twips": 0},
        )

    def test_solid_and_gradient_shape_fill_styles_are_preserved(self):
        zero_rect = bytes([0x08, 0x00])
        line_styles_and_records = bytes([0, 0x10, 0x00])
        solid_payload = (
            struct.pack("<H", 21) + zero_rect
            + bytes([1, 0x00, 255, 16, 32])
            + line_styles_and_records
        )
        gradient_payload = (
            struct.pack("<H", 22) + zero_rect
            + bytes([1, 0x10, 0x00, 0x01, 0x80, 10, 20, 30])
            + line_styles_and_records
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, solid_payload),
            tag(2, gradient_payload),
            tag(0, b""),
        ]))
        solid = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 21
        )["fill_styles"][0]
        gradient = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 22
        )["fill_styles"][0]
        self.assertEqual(solid["kind"], "solid")
        self.assertEqual(
            solid["color"],
            {"red": 255, "green": 16, "blue": 32, "alpha": 255},
        )
        self.assertEqual(gradient["kind"], "linear_gradient")
        self.assertEqual(gradient["spread_mode"], 0)
        self.assertEqual(gradient["interpolation_mode"], 0)
        self.assertEqual(gradient["gradient_records"][0]["ratio"], 128)
        self.assertEqual(
            gradient["gradient_records"][0]["color"],
            {"red": 10, "green": 20, "blue": 30, "alpha": 255},
        )
        self.assertEqual(report["shape_fill_style_count"], 2)

    def test_bitmap_fill_usage_records_shape_edge_geometry(self):
        zero_rect = bytes([0x08, 0x00])
        scale = 20 * 65536
        def signed_bits(value, width):
            return format(value & ((1 << width) - 1), f"0{width}b")
        matrix_bits = (
            "1" + format(22, "05b")
            + signed_bits(scale, 22) + signed_bits(scale, 22)
            + "0" + "00000"
        )
        bitmap_matrix = pack_bits(matrix_bits)
        fill_styles = bytes([1, 0x40]) + struct.pack("<H", 3) + bitmap_matrix
        # Set fillStyle1=1, move to (0,0), draw a 20-twip edge (one bitmap
        # pixel at 20 twips per pixel), then terminate the shape records.
        shape_records = pack_bits(
            "000101" + "00001" + "00"
            + "111" + "0100" + "1" + "010100" + "000000"
            + "000000"
        )
        shape_payload = (
            struct.pack("<H", 12) + zero_rect + fill_styles
            + bytes([0, 0x10]) + shape_records
        )
        external_image = (
            struct.pack("<IHHH", 3, 1, 1024, 1024)
            + bytes([3]) + b"foo"
            + bytes([9]) + b"sheet.dds"
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, shape_payload),
            tag(1009, external_image),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        usage = shape_entry["bitmap_fill_usage"]
        self.assertEqual(len(usage), 1)
        self.assertEqual(usage[0]["global_fill_index"], 1)
        self.assertEqual(usage[0]["edge_count"], 1)
        self.assertEqual(usage[0]["straight_edge_count"], 1)
        self.assertEqual(
            usage[0]["edges"][0]["start"],
            {"x_twips": 0, "y_twips": 0},
        )
        self.assertEqual(
            usage[0]["edges"][0]["end"],
            {"x_twips": 20, "y_twips": 0},
        )
        self.assertEqual(
            usage[0]["edges"][0]["bitmap_pixels"]["end"],
            {"x": 1.0, "y": 0.0},
        )
        self.assertEqual(usage[0]["edges"][0]["fill_side"], "fill1")
        self.assertEqual(usage[0]["bitmap_uv_mapping_status"], "computed")
        self.assertAlmostEqual(usage[0]["bitmap_matrix"]["scale_x"], 20.0)
        self.assertAlmostEqual(usage[0]["bitmap_pixel_bounds"]["x_min"], 0.0)
        self.assertAlmostEqual(usage[0]["bitmap_pixel_bounds"]["x_max"], 1.0)
        self.assertAlmostEqual(
            usage[0]["normalized_uv_bounds"]["u_max"], 1.0 / 1024.0
        )
        self.assertTrue(usage[0]["within_declared_texture_bounds"])
        self.assertEqual(report["bitmap_fill_uv_mapping_count"], 1)

    def test_bitmap_matrix_inverse_respects_swf_rotate_skew_order(self):
        matrix = {
            "scale_x": 0.0,
            "rotate_skew_0": 1.0,
            "rotate_skew_1": -1.0,
            "scale_y": 0.0,
            "translate_x_twips": 20,
            "translate_y_twips": 0,
        }
        pixel = _bitmap_pixel_point(
            matrix, {"x_twips": 18, "y_twips": 3}
        )
        self.assertAlmostEqual(pixel["x"], 3.0)
        self.assertAlmostEqual(pixel["y"], 2.0)

    def test_quadratic_bitmap_edge_bounds_include_interior_extrema(self):
        points = _quadratic_curve_extrema_points(
            {"x": 0.0, "y": 0.0},
            {"x": 2.0, "y": 2.0},
            {"x": 4.0, "y": 0.0},
        )
        self.assertIn({"x": 2.0, "y": 1.0}, points)
        self.assertEqual(len(points), 3)

    def test_shape_bitmap_fill_links_to_external_texture_dictionary_image(self):
        # RECT: Nbits=1 and four zero coordinates, byte-aligned.
        zero_rect = bytes([0x08, 0x00])
        # MATRIX identity: no scale, no rotation, zero translation.
        identity_matrix = bytes([0])
        fill_styles = bytes([1, 0x40]) + struct.pack("<H", 3) + identity_matrix
        # Include the required empty line-style array and an EndShapeRecord.
        shape_payload = (
            struct.pack("<H", 12) + zero_rect + fill_styles
            + bytes([0, 0, 0])
        )
        external_image = (
            struct.pack("<IHHH", 3, 1, 1024, 1024)
            + bytes([3]) + b"foo"
            + bytes([9]) + b"sheet.dds"
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, shape_payload),
            tag(1009, external_image),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        self.assertEqual(len(shape_entry["bitmap_fills"]), 1)
        fill = shape_entry["bitmap_fills"][0]
        self.assertEqual(fill["bitmap_character_id"], 3)
        self.assertEqual(fill["bitmap_resource_kind"], "external_image")
        self.assertEqual(fill["external_image"]["file_name"], "sheet.dds")
        self.assertEqual(fill["bitmap_matrix"]["scale_x"], 1.0)

    def test_shape_bitmap_fill_links_added_by_state_new_styles(self):
        zero_rect = bytes([0x08, 0x00])
        identity_matrix = bytes([0])
        # Initial fill/line arrays are empty; NumFillBits and NumLineBits are zero.
        initial_styles = bytes([0, 0, 0])
        # StateNewStyles record, byte alignment, then one bitmap fill style.
        new_styles_record = bytes([0x40])
        added_fill_styles = (
            bytes([1, 0x40]) + struct.pack("<H", 3) + identity_matrix
            + bytes([0, 0x10, 0x00])
        )
        shape_payload = (
            struct.pack("<H", 12) + zero_rect + initial_styles
            + new_styles_record + added_fill_styles
        )
        external_image = (
            struct.pack("<IHHH", 3, 1, 1024, 1024)
            + bytes([3]) + b"foo"
            + bytes([9]) + b"sheet.dds"
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, shape_payload),
            tag(1009, external_image),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        self.assertEqual(len(shape_entry["bitmap_fills"]), 1)
        fill = shape_entry["bitmap_fills"][0]
        self.assertEqual(fill["style_table_index"], 1)
        self.assertEqual(fill["bitmap_character_id"], 3)
        self.assertEqual(fill["bitmap_resource_kind"], "external_image")
        self.assertEqual(fill["external_image"]["file_name"], "sheet.dds")

    def test_shape_bitmap_fill_global_indices_accumulate_across_state_new_styles(self):
        zero_rect = bytes([0x08, 0x00])
        identity_matrix = bytes([0])
        initial_styles = bytes([0, 0, 0])
        # First appended table contains a solid fill (not a bitmap fill).
        first_new_styles = (
            bytes([0x40])
            + bytes([1, 0x00, 0x11, 0x22, 0x33])
            + bytes([0, 0x00])
        )
        # The bitmap in the second appended table must therefore be global fill 2.
        second_new_styles = (
            bytes([0x40])
            + bytes([1, 0x40]) + struct.pack("<H", 3) + identity_matrix
            + bytes([0, 0x00])
        )
        shape_payload = (
            struct.pack("<H", 12) + zero_rect + initial_styles
            + first_new_styles + second_new_styles
            + bytes([0x00])
        )
        external_image = (
            struct.pack("<IHHH", 3, 1, 1024, 1024)
            + bytes([3]) + b"foo"
            + bytes([9]) + b"sheet.dds"
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, shape_payload),
            tag(1009, external_image),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        self.assertEqual(len(shape_entry["bitmap_fills"]), 1)
        fill = shape_entry["bitmap_fills"][0]
        self.assertEqual(fill["style_table_index"], 2)
        self.assertEqual(fill["fill_index"], 0)
        self.assertEqual(fill["global_fill_index"], 2)
        self.assertEqual(fill["bitmap_character_id"], 3)
        self.assertEqual(fill["external_image"]["file_name"], "sheet.dds")

    def test_shape_inventory_distinguishes_root_timeline_usage_from_unobserved_definitions(self):
        def place_object2(character_id, depth):
            return tag(26, bytes([0x06]) + struct.pack("<HH", depth, character_id))

        def sprite(character_id, child_id):
            payload = struct.pack("<HH", character_id, 1)
            payload += place_object2(child_id, 1)
            payload += tag(1, b"") + tag(0, b"")
            return tag(39, payload)

        def shape(character_id):
            return tag(2, struct.pack("<H", character_id) + b"\0" * 8)

        report = inspect_gfx_bytes(gfx([
            shape(12),
            shape(13),
            sprite(11, 12),
            sprite(10, 11),
            sprite(20, 13),  # Defined but never placed on the root timeline.
            place_object2(10, 1),
            tag(1, b""),
            tag(0, b""),
        ]))
        inventory = {
            item["character_id"]: item for item in report["shape_inventory"]
        }
        self.assertTrue(inventory[12]["root_timeline_usage_observed"])
        self.assertEqual(inventory[12]["root_timeline_usage_status"], "observed")
        self.assertFalse(inventory[13]["root_timeline_usage_observed"])
        self.assertEqual(
            inventory[13]["root_timeline_usage_status"],
            "not_observed_in_parsed_root_timeline",
        )
        self.assertTrue(inventory[13]["nested_sprite_paths"])
        self.assertEqual(report["root_timeline_usage_observed_shape_count"], 1)
        self.assertEqual(
            report["shape_definitions_without_root_timeline_usage_observed"], 1
        )

    def test_place_object2_and_place_object3_preserve_color_transforms(self):
        def packed_cxform_with_alpha():
            def bits(value, count):
                return [(value >> shift) & 1 for shift in range(count - 1, -1, -1)]
            values = [1, 1] + bits(10, 4)
            for value in [256, 128, 0, 256, 1, -2, 3, 4]:
                values += bits(value & 0x3FF, 10)
            values += [0] * ((8 - len(values) % 8) % 8)
            packed = bytearray()
            for offset in range(0, len(values), 8):
                byte = 0
                for bit in values[offset:offset + 8]:
                    byte = (byte << 1) | bit
                packed.append(byte)
            return bytes(packed)

        cxform = packed_cxform_with_alpha()
        matrix = bytes([0])
        place2 = tag(
            26,
            bytes([0x0E]) + struct.pack("<HH", 1, 10) + matrix + cxform,
        )
        place3 = tag(
            70,
            bytes([0x0E, 0x00]) + struct.pack("<HH", 2, 11) + matrix + cxform,
        )
        report = inspect_gfx_bytes(gfx([
            place2,
            place3,
            tag(1, b""),
            tag(0, b""),
        ]))
        display = {
            item["depth"]: item
            for item in report["root_timeline_frames"][0]["display_list"]
        }
        for depth in (1, 2):
            transform = display[depth]["color_transform"]
            self.assertTrue(transform["has_multiply_terms"])
            self.assertTrue(transform["has_add_terms"])
            self.assertEqual(transform["multiply_raw_8_8"]["red"], 256)
            self.assertEqual(transform["multiply"]["green"], 0.5)
            self.assertEqual(transform["add_terms"]["red"], 1)
            self.assertEqual(transform["add_terms"]["green"], -2)
            self.assertEqual(transform["add_terms"]["alpha"], 4)

    def test_nested_sprite_color_transforms_compose_with_root_timeline_transform(self):
        def bits(value, count):
            return [(value >> shift) & 1 for shift in range(count - 1, -1, -1)]

        def cxform(red_multiplier, red_add):
            values = [1, 1] + bits(10, 4)
            for value in [red_multiplier, 256, 256, 256, red_add, 0, 0, 0]:
                values += bits(value & 0x3FF, 10)
            values += [0] * ((8 - len(values) % 8) % 8)
            packed = bytearray()
            for offset in range(0, len(values), 8):
                byte = 0
                for bit in values[offset:offset + 8]:
                    byte = (byte << 1) | bit
                packed.append(byte)
            return bytes(packed)

        def place_object2(character_id, depth, transform):
            return tag(
                26,
                bytes([0x0A]) + struct.pack("<HH", depth, character_id) + transform,
            )

        shape_payload = struct.pack("<H", 12) + b"\x08\x00" + bytes([0, 0, 0])
        sprite_payload = (
            struct.pack("<HH", 10, 1)
            + place_object2(12, 1, cxform(128, 4))
            + tag(1, b"")
            + tag(0, b"")
        )
        report = inspect_gfx_bytes(gfx([
            tag(2, shape_payload),
            tag(39, sprite_payload),
            place_object2(10, 1, cxform(384, 3)),
            tag(1, b""),
            tag(0, b""),
        ]))
        shape_entry = next(
            item for item in report["shape_inventory"]
            if item["character_id"] == 12
        )
        path = shape_entry["root_timeline_nested_paths"][0]["placement_path"]
        composed = path[-1]["world_color_transform"]
        self.assertAlmostEqual(composed["multiply"]["red"], 0.75)
        self.assertAlmostEqual(composed["add_terms"]["red"], 9.0)
        self.assertAlmostEqual(composed["multiply"]["green"], 1.0)
        self.assertAlmostEqual(composed["add_terms"]["green"], 0.0)

    def test_sprite_timeline_tracks_frame_labels_and_removed_shapes(self):
        def place_object2(character_id, depth):
            return tag(26, bytes([0x06]) + struct.pack("<HH", depth, character_id))

        sprite_payload = struct.pack("<HH", 20, 2)
        sprite_payload += place_object2(12, 4)
        sprite_payload += tag(1, b"")
        sprite_payload += tag(43, b"removed\0")
        sprite_payload += tag(28, struct.pack("<H", 4))
        sprite_payload += tag(1, b"")
        sprite_payload += tag(0, b"")
        root_place = place_object2(20, 1)
        report = inspect_gfx_bytes(gfx([
            tag(2, struct.pack("<H", 12) + b"\0" * 8),
            tag(39, sprite_payload),
            root_place,
            tag(1, b""),
            tag(0, b""),
        ]))
        sprite_entry = next(
            item for item in report["sprite_timeline_inventory"]
            if item["character_id"] == 20
        )
        self.assertEqual(len(sprite_entry["timeline_frames"]), 2)
        self.assertEqual(
            sprite_entry["timeline_frames"][0]["display_list"][0]["character_id"],
            12,
        )
        self.assertEqual(sprite_entry["timeline_frames"][1]["display_list"], [])
        self.assertEqual(
            sprite_entry["timeline_frames"][1]["labels"],
            ["removed"],
        )
        self.assertTrue(any(
            event["type"] == "remove" and event["depth"] == 4
            for event in sprite_entry["timeline_events"]
        ))

    def test_malformed_tag_length_is_rejected(self):
        malformed = b"GFX" + bytes([10]) + struct.pack("<I", 15) + b"\0" + struct.pack("<HH", 0, 1) + struct.pack("<HI", (1009 << 6) | 63, 100)
        with self.assertRaises(GfxParseError):
            inspect_gfx_bytes(malformed)


if __name__ == "__main__":
    unittest.main()
