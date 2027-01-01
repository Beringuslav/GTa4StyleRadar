#include "gt4sr/bigmap_state_reader.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/pattern_scan.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <cstring>
#include <limits>

namespace gt4sr::runtime
{
    bool ResolveRipRelativeTarget(
        const std::uint8_t* instructionBytes,
        std::size_t availableBytes,
        std::size_t displacementOffset,
        std::uintptr_t instructionAddress,
        std::uintptr_t& targetAddress) noexcept
    {
        targetAddress = 0;
        if (instructionBytes == nullptr ||
            displacementOffset > availableBytes ||
            sizeof(std::int32_t) > availableBytes - displacementOffset ||
            displacementOffset > std::numeric_limits<std::uintptr_t>::max() -
                instructionAddress ||
            sizeof(std::int32_t) > std::numeric_limits<std::uintptr_t>::max() -
                (instructionAddress + displacementOffset))
            return false;

        std::int32_t displacement = 0;
        std::memcpy(&displacement, instructionBytes + displacementOffset,
            sizeof(displacement));
        const std::uintptr_t nextInstruction =
            instructionAddress + displacementOffset + sizeof(displacement);

        if (displacement < 0)
        {
            const auto magnitude =
                static_cast<std::uintptr_t>(-(static_cast<std::int64_t>(displacement)));
            if (magnitude > nextInstruction)
                return false;
            targetAddress = nextInstruction - magnitude;
        }
        else
        {
            const auto magnitude = static_cast<std::uintptr_t>(displacement);
            if (magnitude > std::numeric_limits<std::uintptr_t>::max() - nextInstruction)
                return false;
            targetAddress = nextInstruction + magnitude;
        }
        return targetAddress != 0;
    }

    const char* BigMapStateStatusName(BigMapStateStatus status) noexcept
    {
        switch (status)
        {
        case BigMapStateStatus::NotInitialized: return "not_initialized";
        case BigMapStateStatus::Available: return "available";
        case BigMapStateStatus::PatternUnavailable: return "pattern_unavailable";
        case BigMapStateStatus::PatternAmbiguous: return "pattern_ambiguous";
        case BigMapStateStatus::TargetInvalid: return "target_invalid";
        default: return "unknown";
        }
    }

    BigMapStateStatus BigMapStateReader::Initialize() noexcept
    {
        stateAddress_ = 0;
        status_ = BigMapStateStatus::NotInitialized;

        static constexpr std::uint8_t signatureBytes[] = {
            0x33, 0xC0, 0x0F, 0x57, 0xC0, 0x00, 0x0D
        };
        constexpr BytePatternView signature{
            signatureBytes, "xxxxx?x", sizeof(signatureBytes)
        };
        const PatternScanResult scan = ScanMainModuleText(signature);
        if (!scan.valid || scan.matchCount == 0)
        {
            status_ = BigMapStateStatus::PatternUnavailable;
            return status_;
        }
        if (!scan.IsUnique())
        {
            status_ = BigMapStateStatus::PatternAmbiguous;
            return status_;
        }

        PeSectionView textSection{};
        PeImageIdentity identity{};
        if (!ReadMainModuleSection(".text", textSection) ||
            !ReadMainModuleIdentity(identity))
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        constexpr std::size_t displacementOffset = 7;
        constexpr std::size_t requiredBytes = displacementOffset + sizeof(std::int32_t);
        if (scan.firstOffset > textSection.size ||
            requiredBytes > textSection.size - scan.firstOffset)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        const auto* match = textSection.data + scan.firstOffset;
        const auto matchAddress = reinterpret_cast<std::uintptr_t>(match);
        std::uintptr_t target = 0;
        if (!ResolveRipRelativeTarget(match, textSection.size - scan.firstOffset,
            displacementOffset, matchAddress, target))
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        HMODULE mainModule = GetModuleHandleW(nullptr);
        if (mainModule == nullptr)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        PeSectionView dataSection{};
        if (!FindPeSection(reinterpret_cast<const std::uint8_t*>(mainModule),
            identity.sizeOfImage, ".data", dataSection) ||
            (dataSection.characteristics & 0x80000000u) == 0)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        const auto dataBegin = reinterpret_cast<std::uintptr_t>(dataSection.data);
        if (target < dataBegin || target - dataBegin >= dataSection.size)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        MEMORY_BASIC_INFORMATION memoryInfo{};
        if (VirtualQuery(reinterpret_cast<const void*>(target),
            &memoryInfo, sizeof(memoryInfo)) == 0 ||
            memoryInfo.State != MEM_COMMIT ||
            memoryInfo.Type != MEM_IMAGE ||
            memoryInfo.AllocationBase != mainModule)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        std::uint8_t initialValue = 0xFF;
        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(GetCurrentProcess(),
            reinterpret_cast<const void*>(target), &initialValue,
            sizeof(initialValue), &bytesRead) ||
            bytesRead != sizeof(initialValue) || initialValue > 1)
        {
            status_ = BigMapStateStatus::TargetInvalid;
            return status_;
        }

        stateAddress_ = target;
        status_ = BigMapStateStatus::Available;
        return status_;
    }

    bool BigMapStateReader::Read(bool& active) const noexcept
    {
        active = false;
        if (status_ != BigMapStateStatus::Available || stateAddress_ == 0)
            return false;

        std::uint8_t value = 0xFF;
        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(GetCurrentProcess(),
            reinterpret_cast<const void*>(stateAddress_), &value,
            sizeof(value), &bytesRead) ||
            bytesRead != sizeof(value) || value > 1)
            return false;

        active = value != 0;
        return true;
    }
}
