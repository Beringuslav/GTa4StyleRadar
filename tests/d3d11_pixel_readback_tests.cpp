#include "gt4sr/d3d11_pixel_readback.hpp"
#include "gt4sr/d3d11_context_state_guard.hpp"
#include "gt4sr/d3d11_ring_renderer.hpp"
#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/radar_texture_asset.hpp"
#include <d3d11_1.h>

#include <wrl/client.h>

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

namespace
{
    using Microsoft::WRL::ComPtr;
    using namespace gt4sr::radar;

    constexpr std::size_t kSourceWidth = 6;
    constexpr std::size_t kSourceHeight = 4;
    constexpr std::size_t kCropWidth = 4;
    constexpr std::size_t kCropHeight = 3;

    void SetPixel(std::array<std::uint8_t, kSourceWidth * kSourceHeight * 4>& pixels,
        std::size_t x, std::size_t y, Rgba8 color)
    {
        const std::size_t offset = (y * kSourceWidth + x) * 4;
        pixels[offset + 0] = color.r;
        pixels[offset + 1] = color.g;
        pixels[offset + 2] = color.b;
        pixels[offset + 3] = color.a;
    }

    bool WaitForReadback(D3D11PixelReadback& readback,
        ID3D11DeviceContext* context, std::uint8_t* destination,
        std::size_t destinationPitch, std::size_t destinationSize,
        D3D11ReadbackResult& result)
    {
        for (int attempt = 0; attempt < 1000; ++attempt)
        {
            if (readback.TryReadback(context, destination, destinationPitch,
                destinationSize, result))
            {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return false;
    }

    bool Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
        }
        return condition;
    }


    bool TestContextStateRestoration(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        D3D11ContextStateGuard guard;
        if (!Check(guard.Initialize(device, context),
            "WARP exposes D3D11.1 context-state support"))
        {
            return false;
        }

        D3D11_RASTERIZER_DESC rasterDesc{};
        rasterDesc.FillMode = D3D11_FILL_SOLID;
        rasterDesc.CullMode = D3D11_CULL_FRONT;
        rasterDesc.ScissorEnable = TRUE;
        rasterDesc.DepthClipEnable = TRUE;

        ComPtr<ID3D11RasterizerState> originalRaster;
        if (!Check(SUCCEEDED(device->CreateRasterizerState(
            &rasterDesc, originalRaster.GetAddressOf())),
            "WARP creates the original rasterizer state"))
        {
            return false;
        }

        D3D11_BLEND_DESC blendDesc{};
        D3D11_RENDER_TARGET_BLEND_DESC& blend = blendDesc.RenderTarget[0];
        blend.BlendEnable = TRUE;
        blend.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        blend.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOp = D3D11_BLEND_OP_ADD;
        blend.SrcBlendAlpha = D3D11_BLEND_ONE;
        blend.DestBlendAlpha = D3D11_BLEND_ZERO;
        blend.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        blend.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

        ComPtr<ID3D11BlendState> originalBlend;
        if (!Check(SUCCEEDED(device->CreateBlendState(
            &blendDesc, originalBlend.GetAddressOf())),
            "WARP creates the original blend state"))
        {
            return false;
        }

        D3D11_TEXTURE2D_DESC textureDesc{};
        textureDesc.Width = 8;
        textureDesc.Height = 8;
        textureDesc.MipLevels = 1;
        textureDesc.ArraySize = 1;
        textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        textureDesc.SampleDesc.Count = 1;
        textureDesc.Usage = D3D11_USAGE_DEFAULT;
        textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET;

        ComPtr<ID3D11Texture2D> targetTexture;
        if (!Check(SUCCEEDED(device->CreateTexture2D(
            &textureDesc, nullptr, targetTexture.GetAddressOf())),
            "WARP creates a context-state test target"))
        {
            return false;
        }

        ComPtr<ID3D11RenderTargetView> originalTarget;
        if (!Check(SUCCEEDED(device->CreateRenderTargetView(
            targetTexture.Get(), nullptr, originalTarget.GetAddressOf())),
            "WARP creates a context-state test RTV"))
        {
            return false;
        }

        const FLOAT originalBlendFactors[4]{ 0.1f, 0.2f, 0.3f, 0.4f };
        constexpr UINT originalSampleMask = 0x12345678;
        const D3D11_VIEWPORT originalViewport{ 3.0f, 5.0f, 17.0f, 19.0f, 0.1f, 0.9f };
        const D3D11_RECT originalScissor{ 1, 2, 13, 14 };

        context->RSSetState(originalRaster.Get());
        context->OMSetBlendState(originalBlend.Get(), originalBlendFactors,
            originalSampleMask);
        context->OMSetRenderTargets(1, originalTarget.GetAddressOf(), nullptr);
        context->RSSetViewports(1, &originalViewport);
        context->RSSetScissorRects(1, &originalScissor);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

        ComPtr<ID3D11RasterizerState> capturedRaster;
        context->RSGetState(capturedRaster.GetAddressOf());
        ComPtr<ID3D11BlendState> capturedBlend;
        FLOAT capturedBlendFactors[4]{};
        UINT capturedSampleMask = 0;
        context->OMGetBlendState(capturedBlend.GetAddressOf(),
            capturedBlendFactors, &capturedSampleMask);
        ComPtr<ID3D11RenderTargetView> capturedTarget;
        context->OMGetRenderTargets(1, capturedTarget.GetAddressOf(), nullptr);
        UINT viewportCount = 1;
        D3D11_VIEWPORT capturedViewport{};
        context->RSGetViewports(&viewportCount, &capturedViewport);
        UINT scissorCount = 1;
        D3D11_RECT capturedScissor{};
        context->RSGetScissorRects(&scissorCount, &capturedScissor);
        D3D11_PRIMITIVE_TOPOLOGY capturedTopology{};
        context->IAGetPrimitiveTopology(&capturedTopology);

        if (!Check(guard.Begin(), "context-state guard activates its private state") ||
            !Check(!guard.Begin(), "nested context-state guard activation is rejected"))
        {
            return false;
        }

        context->RSSetState(nullptr);
        const FLOAT alteredBlendFactors[4]{ 0.9f, 0.8f, 0.7f, 0.6f };
        context->OMSetBlendState(nullptr, alteredBlendFactors, 0xFFFFFFFF);
        context->OMSetRenderTargets(0, nullptr, nullptr);
        const D3D11_VIEWPORT alteredViewport{ 0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 1.0f };
        const D3D11_RECT alteredScissor{ 0, 0, 2, 2 };
        context->RSSetViewports(1, &alteredViewport);
        context->RSSetScissorRects(1, &alteredScissor);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

        if (!Check(guard.End(), "context-state guard restores the previous state"))
        {
            return false;
        }

        ComPtr<ID3D11RasterizerState> restoredRaster;
        context->RSGetState(restoredRaster.GetAddressOf());
        ComPtr<ID3D11BlendState> restoredBlend;
        FLOAT restoredBlendFactors[4]{};
        UINT restoredSampleMask = 0;
        context->OMGetBlendState(restoredBlend.GetAddressOf(),
            restoredBlendFactors, &restoredSampleMask);
        ComPtr<ID3D11RenderTargetView> restoredTarget;
        context->OMGetRenderTargets(1, restoredTarget.GetAddressOf(), nullptr);
        UINT restoredViewportCount = 1;
        D3D11_VIEWPORT restoredViewport{};
        context->RSGetViewports(&restoredViewportCount, &restoredViewport);
        UINT restoredScissorCount = 1;
        D3D11_RECT restoredScissor{};
        context->RSGetScissorRects(&restoredScissorCount, &restoredScissor);
        D3D11_PRIMITIVE_TOPOLOGY restoredTopology{};
        context->IAGetPrimitiveTopology(&restoredTopology);

        const bool viewportMatches =
            restoredViewportCount == viewportCount &&
            restoredViewport.TopLeftX == capturedViewport.TopLeftX &&
            restoredViewport.TopLeftY == capturedViewport.TopLeftY &&
            restoredViewport.Width == capturedViewport.Width &&
            restoredViewport.Height == capturedViewport.Height &&
            restoredViewport.MinDepth == capturedViewport.MinDepth &&
            restoredViewport.MaxDepth == capturedViewport.MaxDepth;
        const bool scissorMatches =
            restoredScissorCount == scissorCount &&
            restoredScissor.left == capturedScissor.left &&
            restoredScissor.top == capturedScissor.top &&
            restoredScissor.right == capturedScissor.right &&
            restoredScissor.bottom == capturedScissor.bottom;
        bool blendFactorsMatch = true;
        for (std::size_t i = 0; i < 4; ++i)
        {
            blendFactorsMatch = blendFactorsMatch &&
                restoredBlendFactors[i] == capturedBlendFactors[i];
        }

        const bool statesRestored =
            restoredRaster.Get() == capturedRaster.Get() &&
            restoredBlend.Get() == capturedBlend.Get() &&
            restoredTarget.Get() == capturedTarget.Get() &&
            restoredSampleMask == capturedSampleMask &&
            blendFactorsMatch &&
            viewportMatches &&
            scissorMatches &&
            restoredTopology == capturedTopology;

        context->ClearState();
        return Check(statesRestored,
            "rasterizer, blend, render target, viewport, scissor and topology are restored");
    }


