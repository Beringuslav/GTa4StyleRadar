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

    // Renderer-independent description: no colours, textures, GPU handles
    // or graphics API assumptions are embedded in this data structure.
    struct RingRenderPlan
    {
        RingBandGeometry band;
        std::array<ArcRange, 3> meterFills;
        std::array<RingSeparatorGeometry, 3> separators;
        // Index 0 is the inner contour; index 1 is the outer contour.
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

    // Meter arrays are ordered Health, Armor, SpecialAbility. Stroke widths
    // use ring-local units and are supplied by the caller, not guessed.
    // On failure, plan is reset to an empty value.
    bool BuildRingRenderPlan(
        const RingBandGeometry& band,
        const std::array<double, 3>& meterValues,
        const std::array<double, 3>& meterMaxima,
        double separatorStrokeWidth,
        double contourStrokeWidth,
        RingRenderPlan& plan) noexcept;

    // Builds a triangle-list mesh for one ring-band arc. Each triangle is
    // three consecutive vertices. Coordinates are centered on (0,0), with
    // +X right, +Y down, and 0 degrees at 12 o'clock increasing clockwise.
    // subdivisionsPerFullCircle is supplied by the renderer; no tessellation
    // quality or pixel scale is silently selected here. The output is cleared
    // on invalid input. Allocation failures may propagate to the caller.
    bool BuildRingArcTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& arc,
        unsigned int subdivisionsPerFullCircle,
        std::vector<RingVertex>& vertices);

    inline constexpr double kDegreesPerSegment = 120.0;
    inline constexpr double kFullCircleDegrees = 360.0;

    // 0 degrees is 12 o'clock; angles increase clockwise. Health is
    // upper-right, armor lower half, and special ability upper-left.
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
