# Radar artwork and gameplay-mask assets

This directory contains two different groups of source images. Do not mix their installation paths.

## Disc artwork layers

- `radardisc.png` — front ring artwork. It does **not** contain the old white background/white field and must not be interpreted using a white-RGB threshold or white-pixel radius estimator.
- `radarringback.png` — filled, semi-transparent backing artwork, drawn beneath the front ring.

Both files are loaded by the ASI from the game-root `radardisc/` folder. The CMake Release build copies them into that folder beside `GTa4StyleRadar.asi`, and the CI artifact includes the same directory. Keep the two PNGs separate and preserve their original RGBA channels. Their artwork-compositing role does not establish either image as the meter-fill stencil; that clipping mechanism remains to be verified.

Expected installed layout:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    ├── radardisc.png
    └── radarringback.png
```

## Modified minimap Scaleform file

- `minimap.gfx` — the project's modified minimap Scaleform file.

To install it, use OpenIV with Edit Mode enabled and replace the existing `minimap.gfx` file **inside** the `scaleform_minimap.rpf` archive. Choose the path that matches your installation method:

**Using the OpenIV `mods` folder:**

```text
mods/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf
```

**Using the game's `game-root` files directly:**

```text
game-root/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf
```

Open the archive at the selected location and replace its existing `minimap.gfx` with the file from this `assets` directory. Do not place the GFX file beside the archive or create an extra folder inside it. Back up the original archive or original `minimap.gfx` before replacing it. The two paths are alternatives; use only the one matching your setup.

## Graphics YTD gameplay masks

- `radarmasksm.png` — reference image for the small gameplay radar mask (`radarmasksm` entry in `graphics.ytd`).
- `radarmasklg.png` — reference image for the expanded gameplay radar mask (`radarmasklg` entry in `graphics.ytd`).

in mods folder
```text
\mods\update\update.rpf\x64\textures
```
or in game-root
```text
update\update.rpf\x64\textures
```

These are separate from the disc artwork layers. They are source images for manually replacing only the matching entries in the user's `graphics.ytd`, if target-build research confirms that this is required. Do not replace the whole dictionary or modify pause-map entries. See the README's "Optional manual radar-mask preparation" section for the example archive paths and precautions.
