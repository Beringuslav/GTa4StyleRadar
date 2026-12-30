# First in-game Script Hook V / minimap Scaleform test

This package validates the runtime connection only. It does not implement or render the circular radar ring.

## Runtime eligibility

The probe has no allowlist of GTA V or Script Hook V versions. Every x64 GTA V Legacy / Script Hook V version combination is eligible for an attempt. Version numbers are logged for diagnosis only. The probe proceeds only when `ScriptHookV.dll` is present and the required API exports resolve; missing or incompatible runtime capabilities are reported in the log rather than rejected by version number. This is permission to attempt the probe, not a guarantee that every combination exposes compatible behavior.

Use Story Mode/offline only. Do not use this test in GTA Online.

## Install and run

1. Extract `GTa4StyleRadar.asi` and `GTa4StyleRadar.ini` into the GTA V game root, beside `GTA5.exe`.
2. If a `GTa4StyleRadar.ini` already exists, merge the `[ScaleformProbe]` section instead of overwriting unrelated settings.
3. Start the game and enter normal gameplay until the gameplay radar and original health/armor display are visible. Do not run the test from the pause menu.
4. During this one-time-per-launch diagnostic, the original health/armor group should disappear briefly (up to about one second) and then return.
5. Close the game and send `GTa4StyleRadar.log` from beside the ASI.
6. After the test, set `EnableVisibilityTest=0` or remove the test INI.

## What the test checks

- Whether the installed Script Hook V exposes all six required x64 API functions.
- Whether Script Hook V actually enters the registered `ScriptMain` callback.
- Whether `REQUEST_SCALEFORM_MOVIE("minimap")` returns a handle that reports as loaded.
- Whether the original `HIDE_HEALTH_ARMOUR` and `SHOW_HEALTH_ARMOUR` methods are accepted on that handle while the gameplay radar is active.

The hide/restore methods are dispatched only for this opt-in diagnostic. The test does not write health, armor, ability or air values; it does not draw a movie; it does not install gameplay hooks; and it does not modify `minimap.gfx`, `graphics.ytd`, or any other game archive. No graphics.ytd mask replacement is needed for this specific test.

## Important interpretation

`scripthookv_export_mask=0x3F` means all six expected API exports were found. `scripthookv_script_register_call_completed=1` means the SDK registration function returned. `scripthookv_script_main=entered` confirms that Script Hook V actually invoked the callback.

`minimap_scaleform_handle=... loaded=1` confirms that the requested movie handle reports as loaded, but does not by itself prove that it is the active game-owned HUD movie. Likewise, `hide_begin_accepted=1` means the method call was accepted by Scaleform; visual disappearance and restoration of the original in-game health/armor group is the evidence needed to confirm that the handle controls the active HUD.

If the bars do not disappear, do not treat the handle as verified; send the log. If they disappear but do not return, close the game and send the log before using the test again.

