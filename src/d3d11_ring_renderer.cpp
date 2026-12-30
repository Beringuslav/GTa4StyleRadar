#include "gt4sr/d3d11_ring_renderer.hpp"

#include <algorithm>
#include <d3dcompiler.h>
#include <cmath>
#include <cstring>
#include <cstdio>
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
            };

            struct VertexOutput
            {
                float4 position : SV_POSITION;
                float4 color : TEXCOORD0;
            };

            VertexOutput VSMain(VertexInput input)
            {
                VertexOutput output;
                output.position = float4(input.position, 0.0f, 1.0f);
                output.color = input.color;
                return output;
            }
        )";

        constexpr char kPixelShaderSource[] = R"(
            float4 PSMain(float4 color : TEXCOORD0) : SV_TARGET
            {
                return float4(1.0f, 0.0f, 0.0f, 1.0f);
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
        ID3D11DeviceContext* context)
    {
        Reset();
        if (device == nullptr || context == nullptr ||
            !contextStateGuard_.Initialize(device, context))
        {
            Reset();
            return false;
        }

        device_ = device;
        context_ = context;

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
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, static_cast<UINT>(offsetof(Vertex, r)),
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
                2,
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

        static_assert(sizeof(Vertex) == sizeof(float) * 6);
        static_assert(offsetof(Vertex, r) == sizeof(float) * 2);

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
        const D3D11RingRenderSettings& settings)
    {
        if (vertices_.size() >= kMaximumVertexCount)
        {
            return false;
        }

        const double pixelX = settings.centerX +
            point.x * settings.pixelsPerUnit;
        const double pixelY = settings.centerY +
            point.y * settings.pixelsPerUnit;
        const double normalizedX = pixelX / viewport.Width;
        const double normalizedY = pixelY / viewport.Height;
        if (!std::isfinite(normalizedX) || !std::isfinite(normalizedY))
        {
            return false;
        }

        vertices_.push_back({
            static_cast<float>(normalizedX * 2.0 - 1.0),
            static_cast<float>(1.0 - normalizedY * 2.0),
            static_cast<float>(color.r) / 255.0f,
            static_cast<float>(color.g) / 255.0f,
            static_cast<float>(color.b) / 255.0f,
            static_cast<float>(color.a) / 255.0f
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
            separator.innerRadius <= 0.0 ||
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

        vertices_.clear();
        std::vector<RingVertex> mesh;

        constexpr std::array<RingSegment, 3> segments{
            RingSegment::Health,
            RingSegment::Armor,
            RingSegment::SpecialAbility
        };
        for (std::size_t index = 0; index < segments.size(); ++index)
        {
            const ArcRange segmentArc = GetSegmentArc(segments[index]);
            const double normalizedValue =
                plan.meterFills[index].sweepDegrees / segmentArc.sweepDegrees;
            if (!BuildRingWaveFillTriangleVertices(
                plan.band,
                segmentArc,
                normalizedValue,
                settings.elapsedSeconds,
                settings.phaseOffset,
                settings.subdivisionsAcrossBand,
                mesh) ||
                !AppendMesh(mesh, style.meterColors[index], viewport, settings))
            {
                return false;
            }
        }

        for (const RingSeparatorGeometry& separator : plan.separators)
        {
            if (!AppendSeparator(separator, style.outlineColor, viewport, settings))
            {
                return false;
            }
        }

        for (const RingContourGeometry& contour : plan.contours)
        {
            RingBandGeometry contourBand{};
            if (!std::isfinite(contour.radius) ||
                !std::isfinite(contour.strokeWidth) ||
                contour.radius <= 0.0 ||
                !BuildRingBandGeometry(
                    contour.radius + contour.strokeWidth * 0.5,
                    contour.strokeWidth,
                    contourBand) ||
                !BuildRingArcTriangleVertices(
                    contourBand,
                    ArcRange{ 0.0, kFullCircleDegrees },
                    settings.subdivisionsPerFullCircle,
                    mesh) ||
                !AppendMesh(mesh, style.outlineColor, viewport, settings))
            {
                return false;
            }
        }

        if (vertices_.empty() ||
            vertices_.size() > std::numeric_limits<UINT>::max() / sizeof(Vertex))
        {
            return false;
        }

        std::size_t cpuRedVertices = 0;
        std::size_t cpuGreenVertices = 0;
        std::size_t cpuBlueVertices = 0;
        for (const Vertex& vertex : vertices_)
        {
            if (vertex.r > 0.7f && vertex.g < 0.4f && vertex.b < 0.4f) ++cpuRedVertices;
            if (vertex.g > 0.5f && vertex.r < 0.4f && vertex.b < 0.4f) ++cpuGreenVertices;
            if (vertex.b > 0.5f && vertex.r < 0.4f && vertex.g < 0.4f) ++cpuBlueVertices;
        }
        std::fprintf(stderr, "Ring CPU vertices: red=%zu green=%zu blue=%zu first=(%.3f,%.3f,%.3f,%.3f)\\n",
            cpuRedVertices, cpuGreenVertices, cpuBlueVertices,
            vertices_.front().r, vertices_.front().g, vertices_.front().b, vertices_.front().a);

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
        context_->Draw(static_cast<UINT>(vertices_.size()), 0);

        return contextStateGuard_.End();
    }

    void D3D11RingRenderer::Reset() noexcept
    {
        contextStateGuard_.Reset();
        vertices_.clear();
        vertexBuffer_.Reset();
        depthStencilState_.Reset();
        rasterizerState_.Reset();
        blendState_.Reset();
        inputLayout_.Reset();
        pixelShader_.Reset();
        vertexShader_.Reset();
        context_.Reset();
        device_.Reset();
        initialized_ = false;
    }
}
