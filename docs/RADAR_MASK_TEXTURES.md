# User-provided circular radar mask references

## Reference inputs

The user identified these mask textures as the starting point for the gameplay radar:

- `radarmasksm.png` — small gameplay HUD radar.
- `radarmasklg.png` — expanded gameplay HUD radar.

The previously identified archive location is:

`update/update.rpf/x64/textures/graphics.ytd`

The user identified these as the small and expanded radar mask resources and supplied colour-inverted previews to make the mask regions easier to see. The original background is black; the white background in the previews is only the result of colour inversion. The previews do not establish the exact mask silhouette, pixel values, alpha channel, or sampling semantics.

**Preview colour clarification:** The user inverted the colours in the preview images solely to make the mask regions easier to see. The white background visible in those previews is not the original texture background; the original background is black. Do not infer the original texture's alpha or sampling semantics from the colour-inverted previews.

**Do not describe these files as verified, unmodified Rockstar originals.** Their exact binary contents, provenance, pixel format and alpha-channel semantics have not been independently inspected in this development environment. The project must use the exact user-provided/target-build files as read-only reference inputs and verify the corresponding installed assets before making build-specific claims.

## Separate responsibilities

1. The mask textures describe the intended circular map region and are the starting reference for the mask work.
2. The game's own radar mechanisms must continue to produce and update map imagery, projection, rotation, zoom and contextual behavior.
3. The correct game rendering stage must apply the mask to the intended gameplay map content. A black texture or a circular-looking image alone does not prove that the engine applies it at the right stage.
4. Blips, edge indicators, area/radius markers and GPS geometry may follow separate submission paths. Their clipping must be verified independently; do not assume the map texture mask clips every element.
5. `radardisc.png` is a separate ASI-owned visual ring overlay. It must not be used as a substitute for the map mask or for the game's own clipping behavior.

## Runtime and asset safety

- The ASI must not patch, rewrite, or replace `graphics.ytd` at runtime.
- The user has explicitly allowed a manually prepared `graphics.ytd` containing adjusted `radarmasksm` and `radarmasklg` entries if that proves necessary to achieve the correct circular gameplay radar. This is an allowed installation dependency, not an instruction to modify the archive speculatively or to make the change before the rendering path is understood.
- Any manual archive change must be limited to the two gameplay-HUD mask entries. The pause-menu resources `pausemap` and `pausemap_mask`, and every unrelated texture, must remain unchanged.
- Do not redistribute a modified Rockstar archive. Keep the original archive recoverable and document the exact two-entry replacement and restoration procedure if this route is ultimately selected.
- Do not cover a rectangular radar with a black overlay as a substitute for correct engine-level masking.
- Preserve the original gameplay radar update paths and apply only a verified, gameplay-only mask behavior.
- Keep the pause-menu map and its mask completely untouched.

## Build-specific research rule

The mask names and their behavior must be checked against each target GTA V Legacy build. A filename or a circular-looking reference image does not establish how a particular build loads, samples or applies the texture. Inspect the target build read-only and record the exact asset identity before approving any runtime interaction. Do not infer standalone behavior from Enhanced or FiveM/Cfx-only implementations.

## Verification requirements

The eventual implementation must be validated with the target build's own mask resources and original radar mechanisms:

- small and expanded gameplay radar;
- map rotation, zoom, GPS route and blips near the perimeter;
- player/heading indicators, labels, off-screen indicators and area/radius markers;
- interiors and floor plans;
- safe-zone and widescreen aspect ratios;
- vehicles, aircraft and swimming;
- radar restart and pause/menu transitions.

The pause-menu map remains completely out of scope and must not be modified.
