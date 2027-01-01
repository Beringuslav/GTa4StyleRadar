#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/radar_layout.hpp"
#include "gt4sr/minimap_component_controller.hpp"

#include <algorithm>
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
    using namespace gt4sr::runtime;

    RingBandGeometry band{};
    Check(BuildRingBandGeometry(1.0, 0.2, band),
        "valid ring band geometry is created");
    Check(NearlyEqual(band.outerRadius, 1.0) &&
          NearlyEqual(band.thickness, 0.2) &&
          NearlyEqual(band.innerRadius, 0.8),
        "ring thickness is the radial distance between outer and inner radii");

    RingBandGeometry alphaDerivedBand{};
    Check(BuildRingBandGeometryFromRatios(0.85546875, 0.8828125, alphaDerivedBand),
        "alpha-derived inner/outer radius ratios create a valid ring band");
    Check(NearlyEqual(alphaDerivedBand.innerRadius, 0.85546875) &&
          NearlyEqual(alphaDerivedBand.outerRadius, 0.8828125) &&
          NearlyEqual(alphaDerivedBand.thickness, 0.02734375),
        "alpha-derived ratios convert to outer radius plus radial thickness");
    Check(!BuildRingBandGeometryFromRatios(0.986, 0.857, alphaDerivedBand),
        "reversed alpha-derived radius ratios are rejected");
    Check(!BuildRingBandGeometryFromRatios(0.857, 1.001, alphaDerivedBand),
        "alpha-derived outer radius above the unit disc is rejected");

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
    RingBandGeometry fullDisc{};
    Check(BuildRingBandGeometry(1.0, 1.0, fullDisc),
        "full-disc sector geometry is created");
    Check(BuildRingSeparatorGeometry(fullDisc, 0.01, separators) &&
          NearlyEqual(separators[0].innerRadius, 0.0),
        "three separators extend from the center of the disc");
    std::vector<RingVertex> fullDiscFill;
    Check(BuildRingDirectionalFillTriangleVertices(
        fullDisc, RingSegment::Health, 0.5, false, 0.0, 0.0, 48, fullDiscFill) &&
        !fullDiscFill.empty(),
        "directional health fill clips correctly across a full disc");
    Check(BuildRingBandGeometry(1.0, 1.0, band) &&
          NearlyEqual(band.innerRadius, 0.0),
        "full-disc geometry is accepted with a zero inner radius");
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
    Check(NearlyEqual(health.startDegrees + health.sweepDegrees,
        360.0), "health touches special ability at the top boundary");
    Check(NearlyEqual(armor.startDegrees + armor.sweepDegrees,
        health.startDegrees), "armor touches health at the lower-left boundary");
    Check(NearlyEqual(ability.startDegrees + ability.sweepDegrees,
        armor.startDegrees), "special ability touches armor at the lower-right boundary");

    Check(NearlyEqual(NormalizeDirectionalWaveCoordinate(
        RingSegment::Health, RingVertex{ -1.0, 0.0 }, 1.0), 0.0) &&
        NearlyEqual(NormalizeDirectionalWaveCoordinate(
            RingSegment::Health, RingVertex{ 0.0, 0.0 }, 1.0), 1.0),
        "health wave spans the complete local left-sector width");
    Check(NearlyEqual(NormalizeDirectionalWaveCoordinate(
        RingSegment::Armor, RingVertex{ 0.0, 0.5 }, 1.0), 0.0) &&
        NearlyEqual(NormalizeDirectionalWaveCoordinate(
            RingSegment::Armor, RingVertex{ 0.0, 1.0 }, 1.0), 1.0),
        "armor wave spans the complete local lower-sector height");
    Check(NearlyEqual(NormalizeDirectionalWaveCoordinate(
        RingSegment::SpecialAbility, RingVertex{ 0.0, 0.0 }, 1.0), 0.0) &&
        NearlyEqual(NormalizeDirectionalWaveCoordinate(
            RingSegment::SpecialAbility, RingVertex{ 1.0, 0.0 }, 1.0), 1.0),
        "ability wave spans the complete local right-sector width");
    Check(NearlyEqual(NormalizeDirectionalWaveCoordinate(
        RingSegment::Health, RingVertex{ 2.0, 0.0 }, 1.0), 1.0) &&
        NearlyEqual(NormalizeDirectionalWaveCoordinate(
            RingSegment::Armor, RingVertex{ 0.0, 0.0 }, 1.0), 0.0),
        "local wave coordinates clamp at sector bounds");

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
        0.015, renderPlan),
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
        0.015, rejectedPlan),
        "render plan rejects a meter with an invalid maximum");
    Check(NearlyEqual(rejectedPlan.band.innerRadius, 0.0) &&
          NearlyEqual(rejectedPlan.separators[0].angleDegrees, 0.0),
        "failed render plan leaves a reset output");
    Check(!BuildRingRenderPlan(
        band,
        std::array<double, 3>{ 50.0, 25.0, 100.0 },
        std::array<double, 3>{ 100.0, 100.0, 100.0 },
        std::numeric_limits<double>::quiet_NaN(), rejectedPlan),
        "render plan rejects non-finite separator width");

    std::vector<RingVertex> directional;
    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::Health, 0.5, false, 0.0, 0.0, 48, directional),
        "half health directional fill is generated");
    double healthMinimumY = std::numeric_limits<double>::max();
    for (const RingVertex& vertex : directional)
        healthMinimumY = std::min(healthMinimumY, vertex.y);
    Check(NearlyEqual(healthMinimumY, -0.25),
        "left health sector retains the lower portion as the fill depletes top-to-bottom");

    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::SpecialAbility, 0.5, false, 0.0, 0.0, 48, directional),
        "half ability directional fill is generated");
    double abilityMinimumY = std::numeric_limits<double>::max();
    for (const RingVertex& vertex : directional)
        abilityMinimumY = std::min(abilityMinimumY, vertex.y);
    Check(NearlyEqual(abilityMinimumY, -0.25),
        "right ability sector retains the lower portion as the fill depletes top-to-bottom");

    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::Armor, 0.5, false, 0.0, 0.0, 48, directional),
        "half armor directional fill is generated");
    double armorMaximumX = std::numeric_limits<double>::lowest();
    for (const RingVertex& vertex : directional)
        armorMaximumX = std::max(armorMaximumX, vertex.x);
    Check(NearlyEqual(armorMaximumX, 0.0),
        "bottom armor retains the left portion as the fill depletes right-to-left");

    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::Health, 1.0, false, 0.0, 0.0, 48, directional) &&
        !directional.empty(), "full directional meter fills its complete sector");
    const std::vector<RingVertex> fullDirectionalStatic = directional;
    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::Health, 0.0, false, 0.0, 0.0, 48, directional) &&
        directional.empty(), "empty directional meter generates no triangles");
    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::Health, 1.0, true, 1.25, 0.7, 48, directional),
        "full meter remains fully filled when the wave option is enabled");
    bool fullWaveMatchesStatic = directional.size() == fullDirectionalStatic.size();
    for (std::size_t index = 0; fullWaveMatchesStatic && index < directional.size(); ++index)
        fullWaveMatchesStatic = NearlyEqual(directional[index].x, fullDirectionalStatic[index].x) &&
            NearlyEqual(directional[index].y, fullDirectionalStatic[index].y);
    Check(fullWaveMatchesStatic,
        "wave animation does not carve gaps into a completely full meter");

    Check(BuildRingDirectionalFillTriangleVertices(
        band, RingSegment::SpecialAbility, 0.5, true, 1.25, 0.7, 48, directional),
        "left ability supports the optional animated depletion edge");
    bool directionalWaveFinite = true;
    for (const RingVertex& vertex : directional)
        directionalWaveFinite = directionalWaveFinite &&
            std::isfinite(vertex.x) && std::isfinite(vertex.y);
    Check(directionalWaveFinite,
        "directional wave mesh contains only finite vertices");

    // Legacy radial mesh helpers remain covered for compatibility.
    std::vector<RingVertex> waveVertices;
    Check(BuildRingRadialFillTriangleVertices(
        band, health, 0.0, 48, waveVertices),
        "zero static radial fill is accepted");
    Check(waveVertices.empty(), "zero meter produces no static fill triangles");

    Check(BuildRingRadialFillTriangleVertices(
        band, armor, 0.5, 48, waveVertices),
        "half-full armor radial fill is generated");
    Check(waveVertices.size() == 48u * 6u,
        "static fill uses 48 angular cells across its 120-degree sector");
    double staticMaximumRadius = 0.0;
    for (const RingVertex& vertex : waveVertices)
        staticMaximumRadius = std::max(staticMaximumRadius,
            std::sqrt(vertex.x * vertex.x + vertex.y * vertex.y));
    Check(NearlyEqual(staticMaximumRadius, 0.9),
        "half-full static fill reaches half the ring thickness");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.0, 1.0, 0.0, 48, waveVertices),
        "zero wave fill is accepted");
    Check(waveVertices.empty(), "zero meter produces no wave-fill triangles");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 0.0, 48, waveVertices),
        "half-full authored liquid wave mesh is generated");
    Check(waveVertices.size() == 48u * 6u,
        "wave preserves the source mechanic's 48 subdivisions across the segment");

    const std::vector<RingVertex> firstWave = waveVertices;
    double waveMinimumRadius = band.outerRadius;
    double waveMaximumRadius = band.innerRadius;
    for (const RingVertex& vertex : firstWave)
    {
        const double radius = std::sqrt(vertex.x * vertex.x + vertex.y * vertex.y);
        waveMinimumRadius = std::min(waveMinimumRadius, radius);
        waveMaximumRadius = std::max(waveMaximumRadius, radius);
    }
    Check(waveMinimumRadius < 0.885 && waveMaximumRadius > 0.915,
        "wave amplitude uses the full disc height and remains visible at normal scale");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 2.0, 0.0, 48, waveVertices),
        "wave mesh can be regenerated at a later animation time");
    bool timeChangedGeometry = waveVertices.size() == firstWave.size();
    bool timeChanged = false;
    for (std::size_t index = 0; index < waveVertices.size(); ++index)
        timeChanged = timeChanged ||
            !NearlyEqual(waveVertices[index].x, firstWave[index].x) ||
            !NearlyEqual(waveVertices[index].y, firstWave[index].y);
    Check(timeChangedGeometry && timeChanged,
        "elapsed time animates the liquid boundary without changing mesh topology");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 1.1, 48, waveVertices),
        "independent wave phase offset is accepted");
    bool phaseChanged = waveVertices.size() == firstWave.size();
    bool phaseDiffers = false;
    for (std::size_t index = 0; index < waveVertices.size(); ++index)
        phaseDiffers = phaseDiffers ||
            !NearlyEqual(waveVertices[index].x, firstWave[index].x) ||
            !NearlyEqual(waveVertices[index].y, firstWave[index].y);
    Check(phaseChanged && phaseDiffers,
        "phase offset changes the wave independently of meter level");

    std::vector<RingVertex> healthWave, armorWave;
    Check(BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.25, 0.0, 48, healthWave) &&
        BuildRingWaveFillTriangleVertices(
        band, armor, 0.5, 1.25, 0.0, 48, armorWave),
        "health and lower armor wave meshes are generated for orientation checks");
    bool reversedAcrossLowerSector = healthWave.size() == armorWave.size();
    for (std::size_t slice = 0; reversedAcrossLowerSector && slice < 48; ++slice)
    {
        const auto maxRadiusForSlice = [](const std::vector<RingVertex>& mesh,
            std::size_t index)
        {
            double maximum = 0.0;
            for (std::size_t vertex = index * 6; vertex < index * 6 + 6; ++vertex)
                maximum = std::max(maximum, std::sqrt(
                    mesh[vertex].x * mesh[vertex].x +
                    mesh[vertex].y * mesh[vertex].y));
            return maximum;
        };
        reversedAcrossLowerSector = NearlyEqual(
            maxRadiusForSlice(armorWave, slice),
            maxRadiusForSlice(healthWave, 47 - slice));
    }
    Check(reversedAcrossLowerSector,
        "bottom armor reverses the local wave axis for left-to-right travel");

    bool allWaveVerticesFinite = true;
    bool allWaveVerticesInsideBand = true;
    for (const RingVertex& vertex : armorWave)
    {
        const double radius = std::sqrt(vertex.x * vertex.x + vertex.y * vertex.y);
        allWaveVerticesFinite = allWaveVerticesFinite &&
            std::isfinite(vertex.x) && std::isfinite(vertex.y);
        allWaveVerticesInsideBand = allWaveVerticesInsideBand &&
            radius >= band.innerRadius - 0.000001 &&
            radius <= band.outerRadius + 0.000001;
    }
    Check(allWaveVerticesFinite, "wave mesh contains only finite coordinates");
    Check(allWaveVerticesInsideBand,
        "wave mesh remains inside the ring band's radial bounds");

    Check(BuildRingWaveFillTriangleVertices(
        band, health, 1.0, 1.0, 0.0, 48, waveVertices),
        "full meter wave fill is generated");
    double fullWaveMinimumRadius = band.outerRadius;
    double fullWaveMaximumRadius = band.innerRadius;
    for (const RingVertex& vertex : waveVertices)
    {
        const double radius = std::sqrt(vertex.x * vertex.x + vertex.y * vertex.y);
        fullWaveMinimumRadius = std::min(fullWaveMinimumRadius, radius);
        fullWaveMaximumRadius = std::max(fullWaveMaximumRadius, radius);
    }
    Check(fullWaveMinimumRadius >= band.innerRadius - 0.000001 &&
          fullWaveMaximumRadius <= band.outerRadius + 0.000001,
        "full meter wave is clamped to the ring band");

    Check(!BuildRingWaveFillTriangleVertices(
        band, health, std::numeric_limits<double>::quiet_NaN(),
        1.0, 0.0, 48, waveVertices),
        "wave fill rejects a NaN meter value");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5,
        std::numeric_limits<double>::infinity(), 0.0, 48, waveVertices),
        "wave fill rejects non-finite animation time");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0,
        std::numeric_limits<double>::quiet_NaN(), 48, waveVertices),
        "wave fill rejects a non-finite phase offset");
    Check(!BuildRingWaveFillTriangleVertices(
        band, health, 0.5, 1.0, 0.0, 0, waveVertices),
        "wave fill rejects zero angular subdivisions");
    Check(!BuildRingWaveFillTriangleVertices(
        band, ArcRange{ 350.0, 20.0 }, 0.5, 1.0, 0.0, 48, waveVertices),
        "wave fill rejects a segment that crosses the full-circle boundary");
    Check(!BuildRingWaveFillTriangleVertices(
        band, ArcRange{ 0.0, 121.0 }, 0.5, 1.0, 0.0, 48, waveVertices),
        "wave fill rejects a segment wider than 120 degrees");

    // GTA IV Complete Edition HD HUD_RADAR height ratio (0.211) is the
    // circular artwork scale reference. Width changes must not distort or
    // enlarge the circle on ultrawide displays.
    {
        constexpr double outerAlpha = 0.9609375;
        struct ViewportCase { double width; double height; };
        const ViewportCase viewports[] = {
            {1200.0, 720.0}, {1280.0, 720.0}, {1920.0, 1080.0},
            {2560.0, 1440.0}, {3840.0, 2160.0},
            {3440.0, 1440.0}, {5120.0, 1440.0}
        };
        for (const auto& viewport : viewports)
        {
            RadarArtworkLayout layout{};
            const bool built = BuildGta4HdRadarArtworkLayout(
                viewport.width, viewport.height,
                0.020, 0.032, 0.111, 0.159,
                outerAlpha, layout);
            Check(built, "GTA IV HD radar layout builds for supported aspect ratios");
            if (built)
            {
                Check(NearlyEqual(layout.radius * 2.0 * outerAlpha,
                    viewport.height * kGta4HdRadarHeightRatio),
                    "radar artwork diameter follows GTA IV HD normalized height");
                Check(NearlyEqual(layout.centerX / viewport.width,
                          0.0755 + kRadarArtworkHorizontalOffsetRatio) &&
                      NearlyEqual(layout.centerY / viewport.height, 0.8885),
                    "radar artwork applies the refined rightward alignment correction");
            }
        }
        RadarArtworkLayout standard{}, ultrawide{};
        Check(BuildGta4HdRadarArtworkLayout(1920.0, 1080.0,
            0.020, 0.032, 0.111, 0.159, outerAlpha, standard) &&
              BuildGta4HdRadarArtworkLayout(3440.0, 1080.0,
            0.020, 0.032, 0.111, 0.159, outerAlpha, ultrawide) &&
              NearlyEqual(standard.radius, ultrawide.radius),
            "ultrawide width does not enlarge the circular radar artwork");
    }

    // Expanded gameplay radar geometry is anchored to the complete bigmap
    // rectangle. It must not inherit the narrower/right-shifted bigmap_mask
    // bounds or the small-radar-only horizontal correction.
    {
        constexpr double outerAlpha = 0.9609375;
        constexpr double bigmapX = -0.003975;
        constexpr double bigmapY = 0.022;
        constexpr double bigmapWidth = 0.364;
        constexpr double bigmapHeight = 0.460416666;
        const double viewports[][2] = {
            {1920.0, 1080.0}, {2560.0, 1440.0},
            {3440.0, 1440.0}, {5120.0, 1440.0}
        };
        for (const auto& viewport : viewports)
        {
            RadarArtworkLayout layout{};
            const bool built = BuildExpandedRadarArtworkLayout(
                viewport[0], viewport[1], bigmapX, bigmapY,
                bigmapWidth, bigmapHeight, outerAlpha, layout);
            Check(built, "expanded radar layout builds for standard and ultrawide viewports");
            if (built)
            {
                const double expectedDiameter = std::min(
                    bigmapWidth * viewport[0], bigmapHeight * viewport[1]);
                Check(NearlyEqual(layout.radius * 2.0 * outerAlpha,
                    expectedDiameter),
                    "expanded radar uses the larger complete bigmap bounds while remaining circular");
                Check(NearlyEqual(layout.centerX - layout.radius, 0.0) &&
                    NearlyEqual(layout.centerY / viewport[1],
                    1.0 - bigmapY - bigmapHeight * 0.5 +
                        kExpandedRadarVerticalOffsetRatio),
                    "expanded disc's left edge touches the viewport edge while retaining its vertical alignment");
            }
        }
        RadarArtworkLayout unchanged{};
        Check(!BuildExpandedRadarArtworkLayout(
            1920.0, 1080.0, bigmapX, bigmapY,
            bigmapWidth, bigmapHeight, 0.0, unchanged),
            "expanded radar rejects an invalid alpha radius");
    }


    // Expanded bigmap component layout: shrink only the map rectangle while
    // preserving its pixel-space aspect ratio and centering it on the fixed disc.
    {
        constexpr double viewportWidth = 1920.0;
        constexpr double viewportHeight = 1080.0;
        constexpr double originalPosX = -0.003975;
        constexpr double originalPosY = 0.022;
        constexpr double originalSizeX = 0.364;
        constexpr double originalSizeY = 0.460416666;
        constexpr double discCenterX = 248.625;
        constexpr double discCenterY = 820.575;
        constexpr double discRadius = 248.625;
        MinimapComponentLayout layout{};
        Check(BuildExpandedBigmapComponentLayout(
            viewportWidth, viewportHeight, originalPosX, originalPosY,
            originalSizeX, originalSizeY, discCenterX, discCenterY,
            discRadius, layout),
            "expanded bigmap component layout builds from valid frontend and disc geometry");
        if (layout.sizeX > 0.0 && layout.sizeY > 0.0)
        {
            const double originalPixelRatio =
                (originalSizeX * viewportWidth) / (originalSizeY * viewportHeight);
            const double reducedPixelRatio =
                (layout.sizeX * viewportWidth) / (layout.sizeY * viewportHeight);
            const double mapDiagonal = std::hypot(
                layout.sizeX * viewportWidth, layout.sizeY * viewportHeight);
            Check(NearlyEqual(originalPixelRatio, reducedPixelRatio),
                "expanded bigmap component preserves its physical aspect ratio");
            Check(NearlyEqual(mapDiagonal, discRadius * 2.0),
                "expanded bigmap component fits its diagonal to the fixed circular disc");
            Check(NearlyEqual((layout.posX + layout.sizeX * 0.5) * viewportWidth,
                    discCenterX) &&
                  NearlyEqual((1.0 - layout.posY - layout.sizeY * 0.5) * viewportHeight,
                    discCenterY),
                "expanded bigmap component is centered on the unchanged radar disc");
            Check(layout.sizeX < originalSizeX && layout.sizeY < originalSizeY,
                "expanded bigmap component is reduced without changing its proportions");
        }
        MinimapComponentLayout invalid{};
        Check(!BuildExpandedBigmapComponentLayout(
            viewportWidth, viewportHeight, originalPosX, originalPosY,
            originalSizeX, originalSizeY, discCenterX, discCenterY, 0.0, invalid),
            "expanded bigmap component rejects a zero-sized disc");
    }

    if (failures != 0)
    {
        std::cerr << failures << " ring geometry test(s) failed.\n";
        return 1;
    }

    std::cout << "All ring geometry tests passed.\n";
    return 0;
}
