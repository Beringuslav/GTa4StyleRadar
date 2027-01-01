# GTa4StyleRadar

A GTA V Legacy PC mod project to develop a circular radar/minimap inspired by the early visual direction of GTA V and the presentation of GTA IV, while preserving the original game's radar behavior and leaving every other HUD element untouched.

## Inspiration

GTa4StyleRadar is inspired by the circular radar concept seen during GTA V's early-to-mid development period (approximately 2008–2012). The project revisits that early visual direction as a fan-made HUD modification; it is not intended to reproduce or claim access to Rockstar's original development assets or implementation. See the [early-development footage](https://www.youtube.com/watch?v=E5tZ2jAZmQ4) and the [community discussion and reference](https://www.reddit.com/r/GTA6unmoderated/comments/1vtfxai/this_is_how_gta_v_looked_in_beta_stage_around/).

## Goal

The circular perimeter is intended to contain three equally sized 120-degree live status segments:

- Health — occupies the right sector and uses the current colour of the original in-game health indicator, including its low-health warning colour.
- Armor — occupies the bottom sector and uses the original in-game armor indicator colour.
- Special ability — occupies the left sector on the surface.
- Air/oxygen — replaces special ability in that same left sector underwater; it never becomes a fourth segment.

The intended meters use live game values and the original HUD palette. On land, the diagnostic sampler reads special ability through an experimental, read-only resolver for the game's internal meter structure. It selects between the single-slot pointer layout and the dual-slot accessor layout using unique executable signatures; missing or ambiguous matches fail closed. No game-version number is used as a compatibility gate. Underwater, the sampler estimates oxygen by normalizing `GET_PLAYER_UNDERWATER_TIME_REMAINING` against the first valid remaining-time sample of the current dive. This is not a verified maximum breath capacity or exact target-HUD percentage. The intended warning colour follows the original threshold (red below 33%, light blue at or above 33%), but the current fail-closed build does not render that warning or any meter. The signature-selected ability reader, dive-baseline ratio and Present renderer are not yet verified in game. The radar must retain the game's original map, blips, markers, GPS routes, rotation, zoom, perspective, interior floor plans, and vehicle/flight/swimming behavior.

**Strict scope:** modify only the gameplay HUD radar/minimap. Maps shown inside the pause menu (including the map tab beside graphics settings and other pause-menu sections) are explicitly out of scope and must remain untouched. See [HUD_RADAR_SCOPE.md](docs/HUD_RADAR_SCOPE.md).

## Status

The x64 ASI records the main executable's PE identity, available runtime capabilities, and the two ASI-relative artwork assets (`radardisc/radardisc.png` and `radardisc/radarringback.png`) in `GTa4StyleRadar.log`. Version numbers are diagnostic metadata, not an allowlist: the runtime attempts to resolve the required Script Hook V exports and register its script thread when the module and APIs are available. Script registration and Present-callback registration are deferred outside `DllMain`. Missing modules, exports, or runtime capabilities are reported rather than rejected solely by version number.

The Script Hook V script thread samples health, armour, underwater context, HUD palette colours and (on land) the primary special-ability meter through a guarded, signature-selected read-only structure reader. Underwater remaining time is normalized against the first valid sample of that dive; this remains a diagnostic estimate, not a verified target-HUD percentage. The D3D11 Present ring renderer and selective minimap Scaleform visibility-method path are enabled as experimental runtime candidates, but their visible in-game behavior and active game-owned movie identity are not yet verified. Independently, the manually installed modified `assets/minimap.gfx` hides the original lower horizontal HUD bars; that is a required game-asset preparation step, not an ASI runtime patch. The ASI does not need to hide those bars a second time. No map, blip, label or GPS clipping is implemented; the two gameplay mask textures described below do not by themselves prove or provide clipping of those elements.

The repository also contains pure C++ ring and circular-clipping geometry, PE identity parsing, a bounded pattern-scanning helper, a pause-map-safe policy model, D3D11 context-state preservation, pixel-readback and renderer test support, plus a read-only inspector for ActionScript exported from the target game's own `minimap.gfx`. These components and tests do not establish that the game's map renderer has been hooked.

**Not implemented or not verified yet:** clipping original map imagery, blips, labels, off-screen indicators, area/radius markers and GPS; handling the expanded gameplay radar; moving the complete gameplay radar; visually validating the original meter artwork and replacement; validating the ability structure reader across supported builds; and proving active game-owned Scaleform movie identity. The modified gameplay `minimap.gfx`, installed manually as described below, is responsible for hiding the original lower horizontal HUD bars. Do not rely on a second ASI visibility mechanism to achieve that result. The special-ability value comes from the guarded read-only structure resolver; underwater oxygen uses a per-dive remaining-time estimate that still needs comparison with the target Scaleform value. No `Position` setting is exposed; whole-radar top/bottom positioning is deliberately deferred until the end. Pause-map isolation remains unverified in game.

The ASI must not patch or replace Scaleform movies or game texture dictionaries at runtime. The release package includes the modified gameplay `minimap.gfx`, `radarmasksm.png`, `radarmasklg.png`, and a separate installation guide under `game-assets/`. These are required manual game-asset preparation files; the ASI does not install them automatically. Do not modify or replace `minimap_main_map.gfx` or pause-menu map assets.

## Required manual game-asset preparation before runtime testing

Complete **both** operations below before any in-game runtime test. The release package contains these files in `game-assets/` together with a copy of this installation guide (`game-assets/README.txt`). They prepare the gameplay HUD assets; the ASI does not perform either archive edit automatically or patch game archives at runtime. Keep backups of the original archives/files. Prefer the `mods` copies so the original game archives remain unchanged. Do not redistribute modified Rockstar archives.

### 1. Install the modified gameplay minimap Scaleform

The repository provides the modified gameplay Scaleform file at [`assets/minimap.gfx`](assets/minimap.gfx). It hides the original lower horizontal HUD bars. This is the intended and required way to remove those bars; do not add a second ASI mechanism to hide the same artwork. The file must be installed manually; the ASI does not patch or replace Scaleform movies at runtime.

With OpenIV and Edit Mode enabled, open `scaleform_minimap.rpf` and replace the existing `minimap.gfx` **inside** the archive. Use the path matching your installation:

**Using a `mods` folder:**

```text
mods/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf
```

**Using `game-root` files directly:**

```text
game-root/update/update.rpf/x64/patch/data/cdimages/scaleform_minimap.rpf
```

Do not place `minimap.gfx` beside the archive or in an extra folder inside it. Back up the original archive or file. These are alternative locations; use only the one matching your installation.

### 2. Replace the two gameplay radar masks in `graphics.ytd`

Both gameplay mask replacements are required: `radarmasksm` is used by the small gameplay radar and `radarmasklg` by the expanded gameplay radar. Replace only these two entries, using the matching images:

- `radarmasksm` ← `assets/radarmasksm.png` (small gameplay radar).
- `radarmasklg` ← `assets/radarmasklg.png` (expanded gameplay radar).

Use the archive location matching your installation:

**With a mods folder (recommended):**

```text
X:\GTA 5\mods\update\update.rpf\x64\textures\graphics.ytd
```

**Directly in the game archives (without a mods folder):**

```text
X:\GTA 5\update\update.rpf\x64\textures\graphics.ytd
```

Here, `X:\GTA 5` is an example path. Back up the archive; prefer editing the `mods` copy. Do not replace the entire `graphics.ytd`; change only the two named entries and preserve every other texture. The PNGs are individual texture inputs, not a complete archive. The ASI does not perform these replacements.

Do not modify `minimap_main_map.gfx`, `pausemap`, `pausemap_mask`, or any pause-menu map asset. These two masks are required gameplay preparation, but do not by themselves implement runtime clipping of map imagery, blips or GPS. Do not redistribute a modified Rockstar archive.

## Original GTA V blip atlases

The repository tracks three original GTA V DDS blip sheets in `assets/gta5_blips/` for research/reference only. They are **not** copied into the release package and are not runtime dependencies. The modified `minimap.gfx` preserves the game's ordered `Blips` symbol list and external atlas references; the design is to let the original game/Scaleform path resolve the user's installed `minimap.ytd`, not to load frozen DDS copies into the ASI. Direct runtime access to atlas memory is not part of the current design.

All three sheets are in scope, including artwork associated with GTA Online. Some mods port Online content into Story Mode / Single Player and continue to reference those original Online blips there. GTa4StyleRadar must not filter atlas entries by game mode or assume that Online-origin sprites are unavailable in Single Player.

**Current progress:** the collector now enumerates active handles through both game-provided iterator buckets, `GET_STANDARD_BLIP_ENUM_ID` and `GET_WAYPOINT_BLIP_ENUM_ID`, and validates the combined result against `GET_NUMBER_OF_ACTIVE_BLIPS`. If the bucket result is incomplete, it falls back to sweeping the ordered sprite IDs from the live minimap movie's `Blips` array. The snapshot records sprite ID, both colour values, alpha, rotation, display/type, world position, flashing, minimap visibility, short-range state and GPS-route association. Sprite IDs outside the current movie catalog are retained and reported instead of silently discarded.

**Important limitation:** the snapshot is diagnostic; the ASI does not draw duplicate blip icons or load static DDS atlases. The modified `minimap.gfx` contains the ordered `Blips` symbol list and original `blipContainer` / `blipLayer` clips, while Script Hook V exposes the live native blip handles and their state. The exact division of final icon drawing between the native radar path and Scaleform is not fully established, so GTa4StyleRadar preserves both instead of introducing a second renderer. The movie also retains its original mask references, but the mask object's source, geometry and runtime coverage of every blip/label/GPS element remain unverified. Native scale and priority readback, label text, custom texture-dictionary resolution, off-screen marker behavior, and visual compatibility with Custom Blips remain unverified.

## Inspect a target minimap Scaleform

The repository includes a read-only inspector for ActionScript exported from the target game's `minimap.gfx`. Those ActionScript exports are research inputs, separate from the manually installable modified gameplay movie at [`assets/minimap.gfx`](assets/minimap.gfx). The inspector does not edit or generate that GFX and does not prove runtime compatibility.

1. Export `minimap.gfx` from the exact GTA V Legacy build with OpenIV or CodeWalker.
2. Open that file in JPEXS Free Flash Decompiler and export the ActionScript for `com.rockstargames.gtav.minimap.MINIMAP`.
3. Run:

```powershell
python tools/inspect_minimap_scaleform.py path\\to\\MINIMAP.as
```

The report lists actual method signatures, original meter visibility controls, setup visibility assignments, and explicit `attachMovie()` targets (including the target object, symbol, instance name and depth). It reports the direct `CONTENT.setMask(TIMELINE.mapMask)` assignment separately and does not infer that other clips are descendants of `CONTENT`. It also reports operations in `healthType == 3` (including `GOLF` attachment, status-container removal and visibility), normal/expanded status layouts, satnav and air-meter features. It does not inspect the `GOLF` symbol artwork, edit the GFX, or prove runtime compatibility. Never use a public extracted sample in place of the installed game's own file.


## External radar ring alpha-mask texture

The ring alpha-mask texture is expected beside the ASI:

```text
GTA V/
├── GTa4StyleRadar.asi
└── radardisc/
    ├── radardisc.png
    └── radarringback.png
```

`radardisc.png` is the front ring artwork and the source stencil for the three meter sectors. `radarringback.png` is the separate semi-transparent backing layer drawn beneath it. Both files are loaded relative to the ASI module path from the `radardisc` subfolder and retain their authored RGBA values. The front texture's alpha and white RGB ring control the meter/trough stencil; the backing image is artwork only. The build now copies both files beside the ASI and includes them in the CI artifact. If the front asset is missing or invalid, the ring renderer fails closed. These artwork files do not replace the user-identified `radarmasksm` / `radarmasklg` entries in `graphics.ytd`, and do not themselves clip the original game's map, blips or GPS. The live gameplay mask integration remains unverified; do not use a black overlay to hide rectangular radar remnants.

## Development artifact (not game-test-ready)

GitHub Actions publishes a `GTa4StyleRadar-x64` CI artifact containing the ASI, default INI, ring artwork, and the `game-assets/` folder with the modified minimap GFX, both gameplay masks, and their installation guide. It is not an acceptance build and must not be treated as ready for in-game testing or installation. The gameplay overlay is intentionally fail-closed, the original radar and meters are untouched, and circular clipping of the original map/blips/GPS is not implemented. Do not ask for or perform an in-game acceptance test until those integration and visual-validation gates are complete.

The build generates `GTa4StyleRadar.ini` from the tracked default template. The active development option is `[Radar] EnableWaveEffect=1`; set it to `0` for a static fill when renderer work is being tested later. The alpha-mask is independent of this setting. A whole-radar `Position` option is not exposed yet because moving the complete radar has not been implemented.

## Build

The native ASI is built with CMake and Visual Studio (MSVC), targeting Windows x64. See docs/SDK_RESEARCH.md, docs/RADAR_RENDERING_MODEL.md and docs/ARCHITECTURE.md.

## Scope and compatibility

- Target: GTA V Legacy for PC, with multi-build support as the compatibility goal.
- GTA V Enhanced is not currently a target.
- Intended compatibility target: supported GTA V Legacy builds.
- Compatibility is not yet verified for any gameplay hook or across all Legacy builds. Executable-specific hooks require independently validated compatibility profiles; unknown or unverified builds remain fail-safe with those hooks disabled. See [BUILD_COMPATIBILITY.md](docs/BUILD_COMPATIBILITY.md).
- Script Hook V version numbers are not used as an allowlist or compatibility gate. The project attempts the runtime probe whenever the required module and API exports are available; actual compatibility is determined by runtime capability and behavior, not by version labels. Script Hook V is not assumed to expose the internal radar renderer.
- FiveM/Cfx-only APIs are research references, not project dependencies unless independently verified for single-player ASI use.
- Fan-made early-development recreations are visual references only, not official Rockstar assets or proof of the original implementation.

## License

Do whatever you want with it. You can mention me, but you don't have to.

## Screenshot
<img width="1920" height="1080" alt="1" src="https://github.com/user-attachments/assets/c2a48868-fcd1-4393-891e-e173feef5c64" />
<img width="1920" height="1080" alt="2" src="https://github.com/user-attachments/assets/7a42ae63-c463-49a9-9e2e-a427d879c8cf" />
<img width="1920" height="1080" alt="3" src="https://github.com/user-attachments/assets/32e2ec46-cbf9-4b44-b9e5-5ba9dea58dc4" />
<img width="1920" height="1080" alt="4" src="https://github.com/user-attachments/assets/ba9eb354-2ec9-44f9-97ae-40be56540894" />
