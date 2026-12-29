#include "gt4sr/ring_geometry.hpp"

#include <cmath>

namespace gt4sr::radar
{
    bool BuildRingBandGeometry(
        double outerRadius,
        double ringThickness,
        RingBandGeometry& geometry) noexcept
    {
        geometry = {};

        if (!std::isfinite(outerRadius) || !std::isfinite(ringThickness) ||
            outerRadius <= 0.0 || ringThickness <= 0.0 ||
            ringThickness >= outerRadius)
        {
            return false;
        }

        geometry.outerRadius = outerRadius;
        geometry.thickness = ringThickness;
        geometry.innerRadius = outerRadius - ringThickness;
        return geometry.innerRadius > 0.0;
    }

    bool BuildRingSeparatorGeometry(
        const RingBandGeometry& band,
        double strokeWidth,
        std::array<RingSeparatorGeometry, 3>& separators) noexcept
    {
        separators = {};

        if (!std::isfinite(band.innerRadius) ||
            !std::isfinite(band.outerRadius) ||
            !std::isfinite(strokeWidth) ||
            band.innerRadius <= 0.0 ||
            band.outerRadius <= band.innerRadius ||
            strokeWidth <= 0.0)
        {
            return false;
        }

        // These are the shared boundaries of the three 120-degree arcs.
        // Keeping separator centerlines independent of the meter fill means
        // a partially filled segment never moves or hides its separator.
        constexpr std::array<double, 3> boundaryAngles{
            0.0, 120.0, 240.0
        };

        for (std::size_t index = 0; index < separators.size(); ++index)
        {
            separators[index] = {
                boundaryAngles[index],
                band.innerRadius,
                band.outerRadius,
                strokeWidth
            };
        }

        return true;
    }

    ArcRange GetSegmentArc(RingSegment segment) noexcept
    {
        switch (segment)
        {
        // 0 degrees is the top of the ring; positive angles run clockwise.
        // Boundaries are shared at 12 o'clock, 4 o'clock, and 8 o'clock.
        case RingSegment::Health:
            return { 0.0, kDegreesPerSegment };
        case RingSegment::Armor:
            return { 120.0, kDegreesPerSegment };
        case RingSegment::SpecialAbility:
            return { 240.0, kDegreesPerSegment };
        default:
            return { 0.0, 0.0 };
        }
    }

    double NormalizeMeterValue(double value, double maximum) noexcept
    {
        if (!std::isfinite(value) || !std::isfinite(maximum) || maximum <= 0.0)
        {
            return 0.0;
        }

        if (value <= 0.0)
        {
            return 0.0;
        }

        if (value >= maximum)
        {
            return 1.0;
        }

        return value / maximum;
    }

    ArcRange GetSegmentFillArc(
        RingSegment segment,
        double value,
        double maximum) noexcept
    {
        const ArcRange arc = GetSegmentArc(segment);
        return { arc.startDegrees,
            arc.sweepDegrees * NormalizeMeterValue(value, maximum) };
    }

    double GetSegmentFillSweepDegrees(
        RingSegment segment,
        double value,
        double maximum) noexcept
    {
        return GetSegmentFillArc(segment, value, maximum).sweepDegrees;
    }
}
