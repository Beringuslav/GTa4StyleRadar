GTa4StyleRadar — v0 Experimental
==================================

An experimental GTA IV-style radar and HUD for GTA V Legacy (PC).

WHAT DOES THIS MOD DO?
----------------------
- Replaces the standard square minimap appearance with a circular radar.
- Adds radial health, armor and special ability indicators.
- Adds a radial oxygen indicator when underwater.
- The included modified minimap.gfx hides the original horizontal health,
  armor, special ability and oxygen bars.

WHAT IS INCLUDED?
-----------------
- GTa4StyleRadar.asi — the main mod file.
- GTa4StyleRadar.ini — the mod configuration file.
- radardisc/radardisc.png — the front radar artwork.
- radardisc/radarringback.png — radar backing option 1 (default).
- radardisc/alternatives/radarringback_option_2.png — radar backing option 2.
- game-assets/scaleform_minimap/minimap.gfx — modified gameplay minimap file.
- game-assets/graphics_ytd/radarmasksm.png — small gameplay radar mask.
- game-assets/graphics_ytd/radarmasklg.png — expanded gameplay radar mask.
- game-assets/README.txt — instructions for installing the game assets.

REQUIREMENTS
------------
- GTA V Legacy for PC. GTA V Enhanced is not supported by this build.
- Script Hook V compatible with your installed version of GTA V.
- An ASI Loader. Script Hook V normally includes the dinput8.dll ASI Loader.
- OpenIV to install the modified game files.

Make sure Script Hook V and the ASI Loader are installed and working before
installing GTa4StyleRadar.

INSTALLATION
------------
STEP 1 — INSTALL THE ASI MOD
1. Open the downloaded ZIP archive.
2. Copy GTa4StyleRadar.asi and GTa4StyleRadar.ini into your GTA V Legacy main
   game folder — the folder containing GTA5.exe.
3. Copy the entire radardisc folder into the same game folder.

STEP 2 — CHOOSE YOUR RADAR BACKING
Two versions of radarringback.png are included. Both are fully supported.
- Option 1 (default): radardisc/radarringback.png
- Option 2: radardisc/alternatives/radarringback_option_2.png

Option 1 is active by default. To use option 2:
1. Open radardisc/alternatives.
2. Copy radarringback_option_2.png into the main radardisc folder.
3. Rename the copied file to radarringback.png and replace the existing file.

Keep a backup of the original radarringback.png if you want to switch back.
The game uses the file named radarringback.png; do not rename radardisc.png.

STEP 3 — INSTALL THE MODIFIED MINIMAP INTERFACE
This step requires OpenIV.
1. Open OpenIV and select GTA V for Windows.
2. Open the archive at the location matching your installation:

   Using the mods folder:
   mods/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf

   Using game-root files directly:
   game-root/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf

3. Find the existing minimap.gfx inside the archive.
4. Back up the original file.
5. Replace it with game-assets/scaleform_minimap/minimap.gfx.

STEP 4 — INSTALL THE RADAR MASKS
This step also requires OpenIV.
1. Open graphics.ytd at the location matching your installation:

   With the mods folder:
   X:\GTA 5\mods\update\update.rpf\x64\textures\graphics.ytd

   Without the mods folder:
   X:\GTA 5\update\update.rpf\x64\textures\graphics.ytd

   Replace X:\GTA 5 with your actual GTA V installation folder.

2. Back up the original graphics.ytd.
3. Find the existing radarmasksm and radarmasklg texture entries.
4. Replace them with the matching PNG files from game-assets/graphics_ytd.
5. Save your changes.

IMPORTANT: Replace only the two named mask textures. Do not replace the entire
graphics.ytd dictionary. Keep backups of the original game files.

FIRST LAUNCH
------------
Start GTA V Legacy normally.

The circular radar and radial indicators should appear during gameplay.

Known startup issue: the minimap and its blips may not be visible immediately
after starting the game. If this happens:
1. Open the Pause Menu.
2. Open the Map.
3. Return to gameplay.

The minimap and blips should become visible after returning to the game.

KNOWN ISSUES
------------
- The minimap and its blips may not appear immediately after starting the game.
  Open the Pause Menu, enter the Map and return to gameplay to make them appear.
- Blips are not yet correctly positioned and rotated for the circular radar.
- Blips are not yet properly clipped to the circular radar area.
- The standard GTA IV radardisc.png works. The alternative radardisc.png from
  GTA IV: The Lost and Damned does not currently display.
- Neither supplied radar mask currently works correctly with the Lost and
  Damned radar disc.
- Some radar and HUD rendering behavior is still experimental and requires
  further testing.

UNINSTALLING
------------
1. Remove GTa4StyleRadar.asi and GTa4StyleRadar.ini from the GTA V game folder.
2. Remove the radardisc folder installed with this mod.
3. Using OpenIV, restore your original minimap.gfx and graphics.ytd backups.

DISCLAIMER
----------
This is an early experimental build, provided for testing.
