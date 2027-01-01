import unittest
from pathlib import Path

from tools.inspect_gfx_blip_assets import inspect_gfx_bytes
from tools.patch_minimap_gfx_asset_catalog import (
    GfxPatchError, patch_gfx_bytes, verify_gfx_bytes,
)


class MinimapGfxAssetCatalogPatchTests(unittest.TestCase):
    def test_real_movie_gets_runtime_count_method_without_changing_blip_ids(self):
        root = Path(__file__).resolve().parents[1]
        source = (root / "assets" / "minimap.gfx").read_bytes()
        patched = patch_gfx_bytes(source)
        self.assertNotEqual(patched, source)
        self.assertTrue(verify_gfx_bytes(patched))
        self.assertEqual(patch_gfx_bytes(patched), patched)
        rows = inspect_gfx_bytes(patched)["blips_as_array"]
        self.assertEqual(len(rows), 726)
        self.assertEqual([row["native_sprite_id"] for row in rows], list(range(726)))

    def test_invalid_input_fails_closed(self):
        with self.assertRaises(GfxPatchError):
            patch_gfx_bytes(b"not a GFX file")


if __name__ == "__main__":
    unittest.main()
