#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::runtime
{
    enum class BigMapStateStatus
    {
        NotInitialized,
        Available,
        PatternUnavailable,
        PatternAmbiguous,
        TargetInvalid
    };

    bool ResolveRipRelativeTarget(
        const std::uint8_t* instructionBytes,
        std::size_t availableBytes,
        std::size_t displacementOffset,
        std::uintptr_t instructionAddress,
        std::uintptr_t& targetAddress) noexcept;

    const char* BigMapStateStatusName(BigMapStateStatus status) noexcept;

    // Reads the same expanded-radar flag exposed by Cfx's IS_BIGMAP_ACTIVE.
    // Resolution is signature-based, read-only, and fails closed.
    class BigMapStateReader
    {
    public:
        BigMapStateStatus Initialize() noexcept;
        bool Read(bool& active) const noexcept;
        BigMapStateStatus Status() const noexcept { return status_; }

    private:
        std::uintptr_t stateAddress_ = 0;
        BigMapStateStatus status_ = BigMapStateStatus::NotInitialized;
    };
}
