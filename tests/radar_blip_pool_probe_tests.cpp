#include "gt4sr/radar_blip_pool_probe.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
    using namespace gt4sr::runtime;

    constexpr std::uint8_t kPoolPointerPattern[] = {
        0x3B, 0x35, 0x00, 0x00, 0x00, 0x00, 0x74, 0x00, 0x48, 0x81, 0xFD
    };
    constexpr std::uint8_t kPossibleCountPattern[] = {
        0xFF, 0xC6, 0x49, 0x83, 0xC6, 0x08, 0x3B, 0x35,
        0x00, 0x00, 0x00, 0x00, 0x7C, 0x9B
    };
    constexpr std::uint8_t kFirstBlipIndexPattern[] = {
        0x8B, 0x44, 0x0A, 0x20, 0x89, 0x01, 0x48, 0x8D, 0x49, 0x04,
        0x49, 0xFF, 0xC8, 0x75, 0xF1, 0xF3, 0xC3, 0x48, 0x63, 0x05
    };
    constexpr std::uint8_t kNorthHandlePattern[] = {
        0x41, 0xB8, 0x07, 0x00, 0x00, 0x00, 0x8B, 0xD0, 0x89, 0x05,
        0x00, 0x00, 0x00, 0x00, 0x41, 0x8D, 0x48, 0xFC
    };
    constexpr std::uint8_t kCenterHandlePattern[] = {
        0x41, 0xB8, 0x06, 0x00, 0x00, 0x00, 0x8B, 0xD0, 0x89, 0x05,
        0x00, 0x00, 0x00, 0x00, 0x41, 0x8D, 0x48, 0xFD
    };

    constexpr std::size_t kImageSize = 0x8000;
    constexpr std::size_t kTextOffset = 0x1000;
    constexpr std::size_t kTextSize = 0x2000;

    int g_failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++g_failures;
        }
    }

    void WritePattern(std::vector<std::uint8_t>& image, std::size_t offset,
        const std::uint8_t* pattern, std::size_t length)
    {
        std::memcpy(image.data() + kTextOffset + offset, pattern, length);
    }

    void WriteRelative(std::vector<std::uint8_t>& image, std::size_t matchOffset,
        std::ptrdiff_t displacementOffset, std::size_t targetOffset)
    {
        const std::uintptr_t imageBase =
            reinterpret_cast<std::uintptr_t>(image.data());
        const std::uintptr_t textBase = imageBase + kTextOffset;
        const std::size_t fieldOffset = static_cast<std::size_t>(
            static_cast<std::ptrdiff_t>(matchOffset) + displacementOffset);
        const std::uintptr_t fieldAddress = textBase + fieldOffset;
        const std::uintptr_t targetAddress = imageBase + targetOffset;
        const std::int32_t displacement = static_cast<std::int32_t>(
            static_cast<std::intptr_t>(targetAddress) -
            static_cast<std::intptr_t>(fieldAddress + sizeof(std::int32_t)));
        std::memcpy(image.data() + kTextOffset + fieldOffset,
            &displacement, sizeof(displacement));
    }

    std::vector<std::uint8_t> MakeValidImage()
    {
        std::vector<std::uint8_t> image(kImageSize, 0xCC);
        WritePattern(image, 0x100, kPoolPointerPattern, sizeof(kPoolPointerPattern));
        WritePattern(image, 0x300, kPossibleCountPattern, sizeof(kPossibleCountPattern));
        WritePattern(image, 0x500, kFirstBlipIndexPattern, sizeof(kFirstBlipIndexPattern));
        WritePattern(image, 0x700, kNorthHandlePattern, sizeof(kNorthHandlePattern));
        WritePattern(image, 0x900, kCenterHandlePattern, sizeof(kCenterHandlePattern));

        WriteRelative(image, 0x100, -4, 0x5000);
        WriteRelative(image, 0x300, 8, 0x5008);
        WriteRelative(image, 0x500, 20, 0x5010);
        WriteRelative(image, 0x700, 10, 0x5018);
        WriteRelative(image, 0x900, 10, 0x5020);
        return image;
    }

    bool Resolve(std::vector<std::uint8_t>& image, RadarBlipPoolProbeResult& result)
    {
        const std::uintptr_t imageBase =
            reinterpret_cast<std::uintptr_t>(image.data());
        const std::uintptr_t textBase = imageBase + kTextOffset;
        return ResolveRadarBlipPoolBindings(
            image.data() + kTextOffset, kTextSize, textBase,
            imageBase, image.size(), result);
    }
}

int main()
{
    RadarBlipPoolProbeResult result{};
    auto image = MakeValidImage();

    Check(Resolve(image, result), "all five unique signatures resolve");
    Check(result.IsReady(), "complete candidate binding set is marked ready");
    Check(result.bindings.poolPointerGlobal ==
        reinterpret_cast<std::uintptr_t>(image.data()) + 0x5000,
        "pool pointer global is resolved from its relative operand");
    Check(result.bindings.possibleCountGlobal ==
        reinterpret_cast<std::uintptr_t>(image.data()) + 0x5008,
        "pool capacity global is resolved");
    Check(result.bindings.firstBlipIndexGlobal ==
        reinterpret_cast<std::uintptr_t>(image.data()) + 0x5010,
        "first-blip index global is resolved");
    Check(result.bindings.northBlipHandleGlobal ==
        reinterpret_cast<std::uintptr_t>(image.data()) + 0x5018,
        "north blip handle global is resolved");
    Check(result.bindings.centerBlipHandleGlobal ==
        reinterpret_cast<std::uintptr_t>(image.data()) + 0x5020,
        "center blip handle global is resolved");

    auto missing = MakeValidImage();
    missing[kTextOffset + 0x900] = 0x90;
    Check(!Resolve(missing, result), "missing signature is rejected");
    Check(result.status == RadarBlipPoolProbeStatus::MissingSignature,
        "missing signature has a distinct fail-closed status");

    auto ambiguous = MakeValidImage();
    WritePattern(ambiguous, 0xA00, kCenterHandlePattern, sizeof(kCenterHandlePattern));
    WriteRelative(ambiguous, 0xA00, 10, 0x5028);
    Check(!Resolve(ambiguous, result), "duplicate signature is rejected");
    Check(result.status == RadarBlipPoolProbeStatus::AmbiguousSignature,
        "ambiguous signature has a distinct fail-closed status");

    auto invalidTarget = MakeValidImage();
    WriteRelative(invalidTarget, 0x300, 8, 0x9000);
    Check(!Resolve(invalidTarget, result), "relative target outside image is rejected");
    Check(result.status == RadarBlipPoolProbeStatus::InvalidRelativeTarget,
        "invalid relative target has a distinct fail-closed status");

    auto invalidInput = MakeValidImage();
    const auto imageBase = reinterpret_cast<std::uintptr_t>(invalidInput.data());
    Check(!ResolveRadarBlipPoolBindings(nullptr, kTextSize,
        imageBase + kTextOffset, imageBase, invalidInput.size(), result),
        "null executable section is rejected");
    Check(result.status == RadarBlipPoolProbeStatus::InvalidInput,
        "invalid input has a distinct status");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " radar blip pool probe test(s) failed.\n";
        return 1;
    }

    std::cout << "All radar blip pool probe tests passed.\n";
    return 0;
}
