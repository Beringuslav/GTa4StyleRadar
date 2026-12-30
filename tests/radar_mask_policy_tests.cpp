#include "gt4sr/radar_mask_policy.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"

#include <iostream>

namespace
{
    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\\n';
            ++failures;
        }
    }

    void CheckGameplayMask(gt4sr::radar::RadarContext context, const char* label)
    {
        using namespace gt4sr::radar;
        Check(ShouldApplyCircularMask(context, RadarContent::MapContent), label);
        Check(ShouldApplyCircularMask(context, RadarContent::BlipContent), label);
        Check(ShouldApplyCircularMask(context, RadarContent::GpsContent),
            "gameplay GPS category is permitted by context policy");
        Check(!ShouldApplyCircularMask(context, RadarContent::StatusContent),
            "status content is never clipped by the radar circle");
        Check(!ShouldApplyCircularMask(context, RadarContent::Other),
            "unrelated content is never clipped");
    }

    void CheckNoGameplayMask(gt4sr::radar::RadarContext context, const char* label)
    {
        using namespace gt4sr::radar;
        Check(!ShouldApplyCircularMask(context, RadarContent::MapContent), label);
        Check(!ShouldApplyCircularMask(context, RadarContent::BlipContent), label);
        Check(!ShouldApplyCircularMask(context, RadarContent::GpsContent),
            "pause, custom, and hidden GPS content is never clipped");
    }
}

int main()
{
    using namespace gt4sr::radar;

    Check(gt4sr::runtime::ShouldPublishGameplayOverlay(true, true, true),
        "overlay state is published only when palette, gameplay and player ped are available");
    Check(!gt4sr::runtime::ShouldPublishGameplayOverlay(true, true, false),
        "missing player ped suppresses the overlay during respawn or player teardown");
    Check(!gt4sr::runtime::ShouldPublishGameplayOverlay(true, false, true),
        "non-gameplay context suppresses the overlay even with a valid player ped");
    Check(!gt4sr::runtime::ShouldPublishGameplayOverlay(false, true, true),
        "missing HUD palette suppresses the overlay");

    Check(gt4sr::runtime::ShouldRenderMaskedOverlay(true, true, true),
        "masked ring renders when state, gameplay visibility and artwork are valid");
    Check(!gt4sr::runtime::ShouldRenderMaskedOverlay(true, true, false),
        "missing disc artwork disables the ring instead of drawing unmasked fills");
    Check(!gt4sr::runtime::ShouldRenderMaskedOverlay(false, true, true),
        "stale state disables masked ring rendering");
    Check(!gt4sr::runtime::ShouldRenderMaskedOverlay(true, false, true),
        "non-gameplay visibility disables masked ring rendering");

    const RadarContext small = ClassifyRadarContext(true, false, false, false);
    Check(small == RadarContext::GameplaySmall,
        "ordinary active radar is classified as small gameplay HUD");
    CheckGameplayMask(small,
        "small gameplay HUD policy allows intended content categories");

    const RadarContext expanded = ClassifyRadarContext(true, true, false, false);
    Check(expanded == RadarContext::GameplayExpanded,
        "expanded gameplay radar is classified separately");
    CheckGameplayMask(expanded,
        "expanded gameplay HUD policy allows intended content categories");

    const RadarContext pause = ClassifyRadarContext(true, true, true, false);
    Check(pause == RadarContext::PauseMap,
        "pause-map state takes precedence over big-map flag");
    CheckNoGameplayMask(pause,
        "pause map never receives gameplay circular clipping");

    const RadarContext custom = ClassifyRadarContext(true, true, false, true);
    Check(custom == RadarContext::CustomMap,
        "custom-map state takes precedence over big-map flag");
    CheckNoGameplayMask(custom,
        "custom map is left untouched");

    CheckNoGameplayMask(RadarContext::Unknown,
        "unknown radar context fails closed without circular clipping");

    const RadarContext hidden = ClassifyRadarContext(false, false, false, false);
    Check(hidden == RadarContext::Hidden,
        "non-rendering radar is classified as hidden");
    CheckNoGameplayMask(hidden,
        "hidden radar receives no circular clipping");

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
