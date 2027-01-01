#include "gt4sr/radar_blip_pool_memory_reader.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
    using namespace gt4sr::runtime;

    constexpr std::size_t kMemorySize = 0x10000;
    constexpr std::uintptr_t kBaseAddress = 0x10000000;
    constexpr std::uintptr_t kPoolGlobal = kBaseAddress + 0x100;
    constexpr std::uintptr_t kCountGlobal = kBaseAddress + 0x108;
    constexpr std::uintptr_t kFirstIndexGlobal = kBaseAddress + 0x10C;
    constexpr std::uintptr_t kNorthHandleGlobal = kBaseAddress + 0x110;
    constexpr std::uintptr_t kCenterHandleGlobal = kBaseAddress + 0x114;
    constexpr std::uintptr_t kPoolArray = kBaseAddress + 0x4000;
    constexpr std::uintptr_t kBlipA = kBaseAddress + 0x5000;
    constexpr std::uintptr_t kBlipB = kBaseAddress + 0x5100;
    constexpr std::uintptr_t kBlipC = kBaseAddress + 0x5200;
    constexpr std::uintptr_t kBlipD = kBaseAddress + 0x5300;

    int g_failures = 0;

    struct FakeMemory
    {
        std::vector<std::uint8_t> bytes;
        bool failBlipD = false;
    };

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++g_failures;
        }
    }

    bool FakeRead(
        std::uintptr_t address,
        void* destination,
        std::size_t size,
        void* context) noexcept
    {
        auto* memory = static_cast<FakeMemory*>(context);
        if (memory == nullptr || destination == nullptr ||
            address < kBaseAddress ||
            size > memory->bytes.size() ||
            address - kBaseAddress > memory->bytes.size() - size)
        {
            return false;
        }
        if (memory->failBlipD && address == kBlipD)
        {
            return false;
        }
        std::memcpy(destination,
            memory->bytes.data() + static_cast<std::size_t>(address - kBaseAddress),
            size);
        return true;
    }

    template <typename T>
    void Write(FakeMemory& memory, std::uintptr_t address, const T& value)
    {
        std::memcpy(memory.bytes.data() +
            static_cast<std::size_t>(address - kBaseAddress), &value, sizeof(value));
    }

    void WriteBlip(FakeMemory& memory, std::uintptr_t address,
        std::uint16_t generation, float x, float y, float z, std::int32_t sprite)
    {
        Write(memory, address + 0x08, generation);
        Write(memory, address + 0x10, x);
        Write(memory, address + 0x14, y);
        Write(memory, address + 0x18, z);
        Write(memory, address + 0x40, sprite);
    }

    FakeMemory MakeMemory()
    {
        FakeMemory memory{};
        memory.bytes.resize(kMemorySize, 0);
        const std::uintptr_t poolAddress = kPoolArray;
        const std::int32_t capacity = 8;
        const std::int32_t firstIndex = 3;
        const std::uint32_t northHandle = (5U << 16) | 4U;
        const std::uint32_t centerHandle = (7U << 16) | 5U;
        Write(memory, kPoolGlobal, poolAddress);
        Write(memory, kCountGlobal, capacity);
        Write(memory, kFirstIndexGlobal, firstIndex);
        Write(memory, kNorthHandleGlobal, northHandle);
        Write(memory, kCenterHandleGlobal, centerHandle);

        Write(memory, kPoolArray + 2 * sizeof(std::uintptr_t), kBlipA);
        Write(memory, kPoolArray + 3 * sizeof(std::uintptr_t), kBlipB);
        Write(memory, kPoolArray + 4 * sizeof(std::uintptr_t), kBlipC);
        Write(memory, kPoolArray + 5 * sizeof(std::uintptr_t), kBlipD);

        WriteBlip(memory, kBlipA, 3, 100.0f, 200.0f, 30.0f, 650);
        WriteBlip(memory, kBlipB, 4, -10.0f, 20.0f, 5.0f, 72);
        WriteBlip(memory, kBlipC, 5, 0.0f, 0.0f, 0.0f, 8);
        WriteBlip(memory, kBlipD, 7, 500.0f, 600.0f, 10.0f, 650);
        return memory;
    }

    RadarBlipPoolBindings Bindings()
    {
        RadarBlipPoolBindings bindings{};
        bindings.poolPointerGlobal = kPoolGlobal;
        bindings.possibleCountGlobal = kCountGlobal;
        bindings.firstBlipIndexGlobal = kFirstIndexGlobal;
        bindings.northBlipHandleGlobal = kNorthHandleGlobal;
        bindings.centerBlipHandleGlobal = kCenterHandleGlobal;
        return bindings;
    }
}

