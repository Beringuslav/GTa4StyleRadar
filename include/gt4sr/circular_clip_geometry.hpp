#pragma once

namespace gt4sr::radar
{
    struct Point2D
    {
        double x;
        double y;
    };

    // Coordinates use a circle-centered normalized space. A point already
    // inside radius is unchanged; an outside point is projected radially
    // onto the perimeter. The caller must apply the game's verified
    // world-to-radar transform before using this helper.
    Point2D ClampBlipToCircle(Point2D point, double radius) noexcept;

    // Converts a rectangular normalized radar coordinate into a circular
    // viewport coordinate while preserving its direction from the center.
    // This is geometry only; it does not hook or alter the game renderer.
    Point2D ClampBlipToCircularViewport(Point2D point) noexcept;
}
