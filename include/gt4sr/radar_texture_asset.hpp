#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gt4sr::assets
{
    struct Rgba8Image
    {
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        std::vector<std::uint8_t> pixels;

        bool IsValid() const noexcept
        {
            if (width == 0 || height == 0 || width > 4096 || height > 4096)
            {
                return false;
            }

            const std::uint64_t pixelCount =
                static_cast<std::uint64_t>(width) * height;
            return pixelCount <= (64ull * 1024ull * 1024ull) / 4ull &&
                pixels.size() == static_cast<std::size_t>(pixelCount * 4ull);
        }

        bool IsSquare() const noexcept
        {
            return IsValid() && width == height;
        }

        bool HasUsableAlphaMask() const noexcept
        {
            if (!IsValid())
            {
                return false;
            }

            bool hasTransparentPixel = false;
            bool hasVisiblePixel = false;
            for (std::size_t offset = 3; offset < pixels.size(); offset += 4)
            {
                const std::uint8_t alpha = pixels[offset];
                hasTransparentPixel = hasTransparentPixel || alpha == 0;
                hasVisiblePixel = hasVisiblePixel || alpha != 0;
                if (hasTransparentPixel && hasVisiblePixel)
                {
                    return true;
                }
            }
            return false;
        }
    };

    // Decodes a PNG into straight-alpha RGBA8 pixels using Windows Imaging
    // Component. Only bounded, square images with both transparent and visible
    // pixels are accepted as radar alpha masks.
    bool LoadPngRgba8(
        const std::wstring& path,
        Rgba8Image& image) noexcept;
}
