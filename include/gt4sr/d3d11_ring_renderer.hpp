#pragma once

#include "gt4sr/d3d11_context_state_guard.hpp"
#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/meter_pixel_sampler.hpp"
#include "gt4sr/radar_texture_asset.hpp"

#include <d3d11.h>
#include <wrl/client.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace gt4sr::radar
{
    struct D3D11RingRenderStyle
    {
        Rgba8 discTint{ 255, 255, 255, 180 };
        // Optional per-meter empty/trough colours. Alpha zero disables this
        // pass; nonzero colours are clipped by the annular sector mesh, not artwork.
        std::array<Rgba8, 3> emptyMeterColors{};
        std::array<Rgba8, 3> meterColors{};
        Rgba8 separatorColor{};
    };

    struct D3D11RingRenderSettings
    {
        // Center is relative to the active viewport, in pixels.
        double centerX = 0.0;
        double centerY = 0.0;
        double pixelsPerUnit = 1.0;
        double elapsedSeconds = 0.0;
        double phaseOffset = 0.0;
        bool enableWaveEffect = true;
        unsigned int subdivisionsAcrossBand = 32;
        unsigned int subdivisionsPerFullCircle = 256;
        // Source-texture radius is independent of the smaller white meter field.
        double discTextureRadius = 0.0;
        // Horizontal-only artwork/layout stretch; UVs remain in source space.
        double horizontalScale = 1.0;
    };

    class D3D11RingRenderer
    {
    public:
        D3D11RingRenderer() = default;
        ~D3D11RingRenderer();

        D3D11RingRenderer(const D3D11RingRenderer&) = delete;
        D3D11RingRenderer& operator=(const D3D11RingRenderer&) = delete;

        bool Initialize(
            ID3D11Device* device,
            ID3D11DeviceContext* context,
            const assets::Rgba8Image& alphaMask,
            const assets::Rgba8Image* backingArtwork = nullptr);
        bool Render(
            ID3D11RenderTargetView* target,
            const RingRenderPlan& plan,
            const D3D11RingRenderStyle& style,
            const D3D11RingRenderSettings& settings);
        void Reset() noexcept;
        bool IsInitialized() const noexcept { return initialized_; }

    private:
        struct Vertex
        {
            float x;
            float y;
            float r;
            float g;
            float b;
            float a;
            float u;
            float v;
            float sampleTextureColor;
        };

        bool AppendMesh(
            const std::vector<RingVertex>& mesh,
            const Rgba8& color,
            const D3D11_VIEWPORT& viewport,
            const D3D11RingRenderSettings& settings);
        bool AppendSeparator(
            const RingSeparatorGeometry& separator,
            const Rgba8& color,
            const D3D11_VIEWPORT& viewport,
            const D3D11RingRenderSettings& settings);
        bool AppendVertex(
            const RingVertex& point,
            const Rgba8& color,
            const D3D11_VIEWPORT& viewport,
            const D3D11RingRenderSettings& settings,
            float sampleTextureMode = 0.0f);

        Microsoft::WRL::ComPtr<ID3D11Device> device_;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
        Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader_;
        Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader_;
        Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout_;
        Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer_;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> alphaMaskTexture_;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> alphaMaskView_;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> backingArtworkTexture_;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> backingArtworkView_;
        Microsoft::WRL::ComPtr<ID3D11SamplerState> alphaMaskSampler_;
        Microsoft::WRL::ComPtr<ID3D11BlendState> blendState_;
        Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState_;
        Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState_;
        D3D11ContextStateGuard contextStateGuard_;
        std::vector<Vertex> vertices_;
        double maskUvRadius_ = 0.0;
        double maskUvScaleU_ = 1.0;
        double maskUvScaleV_ = 1.0;
        std::uint32_t alphaMaskWidth_ = 0;
        std::uint32_t alphaMaskHeight_ = 0;
        bool hasBackingArtwork_ = false;
        bool initialized_ = false;
    };
}
