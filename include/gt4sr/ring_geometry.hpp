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
    };

    bool BuildRingBandGeometry(
        double outerRadius,
        double ringThickness,
        RingBandGeometry& geometry) noexcept;

    // Converts alpha-silhouette inner/outer radius ratios into the
    // outer-radius/thickness form used by BuildRingBandGeometry.
    bool BuildRingBandGeometryFromRatios(
        double innerRadiusRatio,
        double outerRadiusRatio,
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
        RingRenderPlan& plan) noexcept;

    // Directional fill clipped to one fixed 120-degree sector. Health and ability
    // deplete top-to-bottom; armor depletes right-to-left. The optional wave affects only the edge.
    bool BuildRingDirectionalFillTriangleVertices(
        const RingBandGeometry& band,
        RingSegment segment,
        double normalizedValue,
        bool enableWaveEffect,
        double elapsedSeconds,
        double phaseOffset,
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices);

    // Static triangle-list mesh for one filled ring arc.
    bool BuildRingArcTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& arc,
        unsigned int subdivisionsPerFullCircle,
        std::vector<RingVertex>& vertices);

    // Static radial fill. A meter fills outward from the inner radius within
    // its fixed 120-degree sector; zero produces no triangles.
    bool BuildRingRadialFillTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& segmentArc,
        double normalizedValue,
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices);

    // Animated radial fill adapted from Bully-ish-HudUi's two-sine liquid edge.
    // The 48 source columns map to angular distance along the sector; fill depth
    // is radial. Armor reverses its local horizontal coordinate so its wave
    // visibly travels left-to-right across the lower sector. A zero meter is
    // always an empty mesh, and every vertex stays inside the ring band/sector.
    bool BuildRingWaveFillTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& segmentArc,
        double normalizedValue,
        double elapsedSeconds,
        double phaseOffset,
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices);

    inline constexpr double kDegreesPerSegment = 120.0;
    inline constexpr double kFullCircleDegrees = 360.0;

    ArcRange GetSegmentArc(RingSegment segment) noexcept;

    // Normalizes the wave's across-axis coordinate to the local bounds of a
    // specific 120-degree sector, matching the source indicator's full-width
    // 48-column wave rather than compressing it into the full disc width.
    double NormalizeDirectionalWaveCoordinate(
        RingSegment segment,
        const RingVertex& point,
        double outerRadius) noexcept;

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
