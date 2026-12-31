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
            if (width == 0 || height == 0 || width > 16384 || height > 16384)
            {
                return false;
            }

            const std::uint64_t pixelCount =
                static_cast<std::uint64_t>(width) * height;
            return pixelCount <= (256ull * 1024ull * 1024ull) / 4ull &&
                pixels.size() == static_cast<std::size_t>(pixelCount * 4ull);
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

        // Match the shader's smoothstep(0.72, 0.96, luminance) white-field test.
        // White RGB in transparent pixels does not count as a usable meter field.
        bool HasUsableWhiteMeterField() const noexcept
        {
            if (!IsValid())
            {
                return false;
            }

            for (std::size_t offset = 0; offset < pixels.size(); offset += 4)
            {
                if (pixels[offset + 3] == 0)
                {
                    continue;
                }

                const double whiteLevel =
                    (0.2126 * pixels[offset] +
                     0.7152 * pixels[offset + 1] +
                     0.0722 * pixels[offset + 2]) / 255.0;
                if (whiteLevel > 0.72)
                {
                    return true;
                }
            }
            return false;
        }

        bool HasUsableDiscMask() const noexcept
        {
            return HasUsableAlphaMask() && HasUsableWhiteMeterField();
        }

        // Measures the outer radius of the center-connected white meter field
        // in the centered square UV crop used by the D3D11 renderer.
        bool TryMeasureWhiteMeterFieldRadiusRatio(double& ratio) const noexcept;

        // Retains the earlier accepted alpha/white-field asset contract. If the
        // runtime estimator cannot measure that valid artwork, use the
        // previously established normalized ratio for the canonical radardisc.
        bool TryResolveWhiteMeterFieldRadiusRatio(
            double& ratio,
            bool& usedCanonicalFallback) const noexcept;
    };

    // Decodes a PNG into straight-alpha RGBA8 pixels using Windows Imaging
    // Component. Bounded RGBA images with both transparent and visible pixels are accepted.
    bool LoadPngRgba8(
        const std::wstring& path,
        Rgba8Image& image,
        bool requireUsableAlphaMask = true) noexcept;
}
