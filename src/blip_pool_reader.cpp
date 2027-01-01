#include "gt4sr/blip_pool_reader.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/pattern_scan.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <cmath>
#include <cstring>
#include <limits>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::uint8_t kPoolPatternBytes[] = {
            0x3B, 0x35, 0, 0, 0, 0, 0x74, 0, 0x48, 0x81, 0xFD
        };
        constexpr char kPoolPatternMask[] = "xx????x?xxx";
        constexpr std::uint8_t kCapacityPatternBytes[] = {
            0xFF, 0xC6, 0x49, 0x83, 0xC6, 0x08, 0x3B, 0x35,
            0, 0, 0, 0, 0x7C, 0x9B
        };
        constexpr char kCapacityPatternMask[] = "xxxxxxxx????xx";
        constexpr std::size_t kPoolPointerOffset = 0x50;
        constexpr std::size_t kScaleXOffset = 0x50;
        constexpr std::size_t kScaleYOffset = 0x54;
        constexpr std::size_t kGenerationOffset = 0x08;
        constexpr std::size_t kMaxPoolSlots = 65536;

        bool ResolveRelative32(
            const std::uint8_t* text,
            std::size_t textSize,
            std::uintptr_t textBase,
            std::size_t matchOffset,
            std::ptrdiff_t displacementOffset,
            std::size_t instructionEndOffset,
            std::uintptr_t& target) noexcept
        {
            target = 0;
            if (text == nullptr)
            {
                return false;
            }
            const std::int64_t displacementPosition =
                static_cast<std::int64_t>(matchOffset) + displacementOffset;
            if (displacementPosition < 0 ||
                static_cast<std::uint64_t>(displacementPosition) > textSize ||
                sizeof(std::int32_t) > textSize -
                    static_cast<std::size_t>(displacementPosition) ||
                instructionEndOffset > textSize - matchOffset)
            {
                return false;
            }

            std::int32_t displacement = 0;
            std::memcpy(
                &displacement,
                text + static_cast<std::size_t>(displacementPosition),
                sizeof(displacement));
            if (textBase > std::numeric_limits<std::uintptr_t>::max() -
                matchOffset - instructionEndOffset)
            {
                return false;
            }
            const std::uintptr_t instructionEnd =
                textBase + matchOffset + instructionEndOffset;
            const std::int64_t signedTarget =
                static_cast<std::int64_t>(instructionEnd) + displacement;
            if (signedTarget <= 0 ||
                static_cast<std::uint64_t>(signedTarget) >
                    std::numeric_limits<std::uintptr_t>::max())
            {
                return false;
            }
            target = static_cast<std::uintptr_t>(signedTarget);
            return true;
        }

        bool IsReadableProtection(DWORD protection) noexcept
        {
            if ((protection & PAGE_GUARD) != 0)
            {
                return false;
            }
            switch (protection & 0xFF)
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

        bool IsReadableRange(std::uintptr_t address, std::size_t size) noexcept
        {
            if (address == 0 || size == 0 ||
                address > std::numeric_limits<std::uintptr_t>::max() - size)
            {
                return false;
            }
            const std::uintptr_t end = address + size;
            std::uintptr_t cursor = address;
            while (cursor < end)
            {
                MEMORY_BASIC_INFORMATION info{};
                if (VirtualQuery(
                    reinterpret_cast<const void*>(cursor), &info, sizeof(info)) == 0 ||
                    info.State != MEM_COMMIT || !IsReadableProtection(info.Protect))
                {
                    return false;
                }
                const auto regionBase = reinterpret_cast<std::uintptr_t>(info.BaseAddress);
                if (regionBase > std::numeric_limits<std::uintptr_t>::max() - info.RegionSize)
                {
                    return false;
                }
                const std::uintptr_t regionEnd = regionBase + info.RegionSize;
                if (cursor < regionBase || cursor >= regionEnd || regionEnd <= cursor)
                {
                    return false;
                }
                cursor = regionEnd < end ? regionEnd : end;
            }
            return true;
        }

        bool ReadMemory(
            std::uintptr_t address,
            void* destination,
            std::size_t size) noexcept
        {
            if (destination == nullptr || !IsReadableRange(address, size))
            {
                return false;
            }
            SIZE_T bytesRead = 0;
            return ReadProcessMemory(
                GetCurrentProcess(),
                reinterpret_cast<const void*>(address),
                destination,
                size,
                &bytesRead) != FALSE && bytesRead == size;
        }
    }

    const char* BlipPoolReaderStatusName(BlipPoolReaderStatus status) noexcept
    {
        switch (status)
        {
        case BlipPoolReaderStatus::NotAttempted: return "not_attempted";
        case BlipPoolReaderStatus::MainTextUnavailable: return "main_text_unavailable";
        case BlipPoolReaderStatus::PoolSignatureMissing: return "pool_signature_missing";
        case BlipPoolReaderStatus::PoolSignatureAmbiguous: return "pool_signature_ambiguous";
        case BlipPoolReaderStatus::CapacitySignatureMissing: return "capacity_signature_missing";
        case BlipPoolReaderStatus::CapacitySignatureAmbiguous: return "capacity_signature_ambiguous";
        case BlipPoolReaderStatus::RelativeTargetInvalid: return "relative_target_invalid";
        case BlipPoolReaderStatus::ConflictingTargets: return "conflicting_targets";
        case BlipPoolReaderStatus::PoolPointerReadFailed: return "pool_pointer_read_failed";
        case BlipPoolReaderStatus::CapacityReadFailed: return "capacity_read_failed";
        case BlipPoolReaderStatus::PoolPointerInvalid: return "pool_pointer_invalid";
        case BlipPoolReaderStatus::CapacityInvalid: return "capacity_invalid";
        case BlipPoolReaderStatus::SlotOutOfRange: return "slot_out_of_range";
        case BlipPoolReaderStatus::SlotUnavailable: return "slot_unavailable";
        case BlipPoolReaderStatus::GenerationMismatch: return "generation_mismatch";
        case BlipPoolReaderStatus::BlipFieldsReadFailed: return "blip_fields_read_failed";
        case BlipPoolReaderStatus::Ready: return "ready";
        }
        return "unknown";
    }

    bool ResolveBlipPoolLayout(
        const std::uint8_t* text,
        std::size_t textSize,
        std::uintptr_t textBase,
        BlipPoolLayout& layout,
        BlipPoolReaderStatus& status) noexcept
    {
        layout = {};
        status = BlipPoolReaderStatus::RelativeTargetInvalid;
        const PatternScanResult pool = ScanPattern(
            text, textSize, { kPoolPatternBytes, kPoolPatternMask,
                sizeof(kPoolPatternBytes) });
        if (!pool.valid)
        {
            status = BlipPoolReaderStatus::PoolSignatureMissing;
            return false;
        }
        if (pool.matchCount == 0)
        {
            status = BlipPoolReaderStatus::PoolSignatureMissing;
            return false;
        }
        if (pool.matchCount != 1)
        {
            status = BlipPoolReaderStatus::PoolSignatureAmbiguous;
            return false;
        }

        const PatternScanResult capacity = ScanPattern(
            text, textSize, { kCapacityPatternBytes, kCapacityPatternMask,
                sizeof(kCapacityPatternBytes) });
        if (!capacity.valid || capacity.matchCount == 0)
        {
            status = BlipPoolReaderStatus::CapacitySignatureMissing;
            return false;
        }
        if (capacity.matchCount != 1)
        {
            status = BlipPoolReaderStatus::CapacitySignatureAmbiguous;
            return false;
        }

        std::uintptr_t poolStorage = 0;
        std::uintptr_t capacityStorage = 0;
        if (!ResolveRelative32(
            text, textSize, textBase, pool.firstOffset, -4, 0, poolStorage) ||
            !ResolveRelative32(
                text, textSize, textBase, capacity.firstOffset, 8, 12, capacityStorage))
        {
            status = BlipPoolReaderStatus::RelativeTargetInvalid;
            return false;
        }
        if (poolStorage == capacityStorage)
        {
            status = BlipPoolReaderStatus::ConflictingTargets;
            return false;
        }

        layout.poolPointerStorageAddress = poolStorage;
        layout.capacityStorageAddress = capacityStorage;
        layout.valid = true;
        status = BlipPoolReaderStatus::Ready;
        return true;
    }

    bool SelectBlipPriorityOffset(
        std::uint16_t major,
        std::uint16_t minor,
        std::uint16_t build,
        std::uint16_t revision,
        std::size_t& offset) noexcept
    {
        offset = 0;
        if (major != 1 || minor != 0)
        {
            return false;
        }
        if (build > 944 || (build == 944 && revision >= 2))
        {
            offset = 0x5D;
            return true;
        }
        if (build > 463 || (build == 463 && revision >= 1))
        {
            offset = 0x5B;
            return true;
        }
        offset = 0x57;
        return true;
    }

    bool SelectBlipScaleYOffset(
        std::uint16_t major,
        std::uint16_t minor,
        std::uint16_t build,
        std::uint16_t revision,
        std::size_t& offset) noexcept
    {
        offset = kScaleXOffset;
        if (major != 1 || minor != 0)
        {
            return false;
        }
        if (build > 463 || (build == 463 && revision >= 1))
        {
            offset = kScaleYOffset;
        }
        return true;
    }

    bool BlipPoolReader::Initialize() noexcept
    {
        if (initialized_)
        {
            return layout_.valid;
        }
        initialized_ = true;

        PeSectionView text{};
        if (!ReadMainModuleSection(".text", text))
        {
            status_ = BlipPoolReaderStatus::MainTextUnavailable;
            return false;
        }
        if (!ResolveBlipPoolLayout(
            text.data, text.size,
            reinterpret_cast<std::uintptr_t>(text.data),
            layout_, status_))
        {
            return false;
        }

        ExecutableFileVersion version{};
        if (ReadMainModuleExecutableFileVersion(version))
        {
            SelectBlipPriorityOffset(
                version.major, version.minor, version.build, version.revision,
                priorityOffset_);
            SelectBlipScaleYOffset(
                version.major, version.minor, version.build, version.revision,
                scaleYOffset_);
        }
        return true;
    }

    bool BlipPoolReader::Read(
        std::int32_t handle,
        BlipPoolValues& values) noexcept
    {
        values = {};
        if (!Initialize())
        {
            return false;
        }

        std::uintptr_t poolAddress = 0;
        if (!ReadMemory(
            layout_.poolPointerStorageAddress, &poolAddress, sizeof(poolAddress)))
        {
            status_ = BlipPoolReaderStatus::PoolPointerReadFailed;
            return false;
        }
        std::int32_t capacity = 0;
        if (!ReadMemory(
            layout_.capacityStorageAddress, &capacity, sizeof(capacity)))
        {
            status_ = BlipPoolReaderStatus::CapacityReadFailed;
            return false;
        }
        if (poolAddress == 0 || (poolAddress & (alignof(std::uintptr_t) - 1)) != 0)
        {
            status_ = BlipPoolReaderStatus::PoolPointerInvalid;
            return false;
        }
        if (capacity <= 0 || static_cast<std::size_t>(capacity) > kMaxPoolSlots)
        {
            status_ = BlipPoolReaderStatus::CapacityInvalid;
            return false;
        }

        const std::uint32_t handleBits = static_cast<std::uint32_t>(handle);
        const std::uint16_t index = static_cast<std::uint16_t>(handleBits & 0xFFFFu);
        const std::uint16_t generation = static_cast<std::uint16_t>(handleBits >> 16);
        if (index >= static_cast<std::uint32_t>(capacity))
        {
            status_ = BlipPoolReaderStatus::SlotOutOfRange;
            return false;
        }
        if (poolAddress > std::numeric_limits<std::uintptr_t>::max() -
            static_cast<std::uintptr_t>(index) * sizeof(std::uintptr_t))
        {
            status_ = BlipPoolReaderStatus::SlotUnavailable;
            return false;
        }

        const std::uintptr_t slotAddress =
            poolAddress + static_cast<std::uintptr_t>(index) * sizeof(std::uintptr_t);
        std::uintptr_t objectAddress = 0;
        if (!ReadMemory(slotAddress, &objectAddress, sizeof(objectAddress)) ||
            objectAddress == 0 ||
            (objectAddress & (alignof(std::uintptr_t) - 1)) != 0)
        {
            status_ = BlipPoolReaderStatus::SlotUnavailable;
            return false;
        }

        std::uint16_t currentGeneration = 0;
        if (objectAddress > std::numeric_limits<std::uintptr_t>::max() -
            kGenerationOffset ||
            !ReadMemory(
                objectAddress + kGenerationOffset,
                &currentGeneration, sizeof(currentGeneration)))
        {
            status_ = BlipPoolReaderStatus::BlipFieldsReadFailed;
            return false;
        }
        if (currentGeneration != generation)
        {
            status_ = BlipPoolReaderStatus::GenerationMismatch;
            return false;
        }

        constexpr std::size_t kFieldsSize = 0x10;
        std::uint8_t fields[kFieldsSize]{};
        if (objectAddress > std::numeric_limits<std::uintptr_t>::max() -
            kPoolPointerOffset ||
            !ReadMemory(
                objectAddress + kPoolPointerOffset, fields, sizeof(fields)))
        {
            status_ = BlipPoolReaderStatus::BlipFieldsReadFailed;
            return false;
        }

        std::memcpy(&values.scaleX, fields, sizeof(values.scaleX));
        std::memcpy(
            &values.scaleY,
            fields + (scaleYOffset_ - kScaleXOffset),
            sizeof(values.scaleY));
        values.scaleValid = std::isfinite(values.scaleX) &&
            std::isfinite(values.scaleY);
        if (priorityOffset_ >= kPoolPointerOffset &&
            priorityOffset_ < kPoolPointerOffset + kFieldsSize)
        {
            values.priority = fields[priorityOffset_ - kPoolPointerOffset];
            values.priorityValid = true;
        }
        status_ = BlipPoolReaderStatus::Ready;
        return values.scaleValid || values.priorityValid;
    }
}