    bool TestSingleThreadedContextStateGuard()
    {
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        D3D_FEATURE_LEVEL featureLevel{};
        const HRESULT result = D3D11CreateDevice(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            D3D11_CREATE_DEVICE_SINGLETHREADED,
            nullptr,
            0,
            D3D11_SDK_VERSION,
            device.GetAddressOf(),
            &featureLevel,
            context.GetAddressOf());
        if (!Check(SUCCEEDED(result) && device.Get() != nullptr &&
            context.Get() != nullptr,
            "WARP creates a single-threaded D3D11 device"))
        {
            return false;
        }

        D3D11ContextStateGuard guard;
        return Check(guard.Initialize(device.Get(), context.Get()),
            "context-state guard matches the device single-threaded creation flag") &&
            Check(guard.Begin(),
                "single-threaded context-state guard begins on its owner thread") &&
            Check(guard.End(),
                "single-threaded context-state guard restores on its owner thread");
    }

    bool TestDeferredContextRejected(ID3D11Device* device)
    {
        ComPtr<ID3D11DeviceContext> deferredContext;
        if (!Check(SUCCEEDED(device->CreateDeferredContext(
            0, deferredContext.GetAddressOf())),
            "WARP creates a deferred context for rejection testing"))
        {
            return false;
        }

        D3D11ContextStateGuard guard;
        return Check(!guard.Initialize(device, deferredContext.Get()),
            "context-state guard rejects deferred contexts");
    }


