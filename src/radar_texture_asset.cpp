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
#include <vector>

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

    bool Rgba8Image::TryMeasureAlphaRingBandRatios(
        double& innerRadiusRatio,
        double& outerRadiusRatio) const noexcept
    {
        innerRadiusRatio = 0.0;
        outerRadiusRatio = 0.0;
        if (!IsValid()) return false;
        const std::uint32_t side = std::min(width, height);
        if (side < 8) return false;
        const std::uint32_t cropLeft = (width - side) / 2;
        const std::uint32_t cropTop = (height - side) / 2;
        const double center = (static_cast<double>(side) - 1.0) * 0.5;
        const double radiusLimit = static_cast<double>(side) * 0.5;
        constexpr unsigned int kRayCount = 720;
        constexpr double kStep = 0.5;
        constexpr std::uint8_t kVisibleAlpha = 16;
        constexpr double kPi = 3.14159265358979323846;
        std::vector<double> innerRadii;
        std::vector<double> outerRadii;
        innerRadii.reserve(kRayCount);
        outerRadii.reserve(kRayCount);
        for (unsigned int ray = 0; ray < kRayCount; ++ray)
        {
            const double angle = 2.0 * kPi * ray / kRayCount;
            const double dx = std::cos(angle), dy = std::sin(angle);
            double first = -1.0, last = -1.0;
            bool entered = false;
            for (double distance = 0.0; distance <= radiusLimit; distance += kStep)
            {
                const long x = static_cast<long>(std::lround(center + dx * distance));
                const long y = static_cast<long>(std::lround(center + dy * distance));
                if (x < 0 || y < 0 || x >= static_cast<long>(side) || y >= static_cast<long>(side)) break;
                const std::size_t offset =
                    ((static_cast<std::size_t>(cropTop) + static_cast<std::size_t>(y)) * width +
                     static_cast<std::size_t>(cropLeft) + static_cast<std::size_t>(x)) * 4 + 3;
                const bool visible = pixels[offset] >= kVisibleAlpha;
                if (visible)
                {
                    if (!entered) { first = distance; entered = true; }
                    last = distance;
                }
                else if (entered)
                {
                    break;
                }
            }
            if (first >= 0.0 && last > first)
            {
                innerRadii.push_back(first / radiusLimit);
                outerRadii.push_back(last / radiusLimit);
            }
        }
        if (innerRadii.size() < kRayCount * 9 / 10) return false;
        const auto median = [](std::vector<double>& values) noexcept
        {
            const auto middle = values.begin() + values.size() / 2;
            std::nth_element(values.begin(), middle, values.end());
            return *middle;
        };
        const double inner = median(innerRadii);
        const double outer = median(outerRadii);
        if (!std::isfinite(inner) || !std::isfinite(outer) ||
            inner <= 0.0 || outer >= 1.0 || outer <= inner)
            return false;
        innerRadiusRatio = inner;
        outerRadiusRatio = outer;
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
