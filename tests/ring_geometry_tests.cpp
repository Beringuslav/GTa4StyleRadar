#include "gt4sr/ring_geometry.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    bool NearlyEqual(double left, double right)
    {
        return std::fabs(left - right) < 0.000001;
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

    RingBandGeometry band{};
    Check(BuildRingBandGeometry(1.0, 0.2, band),
        "valid ring band geometry is created");
    Check(NearlyEqual(band.outerRadius, 1.0) &&
          NearlyEqual(band.thickness, 0.2) &&
          NearlyEqual(band.innerRadius, 0.8),
        "ring thickness is the radial distance between outer and inner radii");

    std::array<RingSeparatorGeometry, 3> separators{};
    Check(BuildRingSeparatorGeometry(band, 0.015, separators),
        "three separator centerlines are created for a valid ring band");
    Check(NearlyEqual(separators[0].angleDegrees, 0.0) &&
          NearlyEqual(separators[1].angleDegrees, 120.0) &&
          NearlyEqual(separators[2].angleDegrees, 240.0),
        "separator centerlines match the three shared segment boundaries");
    Check(NearlyEqual(separators[0].innerRadius, band.innerRadius) &&
          NearlyEqual(separators[0].outerRadius, band.outerRadius) &&
          NearlyEqual(separators[0].strokeWidth, 0.015),
        "separator geometry spans the ring band with the requested stroke width");
    Check(!BuildRingSeparatorGeometry(band, 0.0, separators),
        "zero-width separator is rejected");
    Check(!BuildRingSeparatorGeometry(band,
        std::numeric_limits<double>::quiet_NaN(), separators),
        "non-finite separator width is rejected");
    Check(!BuildRingSeparatorGeometry(
        RingBandGeometry{ 1.0, 0.5, 0.5 }, 0.01, separators),
        "inconsistent or reversed ring radii are rejected");

    Check(!BuildRingBandGeometry(1.0, 0.0, band),
        "zero ring thickness is rejected");
    Check(!BuildRingBandGeometry(1.0, 1.0, band),
        "ring thickness equal to outer radius is rejected");
    Check(!BuildRingBandGeometry(1.0, 1.1, band),
        "ring thickness larger than outer radius is rejected");
    Check(!BuildRingBandGeometry(
        std::numeric_limits<double>::quiet_NaN(), 0.2, band),
        "non-finite outer radius is rejected");
    Check(!BuildRingBandGeometry(1.0,
        std::numeric_limits<double>::infinity(), band),
        "non-finite ring thickness is rejected");
    Check(BuildRingBandGeometry(1.0, 0.2, band),
        "valid ring band can be rebuilt after rejected input");

    const ArcRange health = GetSegmentArc(RingSegment::Health);
    const ArcRange armor = GetSegmentArc(RingSegment::Armor);
    const ArcRange ability = GetSegmentArc(RingSegment::SpecialAbility);

    Check(NearlyEqual(health.startDegrees, 240.0), "health occupies the left 120-degree sector");
    Check(NearlyEqual(armor.startDegrees, 120.0), "armor occupies the bottom 120-degree sector");
    Check(NearlyEqual(ability.startDegrees, 0.0), "special ability occupies the right 120-degree sector");
    Check(NearlyEqual(health.sweepDegrees, 120.0), "health spans 120 degrees");
    Check(NearlyEqual(armor.sweepDegrees, 120.0), "armor spans 120 degrees");
    Check(NearlyEqual(ability.sweepDegrees, 120.0), "ability spans 120 degrees");
    Check(NearlyEqual(armor.startDegrees + armor.sweepDegrees,
        health.startDegrees), "armor touches health at the lower-left boundary");
    Check(NearlyEqual(health.startDegrees + health.sweepDegrees,
        kFullCircleDegrees), "health closes the ring at 12 o'clock");
    Check(NearlyEqual(ability.startDegrees + ability.sweepDegrees,
        armor.startDegrees), "special ability touches armor at the lower-right boundary");
    Check(NearlyEqual(
        health.sweepDegrees + armor.sweepDegrees + ability.sweepDegrees,
        kFullCircleDegrees), "three segments cover exactly 360 degrees");

    Check(NearlyEqual(NormalizeMeterValue(50.0, 100.0), 0.5),
        "normalizes half-full meter");
    Check(NearlyEqual(NormalizeMeterValue(-5.0, 100.0), 0.0),
        "clamps negative meter to zero");
    Check(NearlyEqual(NormalizeMeterValue(150.0, 100.0), 1.0),
        "clamps overfilled meter to one");
    Check(NearlyEqual(NormalizeMeterValue(20.0, 0.0), 0.0),
        "zero maximum produces zero");
    Check(NearlyEqual(NormalizeMeterValue(20.0, -1.0), 0.0),
        "negative maximum produces zero");
    Check(NearlyEqual(
        NormalizeMeterValue(std::numeric_limits<double>::quiet_NaN(), 100.0),
        0.0), "NaN input produces zero");
    Check(NearlyEqual(
        NormalizeMeterValue(20.0, std::numeric_limits<double>::infinity()),
        0.0), "infinite maximum produces zero");

    const ArcRange halfHealth = GetSegmentFillArc(RingSegment::Health, 50.0, 100.0);
    const ArcRange halfArmor = GetSegmentFillArc(RingSegment::Armor, 50.0, 100.0);
    const ArcRange halfAbility = GetSegmentFillArc(RingSegment::SpecialAbility, 50.0, 100.0);
    Check(NearlyEqual(halfHealth.startDegrees, 240.0) &&
          NearlyEqual(halfHealth.sweepDegrees, 60.0),
        "half health fills 60 degrees within the left sector");
    Check(NearlyEqual(halfArmor.startDegrees, 120.0) &&
          NearlyEqual(halfArmor.sweepDegrees, 60.0),
        "half armor fills 60 degrees within the bottom sector");
    Check(NearlyEqual(halfAbility.startDegrees, 0.0) &&
          NearlyEqual(halfAbility.sweepDegrees, 60.0),
        "half ability fills 60 degrees within the right sector");
    Check(NearlyEqual(
        GetSegmentFillSweepDegrees(RingSegment::Armor, 100.0, 100.0), 120.0),
        "full armor fills 120 degrees");
    Check(NearlyEqual(
        GetSegmentFillSweepDegrees(RingSegment::SpecialAbility, 0.0, 100.0), 0.0),
        "empty ability fills zero degrees");

    RingRenderPlan renderPlan{};
    Check(BuildRingRenderPlan(
        band,
        std::array<double, 3>{ 50.0, 25.0, 100.0 },
        std::array<double, 3>{ 100.0, 100.0, 100.0 },
        0.015, 0.02, renderPlan),
        "complete render plan is built from valid meter and stroke inputs");
    Check(NearlyEqual(renderPlan.band.innerRadius, band.innerRadius) &&
          NearlyEqual(renderPlan.band.outerRadius, band.outerRadius) &&
          NearlyEqual(renderPlan.band.thickness, band.thickness),
        "render plan carries the complete ring band geometry");
    Check(NearlyEqual(renderPlan.meterFills[0].startDegrees, 240.0) &&
          NearlyEqual(renderPlan.meterFills[0].sweepDegrees, 60.0) &&
          NearlyEqual(renderPlan.meterFills[1].startDegrees, 120.0) &&
          NearlyEqual(renderPlan.meterFills[1].sweepDegrees, 30.0) &&
          NearlyEqual(renderPlan.meterFills[2].startDegrees, 0.0) &&
          NearlyEqual(renderPlan.meterFills[2].sweepDegrees, 120.0),
        "render plan preserves left-health, bottom-armor, right-ability order");
    Check(NearlyEqual(renderPlan.contours[0].radius, band.innerRadius) &&
          NearlyEqual(renderPlan.contours[1].radius, band.outerRadius) &&
          NearlyEqual(renderPlan.contours[0].strokeWidth, 0.02) &&
          NearlyEqual(renderPlan.contours[1].strokeWidth, 0.02),
        "render plan includes inner and outer contours with shared width");
    Check(NearlyEqual(renderPlan.separators[0].angleDegrees, 0.0) &&
          NearlyEqual(renderPlan.separators[1].angleDegrees, 120.0) &&
          NearlyEqual(renderPlan.separators[2].angleDegrees, 240.0) &&
          NearlyEqual(renderPlan.separators[1].innerRadius, band.innerRadius) &&
          NearlyEqual(renderPlan.separators[1].outerRadius, band.outerRadius),
        "render plan contains fixed separators spanning the band independently of fill");

    RingRenderPlan rejectedPlan{};
    Check(!BuildRingRenderPlan(
        band,
        std::array<double, 3>{ 50.0, 25.0, 100.0 },
        std::array<double, 3>{ 100.0, 0.0, 100.0 },
        0.015, 0.02, rejectedPlan),
        "render plan rejects a meter with an invalid maximum");
    Check(NearlyEqual(rejectedPlan.band.innerRadius, 0.0) &&
          NearlyEqual(rejectedPlan.contours[0].radius, 0.0) &&
          NearlyEqual(rejectedPlan.separators[0].angleDegrees, 0.0),
        "failed render plan leaves a reset output");
    Check(!BuildRingRenderPlan(
        band,
        std::array<double, 3>{ 50.0, 25.0, 100.0 },
        std::array<double, 3>{ 100.0, 100.0, 100.0 },
        0.015, 0.0, rejectedPlan),
        "render plan rejects zero contour width");
    Check(!BuildRingRenderPlan(
        band,
        std::array<double, 3>{ 50.0, 25.0, 100.0 },
        std::array<double, 3>{ 100.0, 100.0, 100.0 },
        std::numeric_limits<double>::quiet_NaN(), 0.02, rejectedPlan),
        "render plan rejects non-finite separator width");

    // Animated radial fill geometry: empty/full values, stable segment bounds,
    // deterministic animation inputs, and finite triangle-list output.
    std::vector<RingVertex> waveVertices;
    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.0, 1.0, 0.0, 8, waveVertices),
        "zero wave fill is accepted");
    Check(waveVertices.empty(),
        "zero meter produces no wave-fill triangles");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 0.0, 8, waveVertices),
        "half-full animated ring fill is generated");
    Check(waveVertices.size() == 8u * 2u * 6u,
        "half-filled 60-degree wave mesh is split into convex angular cells");

    const std::vector<RingVertex> firstWave = waveVertices;
    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 2.0, 0.0, 8, waveVertices),
        "wave mesh can be regenerated at a later animation time");
    Check(waveVertices.size() == firstWave.size(),
        "wave mesh vertex count remains stable over time");
    bool timeChangedGeometry = false;
    for (std::size_t index = 0; index < waveVertices.size(); ++index)
    {
        if (!NearlyEqual(waveVertices[index].x, firstWave[index].x) ||
            !NearlyEqual(waveVertices[index].y, firstWave[index].y))
        {
            timeChangedGeometry = true;
            break;
        }
    }
    Check(timeChangedGeometry,
        "elapsed time changes the animated wave geometry");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 1.1, 8, waveVertices),
        "independent phase offset is accepted");
    bool phaseChangedGeometry = false;
    for (std::size_t index = 0; index < waveVertices.size(); ++index)
    {
        if (!NearlyEqual(waveVertices[index].x, firstWave[index].x) ||
            !NearlyEqual(waveVertices[index].y, firstWave[index].y))
        {
            phaseChangedGeometry = true;
            break;
        }
    }
    Check(phaseChangedGeometry,
        "phase offset changes the wave geometry independently");

    Check(BuildRingWaveFillTriangleVertices(
        band, armor, 0.35, 1.25, 0.4, 6, waveVertices),
        "wave fill is generated for a non-zero segment start");
    Check(waveVertices.size() == 6u * 6u,
        "custom radial subdivision count controls mesh size");

    bool allWaveVerticesFinite = true;
    bool allWaveVerticesInsideBand = true;
    for (const RingVertex& vertex : waveVertices)
    {
        const double radius = std::sqrt(
            vertex.x * vertex.x + vertex.y * vertex.y);
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y))
        {
            allWaveVerticesFinite = false;
        }
        if (radius < band.innerRadius - 0.000001 ||
            radius > band.outerRadius + 0.000001)
        {
            allWaveVerticesInsideBand = false;
        }
    }
    Check(allWaveVerticesFinite,
        "wave mesh contains only finite vertex coordinates");
    Check(allWaveVerticesInsideBand,
        "wave mesh remains inside the ring band's radial bounds");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 1.0, 1.0, 0.0, 8, waveVertices),
        "full meter wave fill is generated");
    Check(waveVertices.size() == 8u * 3u * 6u,
        "full 120-degree meter is split into three convex angular cells per radial subdivision");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 1.5, 1.0, 0.0, 8, waveVertices),
        "over-range normalized wave value is safely clamped");
    const std::vector<RingVertex> clampedFullWave = waveVertices;
    Check(BuildRingWaveFillTriangleVertices(
        band, health, 1.0, 1.0, 0.0, 8, waveVertices),
        "exact full wave value is accepted");
    bool clampedMatchesFull = clampedFullWave.size() == waveVertices.size();
    for (std::size_t index = 0;
        clampedMatchesFull && index < waveVertices.size(); ++index)
    {
        clampedMatchesFull =
            NearlyEqual(clampedFullWave[index].x, waveVertices[index].x) &&
            NearlyEqual(clampedFullWave[index].y, waveVertices[index].y);
    }
    Check(clampedMatchesFull,
        "over-range wave value produces the same mesh as a full meter");

    Check(!BuildRingWaveFillTriangleVertices(
        band, health, std::numeric_limits<double>::quiet_NaN(),
        1.0, 0.0, 8, waveVertices),
        "wave fill rejects a NaN meter value");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5,
        std::numeric_limits<double>::infinity(), 0.0, 8, waveVertices),
        "wave fill rejects a non-finite animation time");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0,
        std::numeric_limits<double>::quiet_NaN(), 8, waveVertices),
        "wave fill rejects a non-finite phase offset");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 0.0, 0, waveVertices),
        "wave fill rejects zero radial subdivisions");
    Check(!BuildRingWaveFillTriangleVertices(
        band, ArcRange{ 350.0, 20.0 }, 0.5, 1.0, 0.0, 8, waveVertices),
        "wave fill rejects a segment that crosses the full-circle boundary");
    Check(!BuildRingWaveFillTriangleVertices(
        band, ArcRange{ 0.0, 121.0 }, 0.5, 1.0, 0.0, 8, waveVertices),
        "wave fill rejects a segment wider than the project's 120-degree segment");

    if (failures != 0)
    {
        std::cerr << failures << " ring geometry test(s) failed.\n";
        return 1;
    }

    std::cout << "All ring geometry tests passed.\n";
    return 0;
}
