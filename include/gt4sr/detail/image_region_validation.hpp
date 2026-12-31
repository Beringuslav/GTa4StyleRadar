#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace gt4sr::runtime::detail
{
    struct ImageMemoryRegionView
    {
        std::uintptr_t baseAddress = 0;
        std::size_t size = 0;
        std::uintptr_t allocationBase = 0;
        bool committed = false;
        bool image = false;
        bool readable = false;
        bool executable = false;
    };

    // QueryRegion must describe the VirtualQuery region containing the supplied
    // address. The full range is accepted only when adjacent regions cover it
    // without gaps and every region belongs to the expected executable image.
    template <typename QueryRegion>
    bool IsRangeCoveredByExecutableImageRegions(
        std::uintptr_t rangeBase,
        std::size_t rangeSize,
        std::uintptr_t expectedAllocationBase,
        QueryRegion&& queryRegion) noexcept
    {
        if (rangeBase == 0 || rangeSize == 0 || expectedAllocationBase == 0 ||
            rangeBase > std::numeric_limits<std::uintptr_t>::max() - rangeSize)
        {
            return false;
        }

        const std::uintptr_t rangeEnd = rangeBase + rangeSize;
        std::uintptr_t cursor = rangeBase;
        while (cursor < rangeEnd)
        {
            ImageMemoryRegionView region{};
            if (!queryRegion(cursor, region) || region.size == 0 ||
                region.baseAddress >
                    std::numeric_limits<std::uintptr_t>::max() - region.size)
            {
                return false;
            }

            const std::uintptr_t regionEnd = region.baseAddress + region.size;
            if (cursor < region.baseAddress || cursor >= regionEnd ||
                region.allocationBase != expectedAllocationBase ||
                !region.committed || !region.image ||
                !region.readable || !region.executable)
            {
                return false;
            }

            const std::uintptr_t next = regionEnd < rangeEnd ? regionEnd : rangeEnd;
            if (next <= cursor)
            {
                return false;
            }
            cursor = next;
        }
        return true;
    }
}
