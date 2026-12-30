#include "gt4sr/meter_pixel_sampler.hpp"

#include <algorithm>
#include <array>
#include <limits>

namespace gt4sr::radar
{
    namespace
    {
        constexpr std::size_t kMaximumCandidates = 8;

        struct RunStatistics
        {
            std::size_t startColumn = 0;
            std::size_t length = 0;
            std::size_t minimumRow = std::numeric_limits<std::size_t>::max();
            std::size_t maximumRow = 0;
            std::size_t matchedPixels = 0;
            std::array<std::uint64_t, kMaximumCandidates> candidateCounts{};
            std::uint64_t sumR = 0;
            std::uint64_t sumG = 0;
            std::uint64_t sumB = 0;
            std::uint64_t sumA = 0;
        };

        std::uint8_t ChannelDistance(std::uint8_t left, std::uint8_t right) noexcept
        {
            return left > right
                ? static_cast<std::uint8_t>(left - right)
                : static_cast<std::uint8_t>(right - left);
        }

        bool FindMatchingCandidate(
            const Rgba8& pixel,
            const MeterColorCandidate* candidates,
            std::size_t candidateCount,
            std::uint8_t tolerance,
            std::size_t& candidateIndex) noexcept
        {
            unsigned int bestDistance = std::numeric_limits<unsigned int>::max();
            bool found = false;

            for (std::size_t index = 0; index < candidateCount; ++index)
            {
                const Rgba8& expected = candidates[index].color;
                const std::uint8_t dr = ChannelDistance(pixel.r, expected.r);
                const std::uint8_t dg = ChannelDistance(pixel.g, expected.g);
                const std::uint8_t db = ChannelDistance(pixel.b, expected.b);

                if (dr > tolerance || dg > tolerance || db > tolerance)
                {
                    continue;
                }

                const unsigned int distance =
                    static_cast<unsigned int>(dr) +
                    static_cast<unsigned int>(dg) +
                    static_cast<unsigned int>(db);

                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    candidateIndex = index;
                    found = true;
                }
            }

            return found;
        }

        bool IsValidImage(const PixelBufferView& image) noexcept
        {
            if (image.pixels == nullptr || image.width == 0 || image.height == 0)
            {
                return false;
            }

            if (image.width > std::numeric_limits<std::size_t>::max() / 4)
            {
                return false;
            }

            if ((image.channelOrder != PixelChannelOrder::Rgba && image.channelOrder != PixelChannelOrder::Bgra) ||
                image.rowPitchBytes < image.width * 4 ||
                image.rowPitchBytes == 0 ||
                image.height > std::numeric_limits<std::size_t>::max() / image.rowPitchBytes)
            {
                return false;
            }

            return true;
        }

