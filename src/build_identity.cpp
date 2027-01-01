#include "gt4sr/build_identity.hpp"
#include "gt4sr/detail/image_region_validation.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <winver.h>

#include <vector>

namespace
{
    constexpr std::uint16_t kDosSignature = 0x5A4D;
    constexpr std::uint32_t kNtSignature = 0x00004550;
    constexpr std::uint16_t kAmd64Machine = 0x8664;
    constexpr std::uint16_t kPe32PlusMagic = 0x020B;
    constexpr std::size_t kSectionHeaderSize = 40;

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

    bool IsExecutableProtection(DWORD protection) noexcept
    {
        if ((protection & PAGE_GUARD) != 0)
        {
            return false;
        }
        const DWORD baseProtection = protection & 0xFF;
        return baseProtection == PAGE_EXECUTE_READ ||
            baseProtection == PAGE_EXECUTE_READWRITE ||
            baseProtection == PAGE_EXECUTE_WRITECOPY;
    }

    bool ReadNtHeaderOffsets(
        const std::uint8_t* image,
        std::size_t imageSize,
        std::size_t& coffOffset,
        std::size_t& optionalHeaderOffset,
        std::uint16_t& numberOfSections,
        std::uint16_t& optionalHeaderSize) noexcept
    {
        if (image == nullptr || !HasRange(imageSize, 0, 0x40) ||
            ReadU16(image, 0) != kDosSignature)
        {
            return false;
        }

        const std::size_t ntOffset = static_cast<std::size_t>(ReadU32(image, 0x3C));
        if (!HasRange(imageSize, ntOffset, 24) ||
            ReadU32(image, ntOffset) != kNtSignature)
        {
            return false;
        }

        coffOffset = ntOffset + 4;
        numberOfSections = ReadU16(image, coffOffset + 2);
        optionalHeaderSize = ReadU16(image, coffOffset + 16);
        optionalHeaderOffset = coffOffset + 20;

        return optionalHeaderSize >= 60 &&
            HasRange(imageSize, optionalHeaderOffset, optionalHeaderSize);
    }
}

namespace gt4sr::runtime
{
    bool ReadMainModuleExecutableFileVersion(ExecutableFileVersion& version) noexcept
    {
        version = {};
        std::vector<wchar_t> modulePath(32768);
        const DWORD pathLength = GetModuleFileNameW(
            nullptr, modulePath.data(), static_cast<DWORD>(modulePath.size()));
        if (pathLength == 0 || pathLength >= modulePath.size())
        {
            return false;
        }

        DWORD ignored = 0;
        const DWORD versionSize = GetFileVersionInfoSizeW(modulePath.data(), &ignored);
        if (versionSize == 0)
        {
            return false;
        }

        std::vector<std::uint8_t> versionData(versionSize);
        if (!GetFileVersionInfoW(
            modulePath.data(), 0, versionSize, versionData.data()))
        {
            return false;
        }

        void* rawFixedInfo = nullptr;
        UINT fixedInfoSize = 0;
        if (!VerQueryValueW(
            versionData.data(), L"\\",
            &rawFixedInfo, &fixedInfoSize) ||
            rawFixedInfo == nullptr ||
            fixedInfoSize < sizeof(VS_FIXEDFILEINFO))
        {
            return false;
        }

        const auto* fixedInfo = static_cast<const VS_FIXEDFILEINFO*>(rawFixedInfo);
        if (fixedInfo->dwSignature != VS_FFI_SIGNATURE)
        {
            return false;
        }

        version.major = HIWORD(fixedInfo->dwFileVersionMS);
        version.minor = LOWORD(fixedInfo->dwFileVersionMS);
        version.build = HIWORD(fixedInfo->dwFileVersionLS);
        version.revision = LOWORD(fixedInfo->dwFileVersionLS);
        return true;
    }

    bool PeSectionView::IsExecutable() const noexcept
    {
        constexpr std::uint32_t imageScnMemExecute = 0x20000000;
        return (characteristics & imageScnMemExecute) != 0;
    }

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
        std::size_t coffOffset = 0;
        std::size_t optionalHeaderOffset = 0;
        std::uint16_t numberOfSections = 0;
        std::uint16_t optionalHeaderSize = 0;
        if (!ReadNtHeaderOffsets(
            image, imageSize, coffOffset, optionalHeaderOffset,
            numberOfSections, optionalHeaderSize))
        {
            return false;
        }

        (void)numberOfSections;
        (void)optionalHeaderSize;

        const std::uint16_t machine = ReadU16(image, coffOffset);
        const std::uint32_t timeDateStamp = ReadU32(image, coffOffset + 4);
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

