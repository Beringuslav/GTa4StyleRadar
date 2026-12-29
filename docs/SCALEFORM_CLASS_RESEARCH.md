# Minimap Scaleform class research

Research status: based on a publicly available extracted GTA V Scaleform ActionScript sample. The sample's exact game build is not established here; it is not a substitute for inspecting the target Legacy installation.

## Public sample examined

Repository: https://github.com/Local9/Scaleform

Extracted ActionScript file:
`Found - Downloaded/minimap/Action/sprite706.as`

The file defines `com.rockstargames.gtav.minimap.MINIMAP`, an ActionScript 2 class extending `MovieClip`. It exposes the original health, armor, ability, air, satnav, and several blip-presentation methods.

## Structure observed

- `REGISTER_HEALTH_ARMOUR(_healthContainer)` receives the health-container movie clip.
- `INITIALISE()` attaches the map `CONTENT` movie clip and applies `TIMELINE.mapMask`.
- `SETUP_HEALTH_ARMOUR(healthType)` selects the status-bar clip:
  - type 1: `HEALTH_ARMOUR_ABILITY_SMALL`
  - type 2: `HEALTH_ARMOUR_ABILITY_BIG`
  - type 3: `GOLF` (not a project solution; it removes the normal bars)
- The normal layout resolves child clips for health, armor, ability, and air.
- The method assigns original HUD palette colors: green for health, blue for armor, yellow for ability, and light blue for air.
- The normal setup reattaches the `satnav` clip. That behavior must remain intact.
- `SET_AIR_BAR` / `HIDE_AIR_BAR` manage the underwater meter and interact with ability-bar visibility. This interaction must be preserved or explicitly redesigned and tested.

## Value update methods observed

In this extracted sample:

| Method | Signature in this sample | Behavior |
|---|---|---|
| Health | `SET_PLAYER_HEALTH(newHealthValue, wasAdded, capacity)` | Normalizes values against capacity, updates health fill, damage flash, and low-health color state |
| Armor | `SET_PLAYER_ARMOUR(newArmourValue, wasAdded, capacity)` | Normalizes against capacity and updates armor fill |
| Ability | `SET_ABILITY_BAR(newAbilityValue, wasAdded, capacity)` | Normalizes against capacity, updates ability fill and glow state |
| Air | `SET_AIR_BAR(newAirValue)` | Updates underwater air meter and its warning/fade behavior |

The health method's signature differs from a newer community guide that documents an additional `showDamage` argument. This is a concrete warning that Scaleform method signatures can differ between game builds. Never hard-code a method signature from an unrelated build.

## Blip-presentation methods observed

The same class exposes these methods that receive a blip `MovieClip` reference:

- `TOGGLE_BLIP_LABEL(mc, str)` and `SET_BLIP_LABEL(mc, str)` attach or remove the text label.
- `SET_BLIP_DEATH(mc, isDead)` adds/fades a death overlay.
- `START_BLIP_FLASHING(mc, blinkSpeed)` and `STOP_BLIP_FLASHING(mc)` control flashing.
- `REMOVE_BLIP(mc)` stops associated tweens and removes the clip.
- `SET_BLIP_LABEL` counter-rotates the label by `-mc._rotation`, so the text remains upright when the referenced clip is rotated.

This is important, but it does **not** expose a blip world-to-radar transform or a method that clamps a blip to the minimap perimeter. The class receives an already-existing clip reference for these presentation operations. The exact code that assigns the clip's radar position is not identified by this sample; it may be handled by the engine/native caller or another part of the movie/runtime.

Therefore:
- Do not confuse counter-rotation of a label with the rectangular edge behavior reported by the user.
- Do not try to solve the perimeter problem by changing label rotation or by enumerating selected blip clips.
- Continue looking for the position/clamp operation below or around the Scaleform method interface, using the exact target-build GFX and executable.
- Treat this public sample as structural evidence only; do not assume the target Legacy build has identical methods or symbols.

Reference for the public class/method inventory: https://tomgrobbe.com/fivem/scaleform/

## Cross-check against a newer decompile (game build 3889)

A second public decompile, identified by its publisher as GTA V game build `3889`, contains the same `com.rockstargames.gtav.minimap.MINIMAP` class. This provides a newer comparison point than the older Local9 sample, though it still does not replace the target installation's own files.

The newer class retains:
- `INITIALISE()` attaching `CONTENT` and applying `TIMELINE.mapMask` to it;
- `SET_MASK(maskMC)`, which stores a mask MovieClip reference;
- `MOVE_MAPMASKSQUARE(isVisible)`, present but empty in this decompile;
- `SET_COLOUR` and `SET_RADIUS_BLIP_COLOUR` for styling supplied MovieClips;
- blip presentation methods for labels, death overlays, flashing, and removal.

