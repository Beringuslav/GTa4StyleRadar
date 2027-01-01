#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>
namespace gt4sr::runtime {
struct ScaleformProbeStatus {
 bool scriptHookModuleFound=false;
 bool requiredExportsResolved=false;
 std::uint32_t resolvedExportMask=0;
 bool scriptRegisterCallCompleted=false;
 bool scriptMainEntered=false;
 bool presentCallbackRegistrationRequested=false;
 bool presentCallbackInvoked=false;
 bool probeEnableDecisionResolved=false;
 bool probeEnabled=false;
};
void PublishRadarViewportSize(std::uint32_t width, std::uint32_t height) noexcept;
bool RegisterScaleformProbe(HMODULE owner) noexcept;
void UnregisterScaleformProbe(HMODULE owner) noexcept;
void SetScaleformProbeEnabled(bool enabled) noexcept;
ScaleformProbeStatus GetScaleformProbeStatus() noexcept;
}