    bool FindPeSection(
        const std::uint8_t* image,
        std::size_t imageSize,
        std::string_view sectionName,
        PeSectionView& section) noexcept
    {
        section = {};
        if (sectionName.empty() || sectionName.size() > 8)
        {
            return false;
        }

        std::size_t coffOffset = 0;
        std::size_t optionalHeaderOffset = 0;
        std::uint16_t numberOfSections = 0;
        std::uint16_t optionalHeaderSize = 0;
        if (!ReadNtHeaderOffsets(
            image, imageSize, coffOffset, optionalHeaderOffset,
            numberOfSections, optionalHeaderSize))
        {
            return false;
        }

        (void)optionalHeaderOffset;
        const std::size_t sectionTableOffset = coffOffset + 20 + optionalHeaderSize;
        if (numberOfSections == 0 ||
            numberOfSections > (static_cast<std::size_t>(-1) / kSectionHeaderSize))
        {
            return false;
        }

        const std::size_t sectionTableSize =
            static_cast<std::size_t>(numberOfSections) * kSectionHeaderSize;
        if (!HasRange(imageSize, sectionTableOffset, sectionTableSize))
        {
            return false;
        }

        for (std::size_t i = 0; i < numberOfSections; ++i)
        {
            const std::size_t headerOffset = sectionTableOffset + i * kSectionHeaderSize;
            bool nameMatches = true;
            for (std::size_t nameIndex = 0; nameIndex < 8; ++nameIndex)
            {
                const char expected = nameIndex < sectionName.size()
                    ? sectionName[nameIndex]
                    : '\0';
                if (static_cast<char>(image[headerOffset + nameIndex]) != expected)
                {
                    nameMatches = false;
                    break;
                }
            }

            if (!nameMatches)
            {
                continue;
            }

            const std::uint32_t virtualSize = ReadU32(image, headerOffset + 8);
            const std::uint32_t virtualAddress = ReadU32(image, headerOffset + 12);
            const std::uint32_t rawSize = ReadU32(image, headerOffset + 16);
            const std::uint32_t characteristics = ReadU32(image, headerOffset + 36);
            const std::size_t sectionSize = virtualSize != 0 ? virtualSize : rawSize;

            if (sectionSize == 0 ||
                virtualAddress > imageSize ||
                sectionSize > imageSize - virtualAddress)
            {
                return false;
            }

            section.data = image + virtualAddress;
            section.size = sectionSize;
            section.virtualAddress = virtualAddress;
            section.characteristics = characteristics;
            return true;
        }

        return false;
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
            memoryInfo.Type != MEM_IMAGE ||
            memoryInfo.AllocationBase != module ||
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

    bool ReadMainModuleSection(
        std::string_view sectionName,
        PeSectionView& section) noexcept
    {
        section = {};
        PeImageIdentity identity{};
        if (!ReadMainModuleIdentity(identity))
        {
            return false;
        }

        HMODULE module = GetModuleHandleW(nullptr);
        if (module == nullptr)
        {
            return false;
        }

        PeSectionView parsed{};
        if (!FindPeSection(
            reinterpret_cast<const std::uint8_t*>(module),
            identity.sizeOfImage,
            sectionName,
            parsed) ||
            !parsed.IsExecutable())
        {
            return false;
        }

        const auto sectionBase = reinterpret_cast<std::uintptr_t>(parsed.data);
        const auto moduleBase = reinterpret_cast<std::uintptr_t>(module);
        const bool sectionMemoryValid =
            detail::IsRangeCoveredByExecutableImageRegions(
                sectionBase,
                parsed.size,
                moduleBase,
                [](std::uintptr_t address,
                    detail::ImageMemoryRegionView& region) noexcept
                {
                    MEMORY_BASIC_INFORMATION memoryInfo{};
                    if (VirtualQuery(
                        reinterpret_cast<const void*>(address),
                        &memoryInfo,
                        sizeof(memoryInfo)) == 0)
                    {
                        return false;
                    }

                    region.baseAddress = reinterpret_cast<std::uintptr_t>(
                        memoryInfo.BaseAddress);
                    region.size = static_cast<std::size_t>(memoryInfo.RegionSize);
                    region.allocationBase = reinterpret_cast<std::uintptr_t>(
                        memoryInfo.AllocationBase);
                    region.committed = memoryInfo.State == MEM_COMMIT;
                    region.image = memoryInfo.Type == MEM_IMAGE;
                    region.readable = IsReadableProtection(memoryInfo.Protect);
                    region.executable = IsExecutableProtection(memoryInfo.Protect);
                    return true;
                });
        if (!sectionMemoryValid)
        {
            return false;
        }

        section = parsed;
        return true;
    }
}
