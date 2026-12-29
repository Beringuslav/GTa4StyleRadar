#include <Windows.h>

// Bootstrap only. Do not initialize game hooks, call game natives, perform
// file I/O, or start worker threads from DllMain. Runtime initialization will
// be added after a verified GTA V Legacy integration point is selected.

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(module);
    }

    return TRUE;
}
