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
            "non-finite health fails safe to the normal colour")
        ? 0 : 1;
}
