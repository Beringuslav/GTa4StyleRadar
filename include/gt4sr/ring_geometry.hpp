#pragma once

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

    // RingThickness is supplied by the eventual renderer/configuration in
    // the same local units as outerRadius. No GTA IV measurement is assumed.
    bool BuildRingBandGeometry(
        double outerRadius,
        double ringThickness,
        RingBandGeometry& geometry) noexcept;

    inline constexpr double kDegreesPerSegment = 120.0;
    inline constexpr double kFullCircleDegrees = 360.0;

    // Segment angles are expressed in a neutral local coordinate system.
    // Screen orientation and clockwise/counter-clockwise mapping belong to
    // the eventual renderer and are intentionally not fixed here.
    ArcRange GetSegmentArc(RingSegment segment) noexcept;

    // Converts a live game value to [0, 1]. Invalid maxima and non-finite
    // inputs safely produce zero; values are clamped to the valid range.
    double NormalizeMeterValue(double value, double maximum) noexcept;

    // Returns the filled portion of the segment's 120-degree range.
    double GetSegmentFillSweepDegrees(
        RingSegment segment,
        double value,
        double maximum) noexcept;
}
