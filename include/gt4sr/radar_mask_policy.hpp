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

    enum class RadarContent
    {
        MapContent,
        BlipContent,
        StatusContent,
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

    // This policy is intentionally abstract: it does not assume that map,
    // blips, and GPS share a renderer layer. The runtime adapter must prove
    // ownership and clipping coverage before acting on these categories.
    bool ShouldApplyCircularMask(
        RadarContext context,
        RadarContent content) noexcept;
}
