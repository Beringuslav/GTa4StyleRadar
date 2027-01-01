#include "gt4sr/radar_meter_color.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    bool Equal(const gt4sr::radar::Rgba8& left,
        const gt4sr::radar::Rgba8& right) noexcept
    {
        return left.r == right.r && left.g == right.g &&
            left.b == right.b && left.a == right.a;
    }

    bool Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
        }
        return condition;
    }
}

int main()
{
    using gt4sr::radar::Rgba8;
    using gt4sr::radar::SelectHealthMeterColor;
    using gt4sr::radar::SelectHealthMeterTroughColor;
    using gt4sr::radar::SelectAirMeterTroughColor;
    using gt4sr::radar::NormalizeRemainingMeterToBaseline;

    constexpr Rgba8 green{ 80, 220, 100, 255 };
    constexpr Rgba8 red{ 230, 35, 25, 255 };
    constexpr Rgba8 lightBlue{ 80, 170, 240, 255 };
    constexpr Rgba8 airWarningRed{ 230, 35, 25, 255 };
    constexpr Rgba8 darkGreen{ 20, 40, 0, 255 };
    constexpr Rgba8 darkBlue{ 20, 55, 80, 255 };
    constexpr Rgba8 darkYellow{ 80, 48, 0, 255 };
    constexpr Rgba8 darkRed{ 70, 8, 8, 255 };

    return Check(Equal(SelectHealthMeterColor(0.25, green, red), red),
        "25 percent uses the original low-health red threshold") &&
        Check(Equal(SelectHealthMeterColor(0.0, green, red), red),
            "zero health selects the low-health colour") &&
        Check(Equal(SelectHealthMeterColor(0.250001, green, red), green),
            "health above 25 percent restores the normal colour") &&
        Check(Equal(SelectHealthMeterColor(1.0, green, red), green),
            "full health uses the normal colour") &&
        Check(Equal(SelectHealthMeterColor(
            std::numeric_limits<double>::quiet_NaN(), green, red), green),
            "non-finite health fails safe to the normal colour") &&
        Check(Equal(SelectAirMeterColor(0.3299, lightBlue, airWarningRed),
            airWarningRed),
            "air below 33 percent uses the original low-air warning colour") &&
        Check(Equal(SelectAirMeterColor(0.33, lightBlue, airWarningRed),
            lightBlue),
            "air at 33 percent returns to the normal colour") &&
        Check(Equal(SelectAirMeterColor(1.0, lightBlue, airWarningRed),
            lightBlue),
            "full air uses the normal light-blue colour") &&
        Check(Equal(SelectAirMeterColor(
            std::numeric_limits<double>::quiet_NaN(), lightBlue, airWarningRed),
            lightBlue),
            "non-finite air fails safe to the normal colour") &&
        Check(Equal(SelectHealthMeterTroughColor(1.0, darkGreen, darkRed), darkGreen),
            "health empty track uses its dark green counterpart") &&
        Check(Equal(SelectHealthMeterTroughColor(0.25, darkGreen, darkRed), darkRed),
            "low-health empty track switches to dark red with its fill") &&
        Check(Equal(SelectHealthMeterTroughColor(
            std::numeric_limits<double>::quiet_NaN(), darkGreen, darkRed), darkGreen),
            "non-finite health keeps the normal dark trough") &&
        Check(Equal(SelectAirMeterTroughColor(0.33, darkBlue, darkRed), darkBlue),
            "oxygen empty track uses dark blue at the warning boundary") &&
        Check(Equal(SelectAirMeterTroughColor(0.3299, darkBlue, darkRed), darkRed),
            "low-oxygen empty track switches to dark red with its fill") &&
        Check(Equal(SelectAirMeterTroughColor(1.0, darkYellow, darkRed), darkYellow),
            "special-ability empty track uses dark yellow") &&
        Check(NormalizeRemainingMeterToBaseline(40.0, 40.0) == 1.0,
            "dive-start remaining breath begins at a full normalized meter") &&
        Check(std::abs(NormalizeRemainingMeterToBaseline(20.0, 40.0) - 0.5) < 1e-9,
            "remaining breath is normalized against the observed dive-start baseline") &&
        Check(NormalizeRemainingMeterToBaseline(0.0, 40.0) == 0.0,
            "depleted breath produces an empty meter") &&
        Check(NormalizeRemainingMeterToBaseline(50.0, 40.0) == 1.0,
            "breath values above the baseline clamp to a full meter") &&
        Check(NormalizeRemainingMeterToBaseline(10.0, 0.0) == 0.0,
            "a missing dive-start baseline fails closed to an empty meter") &&
        Check(NormalizeRemainingMeterToBaseline(
            std::numeric_limits<double>::quiet_NaN(), 40.0) == 0.0,
            "non-finite remaining breath fails closed")
        ? 0 : 1;
}
