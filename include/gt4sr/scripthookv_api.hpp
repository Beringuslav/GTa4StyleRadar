#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <cstdint>
#include <initializer_list>

namespace gt4sr::runtime
{
    // Function signatures from the Script Hook V SDK API. Resolve them at runtime
    // so the ASI remains inert when Script Hook V is absent or incompatible.
    struct ScriptHookVApi
    {
        using ScriptMain = void (*)();
        using ScriptWaitFn = void (*)(DWORD);
        using ScriptRegisterFn = void (*)(HMODULE, ScriptMain);
        using ScriptUnregisterFn = void (*)(HMODULE);
        using NativeInitFn = void (*)(UINT64);
        using NativePush64Fn = void (*)(UINT64);
        using NativeCallFn = PUINT64 (*)();

        struct Vector3
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
        };
        using PresentCallback = void (*)(void*);
        using PresentCallbackRegistrationFn = void (*)(PresentCallback);

        ScriptWaitFn scriptWait = nullptr;
        ScriptRegisterFn scriptRegister = nullptr;
        ScriptUnregisterFn scriptUnregister = nullptr;
        NativeInitFn nativeInit = nullptr;
        NativePush64Fn nativePush64 = nullptr;
        NativeCallFn nativeCall = nullptr;
        PresentCallbackRegistrationFn presentCallbackRegister = nullptr;
        PresentCallbackRegistrationFn presentCallbackUnregister = nullptr;

        bool Resolve(HMODULE module) noexcept;
        bool IsComplete() const noexcept;
        std::uint32_t ResolvedExportMask() const noexcept;
        bool HasPresentCallbackApi() const noexcept;
        void RegisterPresentCallback(PresentCallback callback) const noexcept;
        void UnregisterPresentCallback(PresentCallback callback) const noexcept;

        void Register(HMODULE owner, ScriptMain main) const noexcept;
        void Unregister(HMODULE owner) const noexcept;
        void Wait(DWORD milliseconds) const noexcept;

        std::uint64_t Invoke(
            std::uint64_t hash,
            std::initializer_list<std::uint64_t> arguments) const noexcept;
        float InvokeFloat(
            std::uint64_t hash,
            std::initializer_list<std::uint64_t> arguments) const noexcept;
        Vector3 InvokeVector3(
            std::uint64_t hash,
            std::initializer_list<std::uint64_t> arguments) const noexcept;
    };
}