        void FinalizeRun(
            const RunStatistics& current,
            RunStatistics& best) noexcept
        {
            if (current.length > best.length)
            {
                best = current;
            }
        }
    }

    bool SampleHorizontalMeter(
        const PixelBufferView& image,
        const MeterPixelSampleConfig& config,
        const MeterColorCandidate* candidates,
        std::size_t candidateCount,
        MeterPixelSample& sample) noexcept
    {
        sample = {};

        if (!IsValidImage(image) ||
            candidates == nullptr ||
            candidateCount == 0 ||
            candidateCount > kMaximumCandidates ||
            config.region.width == 0 ||
            config.region.height == 0 ||
            config.maximumFillWidth == 0 ||
            config.maximumFillWidth > config.region.width ||
            config.minimumMatchingPixelsPerColumn == 0 ||
            config.minimumContiguousColumns == 0 ||
            config.minimumContiguousColumns > config.region.width ||
            config.minimumMatchingPixelsPerColumn > config.region.height ||
            config.region.x > image.width ||
            config.region.y > image.height ||
            config.region.width > image.width - config.region.x ||
            config.region.height > image.height - config.region.y)
        {
            return false;
        }

        RunStatistics currentRun{};
        RunStatistics bestRun{};

        for (std::size_t column = 0; column < config.region.width; ++column)
        {
            std::size_t columnMatches = 0;
            std::size_t columnMinimumRow = std::numeric_limits<std::size_t>::max();
            std::size_t columnMaximumRow = 0;
            std::array<std::uint64_t, kMaximumCandidates> columnCandidateCounts{};
            std::uint64_t columnSumR = 0;
            std::uint64_t columnSumG = 0;
            std::uint64_t columnSumB = 0;
            std::uint64_t columnSumA = 0;

            for (std::size_t row = 0; row < config.region.height; ++row)
            {
                const std::size_t pixelX = config.region.x + column;
                const std::size_t pixelY = config.region.y + row;
                const std::uint8_t* pixelBytes =
                    image.pixels + pixelY * image.rowPitchBytes + pixelX * 4;

                const Rgba8 pixel = image.channelOrder == PixelChannelOrder::Bgra
                    ? Rgba8{ pixelBytes[2], pixelBytes[1], pixelBytes[0], pixelBytes[3] }
                    : Rgba8{ pixelBytes[0], pixelBytes[1], pixelBytes[2], pixelBytes[3] };

                std::size_t candidateIndex = 0;
                if (!FindMatchingCandidate(
                    pixel,
                    candidates,
                    candidateCount,
                    config.channelTolerance,
                    candidateIndex))
                {
                    continue;
                }

                ++columnMatches;
                columnMinimumRow = std::min(columnMinimumRow, row);
                columnMaximumRow = std::max(columnMaximumRow, row);
                ++columnCandidateCounts[candidateIndex];
                columnSumR += pixel.r;
                columnSumG += pixel.g;
                columnSumB += pixel.b;
                columnSumA += pixel.a;
            }

            if (columnMatches < config.minimumMatchingPixelsPerColumn)
            {
                FinalizeRun(currentRun, bestRun);
                currentRun = {};
                continue;
            }

            if (currentRun.length == 0)
            {
                currentRun.startColumn = column;
            }

            ++currentRun.length;
            currentRun.minimumRow = std::min(currentRun.minimumRow, columnMinimumRow);
            currentRun.maximumRow = std::max(currentRun.maximumRow, columnMaximumRow);
            currentRun.matchedPixels += columnMatches;
            currentRun.sumR += columnSumR;
            currentRun.sumG += columnSumG;
            currentRun.sumB += columnSumB;
            currentRun.sumA += columnSumA;

            for (std::size_t index = 0; index < candidateCount; ++index)
            {
                currentRun.candidateCounts[index] += columnCandidateCounts[index];
            }
        }

        FinalizeRun(currentRun, bestRun);

        // A single matching column is common in map labels, blip edges and
        // anti-aliased HUD details. It is not enough evidence for a horizontal
        // meter fill, even when its pixels span several rows.
        if (bestRun.length < config.minimumContiguousColumns)
        {
            bestRun = {};
        }

        sample.valid = true;
        sample.filledColumns = std::min(
            bestRun.length,
            config.maximumFillWidth);
        sample.fillStartColumn = bestRun.length == 0
            ? 0
            : bestRun.startColumn;
        sample.fillStartRow = bestRun.length == 0
            ? 0
            : bestRun.minimumRow;
        sample.fillHeight = bestRun.length == 0
            ? 0
            : bestRun.maximumRow - bestRun.minimumRow + 1;
        sample.rawRunWidth = bestRun.length;
        sample.matchedPixelCount = bestRun.matchedPixels;
        sample.normalizedValue =
            static_cast<double>(sample.filledColumns) /
            static_cast<double>(config.maximumFillWidth);

        std::size_t dominantCandidate = 0;
        for (std::size_t index = 1; index < candidateCount; ++index)
        {
            if (bestRun.candidateCounts[index] >
                bestRun.candidateCounts[dominantCandidate])
            {
                dominantCandidate = index;
            }
        }
        sample.colorCandidateIndex = dominantCandidate;

        if (bestRun.matchedPixels != 0)
        {
            const std::uint64_t count =
                static_cast<std::uint64_t>(bestRun.matchedPixels);
            sample.observedColor = {
                static_cast<std::uint8_t>(bestRun.sumR / count),
                static_cast<std::uint8_t>(bestRun.sumG / count),
                static_cast<std::uint8_t>(bestRun.sumB / count),
                static_cast<std::uint8_t>(bestRun.sumA / count)
            };

            const double possiblePixels =
                static_cast<double>(bestRun.length) *
                static_cast<double>(sample.fillHeight);
            sample.confidence = possiblePixels > 0.0
                ? static_cast<double>(bestRun.matchedPixels) / possiblePixels
                : 0.0;
        }
        else
        {
            sample.observedColor = candidates[dominantCandidate].color;
            sample.confidence = 0.0;
        }

        sample.normalizedValue =
            std::clamp(sample.normalizedValue, 0.0, 1.0);
        sample.confidence =
            std::clamp(sample.confidence, 0.0, 1.0);
        return true;
    }
    bool AdvanceMissingMeterSampleCount(
        unsigned& missingFrames,
        unsigned requiredMissingFrames) noexcept
    {
        if (requiredMissingFrames == 0)
        {
            return true;
        }

        if (missingFrames < requiredMissingFrames)
        {
            ++missingFrames;
        }

        return missingFrames >= requiredMissingFrames;
    }

    bool IsMeterPixelSampleFresh(
        std::uint64_t currentFrameId,
        std::uint64_t sampleFrameId,
        std::uint64_t maxAgeFrames) noexcept
    {
        return sampleFrameId <= currentFrameId &&
            currentFrameId - sampleFrameId <= maxAgeFrames;
    }
}
