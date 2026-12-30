#pragma once

#include "gt4sr/meter_pixel_sampler.hpp"

#include <cmath>

namespace gt4sr::radar
{
    // MINIMAP.as uses a normalized 0..100 threshold of 25 for its red
    // low-health state. The D3D11 ring stores normalized health in 0..1.
    inline Rgba8 SelectHealthMeterColor(
        double normalizedHealth,
        const Rgba8& normalColor,
        const Rgba8& lowHealthColor) noexcept
    {
        return std::isfinite(normalizedHealth) && normalizedHealth <= 0.25
            ? lowHealthColor
            : normalColor;
    }

    // MINIMAP.as switches the air meter to its red warning state below 33%.
    // Exactly 33% is already back to the normal colour.
    inline Rgba8 SelectAirMeterColor(
        double normalizedAir,
        const Rgba8& normalColor,
        const Rgba8& lowAirColor) noexcept
    {
        return std::isfinite(normalizedAir) && normalizedAir < 0.33
            ? lowAirColor
            : normalColor;
    }
}
