#include "gt4sr/d3d11_ring_renderer.hpp"

#include <algorithm>
#include <d3dcompiler.h>
#include <cmath>
#include <cstring>
#include <limits>

namespace gt4sr::radar
{
    namespace
    {
        using Microsoft::WRL::ComPtr;

        constexpr std::size_t kMaximumVertexCount = 70000;
        constexpr unsigned int kMaximumBandSubdivisions = 1024;
        constexpr unsigned int kMaximumCircleSubdivisions = 4096;

        constexpr char kVertexShaderSource[] = R"(
            struct VertexInput
            {
                float2 position : POSITION;
                float4 color : TEXCOORD0;
                float2 uv : TEXCOORD1;
                float sampleTextureMode : TEXCOORD2;
            };

            struct VertexOutput
            {
                float4 position : SV_POSITION;
                float4 color : TEXCOORD0;
                float2 uv : TEXCOORD1;
                float sampleTextureColor : TEXCOORD2;
            };

            VertexOutput VSMain(VertexInput input)
            {
                VertexOutput output;
                output.position = float4(input.position, 0.0f, 1.0f);
                output.color = input.color;
                output.uv = input.uv;
                output.sampleTextureMode = input.sampleTextureMode;
                return output;
            }
        )";

        constexpr char kPixelShaderSource[] = R"(
            struct PixelInput
            {
                float4 position : SV_POSITION;
                float4 color : TEXCOORD0;
                float2 uv : TEXCOORD1;
                float sampleTextureColor : TEXCOORD2;
            };

            Texture2D alphaMaskTexture : register(t0);
            Texture2D backingArtworkTexture : register(t1);
            SamplerState alphaMaskSampler : register(s0);

