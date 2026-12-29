#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gt4sr::runtime
{
    struct BytePatternView
    {
        const std::uint8_t* bytes = nullptr;
        std::string_view mask{};
        std::size_t length = 0;
    };

    struct PatternScanResult
    {
        static constexpr std::size_t NoMatch = static_cast<std::size_t>(-1);

        bool valid = false;
        std::size_t matchCount = 0;
        std::size_t firstOffset = NoMatch;

        bool IsUnique() const noexcept;
    };

    // Scans a bounded byte range. Mask 'x' requires an exact byte match;
    // '?' accepts any byte. The result counts every match so callers can
    // reject both missing and ambiguous signatures.
    PatternScanResult ScanPattern(
        const std::uint8_t* data,
        std::size_t dataSize,
        BytePatternView pattern) noexcept;

    // Scans only the executable .text section of the loaded main module.
    // Other sections are rejected so data cannot be treated as hookable code.
    PatternScanResult ScanMainModuleSection(
        std::string_view sectionName,
        BytePatternView pattern) noexcept;

    PatternScanResult ScanMainModuleText(BytePatternView pattern) noexcept;
}
