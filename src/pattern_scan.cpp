#include "gt4sr/pattern_scan.hpp"
#include "gt4sr/build_identity.hpp"

namespace gt4sr::runtime
{
    bool PatternScanResult::IsUnique() const noexcept
    {
        return valid && matchCount == 1 && firstOffset != NoMatch;
    }

    PatternScanResult ScanPattern(
        const std::uint8_t* data,
        std::size_t dataSize,
        BytePatternView pattern) noexcept
    {
        PatternScanResult result{};

        if (data == nullptr || pattern.bytes == nullptr ||
            pattern.length == 0 || pattern.mask.size() != pattern.length)
        {
            return result;
        }

        for (std::size_t i = 0; i < pattern.length; ++i)
        {
            if (pattern.mask[i] != 'x' && pattern.mask[i] != '?')
            {
                return result;
            }
        }

        result.valid = true;
        if (dataSize < pattern.length)
        {
            return result;
        }

        const std::size_t lastOffset = dataSize - pattern.length;
        for (std::size_t offset = 0; offset <= lastOffset; ++offset)
        {
            bool matches = true;
            for (std::size_t i = 0; i < pattern.length; ++i)
            {
                if (pattern.mask[i] == 'x' &&
                    data[offset + i] != pattern.bytes[i])
                {
                    matches = false;
                    break;
                }
            }

            if (matches)
            {
                if (result.matchCount == 0)
                {
                    result.firstOffset = offset;
                }
                ++result.matchCount;
            }
        }

        return result;
    }

    PatternScanResult ScanMainModuleSection(
        std::string_view sectionName,
        BytePatternView pattern) noexcept
    {
        if (sectionName != ".text")
        {
            return {};
        }

        PeSectionView section{};
        if (!ReadMainModuleSection(sectionName, section))
        {
            return {};
        }

        return ScanPattern(section.data, section.size, pattern);
    }

    PatternScanResult ScanMainModuleText(BytePatternView pattern) noexcept
    {
        return ScanMainModuleSection(".text", pattern);
    }
}
