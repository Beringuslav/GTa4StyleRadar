#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::runtime
{
    struct PeImageIdentity
    {
        std::uint16_t machine = 0;
        std::uint16_t optionalHeaderMagic = 0;
        std::uint32_t timeDateStamp = 0;
        std::uint32_t sizeOfImage = 0;

        bool IsX64() const noexcept;
    };

    // Parses the DOS header, NT signature, COFF header and optional header
    // from an in-memory PE image. Does not read files or modify memory.
    bool ParsePeImageIdentity(
        const std::uint8_t* image,
        std::size_t imageSize,
        PeImageIdentity& identity) noexcept;

    // Reads only the loaded main module's in-memory PE headers. Call this
    // from runtime initialization, never as part of file or game asset I/O.
    bool ReadMainModuleIdentity(PeImageIdentity& identity) noexcept;
}
