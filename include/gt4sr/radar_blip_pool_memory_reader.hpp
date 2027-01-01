#pragma once

#include "gt4sr/radar_blip_pool_probe.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace gt4sr::runtime
{
    using RadarMemoryRead = bool (*)(
        std::uintptr_t address,
        void* destination,
        std::size_t size,
        void* context) noexcept;

    enum class RadarBlipPoolMemoryStatus
    {
        NotAttempted,
        Ready,
        InvalidBindings,
        InvalidCapacity,
        InvalidFirstIndex,
        InvalidCriticalHandle,
        UnreadableGlobal,
        InvalidPoolAddress,
        UnreadablePoolArray,
        InvalidBlipAddress,
        UnreadableBlipEntry
    };

    struct RadarBlipPoolMemoryEntry
    {
        std::uint32_t handle = 0;
        std::uint32_t slotIndex = 0;
        std::uint16_t generation = 0;
        std::uintptr_t blipAddress = 0;
        std::int32_t spriteId = -1;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool positionValid = false;
        bool isFirstBlipIndex = false;
        bool isNorthBlipHandle = false;
        bool isCenterBlipHandle = false;
    };

    struct RadarBlipPoolMemorySnapshot
    {
        RadarBlipPoolMemoryStatus status = RadarBlipPoolMemoryStatus::NotAttempted;
        std::uintptr_t poolAddress = 0;
        std::int32_t capacity = 0;
        std::int32_t firstBlipIndex = -1;
        std::uint32_t northBlipHandle = 0;
        std::uint32_t centerBlipHandle = 0;
        std::size_t nonNullSlotCount = 0;
        std::vector<RadarBlipPoolMemoryEntry> entries;

        bool IsComplete() const noexcept
        {
            return status == RadarBlipPoolMemoryStatus::Ready &&
                entries.size() == nonNullSlotCount;
        }
    };

    const char* RadarBlipPoolMemoryStatusName(
        RadarBlipPoolMemoryStatus status) noexcept;

    // Reads only the pool globals and pointer-slot metadata through a caller
    // supplied guarded reader. It does not mutate game memory or call natives.
    bool ReadRadarBlipPoolMemory(
        const RadarBlipPoolBindings& bindings,
        RadarMemoryRead readMemory,
        void* readContext,
        RadarBlipPoolMemorySnapshot& snapshot) noexcept;
}
