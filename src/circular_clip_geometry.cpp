#include "gt4sr/circular_clip_geometry.hpp"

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
}