Its `SET_BLIP_LABEL(mc, str, labelScale)` additionally adjusts label scale and counter-rotates the label against `mc._rotation`. The class still exposes no method that accepts world coordinates, computes radar coordinates, or clamps a blip to a circular perimeter. This strengthens the current conclusion: the Scaleform class is responsible for important clip presentation, but the actual position/perimeter operation has not been located in its public ActionScript interface.

Do not infer from the empty `MOVE_MAPMASKSQUARE` method that the game has no minimap-square behavior; it only means this method body is empty in this particular decompile. The game may control map/blip positions through native code, timeline objects, or another runtime path.

Source: https://github.com/floppystudiodev/GTAV-Scaleforms-Decompiled/blob/main/minimap.gfx/scripts/__Packages/com/rockstargames/gtav/minimap/MINIMAP.as

### Cross-check: symbol names and build variance

A second public extraction (`TomasA7x/GTA-5-Old-Gen-Repository`) lists `map`, `mapContainer`, `blipLayer`, `blipContainer`, and the three square-mask symbols in `minimap_main_map.gfx`. Its symbol IDs are 34, 35, 40, 41, and 43–45 respectively—different from the IDs in the build-3889 decompile. This confirms that symbol IDs are build-dependent and must be resolved by name.

Its `MINIMAP_MAIN_MAP` ActionScript toggles map components and registers map/roads layers, but does not access or position the named blip containers. The existence of those symbols therefore does not prove that the movie owns the small gameplay radar's live blips. Treat them as timeline objects to inspect, not a confirmed hook point. The target build must identify the active movie for the HUD radar, expanded radar, and pause map separately.

Source: https://github.com/TomasA7x/GTA-5-Old-Gen-Repository/tree/main/Documentation/Scaleforms/Scaleform%20Minimap/minimap_main_map.gfx

### Separate main-map movie and blip containers

The newer build-3889 decompile also contains `minimap_main_map.gfx`, whose root script instantiates `com.rockstargames.gtav.minimap.MINIMAP_MAIN_MAP`. Its symbol table names `blipLayer`, `blipContainer`, and three square-mask symbols for normal, expanded, and pause-map layouts. The `MINIMAP_MAIN_MAP` class registers map and roads layers and toggles map components; it does not expose a blip position/clamp method in its ActionScript.

This separates two things that were previously easy to conflate:
- `minimap.gfx` / `MINIMAP`: status meters, satnav, blip labels and other clip presentation;
- `minimap_main_map.gfx` / `MINIMAP_MAIN_MAP`: map/roads layers plus named blip and mask containers.

The existence of `blipLayer` and `blipContainer` gives us a concrete Scaleform-side place to investigate for a post-transform radial clamp. It does not prove which container owns the live blips, how the symbols are nested, or whether a frame-script update would run after the game's position writes. Those facts must be established from the target build's timeline and runtime behavior before writing a hook.

Source: https://github.com/floppystudiodev/GTAV-Scaleforms-Decompiled/tree/main/minimap_main_map.gfx

## Design implications

1. Preserve the existing Scaleform movie and adapt the visual clips updated by the original methods.
2. Keep the original value/capacity inputs. Convert them to the three ring fills; do not replace them with guessed native polling.
3. Preserve the health damage flash, low-health behavior, armor visibility, ability glow, and all setup/restart behavior unless a deliberate visual replacement is tested.
4. Preserve satnav attachment and updates.
5. Preserve the underwater air meter and understand its interaction with the ability segment before changing visibility rules.
6. Keep the original aircraft warning/yoke and any other non-ring minimap movie methods intact.
7. Do not copy this extracted sample into the project or ship Rockstar assets. Use it only to understand the class structure; the actual patch must be built from the user's own target Legacy files.

## Main-map inspector

The repository also includes `tools/inspect_minimap_main_map.py`. Export the target build's `MINIMAP_MAIN_MAP.as` and `minimap_main_map.gfx/symbolClass/symbols.csv` with JPEXS, then run:

```powershell
python tools/inspect_minimap_main_map.py MINIMAP_MAIN_MAP.as symbols.csv
```

It reports map/roads registration methods, component visibility methods, and whether the target symbol table contains `blipLayer`, `blipContainer`, and the square-mask symbols. It does not infer timeline hierarchy or patch the movie.

## Read-only inspector

The repository includes `tools/inspect_minimap_scaleform.py`. Export the target build's `com.rockstargames.gtav.minimap.MINIMAP` ActionScript from JPEXS and pass the resulting `.as` file to the tool. It reports the method argument lists and checks for key layout, satnav, and air-meter elements. It does not patch `minimap.gfx`.

## Target-build verification checklist

When the target `minimap.gfx` is available:

- Confirm the exact game build and file hash.
- Confirm the class path and method names.
- Confirm each method signature and argument types.
- Confirm which game events invoke each method.
- Confirm the clip names and nesting for normal, expanded, and golf layouts.
- Confirm satnav, air, aircraft, and interior behavior before and after the patch.
- Build a patch from that exact file; never ship a stale public sample.
