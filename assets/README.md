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

- `minimap.gfx` — the project's modified gameplay minimap Scaleform file. It hides the original lower horizontal HUD bars; installation is required, and this responsibility must not be duplicated by an ASI-side hide mechanism.

The Release package includes this file under `game-assets/scaleform_minimap/minimap.gfx`. During packaging, the build preserves the existing `GET_ASSET_ARRAY` method and adds `GET_ASSET_ARRAY_COUNT`, a read-only Scaleform method that returns the current `Blips.getListOfBlips()` array length. The runtime can discover the sprite-ID range from the installed movie instead of shipping a fixed sprite list. To install it, use OpenIV with Edit Mode enabled and replace the existing `minimap.gfx` file **inside** the `scaleform_minimap.rpf` archive. Choose the path that matches your installation method:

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

The Release package includes both images under `game-assets/graphics_ytd/`. Both matching entries must be replaced as part of the required manual gameplay-asset preparation before runtime testing. This is not optional. Only the two gameplay radar entries are in scope; preserve every other texture entry and leave all pause-map resources unchanged.

- `radarmasksm.png` — 512×256, 8-bit RGBA soft-edged circular mask for the small gameplay radar (`radarmasksm` entry in `graphics.ytd`).
- `radarmasklg.png` — 512×512, 8-bit RGBA soft-edged circular mask for the expanded gameplay radar (`radarmasklg` entry in `graphics.ytd`).

in mods folder
```text
\mods\update\update.rpf\x64\textures
```
or in game-root
```text
update\update.rpf\x64\textures
```

These are separate from the disc artwork layers. Manually replace only the matching `radarmasksm` and `radarmasklg` entries in `graphics.ytd` using these PNGs. Do not replace the whole dictionary or modify `pausemap`, `pausemap_mask`, `minimap_main_map.gfx`, or any other pause-map resource. See the README's required manual game-asset preparation section for the example archive paths and precautions.


## Release package contents

The Release artifact includes the three required manual game assets and a standalone installation guide:

```text
game-assets/
├── README.txt
├── scaleform_minimap/
│   └── minimap.gfx
└── graphics_ytd/
    ├── radarmasksm.png
    └── radarmasklg.png
```

The original GTA V blip DDS files under `assets/gta5_blips/` are reference material only and are not included in the release package.
