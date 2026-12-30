#include "gt4sr/air_meter_state.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace
{
    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    bool Near(double left, double right) noexcept
    {
        return std::fabs(left - right) <= 0.000001;
    }
}

int main()
{
    using gt4sr::radar::AirMeterState;
    AirMeterState meter;

    Check(!meter.Observe(true, 15.0),
        "underwater sample is inactive until a surface capacity is observed");
    Check(Near(meter.Ratio(), 0.0),
        "unknown capacity never produces a fabricated fill");

    Check(!meter.Observe(false, 20.0),
        "surface sample records capacity without showing an air segment");
    Check(Near(meter.CapacitySeconds(), 20.0),
        "surface sample records the observed breath-time capacity baseline");
    Check(!meter.Observe(false, 15.0) && Near(meter.CapacitySeconds(), 20.0),
        "a partial surface refill does not lower the observed capacity baseline");

    Check(meter.Observe(true, 15.0),
        "underwater sample activates the air segment");
    Check(Near(meter.Ratio(), 0.75),
        "remaining breath time is normalized against observed capacity");

    Check(meter.Observe(true, 25.0),
        "underwater refill remains a valid sample");
    Check(Near(meter.Ratio(), 1.0),
        "underwater values above capacity are clamped to full");

    Check(meter.Observe(true, 0.0),
        "zero remaining breath is a valid depleted sample");
    Check(Near(meter.Ratio(), 0.0),
        "depleted breath produces an empty segment");

    Check(!meter.Observe(true, std::numeric_limits<double>::quiet_NaN()),
        "non-finite underwater samples are rejected");
    Check(!meter.Active() && Near(meter.Ratio(), 0.0),
        "invalid sample disables the segment without inventing a value");

    Check(!meter.Observe(false, 25.0),
        "new surface sample refreshes the observed capacity");
    Check(Near(meter.CapacitySeconds(), 25.0),
        "a higher surface sample updates capacity to reflect increased breath capacity");
    Check(meter.Observe(true, 12.5) && Near(meter.Ratio(), 0.5),
        "updated capacity is used for the next dive");

    meter.Reset();
    Check(!meter.Active() && Near(meter.CapacitySeconds(), 0.0),
        "player change reset clears the cached capacity");
    Check(!meter.Observe(true, 10.0),
        "air remains hidden until a new capacity sample is observed");

    if (failures != 0)
    {
        std::cerr << failures << " air meter state test(s) failed.\n";
        return 1;
    }

    std::cout << "All air meter state tests passed.\n";
    return 0;
}
