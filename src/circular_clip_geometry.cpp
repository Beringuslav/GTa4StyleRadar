#include "gt4sr/circular_clip_geometry.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
    constexpr double kPolylineJoinTolerance = 1e-10;

    bool SamePoint(gt4sr::radar::Point2D a, gt4sr::radar::Point2D b) noexcept
    {
        return std::hypot(a.x - b.x, a.y - b.y) <= kPolylineJoinTolerance;
    }
}

namespace gt4sr::radar
{
    Point2D ClampBlipToCircle(Point2D point, double radius) noexcept
    {
        if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
            !std::isfinite(radius) || radius <= 0.0)
        {
            return { 0.0, 0.0 };
        }

        const double distance = std::hypot(point.x, point.y);
        if (!std::isfinite(distance) || distance <= radius || distance == 0.0)
        {
            return point;
        }

        const double scale = radius / distance;
        return { point.x * scale, point.y * scale };
    }

    Point2D ClampBlipToCircleWithExtent(
        Point2D point,
        double radius,
        double iconExtent) noexcept
    {
        if (!std::isfinite(iconExtent) || iconExtent < 0.0 ||
            !std::isfinite(radius) || radius <= 0.0)
        {
            return { 0.0, 0.0 };
        }

        const double safeRadius = radius - iconExtent;
        if (safeRadius <= 0.0)
        {
            return { 0.0, 0.0 };
        }

        return ClampBlipToCircle(point, safeRadius);
    }

    Point2D ClampBlipToCircularViewport(Point2D point) noexcept
    {
        return ClampBlipToCircle(point, 1.0);
    }

    bool ComputeLocalRadiiForScreenCircle(
        double screenRadius,
        double stageScaleX,
        double stageScaleY,
        double& localRadiusX,
        double& localRadiusY) noexcept
    {
        localRadiusX = 0.0;
        localRadiusY = 0.0;

        if (!std::isfinite(screenRadius) || screenRadius <= 0.0 ||
            !std::isfinite(stageScaleX) || stageScaleX == 0.0 ||
            !std::isfinite(stageScaleY) || stageScaleY == 0.0)
        {
            return false;
        }

        const double radiusX = screenRadius / std::fabs(stageScaleX);
        const double radiusY = screenRadius / std::fabs(stageScaleY);
        if (!std::isfinite(radiusX) || !std::isfinite(radiusY) ||
            radiusX <= 0.0 || radiusY <= 0.0)
        {
            return false;
        }

        localRadiusX = radiusX;
        localRadiusY = radiusY;
        return true;
    }

    bool BuildEllipseMaskPolygon(
        Point2D center,
        double radiusX,
        double radiusY,
        std::size_t segments,
        Polyline2D& polygon)
    {
        polygon.clear();

        constexpr std::size_t minSegments = 12;
        constexpr std::size_t maxSegments = 512;
        constexpr double pi = 3.14159265358979323846;

        if (!std::isfinite(center.x) || !std::isfinite(center.y) ||
            !std::isfinite(radiusX) || !std::isfinite(radiusY) ||
            radiusX <= 0.0 || radiusY <= 0.0 ||
            segments < minSegments || segments > maxSegments)
        {
            return false;
        }

        polygon.reserve(segments + 1);
        for (std::size_t i = 0; i < segments; ++i)
        {
            const double angle = (2.0 * pi * static_cast<double>(i)) /
                static_cast<double>(segments);
            const Point2D point{
                center.x + radiusX * std::cos(angle),
                center.y + radiusY * std::sin(angle)
            };

            if (!std::isfinite(point.x) || !std::isfinite(point.y))
            {
                polygon.clear();
                return false;
            }

            polygon.push_back(point);
        }

        polygon.push_back(polygon.front());
        return true;
    }

    bool ClipSegmentToCircle(
        Segment2D segment,
        double radius,
        Segment2D& clipped) noexcept
    {
        clipped = { { 0.0, 0.0 }, { 0.0, 0.0 } };

        const Point2D p = segment.start;
        const Point2D q = segment.end;
        if (!std::isfinite(p.x) || !std::isfinite(p.y) ||
            !std::isfinite(q.x) || !std::isfinite(q.y) ||
            !std::isfinite(radius) || radius <= 0.0)
        {
            return false;
        }

        const double dx = q.x - p.x;
        const double dy = q.y - p.y;
        const double a = dx * dx + dy * dy;
        const double radiusSquared = radius * radius;
        const double c = p.x * p.x + p.y * p.y - radiusSquared;

        if (a == 0.0)
        {
            if (c <= 0.0)
            {
                clipped = segment;
                return true;
            }
            return false;
        }

        const double b = 2.0 * (p.x * dx + p.y * dy);
        const double discriminant = b * b - 4.0 * a * c;
        if (!std::isfinite(discriminant) || discriminant < 0.0)
        {
            return false;
        }

        const double root = std::sqrt(discriminant);
        const double inverseTwoA = 1.0 / (2.0 * a);
        const double first = (-b - root) * inverseTwoA;
        const double second = (-b + root) * inverseTwoA;

        const double tStart = std::max(0.0, first);
        const double tEnd = std::min(1.0, second);
        if (tStart > tEnd)
        {
            return false;
        }

        clipped = {
            { p.x + dx * tStart, p.y + dy * tStart },
            { p.x + dx * tEnd, p.y + dy * tEnd }
        };
        return true;
    }

    bool ClipPolylineToCircle(
        const Polyline2D& points,
        double radius,
        PolylineCollection2D& clippedPolylines)
    {
        clippedPolylines.clear();
        if (points.size() < 2 || !std::isfinite(radius) || radius <= 0.0)
        {
            return false;
        }

        Polyline2D current;

        const auto flush = [&]()
        {
            if (current.size() >= 2)
            {
                clippedPolylines.push_back(std::move(current));
            }
            current.clear();
        };

        for (std::size_t i = 1; i < points.size(); ++i)
        {
            Segment2D segment{};
            if (!ClipSegmentToCircle(
                { points[i - 1], points[i] }, radius, segment))
            {
                flush();
                continue;
            }

            // Preserve a tangent or duplicate inside point as a possible
            // join to the next segment. A lone point is discarded by flush.
            if (SamePoint(segment.start, segment.end))
            {
                if (current.empty())
                {
                    current.push_back(segment.start);
                }
                else if (!SamePoint(current.back(), segment.start))
                {
                    flush();
                    current.push_back(segment.start);
                }
                continue;
            }

            if (current.empty())
            {
                current.push_back(segment.start);
                current.push_back(segment.end);
                continue;
            }

            if (!SamePoint(current.back(), segment.start))
            {
                flush();
                current.push_back(segment.start);
            }

            if (!SamePoint(current.back(), segment.end))
            {
                current.push_back(segment.end);
            }
        }

        flush();
        return !clippedPolylines.empty();
    }
}
