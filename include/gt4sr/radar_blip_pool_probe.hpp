#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::runtime
{
    enum class RadarBlipPoolProbeStatus
    {
        NotAttempted,
        Ready,
        InvalidInput,
        MissingSignature,
        AmbiguousSignature,
        InvalidRelativeTarget,
        DuplicateTargets
    };

    struct RadarBlipPoolBindings
    {
        std::uintptr_t poolPointerGlobal = 0;
        std::uintptr_t possibleCountGlobal = 0;
        std::uintptr_t firstBlipIndexGlobal = 0;
        std::uintptr_t northBlipHandleGlobal = 0;
        std::uintptr_t centerBlipHandleGlobal = 0;

        bool IsComplete() const noexcept
        {
            return poolPointerGlobal != 0 &&
                possibleCountGlobal != 0 &&
                firstBlipIndexGlobal != 0 &&
                northBlipHandleGlobal != 0 &&
                centerBlipHandleGlobal != 0;
        }
    };

    struct RadarBlipPoolProbeResult
    {
        RadarBlipPoolProbeStatus status = RadarBlipPoolProbeStatus::NotAttempted;
        RadarBlipPoolBindings bindings{};
        std::size_t matchCounts[5]{};

        bool IsReady() const noexcept
        {
            return status == RadarBlipPoolProbeStatus::Ready &&
                bindings.IsComplete();
        }
    };

    const char* RadarBlipPoolProbeStatusName(
        RadarBlipPoolProbeStatus status) noexcept;

    // Resolves candidate global-variable addresses from unique RIP-relative
    // signatures in the main executable's .text section. It never dereferences
    // those globals or reads the pool; callers must perform separate guarded
    // memory validation before using any resolved address.
    bool ResolveRadarBlipPoolBindings(
        const std::uint8_t* text,
        std::size_t textSize,
        std::uintptr_t textBase,
        std::uintptr_t imageBase,
        std::size_t imageSize,
        RadarBlipPoolProbeResult& result) noexcept;
}
