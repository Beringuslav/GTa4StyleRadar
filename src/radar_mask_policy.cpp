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

    bool ShouldApplyCircularMask(
        RadarContext context,
        RadarContent content) noexcept
    {
        if (context != RadarContext::GameplaySmall &&
            context != RadarContext::GameplayExpanded)
        {
            return false;
        }

        return content == RadarContent::MapContent ||
            content == RadarContent::BlipContent ||
            content == RadarContent::GpsContent;
    }
}
