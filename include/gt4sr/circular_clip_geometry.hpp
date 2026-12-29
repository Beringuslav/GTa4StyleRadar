#pragma once

#include <cstddef>
#include <vector>

namespace gt4sr::radar
{
    struct Point2D
    {
        double x;
        double y;
    };

    struct Segment2D
    {
        Point2D start;
        Point2D end;
    };

    using Polyline2D = std::vector<Point2D>;
    using PolylineCollection2D = std::vector<Polyline2D>;

    // Converts a desired screen-space circle radius into local X/Y radii
    // before a non-uniform Scaleform stage transform. Scale magnitudes are
    // used so mirrored axes remain valid.
    bool ComputeLocalRadiiForScreenCircle(
        double screenRadius,
        double stageScaleX,
        double stageScaleY,
        double& localRadiusX,
        double& localRadiusY) noexcept;

    // Builds a closed polygon suitable for a runtime Scaleform mask. The
    // caller supplies radii in the target mask's local coordinate space;
    // unequal radii can compensate for a non-uniform stage transform.
    // Segment count is bounded to avoid unreasonable allocations.
    bool BuildEllipseMaskPolygon(
        Point2D center,
        double radiusX,
        double radiusY,
        std::size_t segments,
        Polyline2D& polygon);

    // Clips a 2D segment to the filled circular viewport. Returns false when
    // the segment has no point inside the circle or the input is invalid.
    // Coordinates must already be relative to the radar center.
    bool ClipSegmentToCircle(
        Segment2D segment,
        double radius,
        Segment2D& clipped) noexcept;

    // Clips an ordered polyline into one or more continuous visible runs.
    // Disconnected runs remain separate so callers can issue a new moveTo
    // rather than accidentally drawing a chord across an outside region.
    // Input points must already be transformed into radar-centered space.
    bool ClipPolylineToCircle(
        const Polyline2D& points,
        double radius,
        PolylineCollection2D& clippedPolylines);
}
