#include "gt4sr/radar_texture_asset.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace gt4sr::assets
{
    namespace
    {
        using Microsoft::WRL::ComPtr;

        class ComApartment final
        {
        public:
            ComApartment() noexcept
                : result_(CoInitializeEx(nullptr, COINIT_MULTITHREADED))
            {
            }

            ~ComApartment()
            {
                if (SUCCEEDED(result_))
                {
                    CoUninitialize();
                }
            }

            bool IsUsable() const noexcept
            {
                return SUCCEEDED(result_) || result_ == RPC_E_CHANGED_MODE;
            }

        private:
            HRESULT result_;
        };
    }

    bool Rgba8Image::TryMeasureWhiteMeterFieldRadiusRatio(
        double& ratio) const noexcept
    {
        ratio = 0.0;
        if (!IsValid())
        {
            return false;
        }

        const std::uint32_t side = std::min(width, height);
        if (side < 4)
        {
            return false;
        }

        const std::uint32_t cropLeft = (width - side) / 2;
        const std::uint32_t cropTop = (height - side) / 2;
        const double center = (static_cast<double>(side) - 1.0) * 0.5;
        const double radiusLimit = static_cast<double>(side) * 0.5;

        const auto isWhiteFieldPixel = [&](long x, long y) noexcept
        {
            if (x < 0 || y < 0 ||
                x >= static_cast<long>(side) ||
                y >= static_cast<long>(side))
            {
                return false;
            }

            const std::size_t offset =
                ((static_cast<std::size_t>(cropTop) + static_cast<std::size_t>(y)) *
                    width +
                 static_cast<std::size_t>(cropLeft) + static_cast<std::size_t>(x)) * 4;
            if (pixels[offset + 3] == 0)
            {
                return false;
            }

            const double whiteLevel =
                (0.2126 * pixels[offset] +
                 0.7152 * pixels[offset + 1] +
                 0.0722 * pixels[offset + 2]) / 255.0;
            return whiteLevel > 0.72;
        };

        if (!isWhiteFieldPixel(
            static_cast<long>(std::lround(center)),
            static_cast<long>(std::lround(center))))
        {
            return false;
        }

        constexpr unsigned int kRayCount = 720;
        constexpr double kRadialStepPixels = 0.5;
        constexpr double kPi = 3.14159265358979323846;
        double furthestConnectedRadius = 0.0;

        for (unsigned int ray = 0; ray < kRayCount; ++ray)
        {
            const double angle =
                (2.0 * kPi * static_cast<double>(ray)) /
                static_cast<double>(kRayCount);
            const double directionX = std::cos(angle);
            const double directionY = std::sin(angle);
            double connectedRadius = 0.0;

            for (double distance = kRadialStepPixels;
                 distance <= radiusLimit;
                 distance += kRadialStepPixels)
            {
                const long x = static_cast<long>(
                    std::lround(center + directionX * distance));
                const long y = static_cast<long>(
                    std::lround(center + directionY * distance));
                if (!isWhiteFieldPixel(x, y))
                {
                    break;
                }
                connectedRadius = distance;
            }

            furthestConnectedRadius =
                std::max(furthestConnectedRadius, connectedRadius);
        }

        const double measuredRatio = furthestConnectedRadius / radiusLimit;
        if (!std::isfinite(measuredRatio) ||
            measuredRatio <= 0.05 ||
            measuredRatio >= 1.0)
        {
            return false;
        }

        ratio = measuredRatio;
        return true;
    }

    bool Rgba8Image::TryResolveWhiteMeterFieldRadiusRatio(
        double& ratio,
        bool& usedCanonicalFallback) const noexcept
    {
        ratio = 0.0;
        usedCanonicalFallback = false;

        // This is the pre-measurement acceptance rule used by the earlier
        // working renderer. A missing alpha silhouette or visible white field
        // is still a hard failure; only radius estimation receives a fallback.
        if (!HasUsableDiscMask())
        {
            return false;
        }

        if (TryMeasureWhiteMeterFieldRadiusRatio(ratio))
        {
            return true;
        }

        // The 0.736 ratio was previously measured from the canonical
        // radardisc.png artwork and is independent of the GTA V executable.
        constexpr double kCanonicalRadardiscMeterFieldRadiusRatio = 0.736;
        ratio = kCanonicalRadardiscMeterFieldRadiusRatio;
        usedCanonicalFallback = true;
        return true;
    }

    bool LoadPngRgba8(
        const std::wstring& path,
        Rgba8Image& image,
        bool requireUsableAlphaMask) noexcept
    {
        image = {};
        if (path.empty())
        {
            return false;
        }

        try
        {
            ComApartment apartment;
            if (!apartment.IsUsable())
            {
                return false;
            }

            ComPtr<IWICImagingFactory> factory;
            if (FAILED(CoCreateInstance(
                CLSID_WICImagingFactory,
                nullptr,
                CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(factory.GetAddressOf()))))
            {
                return false;
            }

            ComPtr<IWICBitmapDecoder> decoder;
            if (FAILED(factory->CreateDecoderFromFilename(
                path.c_str(),
                nullptr,
                GENERIC_READ,
                WICDecodeMetadataCacheOnDemand,
                decoder.GetAddressOf())))
            {
                return false;
            }

            GUID containerFormat{};
            if (FAILED(decoder->GetContainerFormat(&containerFormat)) ||
                containerFormat != GUID_ContainerFormatPng)
            {
                return false;
            }

            ComPtr<IWICBitmapFrameDecode> frame;
            if (FAILED(decoder->GetFrame(0, frame.GetAddressOf())))
            {
                return false;
            }

            UINT width = 0;
            UINT height = 0;
            if (FAILED(frame->GetSize(&width, &height)) ||
                width == 0 || height == 0 ||
                width > 16384 || height > 16384)
            {
                return false;
            }

            const std::uint64_t byteCount =
                static_cast<std::uint64_t>(width) * height * 4ull;
            if (byteCount == 0 ||
                byteCount > 256ull * 1024ull * 1024ull ||
                byteCount > (std::numeric_limits<UINT>::max)())
            {
                return false;
            }

            ComPtr<IWICFormatConverter> converter;
            if (FAILED(factory->CreateFormatConverter(
                converter.GetAddressOf())) ||
                FAILED(converter->Initialize(
                    frame.Get(),
                    GUID_WICPixelFormat32bppRGBA,
                    WICBitmapDitherTypeNone,
                    nullptr,
                    0.0,
                    WICBitmapPaletteTypeCustom)))
            {
                return false;
            }

            Rgba8Image decoded{};
            decoded.width = width;
            decoded.height = height;
            decoded.pixels.resize(static_cast<std::size_t>(byteCount));

            const UINT stride = width * 4u;
            if (FAILED(converter->CopyPixels(
                nullptr,
                stride,
                static_cast<UINT>(byteCount),
                decoded.pixels.data())) ||
                !decoded.IsValid() ||
                (requireUsableAlphaMask && !decoded.HasUsableAlphaMask()))
            {
                return false;
            }

            image = std::move(decoded);
            return true;
        }
        catch (...)
        {
            image = {};
            return false;
        }
    }
}