int main()
{
    auto memory = MakeMemory();
    RadarBlipPoolMemorySnapshot snapshot{};

    Check(ReadRadarBlipPoolMemory(Bindings(), &FakeRead, &memory, snapshot),
        "valid pool metadata and slots are read");
    Check(snapshot.IsComplete(), "complete memory snapshot is reported");
    Check(snapshot.capacity == 8 && snapshot.nonNullSlotCount == 4,
        "pool capacity and non-null slot count are retained");
    Check(snapshot.entries.size() == 4, "all allocated slots are enumerated");
    Check(snapshot.entries[0].slotIndex == 2 &&
        snapshot.entries[0].handle == ((3U << 16) | 2U) &&
        snapshot.entries[0].spriteId == 650,
        "arbitrary custom sprite ID and generation handle are retained");
    Check(snapshot.entries[0].positionValid &&
        std::fabs(snapshot.entries[0].x - 100.0f) < 0.001f &&
        std::fabs(snapshot.entries[0].y - 200.0f) < 0.001f &&
        std::fabs(snapshot.entries[0].z - 30.0f) < 0.001f,
        "world coordinates are read from the pool entry");
    Check(snapshot.entries[1].isFirstBlipIndex,
        "special first-blip slot is identified");
    Check(snapshot.entries[2].isNorthBlipHandle,
        "north blip handle is identified");
    Check(snapshot.entries[3].isCenterBlipHandle,
        "center blip handle is identified");

    auto badCapacity = MakeMemory();
    Write(badCapacity, kCountGlobal, std::int32_t(65537));
    Check(!ReadRadarBlipPoolMemory(Bindings(), &FakeRead, &badCapacity, snapshot),
        "capacity outside the 16-bit slot-index range is rejected");
    Check(snapshot.status == RadarBlipPoolMemoryStatus::InvalidCapacity,
        "invalid capacity has a distinct status");

    auto badFirstIndex = MakeMemory();
    Write(badFirstIndex, kFirstIndexGlobal, std::int32_t(8));
    Check(!ReadRadarBlipPoolMemory(Bindings(), &FakeRead, &badFirstIndex, snapshot),
        "first index outside pool capacity is rejected");

    auto badCriticalHandle = MakeMemory();
    Write(badCriticalHandle, kNorthHandleGlobal, std::uint32_t((1U << 16) | 9U));
    Check(!ReadRadarBlipPoolMemory(Bindings(), &FakeRead, &badCriticalHandle, snapshot),
        "critical handle with an out-of-range slot is rejected");

    auto unreadableEntry = MakeMemory();
    unreadableEntry.failBlipD = true;
    Check(!ReadRadarBlipPoolMemory(Bindings(), &FakeRead, &unreadableEntry, snapshot),
        "unreadable pool entry fails the snapshot closed");
    Check(snapshot.status == RadarBlipPoolMemoryStatus::UnreadableBlipEntry,
        "unreadable pool entry has a distinct status");

    RadarBlipPoolBindings incomplete{};
    Check(!ReadRadarBlipPoolMemory(incomplete, &FakeRead, &memory, snapshot),
        "incomplete signature bindings are rejected");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " radar blip pool memory test(s) failed.\n";
        return 1;
    }

    std::cout << "All radar blip pool memory tests passed.\n";
    return 0;
}
