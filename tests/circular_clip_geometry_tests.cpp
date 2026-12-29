#include "gt4sr/circular_clip_geometry.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    bool Near(double a, double b)
    {
        return std::fabs(a - b) < 1e-9;
    }

    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }
}

int main()
{
    using namespace gt4sr::radar;

    const Point2D center = ClampBlipToCircularViewport({0.0, 0.0});
    Check(Near(center.x, 0.0) && Near(center.y, 0.0),
        "center remains at center");

    const Point2D inside = ClampBlipToCircularViewport({0.3, 0.4});
    Check(Near(inside.x, 0.3) && Near(inside.y, 0.4),
        "inside blip keeps its world-derived screen position");

    const Point2D corner = ClampBlipToCircularViewport({1.0, 1.0});
    Check(Near(std::hypot(corner.x, corner.y), 1.0),
        "rectangular corner is projected to circular perimeter");
    Check(Near(corner.x, 1.0 / std::sqrt(2.0)) &&
          Near(corner.y, 1.0 / std::sqrt(2.0)),
        "projection preserves direction from radar center");

    const Point2D horizontal = ClampBlipToCircle({2.0, 0.0}, 0.75);
    Check(Near(horizontal.x, 0.75) && Near(horizontal.y, 0.0),
        "outside horizontal blip clamps to configured radius");

    const Point2D invalid = ClampBlipToCircularViewport({
        std::numeric_limits<double>::quiet_NaN(), 1.0});
    Check(Near(invalid.x, 0.0) && Near(invalid.y, 0.0),
        "non-finite coordinates fail safely to center");

    const Point2D invalidRadius = ClampBlipToCircle({0.5, 0.5}, 0.0);
    Check(Near(invalidRadius.x, 0.0) && Near(invalidRadius.y, 0.0),
        "invalid radius fails safely to center");

    Segment2D clipped{};
    Check(ClipSegmentToCircle({{-0.5, 0.0}, {0.5, 0.0}}, 1.0, clipped),
        "segment fully inside circle is accepted");
    Check(Near(clipped.start.x, -0.5) && Near(clipped.end.x, 0.5),
        "segment fully inside circle remains unchanged");

    Check(ClipSegmentToCircle({{-2.0, 0.0}, {2.0, 0.0}}, 1.0, clipped),
        "diameter-crossing segment is clipped");
    Check(Near(clipped.start.x, -1.0) && Near(clipped.start.y, 0.0) &&
          Near(clipped.end.x, 1.0) && Near(clipped.end.y, 0.0),
        "diameter crossing returns both circle intersections");

    Check(ClipSegmentToCircle({{-2.0, 1.0}, {2.0, 1.0}}, 1.0, clipped),
        "tangent segment is retained");
    Check(Near(clipped.start.x, 0.0) && Near(clipped.start.y, 1.0) &&
          Near(clipped.end.x, 0.0) && Near(clipped.end.y, 1.0),
        "tangent is reduced to its single contact point");

    Check(!ClipSegmentToCircle({{-2.0, 2.0}, {2.0, 2.0}}, 1.0, clipped),
        "segment fully outside circle is rejected");

    Check(ClipSegmentToCircle({{0.0, 0.0}, {2.0, 0.0}}, 1.0, clipped),
        "inside-to-outside segment is clipped");
    Check(Near(clipped.start.x, 0.0) && Near(clipped.end.x, 1.0),
        "inside-to-outside segment ends at circle boundary");

    Check(ClipSegmentToCircle({{0.25, 0.25}, {0.25, 0.25}}, 1.0, clipped),
        "zero-length point inside circle is retained");
    Check(!ClipSegmentToCircle({{2.0, 2.0}, {2.0, 2.0}}, 1.0, clipped),
        "zero-length point outside circle is rejected");

    Check(!ClipSegmentToCircle({
        {std::numeric_limits<double>::quiet_NaN(), 0.0}, {0.0, 0.0}},
        1.0, clipped),
        "non-finite segment input is rejected");

    if (failures != 0)
    {
        std::cerr << failures << " circular clipping test(s) failed.\n";
        return 1;
    }

    std::cout << "All circular clipping geometry tests passed.\n";
    return 0;
}
