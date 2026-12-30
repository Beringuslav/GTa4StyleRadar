#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>

namespace gt4sr::runtime
{
    struct ScaleformProbeStatus
    {
        bool scriptHookModuleFound = false;
        bool requiredExportsResolved = false;
        std::uint32_t resolvedExportMask = 0;
        // Script Hook V's scriptRegister returns void; this confirms only that
        // the registration call returned, not that the callback has executed.
        bool scriptRegisterCallCompleted = false;
        bool scriptMainEntered = false;\n        bool presentCallbackRegistered = false;
        bool probeEnableDecisionResolved = false;
        bool probeEnabled = false;
        bool movieRequestCompleted = false;
        int movieHandle = 0;
        bool movieLoaded = false;
        bool loadTimedOut = false;
    };

    // Registers a Script Hook V script thread. It waits for the runtime's
    // runtime probe-enable decision, then requests the original "minimap" Scaleform.
    // By default it does not call movie methods, draw a movie, or change HUD visibility.
    // The opt-in INI visibility probe briefly calls original hide/restore methods.
    bool RegisterScaleformProbe(HMODULE owner, bool fromDllAttach = false) noexcept;
    void UnregisterScaleformProbe(HMODULE owner) noexcept;
    void SetScaleformProbeEnabled(bool enabled) noexcept;
    ScaleformProbeStatus GetScaleformProbeStatus() noexcept;
}
