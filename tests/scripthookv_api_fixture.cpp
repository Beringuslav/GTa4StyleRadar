#include <Windows.h>
#include <cstdint>

namespace
{
    UINT64 g_nativeResult = 0xC0FFEEULL;
}

// Keep C++ linkage: MSVC emits the same decorated export names used by
// the x64 Script Hook V SDK, allowing the production resolver to be tested
// against real GetProcAddress lookups rather than .def aliases.
__declspec(dllexport) void scriptWait(DWORD) {}
__declspec(dllexport) void scriptRegister(HMODULE, void (*)()) {}
__declspec(dllexport) void scriptUnregister(HMODULE) {}
__declspec(dllexport) void nativeInit(UINT64) {}
__declspec(dllexport) void nativePush64(UINT64) {}
__declspec(dllexport) PUINT64 nativeCall() { return &g_nativeResult; }

__declspec(dllexport) void presentCallbackRegister(void (*)(void*)) {}
__declspec(dllexport) void presentCallbackUnregister(void (*)(void*)) {}
