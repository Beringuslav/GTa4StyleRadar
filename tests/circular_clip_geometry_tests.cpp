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

    const Point2D iconInside = ClampBlipToCircleWithExtent({0.7, 0.0}, 1.0, 0.2);
    Check(Near(iconInside.x, 0.7) && Near(iconInside.y, 0.0),
        "icon center stays unchanged when its full extent fits inside the circle");

    const Point2D iconClamped = ClampBlipToCircleWithExtent({1.0, 0.0}, 1.0, 0.2);
    Check(Near(iconClamped.x, 0.8) && Near(iconClamped.y, 0.0),
        "icon center is clamped to radius minus its rendered extent");

    const Point2D iconTooLarge = ClampBlipToCircleWithExtent({0.5, 0.0}, 1.0, 1.0);
    Check(Near(iconTooLarge.x, 0.0) && Near(iconTooLarge.y, 0.0),
        "icon extent equal to radius safely collapses to center");

    const Point2D invalidExtent = ClampBlipToCircleWithExtent({0.5, 0.0}, 1.0, -0.1);
    Check(Near(invalidExtent.x, 0.0) && Near(invalidExtent.y, 0.0),
        "negative icon extent fails safely to center");

    const Point2D invalid = ClampBlipToCircularViewport({
        std::numeric_limits<double>::quiet_NaN(), 1.0});
    Check(Near(invalid.x, 0.0) && Near(invalid.y, 0.0),
        "non-finite coordinates fail safely to center");

    const Point2D invalidRadius = ClampBlipToCircle({0.5, 0.5}, 0.0);
    Check(Near(invalidRadius.x, 0.0) && Near(invalidRadius.y, 0.0),
        "invalid radius fails safely to center");

    double localRadiusX = 0.0;
    double localRadiusY = 0.0;
    Check(ComputeLocalRadiiForScreenCircle(100.0, 2.0, 1.0,
        localRadiusX, localRadiusY),
        "screen circle radii convert through non-uniform stage scale");
    Check(Near(localRadiusX, 50.0) && Near(localRadiusY, 100.0),
        "inverse stage scale keeps the rendered screen radii equal");

    Check(ComputeLocalRadiiForScreenCircle(100.0, -2.0, 0.5,
        localRadiusX, localRadiusY),
        "mirrored stage axes are supported");
    Check(Near(localRadiusX, 50.0) && Near(localRadiusY, 200.0),
        "mirrored axes use scale magnitudes");

    Check(!ComputeLocalRadiiForScreenCircle(100.0, 0.0, 1.0,
        localRadiusX, localRadiusY),
        "zero stage scale is rejected");
    Check(Near(localRadiusX, 0.0) && Near(localRadiusY, 0.0),
        "failed scale conversion clears output radii");

    Check(!ComputeLocalRadiiForScreenCircle(
        std::numeric_limits<double>::infinity(), 1.0, 1.0,
        localRadiusX, localRadiusY),
        "non-finite screen radius is rejected");

    Polyline2D maskPolygon;
    Check(BuildEllipseMaskPolygon({0.0, 0.0}, 1.0, 1.0, 64, maskPolygon),
        "runtime circular mask polygon is generated");
    Check(maskPolygon.size() == 65,
        "closed 64-segment mask polygon includes its repeated first point");
    if (maskPolygon.size() == 65)
    {
        Check(Near(maskPolygon.front().x, maskPolygon.back().x) &&
              Near(maskPolygon.front().y, maskPolygon.back().y),
            "mask polygon is explicitly closed");
        for (std::size_t i = 0; i < 64; ++i)
        {
            Check(Near(std::hypot(maskPolygon[i].x, maskPolygon[i].y), 1.0),
                "circular mask vertices lie on the configured radius");
        }
    }

    Check(BuildEllipseMaskPolygon({2.0, 3.0}, 2.0, 1.0, 32, maskPolygon),
        "aspect-compensated ellipse mask polygon is generated");
    Check(maskPolygon.size() == 33 &&
          Near(maskPolygon.front().x, 4.0) &&
          Near(maskPolygon.front().y, 3.0),
        "ellipse mask uses its local center and independent radii");

    Check(!BuildEllipseMaskPolygon({0.0, 0.0}, 1.0, 1.0, 8, maskPolygon),
        "mask polygon rejects too few segments");
    Check(maskPolygon.empty(),
        "invalid mask request clears stale polygon data");

    Check(!BuildEllipseMaskPolygon({0.0, 0.0}, 0.0, 1.0, 64, maskPolygon),
        "mask polygon rejects a non-positive radius");

    Check(!BuildEllipseMaskPolygon({
        std::numeric_limits<double>::quiet_NaN(), 0.0}, 1.0, 1.0, 64, maskPolygon),
        "mask polygon rejects non-finite center coordinates");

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

    PolylineCollection2D clippedRuns;
    Check(ClipPolylineToCircle(
        {{-2.0, 0.0}, {0.0, 0.0}, {2.0, 0.0}}, 1.0, clippedRuns),
        "crossing route polyline produces a visible run");
    Check(clippedRuns.size() == 1 && clippedRuns[0].size() == 3,
        "continuous route stays one run with its inside vertex");
    if (clippedRuns.size() == 1 && clippedRuns[0].size() == 3)
    {
        Check(Near(clippedRuns[0][0].x, -1.0) &&
              Near(clippedRuns[0][1].x, 0.0) &&
              Near(clippedRuns[0][2].x, 1.0),
            "polyline run preserves order and clips both ends");
    }

    Check(ClipPolylineToCircle(
        {{-2.0, 0.0}, {0.0, 0.0}, {2.0, 0.0},
         {2.0, 2.0}, {0.0, 0.0}, {-2.0, 0.0}},
        1.0, clippedRuns),
        "route with separated visible portions is accepted");
    Check(clippedRuns.size() == 2,
        "outside gap becomes two independent moveTo runs");

    Check(ClipPolylineToCircle(
        {{-2.0, 1.0}, {0.0, 1.0}, {0.0, 0.0}}, 1.0, clippedRuns),
        "tangent route point can join the next visible segment");
    Check(clippedRuns.size() == 1 && clippedRuns[0].size() == 2 &&
          Near(clippedRuns[0][0].x, 0.0) && Near(clippedRuns[0][0].y, 1.0) &&
          Near(clippedRuns[0][1].x, 0.0) && Near(clippedRuns[0][1].y, 0.0),
        "tangent contact is retained only when it connects to a visible run");

    Check(!ClipPolylineToCircle(
        {{-2.0, 1.0}, {0.0, 1.0}}, 1.0, clippedRuns),
        "tangent-only polyline has no drawable line run");

    Check(ClipPolylineToCircle(
        {{-0.5, 0.0}, {-0.5, 0.0}, {0.5, 0.0}}, 1.0, clippedRuns),
        "duplicate route vertices do not break a continuous line");
    Check(clippedRuns.size() == 1 && clippedRuns[0].size() == 2,
        "duplicate vertex is collapsed without splitting the route");

    Check(!ClipPolylineToCircle(
        {{2.0, 2.0}, {3.0, 3.0}, {4.0, 4.0}}, 1.0, clippedRuns),
        "polyline fully outside circle is rejected");
    Check(clippedRuns.empty(),
        "fully outside route leaves no stale clipped runs");

    Check(!ClipPolylineToCircle(
        {{0.0, 0.0}}, 1.0, clippedRuns),
        "single point is not treated as a route segment");

    if (failures != 0)
    {
        std::cerr << failures << " circular clipping test(s) failed.\n";
        return 1;
    }

    std::cout << "All circular clipping geometry tests passed.\n";
    return 0;
}
