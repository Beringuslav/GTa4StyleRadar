# In-game verification gate

Status: **first controlled prototype test candidate**. This is not a feature-complete radar release. It is intended to validate the optional D3D11 overlay callback, small-gameplay-radar placement, geometry-only ring fallback, and pause-map exclusion while leaving all original HUD meters and map rendering untouched.

## Previous diagnostic — historical, do not repeat

An earlier opt-in diagnostic requested the `minimap` Scaleform and called `HIDE_HEALTH_ARMOUR` / `SHOW_HEALTH_ARMOUR`. The user already ran that diagnostic.

The recorded result established that:
- Script Hook V loaded and the required six exports resolved;
- ScriptMain was entered;
- `REQUEST_SCALEFORM_MOVIE("minimap")` returned a handle reported as loaded;
- Scaleform accepted the BEGIN requests for the hide/show methods.

It did **not** establish that the handle controlled the active game-owned gameplay HUD movie, because the user did not observe a confirmed corresponding visual change. A successful BEGIN result is not proof of movie identity or visible effect.

**Do not ask the user to repeat the hide/show diagnostic. Do not re-enable or reintroduce those calls as a probe.** The current runtime must not use `HIDE_HEALTH_ARMOUR`, `SHOW_HEALTH_ARMOUR`, or `SETUP_HEALTH_ARMOUR(3)` as a generic visibility test.

## Current source-level status

- The typed Scaleform call adapter supports ordered Boolean, Integer, and Float parameters.
- The adapter's unit tests and the Windows x64 build passed in GitHub Actions run `52774659451`; later runs `52778834339`, `52779190649`, and `52779574037` also completed successfully.
- The adapter is not yet integrated into the runtime meter update path.
- Active game-owned minimap movie identity remains unverified for standalone GTA V Legacy.
- No original meter visibility method is currently called by the runtime.
- The original `minimap.gfx` remains read-only.
- No claim is made that the circular map, blips, off-screen indicators, or GPS clipping is implemented.
- Present callback registration requests and actual callback invocation are tracked separately; `present_callback_invoked=1` is written later by the script thread when the callback has run.
- The optional D3D11 Present overlay and its gameplay-only timing still require in-game validation. The Present callback now fails closed if its Script Hook V state snapshot is older than 250 ms, and the script-side gate checks both IS_PAUSE_MENU_ACTIVE and GET_PAUSE_MENU_STATE. This prevents a stale visible=true snapshot from persisting if the script thread stops advancing while the pause frontend is open; it still requires an in-game retest.
- The ActionScript parameter lists for the four meter methods are known, but their engine-side native argument types and order remain unverified.

## Scope of the first prototype test

The first test is deliberately narrow:

- Verify that Script Hook V loads the ASI and the optional Present callback is actually invoked.
- Verify that the generated ring geometry appears around the **small gameplay HUD radar** at the expected screen position.
- Verify that the ring overlay is absent from the pause-menu map.
- Verify that the original rectangular map, original health/armor/ability/air bars, satnav, and other minimap elements remain present and unchanged.
- Verify that the ring can render without a custom `radardisc.png`; in that case the runtime uses an opaque 1x1 geometry-only fallback.

This test does **not** validate the final circular map mask, blip/GPS clipping, expanded-radar layout, whole-radar positioning, special-ability percentage, underwater-air percentage, original meter suppression, or the original Scaleform health flash/damage animations. The ring applies the source-confirmed low-health threshold (red at normalized health 25 or lower), but its GET_ENTITY_HEALTH-derived input still requires in-game comparison with the original meter. The third ring segment is intentionally empty in this prototype. Do not describe a successful prototype test as completion of those features.

## Requirements for the next user test

Before requesting a test, prepare a package that:
1. contains no HIDE/SHOW visibility probe;
2. does not call `SETUP_HEALTH_ARMOUR(3)`;
3. uses only method names and ActionScript parameter lists confirmed from the target-build source; the native argument types and order must be independently verified from the engine-side caller before any meter method is invoked;
4. preserves original health, armor, ability, air, satnav, aircraft and other minimap behavior;
5. logs Present callback registration request and actual callback invocation separately; if Scaleform calls are later enabled, it also logs the requested movie handle, load state, method-call acceptance and failures without claiming that acceptance proves visual identity;
6. has passing build and automated tests, with the corresponding GitHub Actions run fully green.

The first user screenshot showed the overlay on the pause-menu map. Source review found that the Present callback could continue using a stale visible=true snapshot if Script Hook V stopped advancing the script loop during pause. A 250 ms freshness gate and GET_PAUSE_MENU_STATE check have been added. The same screenshot showed white separator/contour lines; the runtime was explicitly reading HUD colour index 0 (white), contrary to the project black-line contract. The overlay now uses opaque black separators/contours and forces the three HUD palette fill colours to opaque alpha before the independent disc alpha mask is applied. These changes are not considered verified until a new in-game test.

The player-ped health native reports a 100-point base: the runtime now normalizes as (health - 100) / (maxHealth - 100), rather than health / maxHealth. Armor continues to use the player armor/max-armor ratio. The health correction still needs comparison with the original horizontal meter.

The test instructions must state exactly what the user should observe and which log lines to send. Do not ask for a gameplay test while any workflow is pending or failing.

## Test environment

When a future test is explicitly requested, use GTA V Legacy Story Mode/offline only. Do not use GTA Online. Keep the pause-menu map unchanged. The user should not need to modify or replace `minimap.gfx`; the ASI must not edit game archives at runtime.
