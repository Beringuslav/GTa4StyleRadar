# Script Hook V presentation and texture overlay research

> **Architecture boundary:** The D3D11/WARP ring renderer described below is a test-only experiment for validating geometry, shader output, and pixel readback. It is not the project's selected in-game meter renderer. GTa4StyleRadar's primary design requirement is to preserve GTA V's original health, armor, special-ability, and oxygen meter mechanisms wherever possible, including the game's live value flow and state/transition behavior. Investigate adapting the original minimap/HUD meter presentation first. A custom arc renderer is only a fallback for presentation details that cannot be achieved through a verified original mechanism; it must not silently replace the original meter system.

Status: the source now contains an **experimental optional D3D11 Present callback and ASI-owned ring renderer**. When the optional Script Hook V Present callback exports are available, the runtime registers the callback; the Script Hook V script thread samples health, armor, underwater air and HUD palette colours, then publishes a snapshot for the callback. The callback attempts to draw the ring only when the runtime's current gameplay-radar checks pass and the external alpha-mask texture is loaded. This path is implemented in source and covered by build/tests, but it has **not been validated in game**. Callback availability, ordering relative to the complete HUD, gameplay-only timing, actual placement, alpha appearance, resize/device-reset behavior and pause-map exclusion remain unverified. It does not clip the original map, blips, off-screen indicators or GPS, and it does not suppress the original Scaleform meter artwork. The special-ability percentage remains unresolved. The custom arc renderer is an experimental fallback, not the selected production meter architecture; adapting the original Scaleform meter mechanisms remains the priority.

## 1. Script Hook V SDK rendering APIs

