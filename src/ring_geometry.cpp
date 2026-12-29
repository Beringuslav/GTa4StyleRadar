#include "gt4sr/ring_geometry.hpp"

#include <cmath>

namespace gt4sr::radar
{
    namespace
    {
        bool IsValidBand(const RingBandGeometry& band) noexcept
        {
            return std::isfinite(band.innerRadius) &&
                std::isfinite(band.outerRadius) &&
                std::isfinite(band.thickness) &&
                band.innerRadius > 0.0 &&
                band.outerRadius > band.innerRadius &&
                band.thickness > 0.0 &&
                std::fabs((band.outerRadius - band.innerRadius) -
                    band.thickness) <= 0.000001;
        }
    }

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

        if (!IsValidBand(band) || !std::isfinite(strokeWidth) ||
            strokeWidth <= 0.0)
        {
            return false;
        }

        // These are the shared boundaries of the three 120-degree arcs.
        // Separator positions never depend on meter fill values.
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

    bool BuildRingRenderPlan(
        const RingBandGeometry& band,
        const std::array<double, 3>& meterValues,
        const std::array<double, 3>& meterMaxima,
        double separatorStrokeWidth,
        double contourStrokeWidth,
        RingRenderPlan& plan) noexcept
    {
        plan = {};

        if (!IsValidBand(band) ||
            !std::isfinite(contourStrokeWidth) ||
            contourStrokeWidth <= 0.0)
        {
            return false;
        }

        RingRenderPlan candidate{};
        candidate.band = band;

        if (!BuildRingSeparatorGeometry(
            band, separatorStrokeWidth, candidate.separators))
        {
            return false;
        }

        constexpr std::array<RingSegment, 3> segments{
            RingSegment::Health,
            RingSegment::Armor,
            RingSegment::SpecialAbility
        };

        for (std::size_t index = 0; index < segments.size(); ++index)
        {
            if (!std::isfinite(meterValues[index]) ||
                !std::isfinite(meterMaxima[index]) ||
                meterMaxima[index] <= 0.0)
            {
                return false;
            }

            candidate.meterFills[index] = GetSegmentFillArc(
                segments[index], meterValues[index], meterMaxima[index]);
        }

        candidate.contours[0] = { band.innerRadius, contourStrokeWidth };
        candidate.contours[1] = { band.outerRadius, contourStrokeWidth };
        plan = candidate;
        return true;
    }

    ArcRange GetSegmentArc(RingSegment segment) noexcept
    {
        switch (segment)
        {
        // 0 degrees is the top; positive angles run clockwise.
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
