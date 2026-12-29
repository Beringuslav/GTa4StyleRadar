#include "gt4sr/circular_clip_geometry.hpp"

#include <algorithm>
#include <cmath>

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

    Point2D ClampBlipToCircularViewport(Point2D point) noexcept
    {
        return ClampBlipToCircle(point, 1.0);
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
}