A publicly reproduced Script Hook V SDK header (bearing Alexander Blade's original SDK copyright notice) documents these interfaces:

- `createTexture(const char* texFileName)` loads a PNG texture and returns an internal texture ID. The SDK comment recommends a full path. Texture deletion is automatic when the game reloads scripts.
- `drawTexture(...)` draws/updates a texture instance. Its arguments include instance index, global draw level, lifetime in milliseconds, normalized screen-space size and position, texture-space center, rotation, aspect-ratio correction, and RGBA tint.
- Each texture supports up to 64 simultaneous instances. The corresponding draw call must be repeated often enough to keep the instance visible; the header says its parameters are updated each time the script calls `drawTexture`.
- Both texture functions are documented as callable only from the same thread used for Script Hook V native calls.

This is a supported candidate for drawing the ASI-owned `radardisc/radardisc.png` and possibly other pre-rendered texture elements. It avoids introducing a separate hand-written DXGI detour for simple textured artwork.

**Important distinction:** `drawTexture` is not a map renderer, clipping API, or primitive/arc drawing API. It cannot retroactively clip the game's map tiles, blips, off-screen indicators, or GPS route. The three dynamic 120-degree meter fills still need a suitable renderer/input path; the existing `RingRenderPlan` only describes their geometry.

The SDK header also documents a separate `PresentCallback` API:

- `typedef void(*PresentCallback)(void*)`
- `presentCallbackRegister(PresentCallback)`
- `presentCallbackUnregister(PresentCallback)`

The header comments identify the callback as an `IDXGISwapChain::Present` callback, called immediately before the actual `Present` method. Render-test calls do not trigger it. The opaque callback parameter is shown in the header's example signature as an `IDXGISwapChain*`. The header explicitly warns that native calls must not be made inside the callback. Registration is documented for DLL attach and unregistration for DLL detach.

This callback is a candidate for custom Direct3D drawing only after the actual callback parameter, game device/context, thread, and graphics-state lifecycle have been verified. It is not required merely to call `drawTexture`, and the project must not register it until the Script Hook V runtime dependency and lifecycle are integrated safely.

Source evidence:
- Public Script Hook V SDK header reproduction, including original SDK copyright and API comments: https://github.com/DevBlocky/ScriptHookV_Template/blob/master/inc/main.h
- Matching public SDK declarations: https://github.com/Give-Two/ScriptHookV/blob/master/SDK/inc/main.h
- Official Script Hook V product page and developer SDK link: https://www.dev-c.com/gtav/scripthookv/

The public header copies are supporting evidence for the SDK contract, not a substitute for checking the exact SDK/runtime version installed with the target game. Do not copy third-party mod implementation code into this project.

## 2. Threading and lifecycle rules

The public SDK header establishes the following separation:

| Operation | Documented execution context | Project rule |
|---|---|---|
| `createTexture` | Same thread as native calls | Load the external ring texture from the registered script thread, not from DllMain or Present |
| `drawTexture` | Same thread as native calls | Update texture instances from the registered script thread |
| Native calls | Script Hook V script/native context | Never call from the Present callback |
| Present callback | Immediately before swap-chain Present | Use only for graphics work that has been independently validated |
| Callback registration | DLL attach | Register only after the runtime dependency/lifecycle is explicitly integrated |
| Callback unregistration | DLL detach | Unregister before plugin teardown |

The existing project starts a read-only worker from DllMain. That worker is not the Script Hook V script thread and must not call `createTexture`, `drawTexture`, or game natives. The current bootstrap remains inert until the Script Hook V SDK interface is added and validated.

Any state needed by a Present callback must be sampled on the script thread and transferred through a small, race-safe snapshot. The callback must not invoke natives or wait for the script thread.

## 3. What the SDK overlay APIs can and cannot do

| Task | SDK path | Status |
|---|---|---|
| Draw ASI-owned `radardisc.png` | `createTexture` + repeated `drawTexture` calls | Documented candidate; not implemented |
| Draw a static pre-rendered segment texture | `drawTexture` with RGBA tint | Documented candidate; variable fill semantics and asset strategy still unresolved |
| Draw arbitrary dynamic ring geometry | Custom graphics work from Present callback, or another verified renderer | Possible in principle; not yet implemented or validated |
| Clip original map tiles to a circle | Not provided by these APIs | Unsolved |
| Clip original blips/off-screen markers | Not provided by these APIs | Unsolved |
| Clip original GPS route | Not provided by these APIs | Unsolved |
| Hide only original health/armor/ability art | Not provided by these APIs | Unsolved |

A late presentation overlay cannot change pixels or geometry already submitted by the original radar renderer. Never cover the square radar corners with an opaque patch as a substitute for correct circular clipping.

## 4. Gameplay-only visibility gate

The SDK does not provide a semantic "gameplay radar is visible" callback. A script can query public natives such as `IS_MINIMAP_RENDERING`, `IS_RADAR_HIDDEN`, and `IS_PAUSE_MENU_ACTIVE`, but these do not yet form a complete classifier for small radar, expanded gameplay radar, pause-map page, custom maps, interiors, loading screens, and other frontend states.

The conservative policy is:

- Do not draw the ring when the pause menu is active.
- Do not draw when the minimap is not rendering or the radar is hidden.
- Do not assume these checks alone distinguish every frontend/custom-map state.
- Keep the overlay disabled for any state whose gameplay-only status is not established.
- The expanded gameplay radar remains a separate unresolved state because a read-only standalone big-map state query has not been verified.

The pause-menu map is explicitly out of scope and must remain unchanged.

## 5. Graphics callback constraints

Microsoft defines `IDXGISwapChain::Present` as presentation of a rendered image. It is a frame-level boundary, not a radar-specific event. The Script Hook V SDK callback occurs before the actual Present call, but that timing alone does not establish whether the game has completed every HUD layer for every target build.

If custom Direct3D work is eventually required, validate:
- the actual swap-chain/device/context supplied by the callback;
- callback order relative to the complete HUD;
- backbuffer format, dimensions, viewport and aspect ratio;
- graphics-state preservation;
- resize/fullscreen/device-reset and resource recreation;
- callback reentrancy, thread constraints and teardown;
- gameplay-only gating and pause-map exclusion.

Microsoft documents that `ResizeBuffers` changes the swap-chain backbuffer size/format/count and that device removal/reset must be handled. Any custom renderer must recreate resources safely.

References:
- DXGI Present: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-present
- DXGI ResizeBuffers: https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgiswapchain-resizebuffers
- Device lost handling: https://learn.microsoft.com/en-us/windows/uwp/gaming/handling-device-lost-scenarios

## 6. Next implementation research

1. Integrate the Script Hook V SDK dependency without vendoring proprietary runtime binaries or copying unrelated mod code.
2. Confirm the exact runtime exports and supported Legacy build compatibility.
3. Build a script-thread-only, read-only state sampler; do not activate any overlay until its visibility policy is safe.
4. Add a non-invasive texture API adapter for `createTexture` / `drawTexture`, initially behind a disabled feature gate.
5. Separately solve original map/blip/GPS clipping and original meter-art suppression. Neither may be approximated by a late overlay.

No game-specific address, signature, offset, or internal renderer symbol is proposed here.


## D3D11 cropped pixel-readback component

A reusable `D3D11PixelReadback` component is now part of the project. It accepts a caller-supplied D3D11 source texture and crop box, queues the crop into a three-slot staging-texture ring, ends a `D3D11_QUERY_EVENT` after each copy, and polls it with `GetData(D3D11_ASYNC_GETDATA_DONOTFLUSH)`. It maps only completed staging textures, copies rows into a caller-preallocated CPU buffer, and unmaps before returning. It handles single-sample sources directly and resolves multisampled sources to a single-sample intermediate texture before cropping.

Only 8-bit `R8G8B8A8` and `B8G8R8A8` UNORM/SRGB formats are accepted. The channel order is reported so the CPU sampler can normalize RGBA/BGRA consistently. Unsupported formats fail closed.

All methods must be called on the same render thread and immediate context. No native calls, file I/O, heap allocation, or waits occur inside this helper. The caller must handle unsupported formats, device changes, swap-chain resize, crop-coordinate selection, callback lifecycle, and gameplay-only gating.

The CPU sampler has unit tests for synthetic RGBA/BGRA images. A Windows CI test now creates a D3D11 WARP device and exercises a real single-sample texture crop, asynchronous staging readback, frame/dimension metadata, RGBA and BGRA channel-order reporting, and the hand-off from readback pixels to the CPU meter sampler. The test also creates a 4x multisampled RGBA8 render target, resolves it to a single-sample texture, and verifies the cropped pixel values. This validates the helper's resolve path on a software D3D11 device; it does not validate the game's swap chain, Present timing, resize/device-reset lifecycle, or actual HUD pixel coordinates. The component is not registered or enabled in the game yet.


Microsoft API contracts used by the WARP test:
- [ID3D11Device::CheckMultisampleQualityLevels](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11device-checkmultisamplequalitylevels) reports supported multisample quality levels for a format/sample-count pair.
- [ID3D11DeviceContext::ResolveSubresource](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-resolvesubresource) resolves a multisampled resource into a single-sample resource.


## D3D11.1 context-state preservation candidate

Microsoft documents `ID3D11Device1::CreateDeviceContextState` and `ID3D11DeviceContext1::SwapDeviceContextState` as a mechanism for saving and restoring Direct3D device-context state. The API documentation explicitly describes this as useful for plug-in architectures sharing a Direct3D device. A swap returns the previously active state object, which can later be swapped back to restore the caller's state.

GTa4StyleRadar now contains a small `D3D11ContextStateGuard` helper. It:
- requires both `ID3D11Device1` and `ID3D11DeviceContext1`;
- rejects deferred contexts because Microsoft documents `SwapDeviceContextState` as unsupported on them;
- creates a context-state object using the device's current feature level and the `ID3D11Device1` emulated interface;
- mirrors `D3D11_CREATE_DEVICE_SINGLETHREADED` with `D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED` when the supplied device was created as single-threaded;
- swaps to the private state before caller drawing and restores the previously active state afterward;
- fails initialization if the required D3D11.1 interfaces or state object cannot be obtained.

D3D11 WARP tests change rasterizer state, blend state and factors, render-target binding, viewport, scissor rectangle and primitive topology inside the guard, then verify that the prior values are restored. Additional tests confirm that deferred contexts are rejected and that the required single-threaded creation flag is mirrored on a single-threaded WARP device. This is software-device validation only. It does not prove that GTA V Legacy exposes D3D11.1 interfaces, identify the game's active swap chain, establish callback order, or validate rendering on the game's render thread.

Important constraints from Microsoft's contract:
- `SwapDeviceContextState` is not supported on deferred contexts.
- It is single-threaded with respect to immediate-context methods; the guard must be entered and exited on the owning render thread.
- It changes the active D3D device behavior according to the emulated interface. The helper uses the D3D11.1 interface and must not mix in D3D10 interfaces while active.
- It does not preserve state set through `ID3D11VideoContext` and does not affect asynchronous objects.
- If the required interfaces are unavailable, no overlay draw should proceed through this path; do not silently fall back to incomplete state capture.

This is a state-preservation building block, not a renderer or a game hook. It does not solve target backbuffer selection, overlay draw order, gameplay-only gating, resize/device-loss handling, radar clipping, or original meter suppression.

References:
- Microsoft `ID3D11DeviceContext1::SwapDeviceContextState`: https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11devicecontext1-swapdevicecontextstate
- Microsoft `ID3D11Device1::CreateDeviceContextState`: https://learn.microsoft.com/en-us/windows/win32/api/d3d11_1/nf-d3d11_1-id3d11device1-createdevicecontextstate


## WARP-only experimental D3D11 ring renderer

A test renderer converts the existing `RingRenderPlan` into coloured D3D11 triangle geometry and draws it into a caller-supplied render-target view. This exists solely to exercise geometry and pixel output in an isolated test target; it is not the intended production path for GTA V's status meters. It uses caller-supplied meter colours and outline colour; it contains no hardcoded game palette values. The health, armor and special-ability fill amounts come from the supplied plan, while the existing radial wave-fill geometry determines the animated terminal edge.

The renderer:
- accepts an existing immediate D3D11 device/context and a caller-selected render target;
- derives the active viewport before entering its private context state;
- generates meter-fill, separator and inner/outer contour triangles on the CPU;
- uses alpha blending and an off-screen/caller-provided render target;
- wraps pipeline changes in `D3D11ContextStateGuard` and restores the caller's context state;
- fails initialization if D3D11.1 state isolation or the shader compiler runtime is unavailable.

The HLSL shaders are compiled at renderer initialization by dynamically loading the Windows `d3dcompiler_47.dll`; this avoids making that DLL a static import required merely to load the ASI. If the compiler DLL or its compile entry point is unavailable, renderer initialization fails without enabling any game hook.

A WARP test renders a 128×128 ring target using synthetic colours and verifies actual readback pixels for:
- transparent center;
- a full health arc;
- a half-filled armor arc;
- an empty special-ability segment;
- the outer outline.

This validates the off-screen D3D11 draw path and state restoration on a software device. It does not identify or access GTA V's backbuffer, prove the correct in-game viewport/position, establish Present callback order, or provide gameplay-only gating. The renderer is not registered with the game and is not active in the ASI runtime.

The renderer draws only the ring presentation. It does not clip the game's original map, blips or GPS, suppress the original Scaleform meter art, sample live game values, or alter the pause-map presentation.


## WARP ring-fill triangulation regression

The initial WARP readback failure was not caused by the RGBA/BGRA readback path or by missing CPU vertex colours. Diagnostics confirmed that the renderer generated red health vertices and green armour vertices, and the readback target was DXGI_FORMAT_R8G8B8A8_UNORM. The earlier pixel-shader signature alignment was a valid interface cleanup, but it did not resolve the failing test.

The actual defect was in the animated annular-fill mesh. The wave-fill builder generated one quadrilateral for each radial strip across the entire meter sweep and split that quadrilateral along a single diagonal. A wide annular sector such as the full 120-degree health segment is concave in this representation; that diagonal crosses outside the intended fill area. A narrower 60-degree partial segment can still appear, which explains why the armour pixels were detected while the full health segment was almost entirely absent.

The geometry builder now subdivides each meter's nominal angular sweep into cells no wider than 45 degrees, in addition to the existing radial subdivisions. Each cell is convex before it is split into two triangles, preserving the animated terminal edge while covering the intended annular sector. The WARP regression test now verifies:
- a full 120-degree health segment in its supplied colour;
- a half-filled 60-degree armour segment in its supplied colour;
- an empty special-ability segment;
- a transparent ring centre; and
- the outer contour on a pixel located within the actual contour stroke.

The complete Windows x64 workflow passed after this correction: Release build, all nine unit tests, Scaleform inspector tests, and ASI artifact upload. The generated artifact is GTa4StyleRadar-x64.

This remains an off-screen WARP validation. It does not establish a GTA V backbuffer hook or in-game renderer integration.

## Shader-stage signature note

The pixel shader input now mirrors the vertex shader output order (SV_POSITION, then TEXCOORD0) and returns the interpolated colour. This keeps the adjacent shader-stage interface explicit and consistent with Microsoft's signature rules, but the WARP regression demonstrated that this change alone was not the cause or the fix for the missing health fill.

Reference: Microsoft, [Shader signatures](https://learn.microsoft.com/en-us/windows/desktop/direct3dhlsl/dx-graphics-hlsl-signatures).
