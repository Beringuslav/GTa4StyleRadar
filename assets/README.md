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

## Graphics YTD gameplay masks

- `radarmasksm.png` — reference image for the small gameplay radar mask (`radarmasksm` entry in `graphics.ytd`).
- `radarmasklg.png` — reference image for the expanded gameplay radar mask (`radarmasklg` entry in `graphics.ytd`).

These are separate from the disc artwork layers. They are source images for manually replacing only the matching entries in the user's `graphics.ytd`, if target-build research confirms that this is required. Do not replace the whole dictionary or modify pause-map entries. See the README's "Optional manual radar-mask preparation" section for the example archive paths and precautions.
