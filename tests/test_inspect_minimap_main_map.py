import contextlib
import hashlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from inspect_minimap_main_map import analyze_main_map, main, parse_symbol_table


SAMPLE = r'''
class com.rockstargames.gtav.minimap.MINIMAP_MAIN_MAP extends MovieClip
{
    function MINIMAP_MAIN_MAP(mc) {}
    function REGISTER_MAP_LAYER(_MAP) {}
    function REGISTER_ROADS_LAYER(_ROADS) {}
    function TOGGLE_COMPONENT(component, visible, hudColour) {}
    function SHOW_AIRCRAFT_COMPONENTS(shouldBeVisible) {}
    function SET_BITMAP_MAP_ON(txd, xpos, ypos) {}
    function SET_BITMAP_MAP_OFF(txd) {}
}
'''

QUOTED_SYMBOLS = """46;"blipLayer"
47;"blipContainer"
49;"mapMaskSquarePause"
50;"mapMaskSquareBig"
51;"mapMaskSquare"
"""

UNQUOTED_SYMBOLS = """40;blipLayer
41;blipContainer
43;mapMaskSquarePause
44;mapMaskSquareBig
45;mapMaskSquare
"""


class MinimapMainMapInspectorTests(unittest.TestCase):
    def test_parses_quoted_symbol_table(self):
        symbols = parse_symbol_table(QUOTED_SYMBOLS)
        self.assertEqual(symbols["blipLayer"], [46])
        self.assertEqual(symbols["blipContainer"], [47])
        self.assertEqual(symbols["mapMaskSquare"], [51])

    def test_parses_unquoted_legacy_symbol_table(self):
        symbols = parse_symbol_table(UNQUOTED_SYMBOLS)
        self.assertEqual(symbols["blipLayer"], [40])
        self.assertEqual(symbols["mapMaskSquarePause"], [43])

    def test_reports_main_map_methods_and_blip_container_symbols(self):
        report = analyze_main_map(SAMPLE, QUOTED_SYMBOLS)
        self.assertTrue(report["ready_for_manual_review"])
        self.assertEqual(
            report["class"],
            "com.rockstargames.gtav.minimap.MINIMAP_MAIN_MAP",
        )
        self.assertTrue(report["features"]["map_layer_registration"])
        self.assertTrue(report["features"]["roads_layer_registration"])
        self.assertTrue(report["features"]["component_visibility_control"])
        self.assertTrue(report["features"]["aircraft_component_control"])
        self.assertTrue(report["features"]["bitmap_map_helpers"])
        self.assertEqual(report["symbols"]["blipContainer"], [47])
        self.assertEqual(report["missing_expected_symbols"], [])
        self.assertEqual(report["blip_position_method_candidates"], [])

    def test_reports_display_list_attachments_and_mutation_calls(self):
        source = SAMPLE.replace(
            "    function REGISTER_MAP_LAYER(_MAP) {}",
            "    function REGISTER_MAP_LAYER(_MAP) {\n"
            '        this.blipLayer = this.attachMovie("blipLayer", "blipLayer", 1);\n'
            "        this.blipContainer.addChild(this.blipLayer);\n"
            "        this.blipLayer.setMask(this.mapMask);\n"
            "    }",
        )
        report = analyze_main_map(source, QUOTED_SYMBOLS)
        attachments = report["display_list_attachments"]
        self.assertEqual(len(attachments), 1)
        self.assertEqual(attachments[0]["method"], "REGISTER_MAP_LAYER")
        self.assertEqual(attachments[0]["assignment_target"], "this.blipLayer")
        self.assertEqual(attachments[0]["target"], "this")
        self.assertEqual(attachments[0]["symbol"], "blipLayer")
        operations = report["display_list_operations"]
        add_child = next(item for item in operations if item["operation"] == "addChild")
        set_mask = next(item for item in operations if item["operation"] == "setMask")
        self.assertEqual(add_child["receiver"], "this.blipContainer")
        self.assertEqual(add_child["arguments"], ["this.blipLayer"])
        self.assertEqual(set_mask["receiver"], "this.blipLayer")
        self.assertEqual(set_mask["arguments"], ["this.mapMask"])

    def test_reports_position_method_candidates_when_present(self):
        source = SAMPLE.replace(
            "    function SET_BITMAP_MAP_ON(txd, xpos, ypos) {}",
            "    function SET_BLIP_POSITION(x, y) {}\n"
            "    function SET_BITMAP_MAP_ON(txd, xpos, ypos) {}",
        )
        report = analyze_main_map(source, QUOTED_SYMBOLS)
        self.assertEqual(report["blip_position_method_candidates"], ["SET_BLIP_POSITION"])

    def test_reports_missing_symbols_without_failing_class_review(self):
        report = analyze_main_map(SAMPLE, '46;"blipLayer"\n')
        self.assertTrue(report["ready_for_manual_review"])
        self.assertIn("blipContainer", report["missing_expected_symbols"])

    def test_cli_reports_hashes_of_exact_export_bytes(self):
        source_bytes = b"\xef\xbb\xbf" + SAMPLE.encode("utf-8")
        symbols_bytes = b"\xef\xbb\xbf" + QUOTED_SYMBOLS.encode("utf-8")
        with tempfile.TemporaryDirectory() as temporary_directory:
            source_path = Path(temporary_directory) / "MINIMAP_MAIN_MAP.as"
            symbols_path = Path(temporary_directory) / "symbols.csv"
            source_path.write_bytes(source_bytes)
            symbols_path.write_bytes(symbols_bytes)

            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main([str(source_path), str(symbols_path)])

        self.assertEqual(result, 0)
        report = json.loads(output.getvalue())
        self.assertEqual(
            report["source_sha256"],
            hashlib.sha256(source_bytes).hexdigest(),
        )
        self.assertEqual(
            report["symbols_sha256"],
            hashlib.sha256(symbols_bytes).hexdigest(),
        )
        self.assertIn("not hashes of the original", report["hash_scope"])


if __name__ == "__main__":
    unittest.main()
