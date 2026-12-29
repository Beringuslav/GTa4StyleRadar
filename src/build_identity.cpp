#include "gt4sr/build_identity.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace
{
    constexpr std::uint16_t kDosSignature = 0x5A4D;
    constexpr std::uint32_t kNtSignature = 0x00004550;
    constexpr std::uint16_t kAmd64Machine = 0x8664;
    constexpr std::uint16_t kPe32PlusMagic = 0x020B;

    bool HasRange(std::size_t imageSize, std::size_t offset, std::size_t length) noexcept
    {
        return offset <= imageSize && length <= imageSize - offset;
    }

    std::uint16_t ReadU16(const std::uint8_t* image, std::size_t offset) noexcept
    {
        return static_cast<std::uint16_t>(image[offset]) |
            (static_cast<std::uint16_t>(image[offset + 1]) << 8);
    }

    std::uint32_t ReadU32(const std::uint8_t* image, std::size_t offset) noexcept
    {
        return static_cast<std::uint32_t>(image[offset]) |
            (static_cast<std::uint32_t>(image[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(image[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(image[offset + 3]) << 24);
    }

    bool IsReadableProtection(DWORD protection) noexcept
    {
        if ((protection & PAGE_GUARD) != 0)
        {
            return false;
        }

        const DWORD baseProtection = protection & 0xFF;
        switch (baseProtection)
        {
        case PAGE_READONLY:
        case PAGE_READWRITE:
        case PAGE_WRITECOPY:
        case PAGE_EXECUTE_READ:
        case PAGE_EXECUTE_READWRITE:
        case PAGE_EXECUTE_WRITECOPY:
            return true;
        default:
            return false;
        }
    }
}

namespace gt4sr::runtime
{
    bool PeImageIdentity::IsX64() const noexcept
    {
        return machine == kAmd64Machine && optionalHeaderMagic == kPe32PlusMagic;
    }

    bool ParsePeImageIdentity(
        const std::uint8_t* image,
        std::size_t imageSize,
        PeImageIdentity& identity) noexcept
    {
        identity = {};
        if (image == nullptr || !HasRange(imageSize, 0, 0x40))
        {
            return false;
        }

        if (ReadU16(image, 0) != kDosSignature)
        {
            return false;
        }

        const std::uint32_t ntOffsetValue = ReadU32(image, 0x3C);
        const std::size_t ntOffset = static_cast<std::size_t>(ntOffsetValue);
        if (!HasRange(imageSize, ntOffset, 24))
        {
            return false;
        }

        if (ReadU32(image, ntOffset) != kNtSignature)
        {
            return false;
        }

        const std::size_t coffOffset = ntOffset + 4;
        const std::uint16_t machine = ReadU16(image, coffOffset);
        const std::uint32_t timeDateStamp = ReadU32(image, coffOffset + 4);
        const std::uint16_t optionalHeaderSize = ReadU16(image, coffOffset + 16);
        const std::size_t optionalHeaderOffset = coffOffset + 20;

        if (optionalHeaderSize < 60 ||
            !HasRange(imageSize, optionalHeaderOffset, optionalHeaderSize))
        {
            return false;
        }

        const std::uint16_t optionalHeaderMagic = ReadU16(image, optionalHeaderOffset);
        const std::uint32_t sizeOfImage = ReadU32(image, optionalHeaderOffset + 56);
        if (sizeOfImage == 0)
        {
            return false;
        }

        identity.machine = machine;
        identity.optionalHeaderMagic = optionalHeaderMagic;
        identity.timeDateStamp = timeDateStamp;
        identity.sizeOfImage = sizeOfImage;
        return true;
    }

    bool ReadMainModuleIdentity(PeImageIdentity& identity) noexcept
    {
        identity = {};

        HMODULE module = GetModuleHandleW(nullptr);
        if (module == nullptr)
        {
            return false;
        }

        MEMORY_BASIC_INFORMATION memoryInfo{};
        if (VirtualQuery(module, &memoryInfo, sizeof(memoryInfo)) == 0 ||
            memoryInfo.State != MEM_COMMIT ||
            !IsReadableProtection(memoryInfo.Protect))
        {
            return false;
        }

        const auto regionBase = reinterpret_cast<std::uintptr_t>(memoryInfo.BaseAddress);
        const auto moduleBase = reinterpret_cast<std::uintptr_t>(module);
        if (moduleBase < regionBase ||
            moduleBase - regionBase >= memoryInfo.RegionSize)
        {
            return false;
        }

        const std::size_t available = memoryInfo.RegionSize -
            static_cast<std::size_t>(moduleBase - regionBase);

        PeImageIdentity parsed{};
        if (!ParsePeImageIdentity(
            reinterpret_cast<const std::uint8_t*>(module),
            available,
            parsed) ||
            !parsed.IsX64())
        {
            return false;
        }

        identity = parsed;
        return true;
    }
}
