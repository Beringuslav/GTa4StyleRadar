#pragma once

#include <algorithm>
#include <cmath>

namespace gt4sr::radar
{
    // Tracks the maximum above-water breath-time sample observed for the current ped, then
    // normalizes the documented remaining-time native while submerged.
    class AirMeterState
    {
    public:
        bool Observe(bool underwater, double remainingSeconds) noexcept
        {
            if (!underwater)
            {
                if (std::isfinite(remainingSeconds) && remainingSeconds > 0.0)
                {
                    capacitySeconds_ = std::max(capacitySeconds_, remainingSeconds);
                }
                ratio_ = 0.0;
                active_ = false;
                return false;
            }

            if (!std::isfinite(remainingSeconds) ||
                remainingSeconds < 0.0 ||
                !std::isfinite(capacitySeconds_) ||
                capacitySeconds_ <= 0.0)
            {
                ratio_ = 0.0;
                active_ = false;
                return false;
            }

            ratio_ = std::clamp(remainingSeconds / capacitySeconds_, 0.0, 1.0);
            active_ = true;
            return true;
        }

        void Reset() noexcept
        {
            capacitySeconds_ = 0.0;
            ratio_ = 0.0;
            active_ = false;
        }

        double Ratio() const noexcept { return ratio_; }
        double CapacitySeconds() const noexcept { return capacitySeconds_; }
        bool Active() const noexcept { return active_; }

    private:
        double capacitySeconds_ = 0.0;
        double ratio_ = 0.0;
        bool active_ = false;
    };
}
