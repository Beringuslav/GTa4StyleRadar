#include "gt4sr/meter_pixel_sampler.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    bool NearlyEqual(double left, double right)
    {
        return std::fabs(left - right) < 0.000001;
    }

    void SetPixel(
        std::vector<std::uint8_t>& pixels,
        std::size_t width,
        std::size_t x,
        std::size_t y,
        gt4sr::radar::Rgba8 color)
    {
        const std::size_t offset = (y * width + x) * 4;
        pixels[offset + 0] = color.r;
        pixels[offset + 1] = color.g;
        pixels[offset + 2] = color.b;
        pixels[offset + 3] = color.a;
    }
}

int main()
{
    using namespace gt4sr::radar;

    constexpr std::size_t width = 12;
    constexpr std::size_t height = 5;
    const Rgba8 background{ 0, 0, 0, 255 };
    const Rgba8 green{ 30, 210, 70, 255 };
    const Rgba8 red{ 220, 35, 25, 255 };
    const MeterColorCandidate candidates[]{
        { green },
        { red }
    };

    std::vector<std::uint8_t> pixels(width * height * 4);
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }

    // Five filled columns, with three matching rows in each column.
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 0; x < 5; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }

    const PixelBufferView image{ pixels.data(), width, height, width * 4, PixelChannelOrder::Rgba };
    const MeterPixelSampleConfig config{
        PixelRect{ 0, 1, 10, 3 },
        10,
        2,
        4
    };

    MeterPixelSample sample{};
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "valid RGBA meter region is sampled");
    Check(sample.valid && NearlyEqual(sample.normalizedValue, 0.5),
        "half-width fill returns a normalized value of 0.5");
    Check(sample.filledColumns == 5 && sample.fillStartColumn == 0 &&
          sample.fillStartRow == 0 && sample.fillHeight == 3 &&
          sample.rawRunWidth == 5 && sample.matchedPixelCount == 15,
        "left-anchored fill width, pixel bounds and matching count are reported");
    Check(sample.colorCandidateIndex == 0 &&
          sample.observedColor.r == green.r &&
          sample.observedColor.g == green.g &&
          sample.observedColor.b == green.b,
        "dominant palette candidate and observed colour are returned");
    Check(NearlyEqual(sample.confidence, 1.0),
        "fully matched fill rows report full confidence");

    // Low-health red is identified from a caller-supplied alternate palette
    // candidate rather than a hard-coded game RGB value. Clear the previous
    // green sample first so the two candidates cannot form one contiguous run.
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 0; x < 4; ++x)
        {
            SetPixel(pixels, width, x, y, red);
        }
    }
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "alternate health palette colour is accepted");
    Check(NearlyEqual(sample.normalizedValue, 0.4) &&
          sample.colorCandidateIndex == 1 &&
          sample.observedColor.r == red.r,
        "red health fill is measured and classified without hard-coded colours");

    // One matching pixel per column is below the requested row threshold.
    // Clear the entire previous red run before adding sparse noise.
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t x = 0; x < 8; ++x)
    {
        SetPixel(pixels, width, x, 2, green);
    }
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "sparse row noise is safely processed");
    Check(NearlyEqual(sample.normalizedValue, 0.0) &&
          sample.filledColumns == 0 &&
          NearlyEqual(sample.confidence, 0.0),
        "isolated matching pixels do not create a false filled meter");

    // Empty meter is a valid zero value when the caller has independently
    // established that this exact meter region is active.
    Check(sample.valid && sample.observedColor.r == green.r,
        "empty meter retains the caller-supplied palette colour");

    // Disconnected runs are not joined; the longest valid run is selected.
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 0; x < 3; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
        for (std::size_t x = 5; x < 9; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "disconnected pixel runs are processed");
    Check(NearlyEqual(sample.normalizedValue, 0.4) &&
          sample.fillStartColumn == 5,
        "the longest contiguous run is selected independent of its position");

    // Runtime sampling requires at least two adjacent columns. A single
    // vertical stripe in the map must not be interpreted as a meter.
    const MeterPixelSampleConfig runtimeLikeConfig{
        PixelRect{ 0, 0, width, height },
        10,
        2,
        4,
        2
    };
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        SetPixel(pixels, width, 4, y, green);
    }
    Check(SampleHorizontalMeter(
        image, runtimeLikeConfig, candidates, 2, sample),
        "isolated vertical colour stripe is processed");
    Check(sample.valid && sample.rawRunWidth == 0 &&
          NearlyEqual(sample.normalizedValue, 0.0) &&
          NearlyEqual(sample.confidence, 0.0),
        "single-column map detail is rejected as a meter fill");

    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 4; x <= 5; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }
    Check(SampleHorizontalMeter(
        image, runtimeLikeConfig, candidates, 2, sample),
        "two-column horizontal fill is processed");
    Check(sample.rawRunWidth == 2 &&
          NearlyEqual(sample.normalizedValue, 0.2),
        "minimum-width horizontal fill remains measurable");

    // Right-anchored and center-anchored Flash fills are supported without
    // assuming the symbol's registration point.
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 5; x < 10; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "right-anchored meter is sampled");
    Check(NearlyEqual(sample.normalizedValue, 0.5) &&
          sample.fillStartColumn == 5,
        "right-anchored fill reports its normalized width and position");

    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            SetPixel(pixels, width, x, y, background);
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 3; x < 8; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }
    Check(SampleHorizontalMeter(
        image, config, candidates, 2, sample),
        "center-anchored meter is sampled");
    Check(NearlyEqual(sample.normalizedValue, 0.5) &&
          sample.fillStartColumn == 3,
        "center-anchored fill reports its normalized width and position");

    const MeterPixelSampleConfig fullConfig{
        PixelRect{ 0, 1, 10, 3 },
        10,
        2,
        4
    };
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 0; x < 10; ++x)
        {
            SetPixel(pixels, width, x, y, green);
        }
    }
    Check(SampleHorizontalMeter(
        image, fullConfig, candidates, 2, sample),
        "full meter is sampled");
    Check(NearlyEqual(sample.normalizedValue, 1.0),
        "full meter clamps to normalized value one");


    std::vector<std::uint8_t> bgraPixels(width * height * 4);
    for (std::size_t y = 0; y < height; ++y)
    {
        for (std::size_t x = 0; x < width; ++x)
        {
            const std::size_t offset = (y * width + x) * 4;
            bgraPixels[offset + 0] = background.b;
            bgraPixels[offset + 1] = background.g;
            bgraPixels[offset + 2] = background.r;
            bgraPixels[offset + 3] = background.a;
        }
    }
    for (std::size_t y = 1; y <= 3; ++y)
    {
        for (std::size_t x = 0; x < 5; ++x)
        {
            const std::size_t offset = (y * width + x) * 4;
            bgraPixels[offset + 0] = green.b;
            bgraPixels[offset + 1] = green.g;
            bgraPixels[offset + 2] = green.r;
            bgraPixels[offset + 3] = green.a;
        }
    }
    const PixelBufferView bgraImage{ bgraPixels.data(), width, height, width * 4, PixelChannelOrder::Bgra };
    Check(SampleHorizontalMeter(bgraImage, config, candidates, 2, sample),
        "BGRA8 meter region is sampled");
    Check(NearlyEqual(sample.normalizedValue, 0.5) &&
          sample.observedColor.r == green.r &&
          sample.observedColor.g == green.g &&
          sample.observedColor.b == green.b,
        "BGRA8 channels normalize to the expected RGBA meter sample");

    MeterPixelSample rejected{};
    const PixelBufferView invalidImage{ nullptr, width, height, width * 4, PixelChannelOrder::Rgba };
    Check(!SampleHorizontalMeter(
        invalidImage, config, candidates, 2, rejected),
        "null pixel buffer is rejected");
    Check(!rejected.valid && NearlyEqual(rejected.normalizedValue, 0.0),
        "rejected input resets the output sample");

    const MeterPixelSampleConfig invalidBounds{
        PixelRect{ width - 2, 0, 4, 2 },
        4,
        1,
        4
    };
    Check(!SampleHorizontalMeter(
        image, invalidBounds, candidates, 2, rejected),
        "meter region extending outside the image is rejected");

    const MeterPixelSampleConfig invalidStride{
        PixelRect{ 0, 0, 4, 2 },
        4,
        1,
        4
    };
    const PixelBufferView shortStride{
        pixels.data(), width, height, width * 4 - 1, PixelChannelOrder::Rgba
    };
    Check(!SampleHorizontalMeter(
        shortStride, invalidStride, candidates, 2, rejected),
        "row pitch smaller than the RGBA row size is rejected");

    Check(!SampleHorizontalMeter(
        image, config, nullptr, 2, rejected),
        "null palette candidates are rejected");
    Check(!SampleHorizontalMeter(
        image, config, candidates, 0, rejected),
        "empty palette candidate list is rejected");
    Check(!SampleHorizontalMeter(
        image, config, candidates, 9, rejected),
        "palette candidate count is bounded");
    Check(!SampleHorizontalMeter(
        image,
        MeterPixelSampleConfig{ PixelRect{ 0, 0, 4, 2 }, 0, 1, 4 },
        candidates, 2, rejected),
        "zero maximum fill width is rejected");
    Check(!SampleHorizontalMeter(
        image,
        MeterPixelSampleConfig{ PixelRect{ 0, 0, 4, 2 }, 4, 0, 4 },
        candidates, 2, rejected),
        "zero matching-pixel threshold is rejected");

    unsigned missingFrames = 0;
    Check(!AdvanceMissingMeterSampleCount(missingFrames, 3) && missingFrames == 1,
        "first missing meter sample is debounced");
    Check(!AdvanceMissingMeterSampleCount(missingFrames, 3) && missingFrames == 2,
        "second missing meter sample is debounced");
    Check(AdvanceMissingMeterSampleCount(missingFrames, 3) && missingFrames == 3,
        "third consecutive missing meter sample is accepted as empty");
    Check(AdvanceMissingMeterSampleCount(missingFrames, 3) && missingFrames == 3,
        "missing meter sample counter remains bounded");

    Check(IsMeterPixelSampleFresh(10, 10, 30),
        "current meter readback is fresh");
    Check(IsMeterPixelSampleFresh(40, 10, 30),
        "meter readback remains fresh at the configured age boundary");
    Check(!IsMeterPixelSampleFresh(41, 10, 30),
        "meter readback older than the configured frame age is rejected");
    Check(!IsMeterPixelSampleFresh(10, 11, 30),
        "future-dated meter readback is rejected");

    if (failures != 0)
    {
        std::cerr << failures << " meter pixel sampler test(s) failed.\n";
        return 1;
    }

    std::cout << "All meter pixel sampler tests passed.\n";
    return 0;
}