            float4 PSMain(PixelInput input) : SV_TARGET
            {
                float4 texel = alphaMaskTexture.Sample(
                    alphaMaskSampler, input.uv);
                const float whiteLevel = dot(texel.rgb,
                    float3(0.2126f, 0.7152f, 0.0722f));
                const float whiteField = smoothstep(0.72f, 0.96f, whiteLevel);
                if (input.sampleTextureMode > 1.5f)
                {
                    const float4 backing = backingArtworkTexture.Sample(alphaMaskSampler, input.uv);
                    return float4(backing.rgb * input.color.rgb, backing.a * input.color.a);
                }
                if (input.sampleTextureMode > 0.5f)
                    return float4(texel.rgb * input.color.rgb, texel.a * input.color.a);
                // Match the source-sprite compositing path: white RGB selects the
                // meter field, while the texture's authored alpha remains effective.
                // Do not normalize low-alpha white pixels into opaque solid fills;
                // doing so produces the harsh marker-pen appearance seen in-game.
                const float maskAlpha = whiteField * texel.a;
                return float4(input.color.rgb, input.color.a * maskAlpha);
            }
        )";

        using D3DCompileFunction = HRESULT(WINAPI*)(
            LPCVOID,
            SIZE_T,
            LPCSTR,
            const D3D_SHADER_MACRO*,
            ID3DInclude*,
            LPCSTR,
            LPCSTR,
            UINT,
            UINT,
            ID3DBlob**,
            ID3DBlob**);

        bool CompileShader(
            D3DCompileFunction compile,
            const char* source,
            SIZE_T sourceSize,
            const char* entryPoint,
            const char* target,
            ComPtr<ID3DBlob>& bytecode)
        {
            ComPtr<ID3DBlob> errors;
            return SUCCEEDED(compile(
                source,
                sourceSize,
                "GTa4StyleRadarInlineShader",
                nullptr,
                nullptr,
                entryPoint,
                target,
                D3DCOMPILE_ENABLE_STRICTNESS,
                0,
                bytecode.GetAddressOf(),
                errors.GetAddressOf()));
        }

        RingVertex PointOnCircle(double radius, double angleDegrees) noexcept
        {
            constexpr double pi = 3.14159265358979323846;
            const double radians = angleDegrees * (pi / 180.0);
            return {
                std::sin(radians) * radius,
                -std::cos(radians) * radius
            };
        }

        bool IsFiniteSettings(const D3D11RingRenderSettings& settings) noexcept
        {
            return std::isfinite(settings.centerX) &&
                std::isfinite(settings.centerY) &&
                std::isfinite(settings.pixelsPerUnit) &&
                settings.pixelsPerUnit > 0.0 &&
                std::isfinite(settings.discTextureRadius) &&
                settings.discTextureRadius >= 0.0 &&
                settings.discTextureRadius <= 4.0 &&
                std::isfinite(settings.horizontalScale) &&
                settings.horizontalScale > 0.0 &&
                settings.horizontalScale <= 2.0 &&
                std::isfinite(settings.elapsedSeconds) &&
                std::isfinite(settings.phaseOffset) &&
                settings.subdivisionsAcrossBand > 0 &&
                settings.subdivisionsAcrossBand <= kMaximumBandSubdivisions &&
                settings.subdivisionsPerFullCircle > 0 &&
                settings.subdivisionsPerFullCircle <= kMaximumCircleSubdivisions;
        }
    }

    D3D11RingRenderer::~D3D11RingRenderer()
    {
        Reset();
    }

    bool D3D11RingRenderer::Initialize(
        ID3D11Device* device,
        ID3D11DeviceContext* context,
        const assets::Rgba8Image& alphaMask,
        const assets::Rgba8Image* backingArtwork)
    {
        Reset();
        if (device == nullptr || context == nullptr ||
            !alphaMask.IsValid() ||
            (backingArtwork && (!backingArtwork->IsValid() ||
                static_cast<std::uint64_t>(backingArtwork->width) * alphaMask.height !=
                static_cast<std::uint64_t>(alphaMask.width) * backingArtwork->height)) ||
            !contextStateGuard_.Initialize(device, context))
        {
            Reset();
            return false;
        }

        device_ = device;
        context_ = context;
        alphaMaskWidth_ = alphaMask.width;
        alphaMaskHeight_ = alphaMask.height;

        D3D11_TEXTURE2D_DESC maskTextureDesc{};
        maskTextureDesc.Width = alphaMask.width;
        maskTextureDesc.Height = alphaMask.height;
        maskTextureDesc.MipLevels = 1;
        maskTextureDesc.ArraySize = 1;
        maskTextureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        maskTextureDesc.SampleDesc.Count = 1;
        maskTextureDesc.Usage = D3D11_USAGE_IMMUTABLE;
        maskTextureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA maskInitialData{};
        maskInitialData.pSysMem = alphaMask.pixels.data();
        maskInitialData.SysMemPitch = alphaMask.width * 4u;
        maskInitialData.SysMemSlicePitch =
            static_cast<UINT>(alphaMask.pixels.size());

        if (FAILED(device_->CreateTexture2D(
            &maskTextureDesc,
            &maskInitialData,
            alphaMaskTexture_.GetAddressOf())) ||
            FAILED(device_->CreateShaderResourceView(
                alphaMaskTexture_.Get(),
                nullptr,
                alphaMaskView_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        if (backingArtwork)
        {
            D3D11_TEXTURE2D_DESC desc = maskTextureDesc;
            desc.Width = backingArtwork->width;
            desc.Height = backingArtwork->height;
            D3D11_SUBRESOURCE_DATA data{};
            data.pSysMem = backingArtwork->pixels.data();
            data.SysMemPitch = backingArtwork->width * 4u;
            data.SysMemSlicePitch = static_cast<UINT>(backingArtwork->pixels.size());
            if (FAILED(device_->CreateTexture2D(&desc, &data, backingArtworkTexture_.GetAddressOf())) ||
                FAILED(device_->CreateShaderResourceView(backingArtworkTexture_.Get(), nullptr, backingArtworkView_.GetAddressOf())))
            {
                Reset();
                return false;
            }
            hasBackingArtwork_ = true;
        }

        D3D11_SAMPLER_DESC maskSamplerDesc{};
        maskSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        maskSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        maskSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        maskSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        maskSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(device_->CreateSamplerState(
            &maskSamplerDesc, alphaMaskSampler_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        HMODULE compilerModule = LoadLibraryW(L"d3dcompiler_47.dll");
        if (compilerModule == nullptr)
        {
            Reset();
            return false;
        }

        const auto compile = reinterpret_cast<D3DCompileFunction>(
            GetProcAddress(compilerModule, "D3DCompile"));
        if (compile == nullptr)
        {
            FreeLibrary(compilerModule);
            Reset();
            return false;
        }

        ComPtr<ID3DBlob> vertexBytecode;
        ComPtr<ID3DBlob> pixelBytecode;
        const bool vertexCompiled = CompileShader(
            compile, kVertexShaderSource, sizeof(kVertexShaderSource) - 1,
            "VSMain", "vs_4_0", vertexBytecode);
        const bool pixelCompiled = CompileShader(
            compile, kPixelShaderSource, sizeof(kPixelShaderSource) - 1,
            "PSMain", "ps_4_0", pixelBytecode);

        const D3D11_INPUT_ELEMENT_DESC inputElements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0,
                D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
                static_cast<UINT>(offsetof(Vertex, r)),
                D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0,
                static_cast<UINT>(offsetof(Vertex, u)),
                D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 2, DXGI_FORMAT_R32_FLOAT, 0,
                static_cast<UINT>(offsetof(Vertex, sampleTextureColor)),
                D3D11_INPUT_PER_VERTEX_DATA, 0 }
        };
        const bool shadersCreated =
            vertexCompiled &&
            pixelCompiled &&
            SUCCEEDED(device_->CreateVertexShader(
                vertexBytecode->GetBufferPointer(),
                vertexBytecode->GetBufferSize(),
                nullptr,
                vertexShader_.GetAddressOf())) &&
            SUCCEEDED(device_->CreatePixelShader(
                pixelBytecode->GetBufferPointer(),
                pixelBytecode->GetBufferSize(),
                nullptr,
                pixelShader_.GetAddressOf())) &&
            SUCCEEDED(device_->CreateInputLayout(
                inputElements,
                4,
                vertexBytecode->GetBufferPointer(),
                vertexBytecode->GetBufferSize(),
                inputLayout_.GetAddressOf()));

        // ID3DBlob objects are implemented by D3DCompiler. Release them before
        // unloading the dynamically loaded compiler module.
        vertexBytecode.Reset();
        pixelBytecode.Reset();
        FreeLibrary(compilerModule);

        if (!shadersCreated)
        {
            Reset();
            return false;
        }

        static_assert(sizeof(Vertex) == sizeof(float) * 9);
        static_assert(offsetof(Vertex, r) == sizeof(float) * 2);
        static_assert(offsetof(Vertex, u) == sizeof(float) * 6);
        static_assert(offsetof(Vertex, sampleTextureColor) == sizeof(float) * 8);

        D3D11_BUFFER_DESC bufferDesc{};
        bufferDesc.ByteWidth = static_cast<UINT>(
            sizeof(Vertex) * kMaximumVertexCount);
        bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
        bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device_->CreateBuffer(
            &bufferDesc, nullptr, vertexBuffer_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        D3D11_BLEND_DESC blendDesc{};
        D3D11_RENDER_TARGET_BLEND_DESC& blend = blendDesc.RenderTarget[0];
        blend.BlendEnable = TRUE;
        blend.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        blend.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOp = D3D11_BLEND_OP_ADD;
        blend.SrcBlendAlpha = D3D11_BLEND_ONE;
        blend.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        blend.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device_->CreateBlendState(
            &blendDesc, blendState_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        D3D11_RASTERIZER_DESC rasterizerDesc{};
        rasterizerDesc.FillMode = D3D11_FILL_SOLID;
        rasterizerDesc.CullMode = D3D11_CULL_NONE;
        rasterizerDesc.DepthClipEnable = TRUE;
        rasterizerDesc.MultisampleEnable = TRUE;
        if (FAILED(device_->CreateRasterizerState(
            &rasterizerDesc, rasterizerState_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        D3D11_DEPTH_STENCIL_DESC depthDesc{};
        depthDesc.DepthEnable = FALSE;
        depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        depthDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
        depthDesc.StencilEnable = FALSE;
        if (FAILED(device_->CreateDepthStencilState(
            &depthDesc, depthStencilState_.GetAddressOf())))
        {
            Reset();
            return false;
        }

        vertices_.reserve(kMaximumVertexCount);
        initialized_ = true;
        return true;
    }

    bool D3D11RingRenderer::AppendVertex(
        const RingVertex& point,
        const Rgba8& color,
        const D3D11_VIEWPORT& viewport,
        const D3D11RingRenderSettings& settings,
        float sampleTextureMode)
    {
        if (vertices_.size() >= kMaximumVertexCount)
        {
            return false;
        }

        const double pixelX = settings.centerX +
            point.x * settings.pixelsPerUnit * settings.horizontalScale;
        const double pixelY = settings.centerY +
            point.y * settings.pixelsPerUnit;
        const double normalizedX = pixelX / viewport.Width;
        const double normalizedY = pixelY / viewport.Height;
        if (!std::isfinite(normalizedX) || !std::isfinite(normalizedY))
        {
            return false;
        }

        if (!std::isfinite(maskUvRadius_) || maskUvRadius_ <= 0.0)
        {
            return false;
        }

        const double u = 0.5 + point.x / (2.0 * maskUvRadius_) * maskUvScaleU_;
        const double v = 0.5 + point.y / (2.0 * maskUvRadius_) * maskUvScaleV_;
        if (!std::isfinite(u) || !std::isfinite(v))
        {
            return false;
        }

        vertices_.push_back({
            static_cast<float>(normalizedX * 2.0 - 1.0),
            static_cast<float>(1.0 - normalizedY * 2.0),
            static_cast<float>(color.r) / 255.0f,
            static_cast<float>(color.g) / 255.0f,
            static_cast<float>(color.b) / 255.0f,
            static_cast<float>(color.a) / 255.0f,
            static_cast<float>(u),
            static_cast<float>(v),
            sampleTextureMode
        });
        return true;
    }

    bool D3D11RingRenderer::AppendMesh(
        const std::vector<RingVertex>& mesh,
        const Rgba8& color,
        const D3D11_VIEWPORT& viewport,
        const D3D11RingRenderSettings& settings)
    {
        if (mesh.size() > kMaximumVertexCount - vertices_.size())
        {
            return false;
        }

        for (const RingVertex& point : mesh)
        {
            if (!AppendVertex(point, color, viewport, settings))
            {
                return false;
            }
        }
        return true;
    }

    bool D3D11RingRenderer::AppendSeparator(
        const RingSeparatorGeometry& separator,
        const Rgba8& color,
        const D3D11_VIEWPORT& viewport,
        const D3D11RingRenderSettings& settings)
    {
        if (!std::isfinite(separator.angleDegrees) ||
            !std::isfinite(separator.innerRadius) ||
            !std::isfinite(separator.outerRadius) ||
            !std::isfinite(separator.strokeWidth) ||
            separator.innerRadius < 0.0 ||
            separator.outerRadius <= separator.innerRadius ||
            separator.strokeWidth <= 0.0 ||
            vertices_.size() > kMaximumVertexCount - 6)
        {
            return false;
        }

        constexpr double pi = 3.14159265358979323846;
        const double radians = separator.angleDegrees * (pi / 180.0);
        const double offsetX = std::cos(radians) * separator.strokeWidth * 0.5;
        const double offsetY = std::sin(radians) * separator.strokeWidth * 0.5;
        const RingVertex inner = PointOnCircle(separator.innerRadius, separator.angleDegrees);
        const RingVertex outer = PointOnCircle(separator.outerRadius, separator.angleDegrees);

        const RingVertex innerA{ inner.x - offsetX, inner.y - offsetY };
        const RingVertex innerB{ inner.x + offsetX, inner.y + offsetY };
        const RingVertex outerA{ outer.x + offsetX, outer.y + offsetY };
        const RingVertex outerB{ outer.x - offsetX, outer.y - offsetY };

        return AppendVertex(innerA, color, viewport, settings) &&
            AppendVertex(innerB, color, viewport, settings) &&
            AppendVertex(outerA, color, viewport, settings) &&
            AppendVertex(innerA, color, viewport, settings) &&
            AppendVertex(outerA, color, viewport, settings) &&
            AppendVertex(outerB, color, viewport, settings);
    }

    bool D3D11RingRenderer::Render(
        ID3D11RenderTargetView* target,
        const RingRenderPlan& plan,
        const D3D11RingRenderStyle& style,
        const D3D11RingRenderSettings& settings)
    {
        if (!initialized_ || target == nullptr || !IsFiniteSettings(settings))
        {
            return false;
        }

        ID3D11Device* targetDevice = nullptr;
        target->GetDevice(&targetDevice);
        const bool sameDevice = targetDevice == device_.Get();
        if (targetDevice != nullptr)
        {
            targetDevice->Release();
        }
        if (!sameDevice)
        {
            return false;
        }

        ComPtr<ID3D11Resource> resource;
        target->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;
        if (!resource || FAILED(resource.As(&texture)))
        {
            return false;
        }

        D3D11_TEXTURE2D_DESC targetDesc{};
        texture->GetDesc(&targetDesc);
        if (targetDesc.Format != DXGI_FORMAT_R8G8B8A8_UNORM &&
            targetDesc.Format != DXGI_FORMAT_B8G8R8A8_UNORM)
        {
            return false;
        }

        UINT viewportCount = 1;
        D3D11_VIEWPORT viewport{};
        context_->RSGetViewports(&viewportCount, &viewport);
        if (viewportCount != 1 ||
            !std::isfinite(viewport.TopLeftX) ||
            !std::isfinite(viewport.TopLeftY) ||
            !std::isfinite(viewport.Width) ||
            !std::isfinite(viewport.Height) ||
            viewport.Width <= 0.0f || viewport.Height <= 0.0f ||
            viewport.TopLeftX < 0.0f || viewport.TopLeftY < 0.0f ||
            viewport.TopLeftX + viewport.Width > targetDesc.Width ||
            viewport.TopLeftY + viewport.Height > targetDesc.Height)
        {
            return false;
        }

        maskUvRadius_ = std::max(plan.band.outerRadius,
            settings.discTextureRadius);
        for (const RingSeparatorGeometry& separator : plan.separators)
        {
            maskUvRadius_ = std::max(
                maskUvRadius_,
                separator.outerRadius + separator.strokeWidth * 0.5);
        }
        if (!std::isfinite(maskUvRadius_) || maskUvRadius_ <= 0.0)
        {
            return false;
        }

        if (alphaMaskWidth_ == 0 || alphaMaskHeight_ == 0)
        {
            return false;
        }
        maskUvScaleU_ = std::min(1.0,
            static_cast<double>(alphaMaskHeight_) / alphaMaskWidth_);
        maskUvScaleV_ = std::min(1.0,
            static_cast<double>(alphaMaskWidth_) / alphaMaskHeight_);

        vertices_.clear();
        const RingVertex discQuad[] = {
            { -maskUvRadius_, -maskUvRadius_ },
            { -maskUvRadius_,  maskUvRadius_ },
            {  maskUvRadius_,  maskUvRadius_ },
            { -maskUvRadius_, -maskUvRadius_ },
            {  maskUvRadius_,  maskUvRadius_ },
            {  maskUvRadius_, -maskUvRadius_ }
        };
        if (hasBackingArtwork_)
        {
            for (const RingVertex& point : discQuad)
                if (!AppendVertex(point, Rgba8{255,255,255,255}, viewport, settings, 2.0f)) return false;
        }
        for (const RingVertex& point : discQuad)
            if (!AppendVertex(point, style.discTint, viewport, settings, 1.0f)) return false;

        std::vector<RingVertex> mesh;

        constexpr std::array<RingSegment, 3> segments{
            RingSegment::Health,
            RingSegment::Armor,
            RingSegment::SpecialAbility
        };

        // Draw the requested empty troughs first, underneath each active
        // meter fill. Their alpha is still clipped by the source texture.
        for (std::size_t index = 0; index < segments.size(); ++index)
        {
            const Rgba8& emptyColor = style.emptyMeterColors[index];
            if (emptyColor.a == 0)
            {
                continue;
            }

            mesh.clear();
            if (!BuildRingDirectionalFillTriangleVertices(
                plan.band,
                segments[index],
                1.0,
                false,
                settings.elapsedSeconds,
                settings.phaseOffset,
                settings.subdivisionsAcrossBand,
                mesh) ||
                !AppendMesh(mesh, emptyColor, viewport, settings))
            {
                return false;
            }
        }

        for (std::size_t index = 0; index < segments.size(); ++index)
        {
            const double normalizedValue =
                plan.meterFills[index].sweepDegrees / kDegreesPerSegment;
            const bool fillBuilt = BuildRingDirectionalFillTriangleVertices(
                plan.band,
                segments[index],
                normalizedValue,
                settings.enableWaveEffect,
                settings.elapsedSeconds,
                settings.phaseOffset + (index == 0 ? 0.0 : 1.4),
                settings.subdivisionsAcrossBand,
                mesh);
            if (!fillBuilt ||
                !AppendMesh(mesh, style.meterColors[index], viewport, settings))
            {
                return false;
            }
        }

        for (const RingSeparatorGeometry& separator : plan.separators)
        {
            if (!AppendSeparator(separator, style.separatorColor, viewport, settings))
            {
                return false;
            }
        }

        if (vertices_.empty() ||
            vertices_.size() > std::numeric_limits<UINT>::max() / sizeof(Vertex))
        {
            return false;
        }

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(context_->Map(
            vertexBuffer_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        {
            return false;
        }
        std::memcpy(mapped.pData, vertices_.data(), vertices_.size() * sizeof(Vertex));
        context_->Unmap(vertexBuffer_.Get(), 0);

        if (!contextStateGuard_.Begin())
        {
            return false;
        }

        const UINT stride = sizeof(Vertex);
        const UINT offset = 0;
        ID3D11Buffer* vertexBuffer = vertexBuffer_.Get();
        ID3D11RenderTargetView* renderTarget = target;
        const FLOAT blendFactor[4]{ 0.0f, 0.0f, 0.0f, 0.0f };

        context_->OMSetRenderTargets(1, &renderTarget, nullptr);
        context_->RSSetViewports(1, &viewport);
        context_->RSSetState(rasterizerState_.Get());
        context_->OMSetBlendState(blendState_.Get(), blendFactor, 0xFFFFFFFF);
        context_->OMSetDepthStencilState(depthStencilState_.Get(), 0);
        context_->IASetInputLayout(inputLayout_.Get());
        context_->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
        context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context_->VSSetShader(vertexShader_.Get(), nullptr, 0);
        context_->PSSetShader(pixelShader_.Get(), nullptr, 0);
        ID3D11ShaderResourceView* maskViews[2]{alphaMaskView_.Get(), hasBackingArtwork_ ? backingArtworkView_.Get() : alphaMaskView_.Get()};
        ID3D11SamplerState* maskSampler = alphaMaskSampler_.Get();
        context_->PSSetShaderResources(0, 2, maskViews);
        context_->PSSetSamplers(0, 1, &maskSampler);
        context_->Draw(static_cast<UINT>(vertices_.size()), 0);

        return contextStateGuard_.End();
    }

    void D3D11RingRenderer::Reset() noexcept
    {
        contextStateGuard_.Reset();
        vertices_.clear();
        vertexBuffer_.Reset();
        alphaMaskSampler_.Reset();
        alphaMaskView_.Reset();
        alphaMaskTexture_.Reset();
        backingArtworkView_.Reset();
        backingArtworkTexture_.Reset();
        hasBackingArtwork_ = false;
        depthStencilState_.Reset();
        rasterizerState_.Reset();
        blendState_.Reset();
        inputLayout_.Reset();
        pixelShader_.Reset();
        vertexShader_.Reset();
        context_.Reset();
        device_.Reset();
        maskUvRadius_ = 0.0;
        maskUvScaleU_ = maskUvScaleV_ = 1.0;
        alphaMaskWidth_ = alphaMaskHeight_ = 0;
        initialized_ = false;
    }
}
