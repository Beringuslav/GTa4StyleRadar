#include "gt4sr/blip_pool_reader.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
    int g_failures = 0;
    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            ++g_failures;
            std::cerr << "FAIL: " << message << '\n';
        }
    }

    void WriteRel32(
        std::vector<std::uint8_t>& text,
        std::uintptr_t textBase,
        std::size_t displacementOffset,
        std::uintptr_t target,
        std::uintptr_t instructionEnd)
    {
        const auto next = textBase + instructionEnd;
        const auto delta = static_cast<std::int64_t>(target) -
            static_cast<std::int64_t>(next);
        const auto displacement = static_cast<std::int32_t>(delta);
        std::memcpy(text.data() + displacementOffset, &displacement,
            sizeof(displacement));
    }
}

int main()
{
    using namespace gt4sr::runtime;
    constexpr std::uintptr_t textBase = 0x10000000;
    constexpr std::uintptr_t poolStorage = 0x20001000;
    constexpr std::uintptr_t capacityStorage = 0x20002000;
    std::vector<std::uint8_t> text(256, 0x90);

    const std::array<std::uint8_t, 11> poolPattern{
        0x3B, 0x35, 0, 0, 0, 0, 0x74, 0, 0x48, 0x81, 0xFD
    };
    const std::array<std::uint8_t, 14> capacityPattern{
        0xFF, 0xC6, 0x49, 0x83, 0xC6, 0x08, 0x3B, 0x35,
        0, 0, 0, 0, 0x7C, 0x9B
    };
    constexpr std::size_t poolMatch = 48;
    constexpr std::size_t capacityMatch = 128;
    std::memcpy(text.data() + poolMatch, poolPattern.data(), poolPattern.size());
    std::memcpy(text.data() + capacityMatch, capacityPattern.data(),
        capacityPattern.size());
    // SHVDN's pool pointer reference is the rel32 immediately before the
    // cmp anchor; its instruction ends at the anchor itself.
    WriteRel32(text, textBase, poolMatch - 4, poolStorage, poolMatch);
    // The capacity reference is the disp32 in the cmp at +6.
    WriteRel32(text, textBase, capacityMatch + 8, capacityStorage,
        capacityMatch + 12);

    BlipPoolLayout layout{};
    BlipPoolReaderStatus status{};
    Check(ResolveBlipPoolLayout(
        text.data(), text.size(), textBase, layout, status),
        "unique pool and capacity signatures resolve a layout");
    Check(layout.valid &&
        layout.poolPointerStorageAddress == poolStorage &&
        layout.capacityStorageAddress == capacityStorage,
        "RIP-relative globals resolve to their expected storage addresses");
    Check(status == BlipPoolReaderStatus::Ready,
        "successful layout resolution reports ready");

    std::vector<std::uint8_t> missingCapacity(64, 0x90);
    std::memcpy(missingCapacity.data() + 16,
        poolPattern.data(), poolPattern.size());
    WriteRel32(missingCapacity, textBase, 12, poolStorage, 16);
    layout = {};
    Check(!ResolveBlipPoolLayout(
        missingCapacity.data(), missingCapacity.size(), textBase, layout, status) &&
        status == BlipPoolReaderStatus::CapacitySignatureMissing,
        "missing capacity signature fails closed");

    std::vector<std::uint8_t> ambiguous = text;
    std::memcpy(ambiguous.data() + 200, poolPattern.data(), poolPattern.size());
    layout = {};
    Check(!ResolveBlipPoolLayout(
        ambiguous.data(), ambiguous.size(), textBase, layout, status) &&
        status == BlipPoolReaderStatus::PoolSignatureAmbiguous,
        "ambiguous pool signature fails closed");

    std::size_t offset = 0;
    Check(SelectBlipPriorityOffset(1, 0, 944, 2, offset) && offset == 0x5D,
        "modern file versions select the research-derived priority field offset");
    Check(SelectBlipPriorityOffset(1, 0, 463, 1, offset) && offset == 0x5B,
        "intermediate file versions select their research-derived priority offset");
    Check(SelectBlipPriorityOffset(1, 0, 463, 0, offset) && offset == 0x57,
        "older file versions select the research-derived priority offset");
    Check(!SelectBlipPriorityOffset(2, 0, 1, 0, offset),
        "unknown executable major versions do not guess a priority offset");

    std::size_t scaleOffset = 0;
    Check(SelectBlipScaleYOffset(1, 0, 463, 0, scaleOffset) &&
        scaleOffset == 0x50,
        "pre-b463.1 builds use the scalar scale field for both axes");
    Check(SelectBlipScaleYOffset(1, 0, 463, 1, scaleOffset) &&
        scaleOffset == 0x54,
        "b463.1 and later builds use the separate vertical scale field");
    Check(SelectBlipScaleYOffset(1, 0, 944, 2, scaleOffset) &&
        scaleOffset == 0x54,
        "modern builds retain the separate vertical scale field");
    Check(!SelectBlipScaleYOffset(2, 0, 1, 0, scaleOffset) &&
        scaleOffset == 0x50,
        "unknown executable versions safely fall back to scalar scale");

    return g_failures == 0 ? 0 : 1;
}
