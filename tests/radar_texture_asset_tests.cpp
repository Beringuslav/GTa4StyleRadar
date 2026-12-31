#include "gt4sr/radar_texture_asset.hpp"

#include <filesystem>
#include <iostream>

namespace
{
    bool Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
        }
        return condition;
    }
}

int main()
{
    const std::filesystem::path fixturePath(GT4SR_TEST_PNG_PATH);
    gt4sr::assets::Rgba8Image image;
    if (!Check(gt4sr::assets::LoadPngRgba8(fixturePath.wstring(), image),
        "WIC decodes the PNG alpha-mask fixture"))
    {
        return 1;
    }

    if (!Check(image.IsValid() && image.width == 4 && image.height == 4,
        "decoded image has the expected dimensions") ||
        !Check(image.HasUsableAlphaMask(),
            "decoded PNG retains both transparent and visible alpha pixels") ||
        !Check(image.HasUsableWhiteMeterField(),
            "decoded PNG retains a nontransparent white meter field") ||
        !Check(image.HasUsableDiscMask(),
            "decoded PNG satisfies the combined disc silhouette and white-field contract"))
    {
        return 1;
    }

    const auto alphaAt = [&](std::size_t x, std::size_t y)
    {
        return image.pixels[(y * image.width + x) * 4 + 3];
    };
    if (!Check(alphaAt(3, 0) == 0,
        "WIC preserves fully transparent pixels in the top-right quadrant") ||
        !Check(alphaAt(0, 0) == 255,
            "WIC preserves opaque pixels in the top-left quadrant") ||
        !Check(alphaAt(3, 3) == 255,
            "WIC preserves opaque pixels in the bottom-right quadrant"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image lowAlphaWhiteField;
    lowAlphaWhiteField.width = 2;
    lowAlphaWhiteField.height = 1;
    lowAlphaWhiteField.pixels = {
        255, 255, 255, 35, 0, 0, 0, 0
    };
    if (!Check(lowAlphaWhiteField.HasUsableAlphaMask(),
        "low-alpha white field retains a usable artwork silhouette") ||
        !Check(lowAlphaWhiteField.HasUsableWhiteMeterField(),
            "white RGB field with source alpha 35 remains detectable") ||
        !Check(lowAlphaWhiteField.HasUsableDiscMask(),
            "the actual radardisc low-alpha white-field pattern passes validation"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image alphaOnly;
    alphaOnly.width = 2;
    alphaOnly.height = 1;
    alphaOnly.pixels = { 0, 0, 0, 255, 0, 0, 0, 0 };
    if (!Check(alphaOnly.HasUsableAlphaMask(),
        "alpha-only black silhouette remains a valid alpha mask") ||
        !Check(!alphaOnly.HasUsableDiscMask(),
            "alpha-only silhouette without a white RGB field is rejected"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image transparentWhite;
    transparentWhite.width = 2;
    transparentWhite.height = 1;
    transparentWhite.pixels = { 255, 255, 255, 0, 0, 0, 0, 255 };
    if (!Check(!transparentWhite.HasUsableDiscMask(),
        "transparent white RGB cannot satisfy the visible meter-field requirement"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image nonSquare;
    nonSquare.width = 8;
    nonSquare.height = 4;
    nonSquare.pixels.resize(8u * 4u * 4u, 0x7f);
    if (!Check(nonSquare.IsValid(),
        "non-square source images are accepted") )
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image fourK;
    fourK.width = 4096;
    fourK.height = 4096;
    fourK.pixels.resize(4096ull * 4096ull * 4ull, 0);
    if (!Check(fourK.IsValid(),
        "4K square texture dimensions are supported"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image centralWhiteField;
    centralWhiteField.width = 11;
    centralWhiteField.height = 11;
    centralWhiteField.pixels.resize(11u * 11u * 4u);
    for (std::size_t offset = 0; offset < centralWhiteField.pixels.size(); offset += 4)
    {
        centralWhiteField.pixels[offset + 0] = 0;
        centralWhiteField.pixels[offset + 1] = 0;
        centralWhiteField.pixels[offset + 2] = 0;
        centralWhiteField.pixels[offset + 3] = 255;
    }
    // Preserve a transparent edge pixel so this synthetic image exercises the
    // same alpha-silhouette contract as the installed disc artwork.
    centralWhiteField.pixels[3] = 0;
    for (std::size_t y = 2; y <= 8; ++y)
    {
        for (std::size_t x = 2; x <= 8; ++x)
        {
            const std::size_t offset = (y * 11 + x) * 4;
            centralWhiteField.pixels[offset + 0] = 255;
            centralWhiteField.pixels[offset + 1] = 255;
            centralWhiteField.pixels[offset + 2] = 255;
            centralWhiteField.pixels[offset + 3] = 35;
        }
    }
    double measuredFieldRadius = 0.0;
    if (!Check(centralWhiteField.TryMeasureWhiteMeterFieldRadiusRatio(
        measuredFieldRadius),
        "center-connected white meter field radius is measured") ||
        !Check(measuredFieldRadius > 0.80 && measuredFieldRadius < 0.84,
            "measured radius follows the connected source field rather than a fixed PNG size"))
    {
        return 1;
    }
    const double expectedMeasuredFieldRadius = measuredFieldRadius;

    gt4sr::assets::Rgba8Image missingCenterField = centralWhiteField;
    const std::size_t centerOffset = (5u * 11u + 5u) * 4u;
    missingCenterField.pixels[centerOffset + 0] = 0;
    missingCenterField.pixels[centerOffset + 1] = 0;
    missingCenterField.pixels[centerOffset + 2] = 0;
    if (!Check(!missingCenterField.TryMeasureWhiteMeterFieldRadiusRatio(
        measuredFieldRadius),
        "field measurement rejects an artwork without a white center"))
    {
        return 1;
    }

    bool usedCanonicalFallback = false;
    double resolvedFieldRadius = 0.0;
    if (!Check(missingCenterField.HasUsableDiscMask(),
        "the image still passes the earlier alpha and visible-white-field contract") ||
        !Check(missingCenterField.TryResolveWhiteMeterFieldRadiusRatio(
            resolvedFieldRadius, usedCanonicalFallback),
            "a valid earlier-contract asset remains usable when radius estimation fails") ||
        !Check(usedCanonicalFallback,
            "the legacy radius is explicitly identified as a fallback") ||
        !Check(resolvedFieldRadius == 0.736,
            "the canonical artwork fallback restores the previously used radius"))
    {
        return 1;
    }

    usedCanonicalFallback = false;
    resolvedFieldRadius = 0.0;
    if (!Check(centralWhiteField.TryResolveWhiteMeterFieldRadiusRatio(
        resolvedFieldRadius, usedCanonicalFallback),
        "a measurable white field resolves without fallback") ||
        !Check(!usedCanonicalFallback,
            "successful runtime measurement does not use the fallback") ||
        !Check(resolvedFieldRadius == expectedMeasuredFieldRadius,
            "resolved radius matches the runtime measurement"))
    {
        return 1;
    }

    usedCanonicalFallback = false;
    resolvedFieldRadius = 0.0;
    if (!Check(!alphaOnly.TryResolveWhiteMeterFieldRadiusRatio(
        resolvedFieldRadius, usedCanonicalFallback),
        "an alpha-only silhouette without a visible white field remains rejected") ||
        !Check(resolvedFieldRadius == 0.0 && !usedCanonicalFallback,
            "rejected artwork does not receive a fallback radius"))
    {
        return 1;
    }

    gt4sr::assets::Rgba8Image invalid;
    if (!Check(!gt4sr::assets::LoadPngRgba8(L"", invalid),
        "empty asset path is rejected") ||
        !Check(!invalid.IsValid(),
            "failed PNG load clears the output image") ||
        !Check(!gt4sr::assets::LoadPngRgba8(
            L"GTa4StyleRadar_missing_alpha_mask.png", invalid),
            "missing PNG file is rejected"))
    {
        return 1;
    }

    std::cout << "All radar texture asset tests passed.\n";
    return 0;
}
