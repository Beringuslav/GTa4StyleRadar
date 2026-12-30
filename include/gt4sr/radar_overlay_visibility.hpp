#pragma once
#include <cstdint>

namespace gt4sr::runtime
{
    constexpr bool ShouldRenderMaskedOverlay(
        bool stateFresh,
        bool gameplayVisible,
        bool hasDiscArtwork) noexcept
    {
        return stateFresh && gameplayVisible && hasDiscArtwork;
    }

    constexpr std::uint64_t kMaximumOverlayStateAgeMs = 250;

    constexpr bool IsOverlayStateFresh(
        std::uint64_t nowMs,
        std::uint64_t publishedAtMs,
        std::uint64_t maximumAgeMs = kMaximumOverlayStateAgeMs) noexcept
    {
        return publishedAtMs != 0 && nowMs >= publishedAtMs &&
            nowMs - publishedAtMs <= maximumAgeMs;
    }
}
