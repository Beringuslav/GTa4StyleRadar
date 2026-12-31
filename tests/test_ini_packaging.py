import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class IniPackagingTests(unittest.TestCase):
    def test_default_ini_is_generated_beside_the_asi(self):
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("add_custom_command(TARGET GTa4StyleRadar POST_BUILD", cmake)
        self.assertIn("GTa4StyleRadar.ini.example", cmake)
        self.assertIn("$<TARGET_FILE_DIR:GTa4StyleRadar>/GTa4StyleRadar.ini", cmake)

    def test_ini_template_has_the_runtime_wave_setting(self):
        ini = (ROOT / "GTa4StyleRadar.ini.example").read_text(encoding="utf-8")
        self.assertIn("[Radar]", ini)
        self.assertIn("EnableWaveEffect=1", ini)

    def test_github_artifact_contains_asi_ini_and_both_radar_layers(self):
        workflow = (ROOT / ".github" / "workflows" / "build.yml").read_text(encoding="utf-8")
        self.assertIn("build/Release/GTa4StyleRadar.asi", workflow)
        self.assertIn("build/Release/GTa4StyleRadar.ini", workflow)
        self.assertIn("build/Release/radardisc/radardisc.png", workflow)
        self.assertIn("build/Release/radardisc/radarringback.png", workflow)
        self.assertIn("name: Verify packaged radar artwork", workflow)


if __name__ == "__main__":
    unittest.main()
