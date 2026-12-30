#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scaleform_runtime_probe.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(instance);

        // Script Hook V registration and graphics callback setup are deferred
        // until the diagnostics worker runs outside the loader lock.

        // Start a one-shot diagnostics worker. It performs no game hooks and
        // does not block the loader lock; all file I/O happens after DllMain.
        HANDLE worker = CreateThread(
            nullptr,
            0,
            &gt4sr::runtime::RuntimeDiagnosticsThread,
            instance,
            0,
            nullptr);

        if (worker != nullptr)
        {
            CloseHandle(worker);
        }
        else
        {
            OutputDebugStringA(
                "[GTa4StyleRadar] Could not start runtime diagnostics worker.\n");
        }
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        gt4sr::runtime::UnregisterScaleformProbe(instance);
    }

    return TRUE;
}
