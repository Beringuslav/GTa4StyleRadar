#include <Windows.h>
#include <cstdint>

namespace
{
    UINT64 g_nativeResult = 0xC0FFEEULL;
}

extern "C"
{
    void FixtureScriptWait(DWORD) {}
    void FixtureScriptRegister(HMODULE, void (*)()) {}
    void FixtureScriptUnregister(HMODULE) {}
    void FixtureNativeInit(UINT64) {}
    void FixtureNativePush64(UINT64) {}
    PUINT64 FixtureNativeCall() { return &g_nativeResult; }
}
