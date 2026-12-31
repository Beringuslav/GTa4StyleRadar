#include "gt4sr/build_identity.hpp"
#include "gt4sr/detail/image_region_validation.hpp"
#include <array>
#include <limits>

#include <cstdint>
#include <iostream>
#include <vector>

namespace
{
    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    void WriteU16(std::vector<std::uint8_t>& image, std::size_t offset, std::uint16_t value)
    {
        image[offset] = static_cast<std::uint8_t>(value & 0xFF);
        image[offset + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFF);
    }

    void WriteU32(std::vector<std::uint8_t>& image, std::size_t offset, std::uint32_t value)
    {
        image[offset] = static_cast<std::uint8_t>(value & 0xFF);
        image[offset + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFF);
        image[offset + 2] = static_cast<std::uint8_t>((value >> 16) & 0xFF);
        image[offset + 3] = static_cast<std::uint8_t>((value >> 24) & 0xFF);
    }

    std::vector<std::uint8_t> MakePeImage(
        std::uint16_t machine = 0x8664,
        std::uint16_t optionalMagic = 0x020B,
        std::uint16_t optionalSize = 0xF0)
    {
        std::vector<std::uint8_t> image(512, 0);
        WriteU16(image, 0, 0x5A4D);
        WriteU32(image, 0x3C, 0x80);
        WriteU32(image, 0x80, 0x00004550);
        WriteU16(image, 0x84, machine);
        WriteU32(image, 0x88, 0x12345678);
        WriteU16(image, 0x94, optionalSize);
        WriteU16(image, 0x98, optionalMagic);
        WriteU32(image, 0x98 + 56, 0x00100000);
        return image;
    }

    std::vector<std::uint8_t> MakePeImageWithTextSection()
    {
        std::vector<std::uint8_t> image(0x400, 0);
        WriteU16(image, 0, 0x5A4D);
        WriteU32(image, 0x3C, 0x80);
        WriteU32(image, 0x80, 0x00004550);
        WriteU16(image, 0x84, 0x8664);
        WriteU16(image, 0x86, 1);
        WriteU32(image, 0x88, 0x87654321);
        WriteU16(image, 0x94, 0xF0);
        WriteU16(image, 0x98, 0x020B);
        WriteU32(image, 0x98 + 56, 0x400);

        const std::size_t section = 0x98 + 0xF0;
        image[section + 0] = '.';
        image[section + 1] = 't';
        image[section + 2] = 'e';
        image[section + 3] = 'x';
        image[section + 4] = 't';
        WriteU32(image, section + 8, 0x20);
        WriteU32(image, section + 12, 0x200);
        WriteU32(image, section + 16, 0x20);
        WriteU32(image, section + 36, 0x60000020);

        image[0x200] = 0x48;
        image[0x201] = 0x89;
        image[0x202] = 0x5C;
        image[0x203] = 0x24;
        return image;
    }
}

