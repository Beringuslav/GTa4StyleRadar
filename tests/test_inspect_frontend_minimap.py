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

    def test_matches_user_frontend_layout_and_keeps_pause_map_out_of_scope(self):
        source = """
        <frontend>
          <minimap v="1.0">
            <data name="minimap" alignX="L" alignY="B" posX="-0.0045" posY="0.002" sizeX="0.150" sizeY="0.188888" />
            <data name="minimap_mask" alignX="L" alignY="B" posX="0.020" posY="0.032" sizeX="0.111" sizeY="0.159" />
            <data name="minimap_blur" alignX="L" alignY="B" posX="-0.03" posY="0.022" sizeX="0.266" sizeY="0.237" />
            <data name="bigmap" alignX="L" alignY="B" posX="-0.003975" posY="0.022" sizeX="0.364" sizeY="0.460416666" />
            <data name="bigmap_mask" alignX="L" alignY="B" posX="0.145" posY="0.015" sizeX="0.176" sizeY="0.395" />
            <data name="bigmap_blur" alignX="L" alignY="B" posX="-0.019" posY="0.022" sizeX="0.262" sizeY="0.464" />
            <data name="pausemap" alignX="I" alignY="I" posX="0.0" posY="0.0" sizeX="1.0" sizeY="1.0" />
            <data name="pausemap_mask" alignX="I" alignY="I" posX="0.1615" posY="0.222" sizeX="0.679" sizeY="0.598"/>
            <data name="gallery" alignX="I" alignY="I" posX="0.49218" posY="0.222" sizeX="0.471875" sizeY="0.5975" />
            <data name="gallery_mask" alignX="I" alignY="I" posX="0.700" posY="0.222" sizeX="0.1775" sizeY="0.5975" />
            <data name="golf_courses" alignX="L" alignY="B" posX="0.003" posY="-0.038" sizeX="0.27375" sizeY="0.347" />
          </minimap>
        </frontend>
        """
        items = extract_minimap_components(source)
        by_name = {item["name"]: item for item in items}

        self.assertEqual(len(items), 11)
        self.assertEqual(by_name["minimap"]["sizeX"], "0.150")
        self.assertEqual(by_name["minimap_mask"]["sizeY"], "0.159")
        self.assertEqual(by_name["bigmap"]["sizeY"], "0.460416666")
        self.assertEqual(by_name["bigmap_mask"]["sizeX"], "0.176")

        self.assertEqual(by_name["pausemap"]["scope"], "pause-menu-out-of-scope")
        self.assertEqual(by_name["pausemap"]["sizeX"], "1.0")
        self.assertEqual(by_name["pausemap_mask"]["scope"], "pause-menu-out-of-scope")
        self.assertEqual(by_name["pausemap_mask"]["posX"], "0.1615")
        self.assertEqual(by_name["pausemap_mask"]["sizeY"], "0.598")
        self.assertEqual(by_name["gallery"]["scope"], "unknown")
        self.assertEqual(by_name["gallery_mask"]["scope"], "unknown")
        self.assertEqual(by_name["golf_courses"]["scope"], "preserve-not-a-radar-target")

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
