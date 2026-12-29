#pragma once

namespace gt4sr::radar
{
    enum class RadarContext
    {
        Hidden,
        GameplaySmall,
        GameplayExpanded,
        PauseMap,
        CustomMap
    };

    enum class RadarLayer
    {
        MapBackground,
        Foreground3D,
        Blip2D,
        UnmaskedRoot,
        HealthStatus,
        Other
    };

    // Pause/custom/hidden states take precedence over the expanded-map flag.
    // This is a conservative policy model; the runtime adapter must populate
    // these values from verified target-build state.
    RadarContext ClassifyRadarContext(
        bool shouldRender,
        bool isBigMap,
        bool isPauseMap,
        bool isCustomMap) noexcept;

    // Only the map, foreground 3D blip/GPS layer and targeted 2D blip child
    // receive the gameplay circular mask. Never mask the whole unmasked root
    // or the health/status container.
    bool ShouldApplyCircularMask(
        RadarContext context,
        RadarLayer layer) noexcept;

    // Enables the game's existing radial edge-positioning branch only for
    // gameplay HUD contexts. This does not install a hook or alter game state.
    bool ShouldEnableNativeCircularBlipEdgeMode(
        RadarContext context) noexcept;
}
