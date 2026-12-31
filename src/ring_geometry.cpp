#include "gt4sr/ring_geometry.hpp"

#include <cmath>
#include <cstddef>
#include <algorithm>
#include <limits>

namespace gt4sr::radar
{
    namespace
    {
        bool IsValidBand(const RingBandGeometry& band) noexcept
        {
            return std::isfinite(band.innerRadius) &&
                std::isfinite(band.outerRadius) &&
                std::isfinite(band.thickness) &&
                band.innerRadius >= 0.0 &&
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
            ringThickness > outerRadius)
        {
            return false;
        }

        geometry.outerRadius = outerRadius;
        geometry.thickness = ringThickness;
        geometry.innerRadius = outerRadius - ringThickness;
        return geometry.innerRadius >= 0.0;
    }

    bool BuildRingBandGeometryFromRatios(
        double innerRadiusRatio,
        double outerRadiusRatio,
        RingBandGeometry& geometry) noexcept
    {
        geometry = {};
        if (!std::isfinite(innerRadiusRatio) ||
            !std::isfinite(outerRadiusRatio) ||
            innerRadiusRatio <= 0.0 ||
            outerRadiusRatio <= innerRadiusRatio ||
            outerRadiusRatio > 1.0)
        {
            return false;
        }

        return BuildRingBandGeometry(
            outerRadiusRatio,
            outerRadiusRatio - innerRadiusRatio,
            geometry);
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
        RingRenderPlan& plan) noexcept
    {
        plan = {};

        if (!IsValidBand(band))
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

    bool BuildRingRadialFillTriangleVertices(
        const RingBandGeometry& band,
        const ArcRange& segmentArc,
        double normalizedValue,
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices)
    {
        vertices.clear();
        if (!IsValidBand(band) ||
            !std::isfinite(segmentArc.startDegrees) ||
            !std::isfinite(segmentArc.sweepDegrees) ||
            segmentArc.startDegrees < 0.0 ||
            segmentArc.sweepDegrees <= 0.0 ||
            segmentArc.sweepDegrees > kDegreesPerSegment ||
            segmentArc.startDegrees + segmentArc.sweepDegrees > kFullCircleDegrees ||
            !std::isfinite(normalizedValue) ||
            subdivisionsAlongSegment == 0)
        {
            return false;
        }

        const double value = std::clamp(normalizedValue, 0.0, 1.0);
        if (value == 0.0)
            return true;

        const double filledOuterRadius =
            band.innerRadius + band.thickness * value;
        const std::size_t slices = subdivisionsAlongSegment;
        if (slices > vertices.max_size() / 6)
            return false;

        std::vector<RingVertex> generated;
        generated.reserve(slices * 6);
        for (std::size_t index = 0; index < slices; ++index)
        {
            const double startFraction = double(index) / double(slices);
            const double endFraction = double(index + 1) / double(slices);
            const double startAngle =
                segmentArc.startDegrees + segmentArc.sweepDegrees * startFraction;
            const double endAngle =
                segmentArc.startDegrees + segmentArc.sweepDegrees * endFraction;

            const RingVertex innerStart = PointOnCircle(band.innerRadius, startAngle);
            const RingVertex innerEnd = PointOnCircle(band.innerRadius, endAngle);
            const RingVertex outerStart = PointOnCircle(filledOuterRadius, startAngle);
            const RingVertex outerEnd = PointOnCircle(filledOuterRadius, endAngle);
            generated.push_back(innerStart);
            generated.push_back(innerEnd);
            generated.push_back(outerEnd);
            generated.push_back(innerStart);
            generated.push_back(outerEnd);
            generated.push_back(outerStart);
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
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices)
    {
        vertices.clear();
        if (!IsValidBand(band) ||
            !std::isfinite(segmentArc.startDegrees) ||
            !std::isfinite(segmentArc.sweepDegrees) ||
            segmentArc.startDegrees < 0.0 ||
            segmentArc.sweepDegrees <= 0.0 ||
            segmentArc.sweepDegrees > kDegreesPerSegment ||
            segmentArc.startDegrees + segmentArc.sweepDegrees > kFullCircleDegrees ||
            !std::isfinite(normalizedValue) ||
            !std::isfinite(elapsedSeconds) ||
            !std::isfinite(phaseOffset) ||
            subdivisionsAlongSegment == 0)
        {
            return false;
        }

        const double value = std::clamp(normalizedValue, 0.0, 1.0);
        if (value == 0.0)
            return true;

        constexpr double twoPi = 6.28318530717958647692;
        constexpr double primaryFrequency = 2.2;
        constexpr double secondaryFrequency = 3.7;
        constexpr double primarySpeed = 2.4;
        constexpr double secondarySpeed = 1.65;
        constexpr double secondaryAmplitude = 0.28;

        // Direct adaptation of Bully-ish-HudUi's 48-column liquid edge:
        // the angular coordinate is the local horizontal axis, while fill
        // depth is radial. The lower armor sector is traversed in reverse
        // angular order so its wave travels visually from left to right.
        const bool reverseHorizontal = std::fabs(segmentArc.startDegrees - 120.0) < 0.000001;
        const double fullHeight = band.outerRadius * 2.0;
        const double filledHeight = band.thickness * value;
        const double amplitude = std::min(
            fullHeight * 0.012,
            filledHeight * 0.18);

        const auto outerRadiusAt = [&](double segmentFraction) noexcept
        {
            const double horizontal = reverseHorizontal
                ? 1.0 - segmentFraction
                : segmentFraction;
            const double primaryPhase =
                horizontal * twoPi * primaryFrequency -
                elapsedSeconds * primarySpeed + phaseOffset;
            const double secondaryPhase =
                horizontal * twoPi * secondaryFrequency +
                elapsedSeconds * secondarySpeed + phaseOffset * 0.7;
            const double wave =
                std::sin(primaryPhase) +
                std::sin(secondaryPhase) * secondaryAmplitude;
            return std::clamp(
                band.innerRadius + filledHeight + wave * amplitude,
                band.innerRadius,
                band.outerRadius);
        };

        const std::size_t slices = subdivisionsAlongSegment;
        if (slices > vertices.max_size() / 6)
            return false;

        std::vector<RingVertex> generated;
        generated.reserve(slices * 6);
        for (std::size_t index = 0; index < slices; ++index)
        {
            const double startFraction = double(index) / double(slices);
            const double endFraction = double(index + 1) / double(slices);
            const double startAngle =
                segmentArc.startDegrees + segmentArc.sweepDegrees * startFraction;
            const double endAngle =
                segmentArc.startDegrees + segmentArc.sweepDegrees * endFraction;

            const RingVertex innerStart = PointOnCircle(band.innerRadius, startAngle);
            const RingVertex innerEnd = PointOnCircle(band.innerRadius, endAngle);
            // The authored source computes one wave height at each column's
            // midpoint, then draws a flat quad for that column. Keep the same
            // 48-step profile rather than smoothing it between column edges.
            const double middleFraction = (startFraction + endFraction) * 0.5;
            const double waveRadius = outerRadiusAt(middleFraction);
            const RingVertex outerStart = PointOnCircle(waveRadius, startAngle);
            const RingVertex outerEnd = PointOnCircle(waveRadius, endAngle);

            generated.push_back(innerStart);
            generated.push_back(innerEnd);
            generated.push_back(outerEnd);
            generated.push_back(innerStart);
            generated.push_back(outerEnd);
            generated.push_back(outerStart);
        }
        vertices.swap(generated);
        return true;
    }

    bool BuildRingDirectionalFillTriangleVertices(
        const RingBandGeometry& band,
        RingSegment segment,
        double normalizedValue,
        bool enableWaveEffect,
        double elapsedSeconds,
        double phaseOffset,
        unsigned int subdivisionsAlongSegment,
        std::vector<RingVertex>& vertices)
    {
        vertices.clear();
        const ArcRange arc = GetSegmentArc(segment);
        if (!IsValidBand(band) || !std::isfinite(normalizedValue) ||
            !std::isfinite(elapsedSeconds) || !std::isfinite(phaseOffset) ||
            arc.sweepDegrees != kDegreesPerSegment || subdivisionsAlongSegment == 0)
            return false;

        const double value = std::clamp(normalizedValue, 0.0, 1.0);
        if (value <= 0.0)
            return true;

        const bool verticalDrain = segment != RingSegment::Armor;
        double minimum = std::numeric_limits<double>::max();
        double maximum = std::numeric_limits<double>::lowest();
        for (unsigned int index = 0; index <= subdivisionsAlongSegment; ++index)
        {
            const double fraction = double(index) / double(subdivisionsAlongSegment);
            const RingVertex point = PointOnCircle(
                band.outerRadius, arc.startDegrees + arc.sweepDegrees * fraction);
            const double coordinate = verticalDrain ? point.y : point.x;
            minimum = std::min(minimum, coordinate);
            maximum = std::max(maximum, coordinate);
        }
        const double extent = maximum - minimum;
        if (!std::isfinite(extent) || extent <= 0.0)
            return false;

        // Health and ability retain the lower portion as their value falls:
        // the depletion front travels from the top edge toward the bottom.
        // Armor retains the left portion as its value falls: its front travels
        // from the right edge toward the left.
        const double baseBoundary = verticalDrain
            ? maximum - value * extent
            : minimum + value * extent;

        constexpr double twoPi = 6.28318530717958647692;
        constexpr double primaryFrequency = 2.2;
        constexpr double secondaryFrequency = 3.7;
        constexpr double primarySpeed = 2.4;
        constexpr double secondarySpeed = 1.65;
        constexpr double secondaryAmplitude = 0.28;
        const double waveAmplitude = enableWaveEffect && value < 1.0
            ? std::min(band.outerRadius * 2.0 * 0.012, extent * value * 0.18)
            : 0.0;

        const auto signedDistance = [&](const RingVertex& point) noexcept
        {
            double boundary = baseBoundary;
            if (waveAmplitude > 0.0)
            {
                const double horizontal = NormalizeDirectionalWaveCoordinate(
                    segment, point, band.outerRadius);
                const double primaryPhase =
                    horizontal * twoPi * primaryFrequency -
                    elapsedSeconds * primarySpeed + phaseOffset;
                const double secondaryPhase =
                    horizontal * twoPi * secondaryFrequency +
                    elapsedSeconds * secondarySpeed + phaseOffset * 0.7;
                boundary += waveAmplitude * (std::sin(primaryPhase) +
                    std::sin(secondaryPhase) * secondaryAmplitude);
            }
            return verticalDrain ? point.y - boundary : boundary - point.x;
        };

        const std::size_t slices = subdivisionsAlongSegment;
        if (slices > vertices.max_size() / 12)
            return false;
        std::vector<RingVertex> generated;
        generated.reserve(slices * 12);

        const auto appendClippedTriangle = [&](const RingVertex& a,
            const RingVertex& b, const RingVertex& c)
        {
            std::array<RingVertex, 4> polygon{};
            std::size_t count = 0;
            const std::array<RingVertex, 3> triangle{ a, b, c };
            RingVertex previous = triangle.back();
            double previousDistance = signedDistance(previous);
            bool previousInside = previousDistance >= 0.0;
            for (const RingVertex& current : triangle)
            {
                const double currentDistance = signedDistance(current);
                const bool currentInside = currentDistance >= 0.0;
                if (currentInside != previousInside)
                {
                    const double denominator = previousDistance - currentDistance;
                    if (std::fabs(denominator) > 1.0e-12 && count < polygon.size())
                    {
                        const double fraction = std::clamp(previousDistance / denominator, 0.0, 1.0);
                        polygon[count++] = {
                            previous.x + (current.x - previous.x) * fraction,
                            previous.y + (current.y - previous.y) * fraction
                        };
                    }
                }
                if (currentInside && count < polygon.size())
                    polygon[count++] = current;
                previous = current;
                previousDistance = currentDistance;
                previousInside = currentInside;
            }
            for (std::size_t index = 1; index + 1 < count; ++index)
            {
                generated.push_back(polygon[0]);
                generated.push_back(polygon[index]);
                generated.push_back(polygon[index + 1]);
            }
        };

        for (std::size_t index = 0; index < slices; ++index)
        {
            const double startFraction = double(index) / double(slices);
            const double endFraction = double(index + 1) / double(slices);
            const double startAngle = arc.startDegrees + arc.sweepDegrees * startFraction;
            const double endAngle = arc.startDegrees + arc.sweepDegrees * endFraction;
            const RingVertex innerStart = PointOnCircle(band.innerRadius, startAngle);
            const RingVertex innerEnd = PointOnCircle(band.innerRadius, endAngle);
            const RingVertex outerStart = PointOnCircle(band.outerRadius, startAngle);
            const RingVertex outerEnd = PointOnCircle(band.outerRadius, endAngle);
            appendClippedTriangle(innerStart, innerEnd, outerEnd);
            appendClippedTriangle(innerStart, outerEnd, outerStart);
        }
        vertices.swap(generated);
        return true;
    }

    ArcRange GetSegmentArc(RingSegment segment) noexcept
    {
        switch (segment)
        {
        // 0 degrees is the top; positive angles run clockwise.
        // Health left, armor bottom, special ability / oxygen right.
        case RingSegment::Health:
            return { 240.0, kDegreesPerSegment };
        case RingSegment::Armor:
            return { 120.0, kDegreesPerSegment };
        case RingSegment::SpecialAbility:
            return { 0.0, kDegreesPerSegment };
        default:
            return { 0.0, 0.0 };
        }
    }

    double NormalizeDirectionalWaveCoordinate(
        RingSegment segment,
        const RingVertex& point,
        double outerRadius) noexcept
    {
        if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
            !std::isfinite(outerRadius) || outerRadius <= 0.0)
        {
            return 0.0;
        }

        double coordinate = 0.0;
        switch (segment)
        {
        case RingSegment::Health:
            // Left sector: its local horizontal span is x = -R .. 0.
            coordinate = (point.x + outerRadius) / outerRadius;
            break;
        case RingSegment::Armor:
            // Bottom sector: the rotated wave axis is y = 0.5R .. R.
            coordinate = (point.y - outerRadius * 0.5) /
                (outerRadius * 0.5);
            break;
        case RingSegment::SpecialAbility:
            // Right sector: its local horizontal span is x = 0 .. +R.
            coordinate = point.x / outerRadius;
            break;
        default:
            return 0.0;
        }
        return std::clamp(coordinate, 0.0, 1.0);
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
