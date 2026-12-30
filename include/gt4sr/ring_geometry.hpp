#pragma once

#include <array>
#include <vector>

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

    struct RingSeparatorGeometry
    {
        double angleDegrees;
        double innerRadius;
        double outerRadius;
        double strokeWidth;
    };

    struct RingContourGeometry
    {
        double radius;
        double strokeWidth;
    };

    struct RingVertex
    {
        double x;
        double y;
    };

    struct RingRenderPlan
    {
        RingBandGeometry band;
        std::array<ArcRange, 3> meterFills;
        std::array<RingSeparatorGeometry, 3> separators;
        std::array<RingContourGeometry, 2> contours;
    };

    bool BuildRingBandGeometry(
        double outerRadius,
        double ringThickness,
        RingBandGeometry& geometry) noexcept;

    bool BuildRingSeparatorGeometry(
        const RingBandGeometry& band,
        double strokeWidth,
        std::array<RingSeparatorGeometry, 3>& separators) noexcept;

    bool BuildRingRenderPlan(
        const RingBandGeometry& band,
        const std::array<double, 3>& meterValues,
        const std::array<double, 3>& meterMaxima,
        double separatorStrokeWidth,
        double contourStrokeWidth,
        RingRenderPlan& plan) noexcept;

    // Static triangle-list mesh for one filled ring arc.
    bool BuildRingArcTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& arc,
        unsigned int subdivisionsPerFullCircle,
        std::vector<RingVertex>& vertices);

    // Animated fill mesh. The wave moves the arc's terminal edge across the
    // ring thickness, while the segment's start and end boundaries remain
    // fixed. elapsedSeconds and phaseOffset are supplied by the caller so
    // this geometry helper remains deterministic and renderer-independent.
    // subdivisionsAcrossBand controls radial tessellation; angular cells are
    // added automatically so each triangle pair remains within a convex span.
    // A zero meter produces an empty mesh; full meters retain the subtle wave
    // from the reference mechanic while clamping it to the segment boundary.
    bool BuildRingWaveFillTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& segmentArc,
        double normalizedValue,
        double elapsedSeconds,
        double phaseOffset,
        unsigned int subdivisionsAcrossBand,
        std::vector<RingVertex>& vertices);

    inline constexpr double kDegreesPerSegment = 120.0;
    inline constexpr double kFullCircleDegrees = 360.0;

    ArcRange GetSegmentArc(RingSegment segment) noexcept;
    double NormalizeMeterValue(double value, double maximum) noexcept;
    ArcRange GetSegmentFillArc(
        RingSegment segment,
        double value,
        double maximum) noexcept;
    double GetSegmentFillSweepDegrees(
        RingSegment segment,
        double value,
        double maximum) noexcept;
}
