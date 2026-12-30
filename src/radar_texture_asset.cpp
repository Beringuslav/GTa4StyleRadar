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

    bool LoadPngRgba8(
        const std::wstring& path,
        Rgba8Image& image) noexcept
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
                width != height || width > 4096 || height > 4096)
            {
                return false;
            }

            const std::uint64_t byteCount =
                static_cast<std::uint64_t>(width) * height * 4ull;
            if (byteCount == 0 ||
                byteCount > 64ull * 1024ull * 1024ull ||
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
                !decoded.HasUsableAlphaMask())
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
