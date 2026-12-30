#include "gt4sr/scripthookv_api.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

namespace
{
    int g_failures = 0;
    std::uint64_t g_lastHash = 0;
    std::vector<std::uint64_t> g_arguments;
    std::uint64_t g_resultValue = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++g_failures;
        }
    }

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
    Check(!api.IsComplete(), "empty API table is incomplete");
    Check(api.ResolvedExportMask() == 0,
        "empty API table reports no resolved exports");

    api.scriptWait = &MockScriptWait;
    api.scriptRegister = &MockScriptRegister;
    api.scriptUnregister = &MockScriptUnregister;
    api.nativeInit = &MockNativeInit;
    api.nativePush64 = &MockNativePush64;
    api.nativeCall = &MockNativeCall;
    Check(api.IsComplete(), "all required API functions make the table complete");
    Check(api.ResolvedExportMask() == 0x3Fu,
        "all six Script Hook V exports are represented in the diagnostic mask");

    constexpr std::uint64_t expectedHash = 0x11FE353CF9733E6FULL;
    constexpr std::uint64_t firstArgument = 0x12345678ULL;
    constexpr std::uint64_t secondArgument = 0xABCDEFULL;
    g_resultValue = 0x87654321ULL;

    const std::uint64_t result = api.Invoke(
        expectedHash, { firstArgument, secondArgument });

    Check(g_lastHash == expectedHash, "native hash is forwarded unchanged");
    Check(g_arguments.size() == 2, "both native arguments are forwarded");
    Check(g_arguments.size() >= 2 && g_arguments[0] == firstArgument,
        "first native argument keeps its position");
    Check(g_arguments.size() >= 2 && g_arguments[1] == secondArgument,
        "second native argument keeps its position");
    Check(result == g_resultValue, "native return value is forwarded");

    ScriptHookVApi incomplete{};
    incomplete.nativeInit = &MockNativeInit;
    const std::size_t argumentsBefore = g_arguments.size();
    Check(incomplete.Invoke(expectedHash, { firstArgument }) == 0,
        "incomplete API table fails closed");
    Check(g_arguments.size() == argumentsBefore,
        "incomplete API table does not begin a native call");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " Script Hook V API test(s) failed.\n";
        return 1;
    }

    std::cout << "All Script Hook V API tests passed.\n";
    return 0;
}
