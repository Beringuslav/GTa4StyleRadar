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

    if (!Check(image.IsSquare() && image.width == 4 && image.height == 4,
        "decoded alpha mask has the expected bounded square dimensions") ||
        !Check(image.HasUsableAlphaMask(),
            "decoded PNG retains both transparent and visible alpha pixels"))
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
