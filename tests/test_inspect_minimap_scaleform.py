import contextlib
import hashlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from inspect_minimap_scaleform import analyze_source, extract_methods, main


SAMPLE = r'''
class com.rockstargames.gtav.minimap.MINIMAP extends MovieClip
{
    function SETUP_HEALTH_ARMOUR(healthType)
    {
        if (healthType == 1) {
            HEALTH_ARMOUR_ABILITY = healthContainer.attachMovie("HEALTH_ARMOUR_ABILITY_SMALL", "HEALTH_ARMOUR_ABILITY", 1);
        }
        if (healthType == 2) {
            HEALTH_ARMOUR_ABILITY = healthContainer.attachMovie("HEALTH_ARMOUR_ABILITY_BIG", "HEALTH_ARMOUR_ABILITY", 1);
        }
        if (healthType == 3) {
            HEALTH_ARMOUR_ABILITY = attachMovie("GOLF");
        }
        HEALTH_ARMOUR_ABILITY._visible = true;
        SATNAV = healthContainer.attachMovie("satnav", "satnav", 2);
        // A brace in a comment must not end the function: }
        var marker = "a brace inside a string: }";
    }

    function SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity)
    {
        if (newHealthValue > 0) {
            HEALTH._xscale = newHealthValue;
        }
    }

    function SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)
    {
        ARMOUR._xscale = newArmourValue;
    }

    function SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)
    {
        var value = Math.min(100, Math.max(0, newAbilityValue / capacity * 100));
        ABILITY._width = value * 0.43;
        this.SET_ABILITY_BAR_GLOW_POINT(false, false);
        this.SET_ABILITY_BAR_GLOW(true);
    }

    function SET_AIR_BAR(newAirValue)
    {
        var value = Math.min(100, Math.max(0, newAirValue));
        AIR._width = value * 0.43;
        ABILITY_BAR_MC._visible = false;
        AIR_BAR_MC._visible = true;
    }

    function SHOW_HEALTH_ARMOUR()
    {
        HEALTH_ARMOUR_BAR_MC._visible = true;
    }

    function HIDE_HEALTH_ARMOUR()
    {
        HEALTH_ARMOUR_BAR_MC._visible = false;
    }

    function SET_HEALTH_ARMOUR_BAR_VISIBLE(_vis)
    {
        HEALTH_ARMOUR_BAR_MC._visible = Boolean(_vis);
    }

    function SET_ABILITY_BAR_VISIBLE(isVisible)
    {
        ABILITY_BAR_MC._visible = isVisible;
    }

    function HIDE_AIR_BAR()
    {
        AIR_BAR_MC._visible = false;
        this.rescaleAllBars();
    }

    function INITIALISE()
    {
        this.CONTENT = this.TIMELINE.attachMovie("CONTENT", "CONTENT", 1);
        this.BOUNDING_BOX = this.TIMELINE.attachMovie("BOUNDING_BOX", "BOUNDING_BOX", 2);
        CONTENT.setMask(TIMELINE.mapMask);
    }

    function SET_MASK(maskMC)
    {
        MINIMAP_MASK = maskMC;
    }

    function SET_BLIP_LABEL(mc, str, labelScale)
    {
        mc.attachMovie("blipLabel", "textLabel", 3);
        mc.textLabel = str;
    }

    function SET_BLIP_DEATH(mc, isDead)
    {
        mc.attachMovie("blip_mp_death", "blip_mp_death", 4);
        mc.death = isDead;
    }

    function SET_RADIUS_BLIP_COLOUR(mc, r, g, b, a)
    {
        mc.alpha = a;
    }

    function SHOW_SONAR_SWEEP()
    {
        SONAR._visible = true;
    }

}
'''


