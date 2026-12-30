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
}
