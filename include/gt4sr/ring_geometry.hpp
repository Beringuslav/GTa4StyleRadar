#pragma once

#include <array>

namespace gt4sr::radar
{
    enum class RingSegment
    {
        Health = 0,
        Armor = 1,
        SpecialAbility = 2
    };

    struct ArcRange
    {
        double startDegrees;
        double sweepDegrees;
    };

    struct RingBandGeometry
    {
        double innerRadius;
        double outerRadius;
        double thickness;
    };

    // A radial separator is centered on a shared segment boundary. strokeWidth
    // is the renderer's line width in the same local units as the radii.
    struct RingSeparatorGeometry
    {
        double angleDegrees;
        double innerRadius;
        double outerRadius;
        double strokeWidth;
    };

    // RingThickness is supplied by the eventual renderer/configuration in
    // the same local units as outerRadius. No GTA IV measurement is assumed.
    bool BuildRingBandGeometry(
        double outerRadius,
        double ringThickness,
        RingBandGeometry& geometry) noexcept;

    // Produces the three radial separator centerlines at the shared 12, 4,
    // and 8 o'clock boundaries. The renderer supplies the visual colour
    // (black for the reference design) and line rasterization.
    bool BuildRingSeparatorGeometry(
        const RingBandGeometry& band,
        double strokeWidth,
        std::array<RingSeparatorGeometry, 3>& separators) noexcept;

    inline constexpr double kDegreesPerSegment = 120.0;
    inline constexpr double kFullCircleDegrees = 360.0;

    // Ring-local angle convention: 0 degrees is 12 o'clock and angles
    // increase clockwise. The three equal segments meet at 12, 4, and 8
    // o'clock: health occupies the upper-right, armor the lower half, and
    // special ability the upper-left. The renderer maps this local ring to
    // the gameplay radar's final screen-space center and radius.
    ArcRange GetSegmentArc(RingSegment segment) noexcept;

    // Converts a live game value to [0, 1]. Invalid maxima and non-finite
    // inputs safely produce zero; values are clamped to the valid range.
    double NormalizeMeterValue(double value, double maximum) noexcept;

    // Returns the filled arc while preserving the segment's fixed start angle.
    // Fill grows clockwise from the segment's own start boundary.
    ArcRange GetSegmentFillArc(
        RingSegment segment,
        double value,
        double maximum) noexcept;

    // Returns only the filled sweep for callers that need the scalar amount.
    double GetSegmentFillSweepDegrees(
        RingSegment segment,
        double value,
        double maximum) noexcept;
}
