#include "gt4sr/scripthookv_api.hpp"

#include <cstring>

namespace gt4sr::runtime
{
    namespace
    {
        template <typename Function>
        Function ResolveFunction(HMODULE module, const char* name) noexcept
        {
            if (module == nullptr || name == nullptr)
            {
                return nullptr;
            }

            const FARPROC address = GetProcAddress(module, name);
            if (address == nullptr)
            {
                return nullptr;
            }

            static_assert(sizeof(Function) == sizeof(FARPROC));
            Function function = nullptr;
            std::memcpy(&function, &address, sizeof(function));
            return function;
        }
    }

    bool ScriptHookVApi::Resolve(HMODULE module) noexcept
    {
        *this = {};

        if (module == nullptr)
        {
            return false;
        }

        scriptWait = ResolveFunction<ScriptWaitFn>(module, "?scriptWait@@YAXK@Z");
        scriptRegister = ResolveFunction<ScriptRegisterFn>(module, "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z");
        scriptUnregister = ResolveFunction<ScriptUnregisterFn>(module, "?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z");
        nativeInit = ResolveFunction<NativeInitFn>(module, "?nativeInit@@YAX_K@Z");
        nativePush64 = ResolveFunction<NativePush64Fn>(module, "?nativePush64@@YAX_K@Z");
        nativeCall = ResolveFunction<NativeCallFn>(module, "?nativeCall@@YAPEA_KXZ");
        presentCallbackRegister = ResolveFunction<PresentCallbackRegistrationFn>(
            module, "?presentCallbackRegister@@YAXP6AXPEAX@Z@Z");
        presentCallbackUnregister = ResolveFunction<PresentCallbackRegistrationFn>(
            module, "?presentCallbackUnregister@@YAXP6AXPEAX@Z@Z");

        return IsComplete();
    }

    bool ScriptHookVApi::IsComplete() const noexcept
    {
        return scriptWait != nullptr &&
            scriptRegister != nullptr &&
            scriptUnregister != nullptr &&
            nativeInit != nullptr &&
            nativePush64 != nullptr &&
            nativeCall != nullptr;
    }

    std::uint32_t ScriptHookVApi::ResolvedExportMask() const noexcept
    {
        return (scriptWait != nullptr ? 1u : 0u) |
            (scriptRegister != nullptr ? 2u : 0u) |
            (scriptUnregister != nullptr ? 4u : 0u) |
            (nativeInit != nullptr ? 8u : 0u) |
            (nativePush64 != nullptr ? 16u : 0u) |
            (nativeCall != nullptr ? 32u : 0u);
    }

    bool ScriptHookVApi::HasPresentCallbackApi() const noexcept
    {
        return presentCallbackRegister != nullptr && presentCallbackUnregister != nullptr;
    }

    void ScriptHookVApi::RegisterPresentCallback(PresentCallback callback) const noexcept
    {
        if (presentCallbackRegister != nullptr && callback != nullptr)
        {
            presentCallbackRegister(callback);
        }
    }

    void ScriptHookVApi::UnregisterPresentCallback(PresentCallback callback) const noexcept
    {
        if (presentCallbackUnregister != nullptr && callback != nullptr)
        {
            presentCallbackUnregister(callback);
        }
    }

    void ScriptHookVApi::Register(HMODULE owner, ScriptMain main) const noexcept
    {
        if (scriptRegister != nullptr && owner != nullptr && main != nullptr)
        {
            scriptRegister(owner, main);
        }
    }

    void ScriptHookVApi::Unregister(HMODULE owner) const noexcept
    {
        if (scriptUnregister != nullptr && owner != nullptr)
        {
            scriptUnregister(owner);
        }
    }

    void ScriptHookVApi::Wait(DWORD milliseconds) const noexcept
    {
        if (scriptWait != nullptr)
        {
            scriptWait(milliseconds);
        }
    }

    std::uint64_t ScriptHookVApi::Invoke(
        std::uint64_t hash,
        std::initializer_list<std::uint64_t> arguments) const noexcept
    {
        if (nativeInit == nullptr || nativePush64 == nullptr || nativeCall == nullptr)
        {
            return 0;
        }

        nativeInit(hash);
        for (const std::uint64_t argument : arguments)
        {
            nativePush64(argument);
        }

        PUINT64 result = nativeCall();
        return result != nullptr ? result[0] : 0;
    }
    float ScriptHookVApi::InvokeFloat(
        std::uint64_t hash,
        std::initializer_list<std::uint64_t> arguments) const noexcept
    {
        const std::uint32_t bits =
            static_cast<std::uint32_t>(Invoke(hash, arguments));
        float value = 0.0f;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    ScriptHookVApi::Vector3 ScriptHookVApi::InvokeVector3(
        std::uint64_t hash,
        std::initializer_list<std::uint64_t> arguments) const noexcept
    {
        Vector3 value{};
        if (nativeInit == nullptr || nativePush64 == nullptr || nativeCall == nullptr)
        {
            return value;
        }

        nativeInit(hash);
        for (const std::uint64_t argument : arguments)
        {
            nativePush64(argument);
        }

        const PUINT64 result = nativeCall();
        if (result == nullptr)
        {
            return value;
        }

        const std::uint32_t xBits = static_cast<std::uint32_t>(result[0]);
        const std::uint32_t yBits = static_cast<std::uint32_t>(result[1]);
        const std::uint32_t zBits = static_cast<std::uint32_t>(result[2]);
        std::memcpy(&value.x, &xBits, sizeof(value.x));
        std::memcpy(&value.y, &yBits, sizeof(value.y));
        std::memcpy(&value.z, &zBits, sizeof(value.z));
        return value;
    }

}