    bool TestD3D11RingRenderer(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        constexpr UINT targetWidth = 128;
        constexpr UINT targetHeight = 128;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = targetWidth;
        desc.Height = targetHeight;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET;

        ComPtr<ID3D11Texture2D> texture;
        if (!Check(SUCCEEDED(device->CreateTexture2D(
            &desc, nullptr, texture.GetAddressOf())),
            "WARP creates the ring renderer target texture"))
        {
            return false;
        }

        ComPtr<ID3D11RenderTargetView> target;
        if (!Check(SUCCEEDED(device->CreateRenderTargetView(
            texture.Get(), nullptr, target.GetAddressOf())),
            "WARP creates the ring renderer target view"))
        {
            return false;
        }

        const FLOAT clearColor[4]{ 0.0f, 0.0f, 0.0f, 0.0f };
        context->ClearRenderTargetView(target.Get(), clearColor);
        const D3D11_VIEWPORT viewport{
            0.0f, 0.0f, static_cast<float>(targetWidth),
            static_cast<float>(targetHeight), 0.0f, 1.0f
        };
        context->RSSetViewports(1, &viewport);

        RingBandGeometry band{};
        if (!Check(BuildRingBandGeometry(0.61, 0.61, band),
            "ring band geometry is prepared for the D3D11 renderer"))
        {
            return false;
        }

        RingRenderPlan plan{};
        const std::array<double, 3> meterValues{ 100.0, 50.0, 0.0 };
        const std::array<double, 3> meterMaxima{ 100.0, 100.0, 100.0 };
        if (!Check(BuildRingRenderPlan(
            band, meterValues, meterMaxima, 0.05, plan),
            "ring render plan is prepared for the D3D11 renderer"))
        {
            return false;
        }

        D3D11RingRenderStyle style{};
        style.meterColors = {
            Rgba8{ 220, 40, 30, 255 },
            Rgba8{ 20, 180, 60, 255 },
            Rgba8{ 30, 80, 220, 255 }
        };
        style.separatorColor = { 0, 0, 0, 255 };

        D3D11RingRenderSettings settings{};
        settings.centerX = 64.0;
        settings.centerY = 64.0;
        settings.pixelsPerUnit = 30.0;
        settings.discTextureRadius = 1.0;
        settings.elapsedSeconds = 0.25;
        settings.phaseOffset = 0.0;
        settings.subdivisionsAcrossBand = 64;
        settings.subdivisionsPerFullCircle = 128;

        gt4sr::assets::Rgba8Image ringArtwork{};
        ringArtwork.width = 16;
        ringArtwork.height = 16;
        ringArtwork.pixels.resize(16u * 16u * 4u, 0);
        for (std::size_t y = 0; y < 16; ++y)
        {
            for (std::size_t x = 0; x < 16; ++x)
            {
                const double dx = static_cast<double>(x) + 0.5 - 8.0;
                const double dy = static_cast<double>(y) + 0.5 - 8.0;
                const double radius = std::sqrt(dx * dx + dy * dy);
                const bool ringPixel = radius >= 6.5 && radius <= 8.0;
                const std::size_t offset = (y * 16 + x) * 4;
                ringArtwork.pixels[offset + 0] = 0;
                ringArtwork.pixels[offset + 1] = 0;
                ringArtwork.pixels[offset + 2] = 0;
                ringArtwork.pixels[offset + 3] = ringPixel ? 255 : 0;
            }
        }

        if (!Check(ringArtwork.HasUsableAlphaMask(),
            "canonical black ring artwork has a usable authored alpha silhouette"))
        {
            return false;
        }
        D3D11RingRenderer renderer;
        if (!Check(renderer.Initialize(device, context, ringArtwork),
            "D3D11 ring renderer initializes black ring artwork on transparency"))
        {
            return false;
        }
        if (!Check(renderer.Render(target.Get(), plan, style, settings),
            "D3D11 ring renderer draws the supplied ring plan"))
        {
            return false;
        }

        context->Flush();
        D3D11PixelReadback readback;
        const D3D11_BOX fullTarget{ 0, 0, 0, targetWidth, targetHeight, 1 };
        if (!Check(readback.Queue(device, context, texture.Get(), fullTarget, 99),
            "rendered ring target is queued for pixel verification"))
        {
            return false;
        }

        std::array<std::uint8_t, targetWidth * targetHeight * 4> pixels{};
        D3D11ReadbackResult result{};
        if (!Check(WaitForReadback(readback, context, pixels.data(),
            targetWidth * 4, pixels.size(), result),
            "rendered ring target is read back from WARP"))
        {
            return false;
        }

        const auto pixelAt = [&](std::size_t x, std::size_t y) -> const std::uint8_t*
        {
            return pixels.data() + y * result.rowPitchBytes + x * 4;
        };

        D3D11RingRenderStyle emptyStyle = style;
        emptyStyle.emptyMeterColors = {
            Rgba8{ 13, 47, 25, 255 },
            Rgba8{ 13, 47, 25, 255 },
            Rgba8{ 13, 47, 25, 255 }
        };
        RingRenderPlan emptyPlan{};
        if (!Check(BuildRingRenderPlan(
            band, std::array<double, 3>{ 0.0, 0.0, 0.0 },
            meterMaxima, 0.05, emptyPlan),
            "empty trough plan contains no active fill"))
        {
            return false;
        }
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(renderer.Render(target.Get(), emptyPlan, emptyStyle, settings),
            "renderer draws independent empty trough layers beneath empty meters"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback emptyReadback;
        if (!Check(emptyReadback.Queue(device, context, texture.Get(),
            fullTarget, 102),
            "empty trough target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> emptyPixels{};
        D3D11ReadbackResult emptyResult{};
        if (!Check(WaitForReadback(emptyReadback, context, emptyPixels.data(),
            targetWidth * 4, emptyPixels.size(), emptyResult),
            "empty trough target is read back from WARP"))
        {
            return false;
        }
        const auto emptyPixelAt = [&](std::size_t x, std::size_t y) -> const std::uint8_t*
        {
            return emptyPixels.data() + y * emptyResult.rowPitchBytes + x * 4;
        };
        const std::uint8_t* healthTrough = emptyPixelAt(80, 64);
        const std::uint8_t* armorTrough = emptyPixelAt(64, 80);
        const std::uint8_t* abilityTrough = emptyPixelAt(48, 64);
        if (!Check(healthTrough[0] == 13 && healthTrough[1] == 47 &&
            healthTrough[2] == 25 &&
            armorTrough[0] == 13 && armorTrough[1] == 47 &&
            armorTrough[2] == 25 &&
            abilityTrough[0] == 13 && abilityTrough[1] == 47 &&
            abilityTrough[2] == 25,
            "all three empty sectors use the requested dark-green trough colour"))
        {
            return false;
        }

        const std::uint8_t* discArtworkPixel = pixelAt(93, 64);
        // The texture supplies the perimeter. Sample the 12-o'clock divider
        // stroke inside the authored ring artwork, not an outer contour.
        const std::uint8_t* topDivider = pixelAt(64, 47);

        std::size_t healthPixels = 0;
        std::size_t armorPixels = 0;
        std::size_t abilityPixels = 0;
        for (std::size_t y = 0; y < targetHeight; ++y)
        {
            for (std::size_t x = 0; x < targetWidth; ++x)
            {
                const std::uint8_t* pixel = pixelAt(x, y);
                const double dx = static_cast<double>(x) + 0.5 - 64.0;
                const double dy = static_cast<double>(y) + 0.5 - 64.0;
                const double radius = std::sqrt(dx * dx + dy * dy);
                if (radius < 13.0 || radius > 17.5)
                {
                    continue;
                }

                double angle = std::atan2(dx, -dy) * 180.0 / 3.14159265358979323846;
                if (angle < 0.0)
                {
                    angle += 360.0;
                }

                if (pixel[0] > 200 && pixel[1] < 80 &&
                    pixel[2] < 80 && pixel[3] > 240 &&
                    angle > 5.0 && angle < 115.0)
                {
                    ++healthPixels;
                }
                if (pixel[1] > 150 && pixel[0] < 80 &&
                    pixel[2] < 100 && pixel[3] > 240 &&
                    angle > 125.0 && angle < 235.0)
                {
                    ++armorPixels;
                }
                if (pixel[2] > 150 && pixel[0] < 80 &&
                    pixel[1] < 120 && pixel[3] > 240 &&
                    angle > 245.0 && angle < 355.0)
                {
                    ++abilityPixels;
                }
            }
        }

        const bool discPreservesAuthoredRgb =
            discArtworkPixel[0] <= 1 &&
            discArtworkPixel[1] <= 1 &&
            discArtworkPixel[2] <= 1 &&
            discArtworkPixel[3] >= 170 && discArtworkPixel[3] <= 190;
        const bool healthRed = healthPixels > 100;
        const bool armorGreen = armorPixels > 40;
        const bool emptyAbilityTransparent = abilityPixels == 0;
        const bool separatorBlack = topDivider[0] < 10 &&
            topDivider[1] < 10 && topDivider[2] < 10 &&
            topDivider[3] > 240;

        const bool discCheck = Check(discPreservesAuthoredRgb,
            "ring renderer preserves authored artwork RGB with independent translucency");
        const bool healthCheck = Check(healthRed,
            "full health segment is rasterized with its supplied colour");
        const bool armorCheck = Check(armorGreen,
            "half armor segment is rasterized with its supplied colour");
        const bool abilityCheck = Check(emptyAbilityTransparent,
            "zero special-ability value leaves its segment empty");
        const bool separatorCheck = Check(separatorBlack,
            "the 120-degree sector divider is rasterized with the supplied separator colour");
        if (!discCheck || !healthCheck || !armorCheck ||
            !abilityCheck || !separatorCheck)
        {
            return false;
        }

        // Artwork colour never masks meter geometry. The black artwork remains valid
        // when its source alpha contains transparent and visible pixels.
        gt4sr::assets::Rgba8Image blackArtwork{};
        blackArtwork.width = 4;
        blackArtwork.height = 4;
        blackArtwork.pixels.resize(4u * 4u * 4u, 0);
        // Keep the artwork black, with one opaque corner pixel so the asset
        // has a non-empty alpha silhouette. The sampled meter interior stays
        // transparent, matching the real radardisc front layer's fill field.
        blackArtwork.pixels[(0u * 4u + 0u) * 4u + 3u] = 255;
        if (!Check(blackArtwork.HasUsableAlphaMask(),
            "authored alpha silhouette satisfies the runtime asset contract"))
        {
            return false;
        }

        RingRenderPlan blackArtworkPlan{};
        const std::array<double, 3> geometryValues{ 100.0, 0.0, 100.0 };
        if (!Check(BuildRingRenderPlan(
            band, geometryValues, meterMaxima, 0.05, blackArtworkPlan),
            "black artwork test plan is prepared"))
        {
            return false;
        }

        D3D11RingRenderer blackArtworkRenderer;
        if (!Check(blackArtworkRenderer.Initialize(
            device, context, blackArtwork),
            "D3D11 renderer initializes black artwork without RGB masking"))
        {
            return false;
        }
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(blackArtworkRenderer.Render(
            target.Get(), blackArtworkPlan, style, settings),
            "meter sectors render independently of artwork RGB values"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback blackArtworkReadback;
        if (!Check(blackArtworkReadback.Queue(
            device, context, texture.Get(), fullTarget, 104),
            "black artwork target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> blackArtworkPixels{};
        D3D11ReadbackResult blackArtworkResult{};
        if (!Check(WaitForReadback(blackArtworkReadback, context,
            blackArtworkPixels.data(), targetWidth * 4,
            blackArtworkPixels.size(), blackArtworkResult),
            "black artwork target is read back from WARP"))
        {
            return false;
        }
        const std::uint8_t* leftAbilityPixel =
            blackArtworkPixels.data() + 64 * blackArtworkResult.rowPitchBytes + 48 * 4;
        const std::uint8_t* rightHealthPixel =
            blackArtworkPixels.data() + 64 * blackArtworkResult.rowPitchBytes + 80 * 4;
        if (!Check(leftAbilityPixel[2] > 150 &&
            leftAbilityPixel[0] < 80 && leftAbilityPixel[1] < 120,
            "black artwork RGB does not block the ability fill through transparent front-art pixels") ||
            !Check(rightHealthPixel[0] > 150 &&
            rightHealthPixel[1] < 100 && rightHealthPixel[2] < 100,
            "black RGB artwork does not block the health fill through transparent front-art pixels"))
        {
            return false;
        }

        // Meter fill opacity is controlled by meter state and geometry,
        // never by the alpha channel of either artwork layer.
        gt4sr::assets::Rgba8Image translucentArtwork{};
        translucentArtwork.width = 16;
        translucentArtwork.height = 16;
        translucentArtwork.pixels.resize(16u * 16u * 4u, 0);
        // Keep a low-alpha authored outline at the outside of the disc while
        // leaving the meter field transparent, as in radardisc.png.
        for (std::size_t y = 0; y < 16; ++y)
        {
            for (std::size_t x = 0; x < 16; ++x)
            {
                const double dx = static_cast<double>(x) + 0.5 - 8.0;
                const double dy = static_cast<double>(y) + 0.5 - 8.0;
                const std::size_t offset = (y * 16 + x) * 4;
                translucentArtwork.pixels[offset + 0] = 255;
                translucentArtwork.pixels[offset + 1] = 255;
                translucentArtwork.pixels[offset + 2] = 255;
                const double radius = std::sqrt(dx * dx + dy * dy);
                translucentArtwork.pixels[offset + 3] =
                    radius >= 7.0 ? 35 : 0;
            }
        }
        D3D11RingRenderer translucentArtworkRenderer;
        if (!Check(translucentArtworkRenderer.Initialize(
            device, context, translucentArtwork),
            "D3D11 renderer initializes translucent front artwork for alpha-compositing checks"))
        {
            return false;
        }
        D3D11RingRenderStyle translucentMeterStyle = style;
        translucentMeterStyle.discTint.a = 0;
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(translucentArtworkRenderer.Render(
            target.Get(), plan, translucentMeterStyle, settings),
            "meter fills preserve the source artwork alpha without disc-layer overlap"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback translucentReadback;
        if (!Check(translucentReadback.Queue(
            device, context, texture.Get(), fullTarget, 103),
            "translucent-artwork ring target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> translucentPixels{};
        D3D11ReadbackResult translucentResult{};
        if (!Check(WaitForReadback(translucentReadback, context,
            translucentPixels.data(), targetWidth * 4,
            translucentPixels.size(), translucentResult),
            "translucent-artwork ring target is read back from WARP"))
        {
            return false;
        }
        const std::uint8_t* opaqueMeterPixel =
            translucentPixels.data() + 64 * translucentResult.rowPitchBytes + 80 * 4;
        if (!Check(opaqueMeterPixel[0] >= 215 && opaqueMeterPixel[0] <= 225 &&
            opaqueMeterPixel[1] >= 35 && opaqueMeterPixel[1] <= 45 &&
            opaqueMeterPixel[2] >= 25 && opaqueMeterPixel[2] <= 35 &&
            opaqueMeterPixel[3] >= 250,
            "meter fill uses its full colour and opacity independently of artwork alpha"))
        {
            return false;
        }

        D3D11RingRenderStyle threeSectorStyle = translucentMeterStyle;
        threeSectorStyle.meterColors = {
            Rgba8{ 220, 40, 30, 255 },
            Rgba8{ 20, 180, 60, 255 },
            Rgba8{ 30, 80, 220, 255 }
        };
        RingRenderPlan threeSectorPlan{};
        if (!Check(BuildRingRenderPlan(
            band, std::array<double, 3>{ 100.0, 100.0, 100.0 },
            meterMaxima, 0.05, threeSectorPlan),
            "low-alpha three-sector plan is prepared"))
        {
            return false;
        }
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(translucentArtworkRenderer.Render(
            target.Get(), threeSectorPlan, threeSectorStyle, settings),
            "all three status fills render independently of low-alpha front artwork"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback threeSectorReadback;
        if (!Check(threeSectorReadback.Queue(
            device, context, texture.Get(), fullTarget, 106),
            "low-alpha three-sector target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> threeSectorPixels{};
        D3D11ReadbackResult threeSectorResult{};
        if (!Check(WaitForReadback(threeSectorReadback, context,
            threeSectorPixels.data(), targetWidth * 4,
            threeSectorPixels.size(), threeSectorResult),
            "low-alpha three-sector target is read back from WARP"))
        {
            return false;
        }
        const auto threeSectorPixelAt = [&](std::size_t x, std::size_t y)
            -> const std::uint8_t*
        {
            return threeSectorPixels.data() +
                y * threeSectorResult.rowPitchBytes + x * 4;
        };
        const std::uint8_t* lowAlphaHealth = threeSectorPixelAt(80, 64);
        const std::uint8_t* lowAlphaArmor = threeSectorPixelAt(64, 80);
        const std::uint8_t* lowAlphaAbility = threeSectorPixelAt(48, 64);
        if (!Check(lowAlphaHealth[0] >= 215 && lowAlphaHealth[0] <= 225 &&
            lowAlphaHealth[1] >= 35 && lowAlphaHealth[1] <= 45 &&
            lowAlphaHealth[2] >= 25 && lowAlphaHealth[2] <= 35,
            "health-right fill opacity is independent of artwork alpha") ||
            !Check(lowAlphaArmor[1] >= 175 && lowAlphaArmor[1] <= 185 &&
            lowAlphaArmor[0] >= 15 && lowAlphaArmor[0] <= 25 &&
            lowAlphaArmor[2] >= 55 && lowAlphaArmor[2] <= 65,
            "armor-bottom fill opacity is independent of artwork alpha") ||
            !Check(lowAlphaAbility[2] >= 215 && lowAlphaAbility[2] <= 225 &&
            lowAlphaAbility[0] >= 25 && lowAlphaAbility[0] <= 35 &&
            lowAlphaAbility[1] >= 75 && lowAlphaAbility[1] <= 85,
            "ability-left fill opacity is independent of artwork alpha"))
        {
            return false;
        }

        // Preserve the front texture's authored RGB and alpha. The backing
        // is a separate RGBA layer drawn underneath when available.
        RingRenderPlan emptyDiscPlan{};
        if (!Check(BuildRingRenderPlan(
            band,
            std::array<double, 3>{ 0.0, 0.0, 0.0 },
            meterMaxima,
            0.05,
            emptyDiscPlan),
            "translucent authored-RGB disc plan contains no meter fill"))
        {
            return false;
        }
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(translucentArtworkRenderer.Render(
            target.Get(), emptyDiscPlan, style, settings),
            "translucent authored-RGB disc renders without meter overlays"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback preservedAlphaReadback;
        if (!Check(preservedAlphaReadback.Queue(
            device, context, texture.Get(), fullTarget, 101),
            "authored-alpha disc target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> preservedAlphaPixels{};
        D3D11ReadbackResult preservedAlphaResult{};
        if (!Check(WaitForReadback(preservedAlphaReadback, context,
            preservedAlphaPixels.data(), targetWidth * 4,
            preservedAlphaPixels.size(), preservedAlphaResult),
            "authored-alpha disc target is read back from WARP"))
        {
            return false;
        }
        // Sample inside the artwork but away from the three divider strokes,
        // which meet at the center and are intentionally opaque.
        const std::uint8_t* preservedAlphaPixel =
            preservedAlphaPixels.data() + 64 * preservedAlphaResult.rowPitchBytes + 93 * 4;
        if (!Check(preservedAlphaPixel[0] >= 24 && preservedAlphaPixel[0] <= 26 &&
            preservedAlphaPixel[1] >= 24 && preservedAlphaPixel[1] <= 26 &&
            preservedAlphaPixel[2] >= 24 && preservedAlphaPixel[2] <= 26 &&
            preservedAlphaPixel[3] >= 24 && preservedAlphaPixel[3] <= 26,
            "front artwork preserves its authored RGB and alpha"))
        {
            return false;
        }

        // Artwork alpha is preserved by the front texture only. The empty
        // trough is geometry-driven and keeps its authored meter colour/opacity.
        D3D11RingRenderStyle translucentTroughStyle = style;
        translucentTroughStyle.emptyMeterColors = {
            Rgba8{ 13, 47, 25, 255 },
            Rgba8{ 13, 47, 25, 255 },
            Rgba8{ 13, 47, 25, 255 }
        };
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(translucentArtworkRenderer.Render(
            target.Get(), emptyDiscPlan, translucentTroughStyle, settings),
            "geometry-driven dark-green trough keeps its colour and opacity independently of front artwork alpha"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback troughReadback;
        if (!Check(troughReadback.Queue(
            device, context, texture.Get(), fullTarget, 105),
            "translucent trough target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> troughPixels{};
        D3D11ReadbackResult troughResult{};
        if (!Check(WaitForReadback(troughReadback, context,
            troughPixels.data(), targetWidth * 4,
            troughPixels.size(), troughResult),
            "translucent trough target is read back from WARP"))
        {
            return false;
        }
        const std::uint8_t* translucentTroughPixel =
            troughPixels.data() + 64 * troughResult.rowPitchBytes + 75 * 4;
        if (!Check(translucentTroughPixel[0] >= 11 && translucentTroughPixel[0] <= 15 &&
            translucentTroughPixel[1] >= 45 && translucentTroughPixel[1] <= 49 &&
            translucentTroughPixel[2] >= 23 && translucentTroughPixel[2] <= 27 &&
            translucentTroughPixel[3] >= 250,
            "dark-green trough uses full geometry-driven colour and opacity independently of front artwork alpha"))
        {
            return false;
        }

        // Geometry-only fallback must not draw the fallback 1x1 artwork texture
        // as a visible disc. The ring remains available without disc artwork.
        D3D11RingRenderStyle geometryOnlyStyle = style;
        geometryOnlyStyle.discTint.a = 0;
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(renderer.Render(target.Get(), plan, geometryOnlyStyle, settings),
            "geometry-only fallback draws ring geometry without a disc layer"))
        {
            return false;
        }
        context->Flush();
        D3D11PixelReadback geometryOnlyReadback;
        if (!Check(geometryOnlyReadback.Queue(
            device, context, texture.Get(), fullTarget, 102),
            "geometry-only fallback target is queued for pixel verification"))
        {
            return false;
        }
        std::array<std::uint8_t, targetWidth * targetHeight * 4> geometryOnlyPixels{};
        D3D11ReadbackResult geometryOnlyResult{};
        if (!Check(WaitForReadback(geometryOnlyReadback, context,
            geometryOnlyPixels.data(), targetWidth * 4,
            geometryOnlyPixels.size(), geometryOnlyResult),
            "geometry-only fallback target is read back from WARP"))
        {
            return false;
        }
        const std::uint8_t* geometryOnlyOuterArtwork =
            geometryOnlyPixels.data() + 64 * geometryOnlyResult.rowPitchBytes + 89 * 4;
        if (!Check(geometryOnlyOuterArtwork[3] == 0,
            "geometry-only fallback leaves the outer artwork area untouched"))
        {
            return false;
        }

        // The front-art fixture has one opaque corner detail and a
        // transparent meter field. The geometry-driven fills must remain
        // visible through that transparent field.
        gt4sr::assets::Rgba8Image outlineArtwork{};
        outlineArtwork.width = 4;
        outlineArtwork.height = 4;
        outlineArtwork.pixels.resize(4 * 4 * 4, 0);
        for (std::size_t index = 0; index < outlineArtwork.pixels.size(); index += 4)
        {
            outlineArtwork.pixels[index + 0] = 255;
            outlineArtwork.pixels[index + 1] = 255;
            outlineArtwork.pixels[index + 2] = 255;
        }
        outlineArtwork.pixels[(0u * 4u + 0u) * 4u + 3u] = 255;

        RingRenderPlan geometryPlan{};
        if (!Check(BuildRingRenderPlan(
            band,
            std::array<double, 3>{ 100.0, 50.0, 100.0 },
            meterMaxima,
            0.05,
            geometryPlan),
            "geometry-specific plan includes full health and ability with half armor"))
        {
            return false;
        }

        D3D11RingRenderer geometryRenderer;
        if (!Check(geometryRenderer.Initialize(device, context, outlineArtwork),
            "D3D11 ring renderer initializes front artwork with a transparent meter field") )
        {
            return false;
        }

        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(geometryRenderer.Render(target.Get(), geometryPlan, style, settings),
            "D3D11 ring renderer uses sector geometry independently of artwork alpha"))
        {
            return false;
        }

        context->Flush();
        D3D11PixelReadback geometryReadback;
        if (!Check(geometryReadback.Queue(
            device, context, texture.Get(), fullTarget, 100),
            "geometry-driven ring target is queued for pixel verification"))
        {
            return false;
        }

        std::array<std::uint8_t, targetWidth * targetHeight * 4> geometryPixels{};
        D3D11ReadbackResult geometryResult{};
        if (!Check(WaitForReadback(
            geometryReadback, context, geometryPixels.data(),
            targetWidth * 4, geometryPixels.size(), geometryResult),
            "geometry-driven ring target is read back from WARP"))
        {
            return false;
        }

        const auto geometryPixelAt = [&](std::size_t x, std::size_t y) -> const std::uint8_t*
        {
            return geometryPixels.data() + y * geometryResult.rowPitchBytes + x * 4;
        };
        const std::uint8_t* geometryHealthPixel = geometryPixelAt(75, 53);
        const std::uint8_t* geometryArmorPixel = geometryPixelAt(75, 75);

        if (!Check(geometryHealthPixel[0] > 150 && geometryHealthPixel[3] > 240,
            "transparent artwork alpha does not clip the geometry-driven health fill") ||
            !Check(geometryArmorPixel[1] > 150 && geometryArmorPixel[3] > 240,
                "artwork alpha does not clip the geometry-driven armor fill"))
        {
            return false;
        }

        D3D11RingRenderSettings staticSettings = settings;
        staticSettings.enableWaveEffect = false;
        context->ClearRenderTargetView(target.Get(), clearColor);
        if (!Check(geometryRenderer.Render(
            target.Get(), geometryPlan, style, staticSettings),
            "static fill geometry remains independent of artwork alpha"))
        {
            return false;
        }

        context->Flush();
        D3D11PixelReadback staticReadback;
        if (!Check(staticReadback.Queue(
            device, context, texture.Get(), fullTarget, 101),
            "static-fill geometry-driven target is queued for pixel verification"))
        {
            return false;
        }

        std::array<std::uint8_t, targetWidth * targetHeight * 4> staticPixels{};
        D3D11ReadbackResult staticResult{};
        if (!Check(WaitForReadback(
            staticReadback, context, staticPixels.data(),
            targetWidth * 4, staticPixels.size(), staticResult),
            "static-fill geometry-driven target is read back from WARP"))
        {
            return false;
        }

        const auto staticGeometryPixelAt = [&](std::size_t x, std::size_t y) -> const std::uint8_t*
        {
            return staticPixels.data() + y * staticResult.rowPitchBytes + x * 4;
        };
        const std::uint8_t* staticGeometryHealthPixel = staticGeometryPixelAt(75, 53);
        const std::uint8_t* staticGeometryArmorPixel = staticGeometryPixelAt(75, 75);

        return Check(staticGeometryHealthPixel[0] > 150 &&
            staticGeometryHealthPixel[3] > 240,
            "transparent artwork alpha does not clip static geometry-driven health fill") &&
            Check(staticGeometryArmorPixel[1] > 150 &&
                staticGeometryArmorPixel[3] > 240,
                "artwork alpha does not clip static geometry-driven armor fill");
    }

    bool TestRgbaCropAndMeterSampling(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = static_cast<UINT>(kSourceWidth);
        desc.Height = static_cast<UINT>(kSourceHeight);
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;

        ComPtr<ID3D11Texture2D> source;
        if (!Check(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, source.GetAddressOf())),
            "WARP creates an RGBA source texture"))
        {
            return false;
        }

        constexpr Rgba8 background{ 0, 0, 0, 255 };
        constexpr Rgba8 green{ 24, 190, 72, 255 };
        std::array<std::uint8_t, kSourceWidth * kSourceHeight * 4> sourcePixels{};
        for (std::size_t y = 0; y < kSourceHeight; ++y)
        {
            for (std::size_t x = 0; x < kSourceWidth; ++x)
            {
                SetPixel(sourcePixels, x, y, background);
            }
        }

        // The cropped 4x3 region contains a two-column green meter fill.
        for (std::size_t y = 1; y < 4; ++y)
        {
            SetPixel(sourcePixels, 1, y, green);
            SetPixel(sourcePixels, 2, y, green);
        }
        context->UpdateSubresource(source.Get(), 0, nullptr,
            sourcePixels.data(), static_cast<UINT>(kSourceWidth * 4), 0);

        D3D11PixelReadback readback;
        const D3D11_BOX crop{ 1, 1, 0, 5, 4, 1 };
        if (!Check(readback.Queue(device, context, source.Get(), crop, 42),
            "RGBA crop is queued"))
        {
            return false;
        }
        context->Flush();

        std::array<std::uint8_t, kCropWidth * kCropHeight * 4> pixels{};
        D3D11ReadbackResult result{};
        if (!Check(WaitForReadback(readback, context, pixels.data(),
            kCropWidth * 4, pixels.size(), result),
            "asynchronous RGBA crop completes"))
        {
            return false;
        }

        if (!Check(result.width == kCropWidth && result.height == kCropHeight &&
            result.frameId == 42 && result.channelOrder == PixelChannelOrder::Rgba,
            "readback reports crop dimensions, frame ID and RGBA channel order"))
        {
            return false;
        }

        const PixelBufferView image{
            pixels.data(), result.width, result.height,
            result.rowPitchBytes, result.channelOrder
        };
        const MeterColorCandidate candidate[]{ { green } };
        const MeterPixelSampleConfig config{
            PixelRect{ 0, 0, kCropWidth, kCropHeight },
            kCropWidth,
            2,
            0
        };
        MeterPixelSample sample{};
        if (!Check(SampleHorizontalMeter(image, config, candidate, 1, sample),
            "readback pixels can be passed directly to the meter sampler"))
        {
            return false;
        }

        return Check(sample.valid && sample.filledColumns == 2 &&
            sample.fillStartColumn == 0 &&
            sample.normalizedValue > 0.499999 &&
            sample.normalizedValue < 0.500001 &&
            sample.confidence > 0.999999,
            "cropped meter pixels produce the expected half-width sample");
    }

    bool TestScaleformStageMeterReadback(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        constexpr UINT stageSize = 142;
        constexpr std::size_t rowPitch = stageSize * 4;
        std::vector<std::uint8_t> sourcePixels(stageSize * stageSize * 4, 0);
        for (std::size_t y = 68; y < 72; ++y)
        {
            for (std::size_t x = 40; x < 62; ++x)
            {
                std::uint8_t* pixel = sourcePixels.data() + y * rowPitch + x * 4;
                pixel[0] = 255;
                pixel[1] = 220;
                pixel[2] = 0;
                pixel[3] = 255;
            }
        }

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = stageSize;
        desc.Height = stageSize;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;

        D3D11_SUBRESOURCE_DATA initialData{};
        initialData.pSysMem = sourcePixels.data();
        initialData.SysMemPitch = static_cast<UINT>(rowPitch);
        initialData.SysMemSlicePitch = static_cast<UINT>(sourcePixels.size());

        ComPtr<ID3D11Texture2D> texture;
        if (!Check(SUCCEEDED(device->CreateTexture2D(
            &desc, &initialData, texture.GetAddressOf())),
            "WARP creates a synthetic 142x142 minimap Scaleform stage"))
        {
            return false;
        }

        D3D11PixelReadback readback;
        const D3D11_BOX fullStage{ 0, 0, 0, stageSize, stageSize, 1 };
        if (!Check(readback.Queue(device, context, texture.Get(),
            fullStage, 1),
            "full Scaleform stage is queued for asynchronous readback"))
        {
            return false;
        }
        context->Flush();

        std::vector<std::uint8_t> copiedPixels(sourcePixels.size());
        D3D11ReadbackResult readbackResult{};
        if (!Check(WaitForReadback(readback, context, copiedPixels.data(),
            rowPitch, copiedPixels.size(), readbackResult),
            "full Scaleform stage is copied from the GPU staging texture"))
        {
            return false;
        }

        const PixelBufferView image{
            copiedPixels.data(), readbackResult.width, readbackResult.height,
            readbackResult.rowPitchBytes, readbackResult.channelOrder
        };
        const MeterColorCandidate candidate[]{ { Rgba8{ 255, 220, 0, 255 } } };
        const MeterPixelSampleConfig config{
            PixelRect{ 0, 0, stageSize, stageSize }, 43, 2, 12
        };
        MeterPixelSample sample{};
        if (!Check(SampleHorizontalMeter(image, config, candidate, 1, sample),
            "full-stage scan locates the original Scaleform ability fill"))
        {
            return false;
        }

        return Check(sample.valid && sample.fillStartColumn == 40 &&
            sample.fillStartRow == 68 && sample.fillHeight == 4 &&
            sample.rawRunWidth == 22 && sample.filledColumns == 22 &&
            std::abs(sample.normalizedValue - (22.0 / 43.0)) < 0.001 &&
            sample.confidence > 0.99,
            "0.43 width contract and sampled pixel bounds produce the expected live meter percentage");
    }

    bool TestMultisampleResolve(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        UINT qualityLevels = 0;
        if (!Check(SUCCEEDED(device->CheckMultisampleQualityLevels(
            DXGI_FORMAT_R8G8B8A8_UNORM, 4, &qualityLevels)) && qualityLevels > 0,
            "WARP reports a supported 4x RGBA8 multisample quality level"))
        {
            return false;
        }

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = 4;
        desc.Height = 4;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 4;
        desc.SampleDesc.Quality = qualityLevels - 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET;

        ComPtr<ID3D11Texture2D> source;
        if (!Check(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, source.GetAddressOf())),
            "WARP creates a 4x multisampled source texture"))
        {
            return false;
        }

        ComPtr<ID3D11RenderTargetView> target;
        if (!Check(SUCCEEDED(device->CreateRenderTargetView(
            source.Get(), nullptr, target.GetAddressOf())),
            "WARP creates a render-target view for the multisampled texture"))
        {
            return false;
        }

        const float clearColor[4]{ 0.25f, 0.5f, 0.75f, 1.0f };
        context->ClearRenderTargetView(target.Get(), clearColor);

        D3D11PixelReadback readback;
        const D3D11_BOX crop{ 1, 1, 0, 3, 3, 1 };
        if (!Check(readback.Queue(device, context, source.Get(), crop, 44),
            "multisampled RGBA crop is queued for resolve"))
        {
            return false;
        }
        context->Flush();

        std::array<std::uint8_t, 2 * 2 * 4> pixels{};
        D3D11ReadbackResult result{};
        if (!Check(WaitForReadback(readback, context, pixels.data(),
            2 * 4, pixels.size(), result),
            "resolved multisample crop completes asynchronously"))
        {
            return false;
        }

        if (!Check(result.width == 2 && result.height == 2 &&
            result.frameId == 44 && result.channelOrder == PixelChannelOrder::Rgba,
            "resolved crop reports dimensions, frame ID and RGBA channel order"))
        {
            return false;
        }

        for (std::size_t offset = 0; offset < pixels.size(); offset += 4)
        {
            if (!Check(pixels[offset + 0] >= 63 && pixels[offset + 0] <= 65 &&
                pixels[offset + 1] >= 127 && pixels[offset + 1] <= 129 &&
                pixels[offset + 2] >= 190 && pixels[offset + 2] <= 192 &&
                pixels[offset + 3] == 255,
                "resolved pixels retain the expected clear colour"))
            {
                return false;
            }
        }
        return true;
    }

    bool TestBgraChannelOrder(ID3D11Device* device,
        ID3D11DeviceContext* context)
    {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = 2;
        desc.Height = 2;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;

        ComPtr<ID3D11Texture2D> source;
        if (!Check(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, source.GetAddressOf())),
            "WARP creates a BGRA source texture"))
        {
            return false;
        }

        const std::array<std::uint8_t, 16> expected{
            3, 2, 1, 255, 30, 20, 10, 255,
            60, 50, 40, 255, 90, 80, 70, 255
        };
        context->UpdateSubresource(source.Get(), 0, nullptr,
            expected.data(), 2 * 4, 0);

        D3D11PixelReadback readback;
        const D3D11_BOX crop{ 0, 0, 0, 2, 2, 1 };
        if (!Check(readback.Queue(device, context, source.Get(), crop, 43),
            "BGRA crop is queued"))
        {
            return false;
        }
        context->Flush();

        std::array<std::uint8_t, 16> actual{};
        D3D11ReadbackResult result{};
        if (!Check(WaitForReadback(readback, context, actual.data(),
            2 * 4, actual.size(), result),
            "asynchronous BGRA crop completes"))
        {
            return false;
        }

        return Check(result.width == 2 && result.height == 2 &&
            result.frameId == 43 &&
            result.channelOrder == PixelChannelOrder::Bgra &&
            actual == expected,
            "BGRA bytes are preserved and explicitly identified");
    }
}

int main()
{
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    D3D_FEATURE_LEVEL featureLevel{};

    const HRESULT createResult = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_WARP,
        nullptr,
        0,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        device.GetAddressOf(),
        &featureLevel,
        context.GetAddressOf());

    if (!Check(SUCCEEDED(createResult) && device.Get() != nullptr && context.Get() != nullptr,
        "D3D11 WARP device is available"))
    {
        return 1;
    }

    if (!TestContextStateRestoration(device.Get(), context.Get()) ||
        !TestD3D11RingRenderer(device.Get(), context.Get()) ||
        !TestDeferredContextRejected(device.Get()) ||
        !TestSingleThreadedContextStateGuard() ||
        !TestRgbaCropAndMeterSampling(device.Get(), context.Get()) ||
        !TestScaleformStageMeterReadback(device.Get(), context.Get()) ||
        !TestBgraChannelOrder(device.Get(), context.Get()) ||
        !TestMultisampleResolve(device.Get(), context.Get()))
    {
        return 1;
    }

    std::cout << "All D3D11 pixel readback tests passed on WARP.\n";
    return 0;
}
