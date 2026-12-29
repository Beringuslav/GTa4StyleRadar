# Minimap Scaleform class research

Research status: based on a publicly available extracted GTA V Scaleform ActionScript sample. The sample's exact game build is not established here; it is not a substitute for inspecting the target Legacy installation.

## Public sample examined

Repository: https://github.com/Local9/Scaleform

Extracted ActionScript file:
`Found - Downloaded/minimap/Action/sprite706.as`

The file defines `com.rockstargames.gtav.minimap.MINIMAP`, an ActionScript 2 class extending `MovieClip`. It exposes the original health, armor, ability, air, and satnav presentation logic.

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

## Design implications

1. Preserve the existing Scaleform movie and adapt the visual clips updated by the original methods.
2. Keep the original value/capacity inputs. Convert them to the three ring fills; do not replace them with guessed native polling.
3. Preserve the health damage flash, low-health behavior, armor visibility, ability glow, and all setup/restart behavior unless a deliberate visual replacement is tested.
4. Preserve satnav attachment and updates.
5. Preserve the underwater air meter and understand its interaction with the ability segment before changing visibility rules.
6. Keep the original aircraft warning/yoke and any other non-ring minimap movie methods intact.
7. Do not copy this extracted sample into the project or ship Rockstar assets. Use it only to understand the class structure; the actual patch must be built from the user's own target Legacy files.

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
