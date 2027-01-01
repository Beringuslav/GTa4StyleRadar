#include "gt4sr/scaleform_native_calls.hpp"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
    struct NativeCallRecord
    {
        std::uint64_t hash = 0;
        std::vector<std::uint64_t> arguments;
    };

    int g_failures = 0;
    std::uint64_t g_lastHash = 0;
    std::uint64_t g_beginResult = 1;
    std::uint64_t g_returnHandle = 13;
    std::uint64_t g_returnReady = 1;
    std::uint64_t g_returnBool = 1;
    std::uint64_t g_returnInt = 726;
    std::uint64_t g_namedMovieLoaded = 1;
    std::uint64_t g_movieLoaded = 1;
    std::uint64_t g_requestedMovieHandle = 51;
    int g_namedMovieHandle = 42;
    std::vector<NativeCallRecord> g_calls;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++g_failures;
        }
    }

    void MockNativeInit(UINT64 hash)
    {
        g_lastHash = hash;
        g_calls.push_back({ hash, {} });
    }

    void MockNativePush64(UINT64 value)
    {
        if (!g_calls.empty())
        {
            g_calls.back().arguments.push_back(value);
        }
    }

    PUINT64 MockNativeCall()
    {
        static std::uint64_t result[1];
        switch (g_lastHash)
        {
        case 0x11FE353CF9733E6FULL:
            result[0] = g_requestedMovieHandle;
            break;
        case 0x85F01B8D5B90570EULL:
            result[0] = g_movieLoaded;
            break;
        case 0x9743BCCF7CD6E1F6ULL:
            if (!g_calls.empty() && g_calls.back().arguments.size() == 2)
            {
                auto* outputHandle = reinterpret_cast<int*>(
                    static_cast<std::uintptr_t>(g_calls.back().arguments[0]));
                if (outputHandle != nullptr)
                {
                    *outputHandle = g_namedMovieHandle;
                }
            }
            result[0] = g_namedMovieLoaded;
            break;
        case 0xF6E48914C7A8694EULL:
            result[0] = g_beginResult;
            break;
        case 0xC50AA39A577AF886ULL:
            result[0] = g_returnHandle;
            break;
        case 0x768FF8961BA904D6ULL:
            result[0] = g_returnReady;
            break;
        case 0xD80A80346A45D761ULL:
            result[0] = g_returnBool;
            break;
        case 0x2DE7EFA66B906036ULL:
            result[0] = g_returnInt;
            break;
        default:
            result[0] = 0;
            break;
        }
        return result;
    }

    gt4sr::runtime::ScriptHookVApi MakeApi()
    {
        gt4sr::runtime::ScriptHookVApi api{};
        api.nativeInit = &MockNativeInit;
        api.nativePush64 = &MockNativePush64;
        api.nativeCall = &MockNativeCall;
        return api;
    }

    std::uint32_t FloatBits(float value)
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }
}

