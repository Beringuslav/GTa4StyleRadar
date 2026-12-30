#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::radar
{
    struct Rgba8
    {
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
    };

    enum class PixelChannelOrder { Rgba, Bgra };

    struct PixelBufferView
    {
        const std::uint8_t* pixels;
        std::size_t width;
        std::size_t height;
        std::size_t rowPitchBytes;
        PixelChannelOrder channelOrder = PixelChannelOrder::Rgba;
    };

    struct PixelRect
    {
        std::size_t x;
        std::size_t y;
        std::size_t width;
        std::size_t height;
    };

    struct MeterColorCandidate
    {
        Rgba8 color;
    };

    struct MeterPixelSampleConfig
    {
        PixelRect region;
        std::size_t maximumFillWidth;
        std::size_t minimumMatchingPixelsPerColumn;
        std::uint8_t channelTolerance;
        // Reject isolated palette-coloured pixels that cannot represent a bar.
        std::size_t minimumContiguousColumns = 1;
    };

    struct MeterPixelSample
    {
        bool valid;
        double normalizedValue;
        Rgba8 observedColor;
        std::size_t filledColumns;
        std::size_t fillStartColumn;
        std::size_t fillStartRow;
        std::size_t fillHeight;
        std::size_t rawRunWidth;
        std::size_t matchedPixelCount;
        std::size_t colorCandidateIndex;
        double confidence;
    };

    // Samples the longest contiguous horizontal colour run anywhere in a
    // bounded 8-bit RGBA/BGRA image region. This supports left-, right-, and center-
    // anchored fills without assuming the Flash symbol registration point.
    // Candidate colours are supplied by the caller; this
    // helper contains no game palette constants or assumptions about
    // meter position. A valid empty region returns a zero fill.
    // Returns false for future-dated samples and samples older than maxAgeFrames.
    bool AdvanceMissingMeterSampleCount(
        unsigned& missingFrames,
        unsigned requiredMissingFrames) noexcept;

    bool IsMeterPixelSampleFresh(
        std::uint64_t currentFrameId,
        std::uint64_t sampleFrameId,
        std::uint64_t maxAgeFrames) noexcept;

    bool SampleHorizontalMeter(
        const PixelBufferView& image,
        const MeterPixelSampleConfig& config,
        const MeterColorCandidate* candidates,
        std::size_t candidateCount,
        MeterPixelSample& sample) noexcept;
}
