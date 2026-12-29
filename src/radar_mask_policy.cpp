#include "gt4sr/radar_mask_policy.hpp"

namespace gt4sr::radar
{
    RadarContext ClassifyRadarContext(
        bool shouldRender,
        bool isBigMap,
        bool isPauseMap,
        bool isCustomMap) noexcept
    {
        if (!shouldRender)
        {
            return RadarContext::Hidden;
        }

        if (isPauseMap)
        {
            return RadarContext::PauseMap;
        }

        if (isCustomMap)
        {
            return RadarContext::CustomMap;
        }

        return isBigMap
            ? RadarContext::GameplayExpanded
            : RadarContext::GameplaySmall;
    }

    bool ShouldEnableNativeCircularBlipEdgeMode(
        RadarContext context) noexcept
    {
        return context == RadarContext::GameplaySmall ||
            context == RadarContext::GameplayExpanded;
    }

    bool ShouldApplyCircularMask(
        RadarContext context,
        RadarLayer layer) noexcept
    {
        if (context != RadarContext::GameplaySmall &&
            context != RadarContext::GameplayExpanded)
        {
            return false;
        }

        switch (layer)
        {
        case RadarLayer::MapBackground:
        case RadarLayer::Foreground3D:
        case RadarLayer::Blip2D:
            return true;
        case RadarLayer::UnmaskedRoot:
        case RadarLayer::HealthStatus:
        case RadarLayer::Other:
        default:
            return false;
        }
    }
}
