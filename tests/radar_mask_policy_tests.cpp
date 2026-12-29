#include "gt4sr/radar_mask_policy.hpp"

#include <iostream>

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

    void CheckGameplayMask(gt4sr::radar::RadarContext context, const char* label)
    {
        using namespace gt4sr::radar;
        Check(ShouldApplyCircularMask(context, RadarLayer::MapBackground), label);
        Check(ShouldApplyCircularMask(context, RadarLayer::Foreground3D), label);
        Check(ShouldApplyCircularMask(context, RadarLayer::Blip2D), label);
        Check(!ShouldApplyCircularMask(context, RadarLayer::UnmaskedRoot),
            "whole unmasked root is never masked");
        Check(!ShouldApplyCircularMask(context, RadarLayer::HealthStatus),
            "health/status container is never masked");
        Check(!ShouldApplyCircularMask(context, RadarLayer::Other),
            "unrelated layers are never masked");
    }

    void CheckNoGameplayMask(gt4sr::radar::RadarContext context, const char* label)
    {
        using namespace gt4sr::radar;
        Check(!ShouldApplyCircularMask(context, RadarLayer::MapBackground), label);
        Check(!ShouldApplyCircularMask(context, RadarLayer::Foreground3D), label);
        Check(!ShouldApplyCircularMask(context, RadarLayer::Blip2D), label);
    }
}

int main()
{
    using namespace gt4sr::radar;

    const RadarContext small = ClassifyRadarContext(true, false, false, false);
    Check(ShouldEnableNativeCircularBlipEdgeMode(small),
        "native circular blip edge mode is enabled for the small gameplay radar");
    Check(small == RadarContext::GameplaySmall,
        "ordinary active radar is classified as small gameplay HUD");
    CheckGameplayMask(small,
        "small gameplay HUD receives circular masks on intended layers");

    const RadarContext expanded = ClassifyRadarContext(true, true, false, false);
    Check(ShouldEnableNativeCircularBlipEdgeMode(expanded),
        "native circular blip edge mode is enabled for the expanded gameplay radar");
    Check(expanded == RadarContext::GameplayExpanded,
        "expanded gameplay radar is classified separately");
    CheckGameplayMask(expanded,
        "expanded gameplay HUD receives circular masks on intended layers");

    const RadarContext pause = ClassifyRadarContext(true, true, true, false);
    Check(pause == RadarContext::PauseMap,
        "pause-map state takes precedence over big-map flag");
    CheckNoGameplayMask(pause,
        "pause map never receives gameplay circular masks");
    Check(!ShouldEnableNativeCircularBlipEdgeMode(pause),
        "native circular blip edge mode is disabled for the pause map");

    const RadarContext custom = ClassifyRadarContext(true, true, false, true);
    Check(custom == RadarContext::CustomMap,
        "custom-map state takes precedence over big-map flag");
    CheckNoGameplayMask(custom,
        "custom map is left untouched");
    Check(!ShouldEnableNativeCircularBlipEdgeMode(custom),
        "native circular blip edge mode is disabled for custom maps");

    const RadarContext hidden = ClassifyRadarContext(false, false, false, false);
    Check(hidden == RadarContext::Hidden,
        "non-rendering radar is classified as hidden");
    CheckNoGameplayMask(hidden,
        "hidden radar receives no circular mask");
    Check(!ShouldEnableNativeCircularBlipEdgeMode(hidden),
        "native circular blip edge mode is disabled when the radar is hidden");

    const RadarContext hiddenPause = ClassifyRadarContext(false, false, true, false);
    Check(hiddenPause == RadarContext::Hidden,
        "hidden state takes precedence over pause-map flag");

    if (failures != 0)
    {
        std::cerr << failures << " radar mask policy test(s) failed.\n";
        return 1;
    }

    std::cout << "All radar mask policy tests passed.\n";
    return 0;
}