int main()
{
    using namespace gt4sr::runtime;

    auto api = MakeApi();
    ScaleformNativeCalls calls(api);
    constexpr int handle = 37;
    constexpr std::uint64_t requestMovieHash = 0x11FE353CF9733E6FULL;
    constexpr std::uint64_t movieLoadedHash = 0x85F01B8D5B90570EULL;
    constexpr std::uint64_t namedMovieLoadedHash = 0x9743BCCF7CD6E1F6ULL;
    const char* minimapMovieName = "minimap";
    int discoveredMovieHandle = 0;
    int requestedMovieHandle = 0;
    g_calls.clear();
    g_requestedMovieHandle = 51;
    Check(calls.TryRequestMovieHandle("minimap", requestedMovieHandle) &&
        requestedMovieHandle == 51,
        "ordinary Scaleform request returns its movie handle");
    Check(g_calls.size() == 1 && g_calls[0].hash == requestMovieHash &&
        g_calls[0].arguments.size() == 1 &&
        g_calls[0].arguments[0] == static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(minimapMovieName)),
        "movie request forwards the exact name pointer");
    g_calls.clear();
    requestedMovieHandle = 99;
    g_requestedMovieHandle = 0;
    Check(!calls.TryRequestMovieHandle("minimap", requestedMovieHandle) &&
        requestedMovieHandle == 0,
        "movie request rejects a zero handle and clears output");
    g_requestedMovieHandle = 51;
    g_calls.clear();
    Check(!calls.TryRequestMovieHandle(nullptr, requestedMovieHandle) &&
        g_calls.empty(),
        "null movie request is rejected without a native call");
    Check(!calls.TryRequestMovieHandle("", requestedMovieHandle) &&
        g_calls.empty(),
        "empty movie request is rejected without a native call");

    g_calls.clear();
    g_namedMovieLoaded = 1;
    g_namedMovieHandle = 42;
    g_movieLoaded = 1;
    Check(calls.TryGetLoadedMovieHandleByName(minimapMovieName, discoveredMovieHandle),
        "named Scaleform lookup finds an already-loaded movie");
    Check(discoveredMovieHandle == g_namedMovieHandle,
        "named Scaleform lookup returns the native output handle");
    Check(g_calls.size() == 2 && g_calls[0].hash == namedMovieLoadedHash &&
        g_calls[0].arguments.size() == 2 && g_calls[0].arguments[0] != 0 &&
        g_calls[0].arguments[1] == static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(minimapMovieName)) &&
        g_calls[1].hash == movieLoadedHash && g_calls[1].arguments.size() == 1 &&
        g_calls[1].arguments[0] == static_cast<std::uint64_t>(g_namedMovieHandle),
        "named lookup forwards output pointer and name, then validates returned handle");
    g_calls.clear();
    discoveredMovieHandle = 99;
    g_namedMovieLoaded = 0;
    Check(!calls.TryGetLoadedMovieHandleByName(minimapMovieName, discoveredMovieHandle) &&
        discoveredMovieHandle == 0 && g_calls.size() == 1 &&
        g_calls[0].hash == namedMovieLoadedHash,
        "unloaded named movie is rejected and output handle is cleared");
    g_namedMovieLoaded = 1;
    g_namedMovieHandle = 0;
    discoveredMovieHandle = 99;
    g_calls.clear();
    Check(!calls.TryGetLoadedMovieHandleByName(minimapMovieName, discoveredMovieHandle) &&
        discoveredMovieHandle == 0 && g_calls.size() == 1,
        "named lookup rejects a zero output handle");
    g_namedMovieHandle = 42;
    g_movieLoaded = 0;
    discoveredMovieHandle = 99;
    g_calls.clear();
    Check(!calls.TryGetLoadedMovieHandleByName(minimapMovieName, discoveredMovieHandle) &&
        discoveredMovieHandle == 0 && g_calls.size() == 2 &&
        g_calls[1].hash == movieLoadedHash,
        "named lookup rejects a returned handle that fails the handle-loaded check");
    g_movieLoaded = 1;
    g_calls.clear();
    Check(!calls.TryGetLoadedMovieHandleByName(nullptr, discoveredMovieHandle) &&
        g_calls.empty(),
        "null named movie is rejected without a native call");
    Check(!calls.TryGetLoadedMovieHandleByName("", discoveredMovieHandle) &&
        g_calls.empty(),
        "empty named movie is rejected without a native call");
    g_calls.clear();
    Check(calls.IsMovieLoaded(handle),
        "movie loaded-state check invokes the handle-based Scaleform native");
    Check(g_calls.size() == 1 && g_calls[0].hash == movieLoadedHash &&
        g_calls[0].arguments.size() == 1 && g_calls[0].arguments[0] == handle,
        "HAS_SCALEFORM_MOVIE_LOADED uses exact hash and forwards the movie handle");
    g_calls.clear();
    Check(!calls.IsMovieLoaded(0) && g_calls.empty(),
        "invalid movie handle is rejected without a native call");
    constexpr std::uint64_t beginHash = 0xF6E48914C7A8694EULL;
    constexpr std::uint64_t addBoolHash = 0xC58424BA936EB458ULL;
    constexpr std::uint64_t addFloatHash = 0xD69736AAE04DB51AULL;
    constexpr std::uint64_t addIntHash = 0xC3D0841A0CC546A6ULL;
    constexpr std::uint64_t endHash = 0xC6796A8FFA375E53ULL;
    constexpr std::uint64_t endReturnHash = 0xC50AA39A577AF886ULL;
    constexpr std::uint64_t returnReadyHash = 0x768FF8961BA904D6ULL;
    constexpr std::uint64_t returnBoolHash = 0xD80A80346A45D761ULL;
    constexpr std::uint64_t returnIntHash = 0x2DE7EFA66B906036ULL;

    g_calls.clear();
    g_beginResult = 1;
    const char* hideMethod = "HIDE_HEALTH_ARMOUR";
    Check(calls.CallNoArgs(handle, hideMethod),
        "no-argument method is accepted when BEGIN succeeds");
    Check(g_calls.size() == 2, "no-argument call emits begin and end");
    Check(g_calls.size() >= 1 && g_calls[0].hash == beginHash,
        "no-argument call begins the requested Scaleform method");
    Check(g_calls.size() >= 1 && g_calls[0].arguments.size() == 2,
        "begin call pushes handle and method name");
    Check(g_calls.size() >= 1 && g_calls[0].arguments[0] == handle,
        "begin call forwards the Scaleform handle");
    Check(g_calls.size() >= 1 &&
        g_calls[0].arguments[1] == static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(hideMethod)),
        "begin call forwards the method-name pointer");
    Check(g_calls.size() >= 2 && g_calls[1].hash == endHash,
        "no-argument call ends the Scaleform method");

    g_calls.clear();
    const char* abilityMethod = "SET_ABILITY_BAR_VISIBLE";
    Check(calls.CallBool(handle, abilityMethod, false),
        "boolean method is accepted when BEGIN succeeds");
    Check(g_calls.size() == 3, "boolean call emits begin, parameter, and end");
    Check(g_calls.size() >= 2 && g_calls[1].hash == addBoolHash,
        "boolean call pushes the boolean parameter");
    Check(g_calls.size() >= 2 && g_calls[1].arguments.size() == 1 &&
        g_calls[1].arguments[0] == 0,
        "false is encoded as a zero boolean argument");
    Check(g_calls.size() >= 3 && g_calls[2].hash == endHash,
        "boolean call ends the Scaleform method");

    g_calls.clear();
    int methodReturnHandle = 0;
    Check(calls.CallBoolReturning(handle, abilityMethod, false, methodReturnHandle),
        "Boolean Scaleform method can return an asynchronous result handle");
    Check(methodReturnHandle == static_cast<int>(g_returnHandle),
        "return-value handle is preserved from END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE");
    Check(g_calls.size() == 3 && g_calls[2].hash == endReturnHash,
        "returning Boolean call uses END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE");
    Check(g_calls[1].hash == addBoolHash && g_calls[1].arguments[0] == 0,
        "returning Boolean call preserves the false parameter");
    g_returnHandle = 0;
    g_calls.clear();
    int missingAsyncResultHandle = 99;
    Check(calls.CallBoolReturning(
        handle, abilityMethod, false, missingAsyncResultHandle),
        "method dispatch remains accepted when no asynchronous result handle is returned");
    Check(missingAsyncResultHandle == 0 && g_calls.size() == 3 &&
        g_calls[2].hash == endReturnHash,
        "zero asynchronous result handle is reported separately from successful dispatch");
    g_returnHandle = 13;
    g_calls.clear();

    Check(calls.IsReturnValueReady(methodReturnHandle),
        "Scaleform return-value readiness is queried with its handle");
    Check(g_calls.size() == 1 && g_calls[0].hash == returnReadyHash &&
        g_calls[0].arguments[0] == static_cast<std::uint64_t>(methodReturnHandle),
        "return readiness native receives the exact return handle");
    g_calls.clear();
    bool methodReturnValue = false;
    Check(calls.GetReturnValueBool(methodReturnHandle, methodReturnValue) &&
        methodReturnValue,
        "ready Boolean method result is retrieved separately");
    Check(g_calls.size() == 2 && g_calls[0].hash == returnReadyHash &&
        g_calls[1].hash == returnBoolHash,
        "Boolean result retrieval waits for readiness before reading");
    g_returnBool = 0;
    g_calls.clear();
    methodReturnValue = true;
    Check(calls.GetReturnValueBool(methodReturnHandle, methodReturnValue) &&
        !methodReturnValue,
        "a successful false ActionScript result is distinguished from retrieval failure");
    g_returnBool = 1;
    g_returnReady = 0;
    g_calls.clear();
    methodReturnValue = true;
    Check(!calls.GetReturnValueBool(methodReturnHandle, methodReturnValue) &&
        !methodReturnValue,
        "an unready return handle is not read");
    g_returnReady = 1;
    g_calls.clear();

    g_calls.clear();
    const char* meterMethod = "SET_PLAYER_HEALTH";
    Check(calls.Call(handle, meterMethod, {
        ScaleformParameter::Float(72.5f),
        ScaleformParameter::Boolean(true),
        ScaleformParameter::Integer(-100)
    }), "mixed typed parameters are accepted");
    Check(g_calls.size() == 5,
        "mixed call emits begin, three parameters, and end");
    Check(g_calls.size() >= 5 && g_calls[1].hash == addFloatHash &&
        g_calls[1].arguments[0] == FloatBits(72.5f),
        "float parameter preserves its IEEE-754 bits");
    Check(g_calls.size() >= 5 && g_calls[2].hash == addBoolHash &&
        g_calls[2].arguments[0] == 1,
        "boolean parameter is dispatched in order");
    Check(g_calls.size() >= 5 && g_calls[3].hash == addIntHash &&
        g_calls[3].arguments[0] == 0xFFFFFF9CULL,
        "negative integer preserves its 32-bit representation");
    Check(g_calls.size() >= 5 && g_calls[4].hash == endHash,
        "mixed call ends the Scaleform method");

    g_calls.clear();
    g_beginResult = 1;
    const auto methodNameAt = [](std::size_t index, const char* expected)
    {
        return index < g_calls.size() &&
            g_calls[index].arguments.size() == 2 &&
            std::strcmp(reinterpret_cast<const char*>(static_cast<std::uintptr_t>(
                g_calls[index].arguments[1])), expected) == 0;
    };
    Check(ApplyOriginalMinimapHealthArmorVisibilityOverride(api, handle),
        "health/armour visibility can be suppressed without touching third-meter clips");
    Check(g_calls.size() == 3,
        "health/armour suppression emits only one Scaleform method");
    Check(methodNameAt(0, "SET_HEALTH_ARMOUR_BAR_VISIBLE"),
        "health and armour use the direct target-source visibility setter");
    Check(g_calls.size() >= 2 && g_calls[1].hash == addBoolHash &&
        g_calls[1].arguments.size() == 1 && g_calls[1].arguments[0] == 0,
        "health and armour visibility receives false");
    Check(g_calls.size() == 3 && methodNameAt(0, "SET_HEALTH_ARMOUR_BAR_VISIBLE"),
        "no air or ability visibility method is submitted");

    g_calls.clear();
    Check(ApplyOriginalMinimapHealthArmorVisibilityOverride(api, handle),
        "health/armour suppression is independent of land/underwater third-meter state");
    Check(g_calls.size() == 3 && methodNameAt(0, "SET_HEALTH_ARMOUR_BAR_VISIBLE"),
        "land suppression also leaves ability and air clips untouched");

    g_calls.clear();
    g_beginResult = 1;
    Check(ApplyOriginalMinimapUnderwaterVisibilityOverride(api, handle),
        "underwater visibility hides air and then any ability clip restored by air rescaling");
    Check(g_calls.size() == 8,
        "underwater visibility hides air, clears the multiplayer gate, then hides ability");
    Check(methodNameAt(0, "HIDE_AIR_BAR") &&
          methodNameAt(2, "SET_ABILITY_BAR_VISIBILITY_IN_MULTIPLAYER") &&
          methodNameAt(5, "SET_ABILITY_BAR_VISIBLE"),
        "underwater visibility preserves air rescaling before both ability visibility gates");
    Check(g_calls.size() >= 7 && g_calls[6].hash == addBoolHash &&
          g_calls[6].arguments.size() == 1 && g_calls[6].arguments[0] == 0,
        "underwater ability visibility is explicitly set false after clearing the multiplayer gate");

    g_calls.clear();
    int underwaterReturnHandle = 0;
    Check(ApplyOriginalMinimapUnderwaterVisibilityOverride(
        api, handle, &underwaterReturnHandle),
        "underwater handoff can capture the ability visibility method result");
    Check(underwaterReturnHandle == static_cast<int>(g_returnHandle) &&
        g_calls.size() == 8 && g_calls[7].hash == endReturnHash,
        "underwater handoff returns the Boolean ability method's asynchronous handle");

    g_calls.clear();
    Check(ApplyOriginalMinimapLandVisibilityOverride(api, handle),
        "land transition hides air, runs original rescale, then explicitly hides ability");
    Check(g_calls.size() == 8 &&
          methodNameAt(0, "HIDE_AIR_BAR") &&
          methodNameAt(2, "SET_ABILITY_BAR_VISIBILITY_IN_MULTIPLAYER") &&
          methodNameAt(5, "SET_ABILITY_BAR_VISIBLE"),
        "land transition clears multiplayer visibility before hiding the ability clip");

    g_calls.clear();
    int transitionReturnHandle = 0;
    Check(ApplyOriginalMinimapLandVisibilityOverride(
        api, handle, &transitionReturnHandle),
        "land handoff can capture the ability visibility method result");
    Check(transitionReturnHandle == static_cast<int>(g_returnHandle) &&
        g_calls.size() == 8 && g_calls[7].hash == endReturnHash,
        "land handoff returns the Boolean ability method's asynchronous handle");

    g_calls.clear();
    Check(ApplyOriginalMinimapAbilityVisibilityOverride(api, handle),
        "land ability visibility is reasserted independently of the air handoff");
    Check(g_calls.size() == 6 &&
          methodNameAt(0, "SET_ABILITY_BAR_VISIBILITY_IN_MULTIPLAYER") &&
          methodNameAt(3, "SET_ABILITY_BAR_VISIBLE") &&
          g_calls[4].hash == addBoolHash && g_calls[4].arguments[0] == 0,
        "land reassertion clears multiplayer visibility and submits SET_ABILITY_BAR_VISIBLE(false)");

    g_calls.clear();
    g_beginResult = 0;
    Check(!calls.CallBool(handle, abilityMethod, true),
        "method call fails when BEGIN rejects the method");
    Check(g_calls.size() == 1 && g_calls[0].hash == beginHash,
        "failed BEGIN does not push parameters or call END");
    g_calls.clear();
    int rejectedReturnHandle = 99;
    Check(!calls.CallBoolReturning(
        handle, abilityMethod, false, rejectedReturnHandle) &&
        rejectedReturnHandle == 0,
        "rejected BEGIN clears the asynchronous return handle");
    Check(g_calls.size() == 1 && g_calls[0].hash == beginHash,
        "rejected returning call does not push parameters or end the method");

    g_calls.clear();
    Check(!calls.CallNoArgs(0, hideMethod), "zero movie handle is rejected");
    Check(g_calls.empty(), "invalid handle does not invoke a native");
    Check(!calls.IsReturnValueReady(0),
        "zero return handle is rejected without querying readiness");
    Check(g_calls.empty(),
        "invalid return handle does not invoke a native");
    Check(!calls.CallNoArgs(handle, nullptr), "null method name is rejected");
    Check(g_calls.empty(), "null method name does not invoke a native");

    g_calls.clear();
    const ScaleformParameter invalid{
        static_cast<ScaleformParameterType>(0xFF), 0
    };
    Check(!calls.Call(handle, meterMethod, { invalid }),
        "unknown parameter type is rejected");
    Check(g_calls.empty(),
        "invalid parameter list is rejected before BEGIN");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " Scaleform native-call test(s) failed.\n";
        return 1;
    }

    std::cout << "All Scaleform native-call tests passed.\n";
    return 0;
}
