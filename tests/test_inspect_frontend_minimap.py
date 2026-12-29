import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from inspect_frontend_minimap import classify_component, extract_minimap_components


class FrontendMinimapInspectorTests(unittest.TestCase):
    def test_classifies_small_hud_and_pause_map_separately(self):
        self.assertEqual(classify_component("minimap"), "gameplay-hud")
        self.assertEqual(classify_component("minimap_mask"), "gameplay-hud")
        self.assertEqual(classify_component("minimap_blur"), "gameplay-hud")
        self.assertEqual(classify_component("pausemap"), "pause-menu-out-of-scope")
        self.assertEqual(classify_component("pausemap_mask"), "pause-menu-out-of-scope")

    def test_expanded_hud_is_separate_from_pause_map(self):
        self.assertEqual(classify_component("bigmap"), "expanded-gameplay-hud")
        self.assertEqual(classify_component("bigmap_mask"), "expanded-gameplay-hud")
        self.assertEqual(classify_component("bigmap_blur"), "expanded-gameplay-hud")

    def test_extracts_only_minimap_block_and_keeps_attributes(self):
        source = """
        <root>
          <other><data name="unrelated" posX="99" /></other>
          <minimap v="1.0">
            <!-- comment with malformed -- token -->
            <data name="minimap" alignX="L" alignY="B" posX="-0.0045" />
            <data name='pausemap' alignX='I' alignY='I' sizeX='1.0' />
            <data name="bigmap_mask" sizeY="0.395"/>
          </minimap>
        </root>
        """
        items = extract_minimap_components(source)
        self.assertEqual([item["name"] for item in items], [
            "minimap", "pausemap", "bigmap_mask"
        ])
        self.assertEqual(items[0]["posX"], "-0.0045")
        self.assertEqual(items[1]["scope"], "pause-menu-out-of-scope")
        self.assertEqual(items[2]["scope"], "expanded-gameplay-hud")

    def test_missing_minimap_block_is_reported(self):
        with self.assertRaisesRegex(ValueError, "No <minimap"):
            extract_minimap_components("<root><data name='minimap'/></root>")

    def test_entries_without_name_are_ignored(self):
        items = extract_minimap_components(
            '<minimap><data posX="0"/><data name="golf_courses"/></minimap>'
        )
        self.assertEqual([item["name"] for item in items], ["golf_courses"])
        self.assertEqual(items[0]["scope"], "preserve-not-a-radar-target")


if __name__ == "__main__":
    unittest.main()
