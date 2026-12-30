#include "gt4sr/radar_meter_color.hpp"

#include <cmath>
#include <iostream>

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

    constexpr Rgba8 green{ 80, 220, 100, 255 };
    constexpr Rgba8 red{ 230, 35, 25, 255 };
    constexpr Rgba8 lightBlue{ 80, 170, 240, 255 };
    constexpr Rgba8 airWarningRed{ 230, 35, 25, 255 };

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
            "non-finite air fails safe to the normal colour")
        ? 0 : 1;
}
