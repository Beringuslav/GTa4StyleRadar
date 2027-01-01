#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gt4sr::runtime
{
    struct ExecutableFileVersion
    {
        std::uint16_t major = 0;
        std::uint16_t minor = 0;
        std::uint16_t build = 0;
        std::uint16_t revision = 0;
    };

    bool ReadMainModuleExecutableFileVersion(ExecutableFileVersion& version) noexcept;

    struct PeImageIdentity
    {
        std::uint16_t machine = 0;
        std::uint16_t optionalHeaderMagic = 0;
        std::uint32_t timeDateStamp = 0;
        std::uint32_t sizeOfImage = 0;

        bool IsX64() const noexcept;
    };

    struct PeSectionView
    {
        const std::uint8_t* data = nullptr;
        std::size_t size = 0;
        std::uint32_t virtualAddress = 0;
        std::uint32_t characteristics = 0;

        bool IsExecutable() const noexcept;
    };

    // Parses the DOS header, NT signature, COFF header and optional header
    // from an in-memory PE image. Does not read files or modify memory.
    bool ParsePeImageIdentity(
        const std::uint8_t* image,
        std::size_t imageSize,
        PeImageIdentity& identity) noexcept;

    // Finds a section in a loaded-image layout using its PE section name.
    // The returned view points into the supplied image buffer.
    bool FindPeSection(
        const std::uint8_t* image,
        std::size_t imageSize,
        std::string_view sectionName,
        PeSectionView& section) noexcept;

    // Reads only the loaded main module's in-memory PE headers. Call this
    // from runtime initialization, never as part of file or game asset I/O.
    bool ReadMainModuleIdentity(PeImageIdentity& identity) noexcept;

    // Returns a readable, executable view of a section in the loaded main module.
    // Validates every VirtualQuery region covering the complete section range.
    bool ReadMainModuleSection(
        std::string_view sectionName,
        PeSectionView& section) noexcept;
}