GOLF_TYPE3_SAMPLE = r'''
class com.rockstargames.gtav.minimap.MINIMAP extends MovieClip
{
    function SETUP_HEALTH_ARMOUR(healthType)
    {
        HEALTH_ARMOUR_ABILITY = attachMovie("HEALTH_ARMOUR_ABILITY_BIG");
        if (healthType == 3) {
            HEALTH_ARMOUR_ABILITY.removeMovieClip();
            HEALTH_ARMOUR_ABILITY = attachMovie("GOLF");
            HEALTH_ARMOUR_ABILITY._visible = false;
        }
        if (healthType != 3) {
            HEALTH_ARMOUR_ABILITY._visible = true;
        }
    }
}
'''


class MinimapScaleformInspectorTests(unittest.TestCase):
    def test_extracts_required_methods_and_signatures(self):
        report = analyze_source(SAMPLE, "sample.as")
        self.assertTrue(report["ready_for_manual_review"])
        self.assertEqual(
            report["class"],
            "com.rockstargames.gtav.minimap.MINIMAP",
        )
        self.assertEqual(
            report["methods"]["SET_PLAYER_HEALTH"]["argument_count"],
            3,
        )
        self.assertEqual(
            report["methods"]["SET_ABILITY_BAR"]["arguments"],
            ["newAbilityValue", "wasAdded", "capacity"],
        )
        ability = report["methods"]["SET_ABILITY_BAR"]["fill_contract"]
        self.assertTrue(ability["normalizes_against_capacity"])
        self.assertAlmostEqual(ability["width_scale"], 0.43)
        self.assertEqual(
            ability["glow_feedback_methods"],
            ["SET_ABILITY_BAR_GLOW", "SET_ABILITY_BAR_GLOW_POINT"],
        )
        air = report["methods"]["SET_AIR_BAR"]["fill_contract"]
        self.assertAlmostEqual(air["width_scale"], 0.43)
        self.assertTrue(report["features"]["ability_hides_air_on_update"])
        self.assertTrue(report["features"]["air_hide_restores_layout"])

    def test_detects_layout_and_preservation_features(self):
        report = analyze_source(SAMPLE)
        self.assertTrue(report["features"]["small_status_layout"])
        self.assertTrue(report["features"]["big_status_layout"])
        self.assertTrue(report["features"]["golf_layout_branch"])
        self.assertTrue(report["features"]["satnav_reattached"])
        self.assertTrue(report["features"]["air_meter_method"])

    def test_reports_type3_golf_layout_operations_and_visibility(self):
        report = analyze_source(GOLF_TYPE3_SAMPLE)
        layout = report["health_type_3_layout"]
        self.assertTrue(layout["branch_present"])
        self.assertTrue(layout["golf_attached"])
        self.assertTrue(layout["status_container_removed"])
        self.assertTrue(layout["standard_setup_guarded_from_type3"])
        self.assertEqual(
            layout["status_container_visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_ABILITY", "expression": "false"}],
        )
        self.assertTrue(report["features"]["status_container_hidden_in_type3"])

    def test_reports_type3_golf_layout_when_status_container_remains_visible(self):
        visible_variant = GOLF_TYPE3_SAMPLE.replace(
            "HEALTH_ARMOUR_ABILITY._visible = false;",
            "HEALTH_ARMOUR_ABILITY._visible = true;",
        ).replace(
            "HEALTH_ARMOUR_ABILITY.removeMovieClip();",
            "",
        )
        report = analyze_source(visible_variant)
        layout = report["health_type_3_layout"]
        self.assertTrue(layout["golf_attached"])
        self.assertFalse(layout["status_container_removed"])
        self.assertEqual(
            layout["status_container_visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_ABILITY", "expression": "true"}],
        )
        self.assertFalse(report["features"]["status_container_hidden_in_type3"])

    def test_reports_original_meter_visibility_controls_and_assignments(self):
        report = analyze_source(SAMPLE)
        self.assertTrue(report["features"]["health_armour_show_method"])
        self.assertTrue(report["features"]["health_armour_hide_method"])
        self.assertTrue(report["features"]["health_armour_visibility_method"])
        self.assertTrue(report["features"]["ability_visibility_method"])
        self.assertTrue(report["features"]["air_hide_method"])
        self.assertEqual(
            report["visibility_methods"]["SHOW_HEALTH_ARMOUR"]["visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_BAR_MC", "expression": "true"}],
        )
        self.assertEqual(
            report["visibility_methods"]["SET_HEALTH_ARMOUR_BAR_VISIBLE"]["visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_BAR_MC", "expression": "Boolean(_vis)"}],
        )
        self.assertEqual(
            report["visibility_methods"]["SET_ABILITY_BAR_VISIBLE"]["visibility_assignments"],
            [{"clip": "ABILITY_BAR_MC", "expression": "isVisible"}],
        )
        self.assertEqual(
            report["visibility_methods"]["HIDE_AIR_BAR"]["visibility_assignments"],
            [{"clip": "AIR_BAR_MC", "expression": "false"}],
        )

    def test_detects_modified_health_armour_visibility_behavior(self):
        modified = SAMPLE.replace(
            "HEALTH_ARMOUR_BAR_MC._visible = true;",
            "HEALTH_ARMOUR_BAR_MC._visible = false;",
            1,
        )
        report = analyze_source(modified)
        self.assertEqual(
            report["visibility_methods"]["SHOW_HEALTH_ARMOUR"]["visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_BAR_MC", "expression": "false"}],
        )


    def test_runtime_enables_original_horizontal_meter_suppression_independently_of_radial_readiness(self):
        source_path = (
            Path(__file__).resolve().parents[1]
            / "src"
            / "scaleform_runtime_probe.cpp"
        )
        source = source_path.read_text(encoding="utf-8")

        self.assertIn(
            "constexpr bool kOriginalMeterSuppressionEnabled=true;",
            source,
        )
        self.assertIn(
            "if(kOriginalMeterSuppressionEnabled&&gameplayContext)",
            source,
        )
        suppression_branch = source.split(
            "if(kOriginalMeterSuppressionEnabled&&gameplayContext)", 1
        )[1].split("PublishRadarOverlayState", 1)[0]
        self.assertIn("if(minimapMovieLoaded)", suppression_branch)
        self.assertIn("RequestOrCheckMinimapScaleformLoaded", source)
        resolver = source.split(
            "bool RequestOrCheckMinimapScaleformLoaded", 1
        )[1].split("\nbool ReadHudColor", 1)[0]
        self.assertLess(
            resolver.index('TryGetLoadedMovieHandleByName("minimap"'),
            resolver.index('TryRequestMovieHandle("minimap"'),
        )
        self.assertIn("handleFromNamedLookup=true", resolver)
        self.assertIn("namedLookupMatchesCachedHandle", resolver)
        self.assertIn("handle_source=%s", source)
        self.assertIn("active_game_movie_identity=unverified", source)
        self.assertIn("minimapMovieWasLoaded=false", source)
        self.assertIn("if(previouslyLoaded)", source)
        self.assertIn("request once and validate it by handle", source)
        self.assertIn("minimap_scaleform_named_lookup_found", source)
        self.assertIn("request_attempted=%u", source)
        self.assertIn("original_meter_visibility=not_verified", source)
        self.assertIn("ApplyOriginalMinimapHealthArmorVisibilityOverride", suppression_branch)
        self.assertIn("ApplyOriginalMinimapUnderwaterVisibilityOverride", suppression_branch)
        self.assertIn("ApplyOriginalMinimapLandVisibilityOverride", suppression_branch)
        self.assertIn("ApplyOriginalMinimapAbilityVisibilityOverride", suppression_branch)
        self.assertNotIn("if(visible", suppression_branch)
        self.assertNotIn("paletteReady&&", suppression_branch)
        self.assertNotIn("kGameplayRingEnabled&&", suppression_branch)

    def test_reports_blip_presentation_and_mask_methods(self):
        report = analyze_source(SAMPLE)
        self.assertIn("SET_BLIP_LABEL", report["blip_presentation_methods"])
        self.assertIn("SET_BLIP_DEATH", report["blip_presentation_methods"])
        self.assertIn("SET_RADIUS_BLIP_COLOUR", report["blip_presentation_methods"])
        self.assertEqual(report["blip_position_method_candidates"], [])
        self.assertEqual(report["mask_methods"], ["SET_MASK"])
        self.assertTrue(report["features"]["map_content_mask_applied"])
        self.assertTrue(report["features"]["mask_method_present"])

    def test_reports_exact_mask_target_and_separate_mask_storage(self):
        report = analyze_source(SAMPLE)
        self.assertEqual(
            report["mask_contract"]["direct_set_mask_assignments"],
            [{"target": "CONTENT", "mask": "TIMELINE.mapMask"}],
        )
        self.assertTrue(report["mask_contract"]["set_mask_stores_argument"])
        self.assertFalse(report["mask_contract"]["move_map_mask_square_present"])

    def test_reports_display_list_mutation_receivers_and_arguments(self):
        report = analyze_source(SAMPLE)
        operations = report["display_list_operations"]
        mask_calls = [
            item for item in operations
            if item["method"] == "INITIALISE" and item["operation"] == "setMask"
        ]
        self.assertEqual(
            mask_calls,
            [{
                "method": "INITIALISE",
                "line": 4,
                "receiver": "CONTENT",
                "operation": "setMask",
                "arguments": ["TIMELINE.mapMask"],
                "argument_count": 1,
            }],
        )

        golf_operations = analyze_source(GOLF_TYPE3_SAMPLE)["display_list_operations"]
        remove_calls = [
            item for item in golf_operations
            if item["operation"] == "removeMovieClip"
        ]
        self.assertEqual(len(remove_calls), 1)
        self.assertEqual(remove_calls[0]["receiver"], "HEALTH_ARMOUR_ABILITY")
        self.assertEqual(remove_calls[0]["arguments"], [])

    def test_reports_explicit_display_list_attachment_targets(self):
        report = analyze_source(SAMPLE)
        attachments = report["display_list_attachments"]
        expected = {
            ("INITIALISE", "this.TIMELINE", "CONTENT", "CONTENT", "1"),
            ("INITIALISE", "this.TIMELINE", "BOUNDING_BOX", "BOUNDING_BOX", "2"),
            ("SETUP_HEALTH_ARMOUR", "healthContainer", "HEALTH_ARMOUR_ABILITY_SMALL", "HEALTH_ARMOUR_ABILITY", "1"),
            ("SETUP_HEALTH_ARMOUR", "healthContainer", "satnav", "satnav", "2"),
            ("SET_BLIP_LABEL", "mc", "blipLabel", "textLabel", "3"),
            ("SET_BLIP_DEATH", "mc", "blip_mp_death", "blip_mp_death", "4"),
        }
        actual = {
            (item["method"], item["target"], item["symbol"], item["instance"], item["depth"])
            for item in attachments
        }
        self.assertTrue(expected.issubset(actual))
        by_call = {
            (item["method"], item["symbol"]): item
            for item in attachments
        }
        self.assertEqual(
            by_call[("INITIALISE", "CONTENT")]["assignment_target"],
            "this.CONTENT",
        )
        self.assertEqual(
            by_call[("SETUP_HEALTH_ARMOUR", "HEALTH_ARMOUR_ABILITY_SMALL")]["assignment_target"],
            "HEALTH_ARMOUR_ABILITY",
        )
        self.assertGreater(by_call[("INITIALISE", "CONTENT")]["line"], 0)
        self.assertEqual(
            report["setup_visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_ABILITY", "expression": "true"}],
        )
        self.assertTrue(report["features"]["sonar_sweep_method_present"])

    def test_reports_one_two_and_three_argument_attach_movie_calls(self):
        source = SAMPLE.replace(
            '        SATNAV = healthContainer.attachMovie("satnav", "satnav", 2);',
            """        SATNAV = healthContainer.attachMovie("satnav", "satnav", 2);
        var multiline =
            this.TIMELINE.attachMovie("multiline", "multilineClip", 8);
        var depth = healthContainer.attachMovie("depth_bar", "depthBar");
        var nested = healthContainer.attachMovie("nested", makeName("a,b"), calculateDepth(1, 2));
        // attachMovie("commented", "fake", 99)
        var text = 'attachMovie("string", "fake", 99)';""",
        )
        attachments = analyze_source(source)["display_list_attachments"]
        by_symbol = {item["symbol"]: item for item in attachments}
        self.assertEqual(
            (by_symbol["GOLF"]["target"], by_symbol["GOLF"]["argument_count"],
             by_symbol["GOLF"]["instance"], by_symbol["GOLF"]["depth"]),
            ("this", 1, None, None),
        )
        self.assertEqual(
            (by_symbol["depth_bar"]["target"], by_symbol["depth_bar"]["argument_count"],
             by_symbol["depth_bar"]["instance"], by_symbol["depth_bar"]["depth"]),
            ("healthContainer", 2, "depthBar", None),
        )
        self.assertEqual(
            (by_symbol["nested"]["argument_count"], by_symbol["nested"]["instance"],
             by_symbol["nested"]["depth"]),
            (3, None, "calculateDepth(1, 2)"),
        )
        self.assertEqual(
            by_symbol["nested"]["instance_expression"],
            'makeName("a,b")',
        )
        self.assertEqual(
            by_symbol["multiline"]["assignment_target"],
            "multiline",
        )
        self.assertNotIn("commented", by_symbol)
        self.assertNotIn("string", by_symbol)

    def test_modified_source_reports_hidden_status_container_and_missing_sonar(self):
        modified = SAMPLE.replace(
            "HEALTH_ARMOUR_ABILITY._visible = true;",
            "HEALTH_ARMOUR_ABILITY._visible = false;",
        ).replace(
            "    function SHOW_SONAR_SWEEP()\n    {\n        SONAR._visible = true;\n    }\n",
            "",
        )
        report = analyze_source(modified)
        self.assertEqual(
            report["setup_visibility_assignments"],
            [{"clip": "HEALTH_ARMOUR_ABILITY", "expression": "false"}],
        )
        self.assertFalse(report["features"]["sonar_sweep_method_present"])

    def test_missing_method_is_reported(self):
        source = SAMPLE.replace(
            "function SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)",
            "function SET_ABILITY_BAR_REMOVED(newAbilityValue, wasAdded, capacity)",
        )
        report = analyze_source(source)
        self.assertFalse(report["ready_for_manual_review"])
        self.assertIn("SET_ABILITY_BAR", report["missing_required_methods"])

    def test_cli_reports_sha256_of_exact_source_bytes(self):
        with tempfile.TemporaryDirectory() as directory:
            source_path = Path(directory) / "MINIMAP.as"
            source_bytes = SAMPLE.encode("utf-8")
            source_path.write_bytes(source_bytes)
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                exit_code = main([str(source_path)])
            report = json.loads(output.getvalue())
            self.assertEqual(exit_code, 0)
            self.assertEqual(
                report["source_sha256"],
                hashlib.sha256(source_bytes).hexdigest(),
            )

    def test_brace_scanner_ignores_nested_strings_and_comments(self):
        methods = extract_methods(SAMPLE)
        self.assertIn("HEALTH._xscale = newHealthValue;", methods["SET_PLAYER_HEALTH"]["body"])
        self.assertIn('var marker = "a brace inside a string: }";', methods["SETUP_HEALTH_ARMOUR"]["body"])


if __name__ == "__main__":
    unittest.main()