int main()
{
    using namespace gt4sr::runtime;

    auto image = MakePeImage();
    PeImageIdentity identity{};

    Check(ParsePeImageIdentity(image.data(), image.size(), identity),
        "valid in-memory PE image parses");
    Check(identity.IsX64(),
        "AMD64 PE32+ image is identified as x64");
    Check(identity.machine == 0x8664,
        "machine type is extracted");
    Check(identity.optionalHeaderMagic == 0x020B,
        "PE32+ optional header magic is extracted");
    Check(identity.timeDateStamp == 0x12345678,
        "PE timestamp is extracted");
    Check(identity.sizeOfImage == 0x00100000,
        "SizeOfImage is extracted");

    auto x86Image = MakePeImage(0x014C, 0x010B);
    Check(ParsePeImageIdentity(x86Image.data(), x86Image.size(), identity),
        "valid x86 PE image still parses");
    Check(!identity.IsX64(),
        "x86 image is not accepted as x64");

    image = MakePeImage();
    WriteU16(image, 0, 0);
    Check(!ParsePeImageIdentity(image.data(), image.size(), identity),
        "invalid DOS signature is rejected");

    image = MakePeImage();
    WriteU32(image, 0x3C, 0xFFFFFFF0);
    Check(!ParsePeImageIdentity(image.data(), image.size(), identity),
        "out-of-range NT header offset is rejected");

    image = MakePeImage();
    WriteU32(image, 0x80, 0);
    Check(!ParsePeImageIdentity(image.data(), image.size(), identity),
        "invalid NT signature is rejected");

    image = MakePeImage(0x8664, 0x020B, 0x20);
    Check(!ParsePeImageIdentity(image.data(), image.size(), identity),
        "truncated optional header is rejected");

    image = MakePeImage();
    WriteU32(image, 0x98 + 56, 0);
    Check(!ParsePeImageIdentity(image.data(), image.size(), identity),
        "zero image size is rejected");

    Check(!ParsePeImageIdentity(nullptr, 0, identity),
        "null image pointer is rejected");

    auto imageWithSection = MakePeImageWithTextSection();
    PeSectionView section{};
    Check(FindPeSection(imageWithSection.data(), imageWithSection.size(),
        ".text", section),
        "PE text section is found");
    Check(section.data == imageWithSection.data() + 0x200 &&
          section.size == 0x20 && section.virtualAddress == 0x200,
        "PE text section view uses mapped virtual address and size");
    Check(section.characteristics == 0x60000020 && section.IsExecutable(),
        "PE section characteristics identify executable code");
    section.characteristics = 0x40000040;
    Check(!section.IsExecutable(),
        "PE section without IMAGE_SCN_MEM_EXECUTE is not executable");
    Check(!FindPeSection(imageWithSection.data(), imageWithSection.size(),
        ".rdata", section),
        "missing PE section is rejected");

    imageWithSection = MakePeImageWithTextSection();
    const std::size_t sectionHeader = 0x98 + 0xF0;
    WriteU32(imageWithSection, sectionHeader + 12, 0x3F0);
    Check(!FindPeSection(imageWithSection.data(), imageWithSection.size(),
        ".text", section),
        "out-of-range PE section is rejected");

    using gt4sr::runtime::detail::ImageMemoryRegionView;
    const std::array<ImageMemoryRegionView, 2> adjacentExecutableRegions{{
        { 0x1000, 0x1000, 0x1000, true, true, true, true },
        { 0x2000, 0x1000, 0x1000, true, true, true, true }
    }};
    const auto queryAdjacentRegions = [&adjacentExecutableRegions](
        std::uintptr_t address, ImageMemoryRegionView& region) noexcept
    {
        for (const auto& candidate : adjacentExecutableRegions)
        {
            if (candidate.size != 0 &&
                address >= candidate.baseAddress &&
                address - candidate.baseAddress < candidate.size)
            {
                region = candidate;
                return true;
            }
        }
        return false;
    };
    Check(gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryAdjacentRegions),
        "executable image section may span adjacent VirtualQuery regions");

    const std::array<ImageMemoryRegionView, 2> gappedRegions{{
        adjacentExecutableRegions[0],
        { 0x2100, 0x1000, 0x1000, true, true, true, true }
    }};
    const auto queryGappedRegions = [&gappedRegions](
        std::uintptr_t address, ImageMemoryRegionView& region) noexcept
    {
        for (const auto& candidate : gappedRegions)
        {
            if (candidate.size != 0 &&
                address >= candidate.baseAddress &&
                address - candidate.baseAddress < candidate.size)
            {
                region = candidate;
                return true;
            }
        }
        return false;
    };
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryGappedRegions),
        "gap between image regions is rejected");

    auto invalidRegions = adjacentExecutableRegions;
    const auto queryInvalidRegions = [&invalidRegions](
        std::uintptr_t address, ImageMemoryRegionView& region) noexcept
    {
        for (const auto& candidate : invalidRegions)
        {
            if (candidate.size != 0 &&
                address >= candidate.baseAddress &&
                address - candidate.baseAddress < candidate.size)
            {
                region = candidate;
                return true;
            }
        }
        return false;
    };
    invalidRegions[1].image = false;
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryInvalidRegions),
        "non-image region inside executable section is rejected");
    invalidRegions[1] = adjacentExecutableRegions[1];
    invalidRegions[1].executable = false;
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryInvalidRegions),
        "non-executable region inside executable section is rejected");
    invalidRegions[1] = adjacentExecutableRegions[1];
    invalidRegions[1].readable = false;
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryInvalidRegions),
        "unreadable region inside executable section is rejected");
    invalidRegions[1] = adjacentExecutableRegions[1];
    invalidRegions[1].allocationBase = 0x9000;
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryInvalidRegions),
        "region from another image allocation is rejected");
    invalidRegions[1] = adjacentExecutableRegions[1];
    invalidRegions[1].committed = false;
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        0x1800, 0x1000, 0x1000, queryInvalidRegions),
        "uncommitted region inside executable section is rejected");
    Check(!gt4sr::runtime::detail::IsRangeCoveredByExecutableImageRegions(
        std::numeric_limits<std::uintptr_t>::max() - 3, 8, 0x1000,
        queryAdjacentRegions),
        "overflowing executable section range is rejected");

    Check(ReadMainModuleIdentity(identity),
        "current test process main module headers are readable");
    Check(identity.IsX64(),
        "current test process is identified as x64");
    Check(identity.sizeOfImage != 0,
        "current test process image size is available");

    Check(ReadMainModuleSection(".text", section),
        "current test process text section is readable");
    Check(section.data != nullptr && section.size != 0,
        "current process text section view is populated");
    Check(section.IsExecutable(),
        "current process text section has executable PE characteristics");

    if (failures != 0)
    {
        std::cerr << failures << " build identity test(s) failed.\n";
        return 1;
    }

    std::cout << "All PE build identity tests passed.\n";
    return 0;
}
