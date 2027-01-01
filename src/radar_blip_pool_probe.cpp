#include "gt4sr/radar_blip_pool_probe.hpp"
#include "gt4sr/pattern_scan.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

namespace gt4sr::runtime
{
    namespace
    {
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

        constexpr char kPoolPointerMask[] = "xx????x?xxx";
        constexpr char kPossibleCountMask[] = "xxxxxxxx????xx";
        constexpr char kFirstBlipIndexMask[] = "xxxxxxxxxxxxxxxxxxxx";
        constexpr char kNorthHandleMask[] = "xxxxxxxxxx????xxxx";
        constexpr char kCenterHandleMask[] = "xxxxxxxxxx????xxxx";

        struct SignatureSpec
        {
            const std::uint8_t* bytes;
            const char* mask;
            std::size_t length;
            std::ptrdiff_t displacementOffset;
        };

        constexpr SignatureSpec kSignatures[] = {
            { kPoolPointerPattern, kPoolPointerMask, sizeof(kPoolPointerPattern), -4 },
            { kPossibleCountPattern, kPossibleCountMask, sizeof(kPossibleCountPattern), 8 },
            { kFirstBlipIndexPattern, kFirstBlipIndexMask, sizeof(kFirstBlipIndexPattern), 20 },
            { kNorthHandlePattern, kNorthHandleMask, sizeof(kNorthHandlePattern), 10 },
            { kCenterHandlePattern, kCenterHandleMask, sizeof(kCenterHandlePattern), 10 }
        };

        bool ResolveRelativeTarget(
            const std::uint8_t* text,
            std::size_t textSize,
            std::uintptr_t textBase,
            std::size_t matchOffset,
            std::ptrdiff_t displacementOffset,
            std::uintptr_t imageBase,
            std::size_t imageSize,
            std::uintptr_t& target) noexcept
        {
            target = 0;
            const std::int64_t fieldOffsetSigned =
                static_cast<std::int64_t>(matchOffset) +
                static_cast<std::int64_t>(displacementOffset);
            if (fieldOffsetSigned < 0)
            {
                return false;
            }

            const std::size_t fieldOffset =
                static_cast<std::size_t>(fieldOffsetSigned);
            if (fieldOffset > textSize || sizeof(std::int32_t) > textSize - fieldOffset)
            {
                return false;
            }

            if (textBase > std::numeric_limits<std::uintptr_t>::max() - fieldOffset)
            {
                return false;
            }

            std::int32_t displacement = 0;
            std::memcpy(&displacement, text + fieldOffset, sizeof(displacement));

            const std::uintptr_t fieldAddress = textBase + fieldOffset;
            if (fieldAddress > std::numeric_limits<std::uintptr_t>::max() - sizeof(displacement))
            {
                return false;
            }

            const std::int64_t targetSigned =
                static_cast<std::int64_t>(fieldAddress) +
                static_cast<std::int64_t>(sizeof(displacement)) +
                static_cast<std::int64_t>(displacement);
            if (targetSigned <= 0)
            {
                return false;
            }

            target = static_cast<std::uintptr_t>(targetSigned);
            if (imageBase > std::numeric_limits<std::uintptr_t>::max() - imageSize)
            {
                return false;
            }

            const std::uintptr_t imageEnd = imageBase + imageSize;
            if (target < imageBase || target >= imageEnd)
            {
                target = 0;
                return false;
            }

            const std::uintptr_t textEnd = textBase + textSize;
            if (textEnd < textBase || (target >= textBase && target < textEnd))
            {
                target = 0;
                return false;
            }

            return true;
        }

        bool IsDuplicateTarget(
            const std::array<std::uintptr_t, 5>& targets) noexcept
        {
            for (std::size_t i = 0; i < targets.size(); ++i)
            {
                for (std::size_t j = i + 1; j < targets.size(); ++j)
                {
                    if (targets[i] == targets[j])
                    {
                        return true;
                    }
                }
            }
            return false;
        }
    }

    const char* RadarBlipPoolProbeStatusName(
        RadarBlipPoolProbeStatus status) noexcept
    {
        switch (status)
        {
        case RadarBlipPoolProbeStatus::NotAttempted: return "not_attempted";
        case RadarBlipPoolProbeStatus::Ready: return "ready";
        case RadarBlipPoolProbeStatus::InvalidInput: return "invalid_input";
        case RadarBlipPoolProbeStatus::MissingSignature: return "missing_signature";
        case RadarBlipPoolProbeStatus::AmbiguousSignature: return "ambiguous_signature";
        case RadarBlipPoolProbeStatus::InvalidRelativeTarget: return "invalid_relative_target";
        case RadarBlipPoolProbeStatus::DuplicateTargets: return "duplicate_targets";
        default: return "unknown";
        }
    }

    bool ResolveRadarBlipPoolBindings(
        const std::uint8_t* text,
        std::size_t textSize,
        std::uintptr_t textBase,
        std::uintptr_t imageBase,
        std::size_t imageSize,
        RadarBlipPoolProbeResult& result) noexcept
    {
        result = {};
        if (text == nullptr || textSize == 0 || textBase == 0 ||
            imageBase == 0 || imageSize == 0 ||
            textBase > std::numeric_limits<std::uintptr_t>::max() - textSize ||
            imageBase > std::numeric_limits<std::uintptr_t>::max() - imageSize)
        {
            result.status = RadarBlipPoolProbeStatus::InvalidInput;
            return false;
        }

        std::array<std::uintptr_t, 5> targets{};
        for (std::size_t i = 0; i < std::size(kSignatures); ++i)
        {
            const SignatureSpec& signature = kSignatures[i];
            const PatternScanResult scan = ScanPattern(
                text,
                textSize,
                { signature.bytes, signature.mask, signature.length });
            result.matchCounts[i] = scan.matchCount;

            if (!scan.valid || scan.matchCount == 0)
            {
                result.status = RadarBlipPoolProbeStatus::MissingSignature;
                return false;
            }
            if (!scan.IsUnique())
            {
                result.status = RadarBlipPoolProbeStatus::AmbiguousSignature;
                return false;
            }
            if (!ResolveRelativeTarget(
                text,
                textSize,
                textBase,
                scan.firstOffset,
                signature.displacementOffset,
                imageBase,
                imageSize,
                targets[i]))
            {
                result.status = RadarBlipPoolProbeStatus::InvalidRelativeTarget;
                return false;
            }
        }

        if (IsDuplicateTarget(targets))
        {
            result.status = RadarBlipPoolProbeStatus::DuplicateTargets;
            return false;
        }

        result.bindings.poolPointerGlobal = targets[0];
        result.bindings.possibleCountGlobal = targets[1];
        result.bindings.firstBlipIndexGlobal = targets[2];
        result.bindings.northBlipHandleGlobal = targets[3];
        result.bindings.centerBlipHandleGlobal = targets[4];
        result.status = RadarBlipPoolProbeStatus::Ready;
        return true;
    }
}
