#include "gt4sr/ring_geometry.hpp"

#include <cmath>
#include <limits>
#include <iostream>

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

    const ArcRange health = GetSegmentArc(RingSegment::Health);
    const ArcRange armor = GetSegmentArc(RingSegment::Armor);
    const ArcRange ability = GetSegmentArc(RingSegment::SpecialAbility);

    Check(NearlyEqual(health.startDegrees, 0.0), "health starts at the 12 o'clock boundary");
    Check(NearlyEqual(armor.startDegrees, 120.0), "armor starts at the lower-right 4 o'clock boundary");
    Check(NearlyEqual(ability.startDegrees, 240.0), "special ability starts at the lower-left 8 o'clock boundary");
    Check(NearlyEqual(health.sweepDegrees, 120.0), "health spans 120 degrees");
    Check(NearlyEqual(armor.sweepDegrees, 120.0), "armor spans 120 degrees");
    Check(NearlyEqual(ability.sweepDegrees, 120.0), "ability spans 120 degrees");
    Check(NearlyEqual(health.startDegrees + health.sweepDegrees,
        armor.startDegrees), "health touches armor at the lower-right boundary");
    Check(NearlyEqual(armor.startDegrees + armor.sweepDegrees,
        ability.startDegrees), "armor touches special ability at the lower-left boundary");
    Check(NearlyEqual(ability.startDegrees + ability.sweepDegrees,
        kFullCircleDegrees), "special ability closes the ring at 12 o'clock");
    Check(NearlyEqual(
        health.sweepDegrees + armor.sweepDegrees + ability.sweepDegrees,
        kFullCircleDegrees),
        "three contiguous segments cover exactly 360 degrees");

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
        0.0),
        "NaN input produces zero");
    Check(NearlyEqual(
        NormalizeMeterValue(20.0, std::numeric_limits<double>::infinity()),
        0.0),
        "infinite maximum produces zero");

    const ArcRange halfHealth = GetSegmentFillArc(RingSegment::Health, 50.0, 100.0);
    const ArcRange halfArmor = GetSegmentFillArc(RingSegment::Armor, 50.0, 100.0);
    const ArcRange halfAbility = GetSegmentFillArc(RingSegment::SpecialAbility, 50.0, 100.0);
    Check(NearlyEqual(halfHealth.startDegrees, 0.0) &&
          NearlyEqual(halfHealth.sweepDegrees, 60.0),
        "half health fills 60 degrees from the fixed 12 o'clock boundary");
    Check(NearlyEqual(halfArmor.startDegrees, 120.0) &&
          NearlyEqual(halfArmor.sweepDegrees, 60.0),
        "half armor fills 60 degrees from the fixed 4 o'clock boundary");
    Check(NearlyEqual(halfAbility.startDegrees, 240.0) &&
          NearlyEqual(halfAbility.sweepDegrees, 60.0),
        "half ability fills 60 degrees from the fixed 8 o'clock boundary");
    Check(NearlyEqual(
        GetSegmentFillSweepDegrees(RingSegment::Armor, 100.0, 100.0),
        120.0),
        "full armor fills 120 degrees");
    Check(NearlyEqual(
        GetSegmentFillSweepDegrees(RingSegment::SpecialAbility, 0.0, 100.0),
        0.0),
        "empty ability fills zero degrees");

    if (failures != 0)
    {
        std::cerr << failures << " ring geometry test(s) failed.\n";
        return 1;
    }

    std::cout << "All ring geometry tests passed.\n";
    return 0;
}
