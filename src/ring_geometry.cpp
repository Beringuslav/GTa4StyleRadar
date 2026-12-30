#include "gt4sr/ring_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <algorithm>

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

        RingVertex PointOnCircle(double radius, double angleDegrees) noexcept
        {
            constexpr double pi = 3.14159265358979323846;
            const double radians = angleDegrees * (pi / 180.0);
            return {
                std::sin(radians) * radius,
                -std::cos(radians) * radius
            };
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

    bool BuildRingArcTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& arc,
        unsigned int subdivisionsPerFullCircle,
        std::vector<RingVertex>& vertices)
    {
        vertices.clear();

        if (!IsValidBand(band) ||
            !std::isfinite(arc.startDegrees) ||
            !std::isfinite(arc.sweepDegrees) ||
            arc.sweepDegrees < 0.0 ||
            arc.sweepDegrees > kFullCircleDegrees ||
            subdivisionsPerFullCircle == 0)
        {
            return false;
        }

        if (arc.sweepDegrees == 0.0)
        {
            return true;
        }

        const double requestedSlices = std::ceil(
            arc.sweepDegrees *
            static_cast<double>(subdivisionsPerFullCircle) /
            kFullCircleDegrees);

        const std::size_t maxSlices = vertices.max_size() / 6;
        if (!std::isfinite(requestedSlices) ||
            requestedSlices < 1.0 ||
            requestedSlices > static_cast<double>(maxSlices))
        {
            return false;
        }

        const std::size_t slices = static_cast<std::size_t>(requestedSlices);
        std::vector<RingVertex> generated;
        generated.reserve(slices * 6);

        for (std::size_t index = 0; index < slices; ++index)
        {
            const double startFraction =
                static_cast<double>(index) / static_cast<double>(slices);
            const double endFraction =
                static_cast<double>(index + 1) / static_cast<double>(slices);

            const double startAngle =
                arc.startDegrees + arc.sweepDegrees * startFraction;
            const double endAngle =
                arc.startDegrees + arc.sweepDegrees * endFraction;

            const RingVertex innerStart =
                PointOnCircle(band.innerRadius, startAngle);
            const RingVertex outerStart =
                PointOnCircle(band.outerRadius, startAngle);
            const RingVertex innerEnd =
                PointOnCircle(band.innerRadius, endAngle);
            const RingVertex outerEnd =
                PointOnCircle(band.outerRadius, endAngle);

            // Two triangles form one ring-band quad. The six vertices are
            // deliberately duplicated so this is a simple triangle list.
            generated.push_back(innerStart);
            generated.push_back(outerStart);
            generated.push_back(outerEnd);
            generated.push_back(innerStart);
            generated.push_back(outerEnd);
            generated.push_back(innerEnd);
        }

        vertices.swap(generated);
        return true;
    }

    bool BuildRingWaveFillTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& segmentArc,
        double normalizedValue,
        double elapsedSeconds,
        double phaseOffset,
        unsigned int subdivisionsAcrossBand,
        std::vector<RingVertex>& vertices)
    {
        vertices.clear();

        if (!IsValidBand(band) ||
            !std::isfinite(segmentArc.startDegrees) ||
            !std::isfinite(segmentArc.sweepDegrees) ||
            segmentArc.startDegrees < 0.0 ||
            segmentArc.sweepDegrees <= 0.0 ||
            segmentArc.sweepDegrees > kDegreesPerSegment ||
            segmentArc.startDegrees + segmentArc.sweepDegrees >
                kFullCircleDegrees ||
            !std::isfinite(normalizedValue) ||
            !std::isfinite(elapsedSeconds) ||
            !std::isfinite(phaseOffset) ||
            subdivisionsAcrossBand == 0)
        {
            return false;
        }

        const double value = std::clamp(normalizedValue, 0.0, 1.0);
        if (value == 0.0)
        {
            return true;
        }

        const double nominalSweep = segmentArc.sweepDegrees * value;

        // Adapt the source mechanic's two-component liquid edge to the
        // radial direction of an annular segment. The nominal meter value
        // remains the center of the animated edge; amplitude is limited by
        // both the segment size and the amount currently filled.
        constexpr double twoPi = 6.28318530717958647692;
        constexpr double primaryFrequency = 2.2;
        constexpr double secondaryFrequency = 3.7;
        constexpr double primarySpeed = 2.4;
        constexpr double secondarySpeed = 1.65;
        constexpr double secondaryAmplitude = 0.28;

        const double amplitude = std::min(
            segmentArc.sweepDegrees * 0.012,
            nominalSweep * 0.18);

        const auto terminalAngleAt = [&](double radialFraction) noexcept
        {
            const double primaryPhase =
                radialFraction * twoPi * primaryFrequency -
                elapsedSeconds * primarySpeed + phaseOffset;
            const double secondaryPhase =
                radialFraction * twoPi * secondaryFrequency +
                elapsedSeconds * secondarySpeed + phaseOffset * 0.7;

            const double displacement = amplitude * (
                std::sin(primaryPhase) +
                std::sin(secondaryPhase) * secondaryAmplitude);

            return std::clamp(
                segmentArc.startDegrees + nominalSweep + displacement,
                segmentArc.startDegrees,
                segmentArc.startDegrees + segmentArc.sweepDegrees);
        };

        const std::size_t radialSlices =
            static_cast<std::size_t>(subdivisionsAcrossBand);
        // A wide annular sector is concave when represented by one quad.
        // Split the angular span into convex cells before triangulating each
        // radial strip; otherwise the diagonal can cross outside the fill.
        constexpr double maxDegreesPerAngularCell = 45.0;
        const std::size_t angularSlices = static_cast<std::size_t>(
            std::max(1.0, std::ceil(nominalSweep / maxDegreesPerAngularCell)));
        const std::size_t maxSlices = vertices.max_size() / 6;
        if (angularSlices == 0 || radialSlices > maxSlices / angularSlices)
        {
            return false;
        }

        std::vector<RingVertex> generated;
        generated.reserve(radialSlices * angularSlices * 6);

        for (std::size_t radialIndex = 0; radialIndex < radialSlices; ++radialIndex)
        {
            const double innerFraction =
                static_cast<double>(radialIndex) / static_cast<double>(radialSlices);
            const double outerFraction =
                static_cast<double>(radialIndex + 1) / static_cast<double>(radialSlices);

            const double innerRadius =
                band.innerRadius + band.thickness * innerFraction;
            const double outerRadius =
                band.innerRadius + band.thickness * outerFraction;

            const double innerTerminal = terminalAngleAt(innerFraction);
            const double outerTerminal = terminalAngleAt(outerFraction);
            const double innerSweep = innerTerminal - segmentArc.startDegrees;
            const double outerSweep = outerTerminal - segmentArc.startDegrees;

            for (std::size_t angularIndex = 0; angularIndex < angularSlices; ++angularIndex)
            {
                const double angularStartFraction =
                    static_cast<double>(angularIndex) / static_cast<double>(angularSlices);
                const double angularEndFraction =
                    static_cast<double>(angularIndex + 1) / static_cast<double>(angularSlices);

                const RingVertex innerStart = PointOnCircle(
                    innerRadius,
                    segmentArc.startDegrees + innerSweep * angularStartFraction);
                const RingVertex innerEnd = PointOnCircle(
                    innerRadius,
                    segmentArc.startDegrees + innerSweep * angularEndFraction);
                const RingVertex outerStart = PointOnCircle(
                    outerRadius,
                    segmentArc.startDegrees + outerSweep * angularStartFraction);
                const RingVertex outerEnd = PointOnCircle(
                    outerRadius,
                    segmentArc.startDegrees + outerSweep * angularEndFraction);

                generated.push_back(innerStart);
                generated.push_back(innerEnd);
                generated.push_back(outerEnd);
                generated.push_back(innerStart);
                generated.push_back(outerEnd);
                generated.push_back(outerStart);
            }
        }

        vertices.swap(generated);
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
