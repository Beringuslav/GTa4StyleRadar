#include "gt4sr/build_identity.hpp"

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
}

int main()
{
    using gt4sr::runtime::ParsePeImageIdentity;
    using gt4sr::runtime::PeImageIdentity;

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

    Check(gt4sr::runtime::ReadMainModuleIdentity(identity),
        "current test process main module headers are readable");
    Check(identity.IsX64(),
        "current test process is identified as x64");
    Check(identity.sizeOfImage != 0,
        "current test process image size is available");

    if (failures != 0)
    {
        std::cerr << failures << " build identity test(s) failed.\n";
        return 1;
    }

    std::cout << "All PE build identity tests passed.\n";
    return 0;
}
