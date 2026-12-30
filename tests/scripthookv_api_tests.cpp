#include "gt4sr/scripthookv_api.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

namespace
{
    std::uint64_t g_lastHash = 0;
    std::vector<std::uint64_t> g_arguments;
    std::uint64_t g_resultValue = 0;

    void MockScriptWait(DWORD) {}
    void MockScriptRegister(HMODULE, gt4sr::runtime::ScriptHookVApi::ScriptMain) {}
    void MockScriptUnregister(HMODULE) {}
    void MockNativeInit(UINT64 hash)
    {
        g_lastHash = hash;
        g_arguments.clear();
    }
    void MockNativePush64(UINT64 value)
    {
        g_arguments.push_back(value);
    }
    PUINT64 MockNativeCall()
    {
        static std::uint64_t result[1];
        result[0] = g_resultValue;
        return result;
    }
}

int main()
{
    using gt4sr::runtime::ScriptHookVApi;

    ScriptHookVApi api{};
    assert(!api.IsComplete());

    api.scriptWait = &MockScriptWait;
    api.scriptRegister = &MockScriptRegister;
    api.scriptUnregister = &MockScriptUnregister;
    api.nativeInit = &MockNativeInit;
    api.nativePush64 = &MockNativePush64;
    api.nativeCall = &MockNativeCall;
    assert(api.IsComplete());

    constexpr std::uint64_t expectedHash = 0x11FE353CF9733E6FULL;
    constexpr std::uint64_t firstArgument = 0x12345678ULL;
    constexpr std::uint64_t secondArgument = 0xABCDEFULL;
    g_resultValue = 0x87654321ULL;

    const std::uint64_t result = api.Invoke(
        expectedHash, { firstArgument, secondArgument });

    assert(g_lastHash == expectedHash);
    assert(g_arguments.size() == 2);
    assert(g_arguments[0] == firstArgument);
    assert(g_arguments[1] == secondArgument);
    assert(result == g_resultValue);

    ScriptHookVApi incomplete{};
    incomplete.nativeInit = &MockNativeInit;
    assert(incomplete.Invoke(expectedHash, { firstArgument }) == 0);
    assert(g_arguments.size() == 2);

    return 0;
}
