#include "gt4sr/radar_blip_pool_memory_reader.hpp"

#include <array>
#include <cmath>
#include <cstring>
#include <limits>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::size_t kBlipEntryReadSize = 0x44;
        constexpr std::size_t kGenerationOffset = 0x08;
        constexpr std::size_t kPositionXOffset = 0x10;
        constexpr std::size_t kPositionYOffset = 0x14;
        constexpr std::size_t kPositionZOffset = 0x18;
        constexpr std::size_t kSpriteIdOffset = 0x40;
        constexpr std::int32_t kMaximumPoolCapacity = 0x10000;

        template <typename T>
        bool ReadValue(
            RadarMemoryRead readMemory,
            void* context,
            std::uintptr_t address,
            T& value) noexcept
        {
            return readMemory != nullptr &&
                readMemory(address, &value, sizeof(value), context);
        }

        bool IsValidHandleIndex(
            std::uint32_t handle,
            std::int32_t capacity) noexcept
        {
            return handle == 0 ||
                (handle & 0xFFFFU) < static_cast<std::uint32_t>(capacity);
        }

        bool IsFinitePosition(float x, float y, float z) noexcept
        {
            return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
        }
    }

    const char* RadarBlipPoolMemoryStatusName(
        RadarBlipPoolMemoryStatus status) noexcept
    {
        switch (status)
        {
        case RadarBlipPoolMemoryStatus::NotAttempted: return "not_attempted";
        case RadarBlipPoolMemoryStatus::Ready: return "ready";
        case RadarBlipPoolMemoryStatus::InvalidBindings: return "invalid_bindings";
        case RadarBlipPoolMemoryStatus::InvalidCapacity: return "invalid_capacity";
        case RadarBlipPoolMemoryStatus::InvalidFirstIndex: return "invalid_first_index";
        case RadarBlipPoolMemoryStatus::InvalidCriticalHandle: return "invalid_critical_handle";
        case RadarBlipPoolMemoryStatus::UnreadableGlobal: return "unreadable_global";
        case RadarBlipPoolMemoryStatus::InvalidPoolAddress: return "invalid_pool_address";
        case RadarBlipPoolMemoryStatus::UnreadablePoolArray: return "unreadable_pool_array";
        case RadarBlipPoolMemoryStatus::InvalidBlipAddress: return "invalid_blip_address";
        case RadarBlipPoolMemoryStatus::UnreadableBlipEntry: return "unreadable_blip_entry";
        default: return "unknown";
        }
    }

    bool ReadRadarBlipPoolMemory(
        const RadarBlipPoolBindings& bindings,
        RadarMemoryRead readMemory,
        void* readContext,
        RadarBlipPoolMemorySnapshot& snapshot) noexcept
    {
        snapshot = {};
        if (!bindings.IsComplete() || readMemory == nullptr)
        {
            snapshot.status = RadarBlipPoolMemoryStatus::InvalidBindings;
            return false;
        }

        try
        {
            std::uintptr_t poolAddress = 0;
            std::int32_t capacity = 0;
            std::int32_t firstBlipIndex = -1;
            std::uint32_t northHandle = 0;
            std::uint32_t centerHandle = 0;

            if (!ReadValue(readMemory, readContext, bindings.poolPointerGlobal, poolAddress) ||
                !ReadValue(readMemory, readContext, bindings.possibleCountGlobal, capacity) ||
                !ReadValue(readMemory, readContext, bindings.firstBlipIndexGlobal, firstBlipIndex) ||
                !ReadValue(readMemory, readContext, bindings.northBlipHandleGlobal, northHandle) ||
                !ReadValue(readMemory, readContext, bindings.centerBlipHandleGlobal, centerHandle))
            {
                snapshot.status = RadarBlipPoolMemoryStatus::UnreadableGlobal;
                return false;
            }

            snapshot.poolAddress = poolAddress;
            snapshot.capacity = capacity;
            snapshot.firstBlipIndex = firstBlipIndex;
            snapshot.northBlipHandle = northHandle;
            snapshot.centerBlipHandle = centerHandle;

            if (capacity <= 0 || capacity > kMaximumPoolCapacity)
            {
                snapshot.status = RadarBlipPoolMemoryStatus::InvalidCapacity;
                return false;
            }
            if (firstBlipIndex < -1 || firstBlipIndex >= capacity)
            {
                snapshot.status = RadarBlipPoolMemoryStatus::InvalidFirstIndex;
                return false;
            }
            if (!IsValidHandleIndex(northHandle, capacity) ||
                !IsValidHandleIndex(centerHandle, capacity))
            {
                snapshot.status = RadarBlipPoolMemoryStatus::InvalidCriticalHandle;
                return false;
            }
            if (poolAddress == 0 ||
                (poolAddress % alignof(std::uintptr_t)) != 0 ||
                static_cast<std::size_t>(capacity) >
                    std::numeric_limits<std::size_t>::max() / sizeof(std::uintptr_t))
            {
                snapshot.status = RadarBlipPoolMemoryStatus::InvalidPoolAddress;
                return false;
            }

            const std::size_t pointerArraySize =
                static_cast<std::size_t>(capacity) * sizeof(std::uintptr_t);
            if (poolAddress > std::numeric_limits<std::uintptr_t>::max() - pointerArraySize)
            {
                snapshot.status = RadarBlipPoolMemoryStatus::InvalidPoolAddress;
                return false;
            }

            std::vector<std::uintptr_t> slots(static_cast<std::size_t>(capacity), 0);
            if (!readMemory(poolAddress, slots.data(), pointerArraySize, readContext))
            {
                snapshot.status = RadarBlipPoolMemoryStatus::UnreadablePoolArray;
                return false;
            }

            snapshot.entries.reserve(slots.size());
            for (std::size_t index = 0; index < slots.size(); ++index)
            {
                const std::uintptr_t blipAddress = slots[index];
                if (blipAddress == 0)
                {
                    continue;
                }

                if ((blipAddress % alignof(std::uintptr_t)) != 0 ||
                    blipAddress > std::numeric_limits<std::uintptr_t>::max() -
                        kBlipEntryReadSize)
                {
                    snapshot.status = RadarBlipPoolMemoryStatus::InvalidBlipAddress;
                    return false;
                }

                std::array<std::uint8_t, kBlipEntryReadSize> raw{};
                if (!readMemory(blipAddress, raw.data(), raw.size(), readContext))
                {
                    snapshot.status = RadarBlipPoolMemoryStatus::UnreadableBlipEntry;
                    return false;
                }

                RadarBlipPoolMemoryEntry entry{};
                entry.slotIndex = static_cast<std::uint32_t>(index);
                entry.blipAddress = blipAddress;
                std::memcpy(&entry.generation,
                    raw.data() + kGenerationOffset, sizeof(entry.generation));
                entry.handle =
                    (static_cast<std::uint32_t>(entry.generation) << 16) |
                    entry.slotIndex;
                std::memcpy(&entry.x, raw.data() + kPositionXOffset, sizeof(entry.x));
                std::memcpy(&entry.y, raw.data() + kPositionYOffset, sizeof(entry.y));
                std::memcpy(&entry.z, raw.data() + kPositionZOffset, sizeof(entry.z));
                std::memcpy(&entry.spriteId, raw.data() + kSpriteIdOffset, sizeof(entry.spriteId));
                entry.positionValid = IsFinitePosition(entry.x, entry.y, entry.z);
                entry.isFirstBlipIndex =
                    firstBlipIndex >= 0 &&
                    entry.slotIndex == static_cast<std::uint32_t>(firstBlipIndex);
                entry.isNorthBlipHandle = northHandle != 0 && entry.handle == northHandle;
                entry.isCenterBlipHandle = centerHandle != 0 && entry.handle == centerHandle;

                snapshot.entries.push_back(entry);
            }

            snapshot.nonNullSlotCount = snapshot.entries.size();
            snapshot.status = RadarBlipPoolMemoryStatus::Ready;
            return true;
        }
        catch (...)
        {
            snapshot.status = RadarBlipPoolMemoryStatus::UnreadableBlipEntry;
            return false;
        }
    }
}
