#include "gt4sr/scaleform_native_calls.hpp"

#include <cstring>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::uint64_t kRequestScaleformMovie = 0x11FE353CF9733E6FULL;
        constexpr std::uint64_t kHasScaleformMovieLoaded = 0x85F01B8D5B90570EULL;
        constexpr std::uint64_t kHasScaleformMovieNamedLoaded = 0x9743BCCF7CD6E1F6ULL;
        constexpr std::uint64_t kBeginScaleformMovieMethod = 0xF6E48914C7A8694EULL;
        constexpr std::uint64_t kScaleformMovieMethodAddParamBool = 0xC58424BA936EB458ULL;
        constexpr std::uint64_t kScaleformMovieMethodAddParamFloat = 0xD69736AAE04DB51AULL;
        constexpr std::uint64_t kScaleformMovieMethodAddParamInt = 0xC3D0841A0CC546A6ULL;
        constexpr std::uint64_t kEndScaleformMovieMethod = 0xC6796A8FFA375E53ULL;
        constexpr std::uint64_t kEndScaleformMovieMethodReturnValue = 0xC50AA39A577AF886ULL;
        constexpr std::uint64_t kIsScaleformMovieMethodReturnValueReady = 0x768FF8961BA904D6ULL;
        constexpr std::uint64_t kGetScaleformMovieMethodReturnValueBool = 0xD80A80346A45D761ULL;
        constexpr std::uint64_t kGetScaleformMovieMethodReturnValueInt = 0x2DE7EFA66B906036ULL;

        bool IsSupported(ScaleformParameterType type) noexcept
        {
            switch (type)
            {
            case ScaleformParameterType::Boolean:
            case ScaleformParameterType::Integer:
            case ScaleformParameterType::Float:
                return true;
            default:
                return false;
            }
        }

        std::uint64_t GetParameterNative(ScaleformParameterType type) noexcept
        {
            switch (type)
            {
            case ScaleformParameterType::Boolean:
                return kScaleformMovieMethodAddParamBool;
            case ScaleformParameterType::Integer:
                return kScaleformMovieMethodAddParamInt;
            case ScaleformParameterType::Float:
                return kScaleformMovieMethodAddParamFloat;
            default:
                return 0;
            }
        }

        bool HideAbilityClip(
            const ScaleformNativeCalls& calls,
            int scaleformHandle,
            int* abilityMethodReturnHandle) noexcept
        {
            // The minimap Scaleform has a separate multiplayer-visibility
            // gate. Clear it as well as the normal ability visibility flag;
            // this is harmless in single-player and prevents the MP gate from
            // restoring the horizontal clip.
            (void)calls.CallBool(
                scaleformHandle, "SET_ABILITY_BAR_VISIBILITY_IN_MULTIPLAYER", false);
            if (abilityMethodReturnHandle != nullptr)
            {
                return calls.CallBoolReturning(
                    scaleformHandle, "SET_ABILITY_BAR_VISIBLE", false,
                    *abilityMethodReturnHandle);
            }
            return calls.CallBool(
                scaleformHandle, "SET_ABILITY_BAR_VISIBLE", false);
        }
    }

    ScaleformParameter ScaleformParameter::Boolean(bool value) noexcept
    {
        return { ScaleformParameterType::Boolean, value ? 1ULL : 0ULL };
    }

    ScaleformParameter ScaleformParameter::Integer(std::int32_t value) noexcept
    {
        return {
            ScaleformParameterType::Integer,
            static_cast<std::uint32_t>(value)
        };
    }

    ScaleformParameter ScaleformParameter::Float(float value) noexcept
    {
        std::uint32_t bits = 0;
        static_assert(sizeof(bits) == sizeof(value));
        std::memcpy(&bits, &value, sizeof(bits));
        return { ScaleformParameterType::Float, bits };
    }

    bool ScaleformNativeCalls::IsMovieLoaded(int scaleformHandle) const noexcept
    {
        if (scaleformHandle <= 0)
        {
            return false;
        }
        return api_.Invoke(kHasScaleformMovieLoaded,
            { static_cast<std::uint64_t>(scaleformHandle) }) != 0;
    }

    bool ScaleformNativeCalls::TryRequestMovieHandle(
        const char* scaleformName, int& scaleformHandle) const noexcept
    {
        scaleformHandle = 0;
        if (scaleformName == nullptr || scaleformName[0] == '\0')
        {
            return false;
        }

        const std::uint64_t namePointer = static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(scaleformName));
        const int requestedHandle = static_cast<int>(api_.Invoke(
            kRequestScaleformMovie, { namePointer }));
        if (requestedHandle <= 0)
        {
            return false;
        }

        scaleformHandle = requestedHandle;
        return true;
    }

    bool ScaleformNativeCalls::TryGetLoadedMovieHandleByName(
        const char* scaleformName, int& scaleformHandle) const noexcept
    {
        scaleformHandle = 0;
        if (scaleformName == nullptr || scaleformName[0] == '\0')
        {
            return false;
        }

        int candidateHandle = 0;
        const std::uint64_t outputPointer = static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(&candidateHandle));
        const std::uint64_t namePointer = static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(scaleformName));
        const bool namedMovieLoaded = api_.Invoke(
            kHasScaleformMovieNamedLoaded,
            { outputPointer, namePointer }) != 0;
        if (!namedMovieLoaded || candidateHandle <= 0 ||
            !IsMovieLoaded(candidateHandle))
        {
            return false;
        }

        scaleformHandle = candidateHandle;
        return true;
    }

    bool ScaleformNativeCalls::Begin(
        int scaleformHandle,
        const char* methodName) const noexcept
    {
        if (scaleformHandle <= 0 || methodName == nullptr || methodName[0] == '\0')
        {
            return false;
        }

        const std::uint64_t methodPointer = static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(methodName));

        return api_.Invoke(
            kBeginScaleformMovieMethod,
            {
                static_cast<std::uint64_t>(scaleformHandle),
                methodPointer
            }) != 0;
    }

    bool ScaleformNativeCalls::Call(
        int scaleformHandle,
        const char* methodName,
        std::initializer_list<ScaleformParameter> parameters) const noexcept
    {
        // Validate the entire argument list before BEGIN so malformed input
        // cannot leave an unfinished Scaleform method on the native stack.
        for (const ScaleformParameter& parameter : parameters)
        {
            if (!IsSupported(parameter.type))
            {
                return false;
            }
        }

        if (!Begin(scaleformHandle, methodName))
        {
            return false;
        }

        for (const ScaleformParameter& parameter : parameters)
        {
            api_.Invoke(GetParameterNative(parameter.type), { parameter.bits });
        }

        // END_SCALEFORM_MOVIE_METHOD returns void.
        api_.Invoke(kEndScaleformMovieMethod, {});
        return true;
    }

    bool ScaleformNativeCalls::CallNoArgs(
        int scaleformHandle,
        const char* methodName) const noexcept
    {
        return Call(scaleformHandle, methodName, {});
    }

    bool ScaleformNativeCalls::CallBool(
        int scaleformHandle,
        const char* methodName,
        bool value) const noexcept
    {
        return Call(
            scaleformHandle,
            methodName,
            { ScaleformParameter::Boolean(value) });
    }
    bool ScaleformNativeCalls::CallNoArgsReturning(
        int scaleformHandle,
        const char* methodName,
        int& returnValueHandle) const noexcept
    {
        returnValueHandle = 0;
        if (!Begin(scaleformHandle, methodName))
        {
            return false;
        }
        returnValueHandle = static_cast<int>(
            api_.Invoke(kEndScaleformMovieMethodReturnValue, {}));
        return true;
    }

    bool ScaleformNativeCalls::CallBoolReturning(
        int scaleformHandle,
        const char* methodName,
        bool value,
        int& returnValueHandle) const noexcept
    {
        returnValueHandle = 0;
        if (!Begin(scaleformHandle, methodName))
        {
            return false;
        }

        api_.Invoke(
            kScaleformMovieMethodAddParamBool,
            { value ? 1ULL : 0ULL });

        returnValueHandle = static_cast<int>(
            api_.Invoke(kEndScaleformMovieMethodReturnValue, {}));
        // A zero result handle does not undo an accepted method dispatch.
        // The caller tracks dispatch acceptance separately from result readiness.
        return true;
    }

    bool ScaleformNativeCalls::IsReturnValueReady(
        int returnValueHandle) const noexcept
    {
        if (returnValueHandle <= 0)
        {
            return false;
        }

        return api_.Invoke(
            kIsScaleformMovieMethodReturnValueReady,
            { static_cast<std::uint64_t>(returnValueHandle) }) != 0;
    }

    bool ScaleformNativeCalls::GetReturnValueBool(
        int returnValueHandle,
        bool& value) const noexcept
    {
        value = false;
        if (!IsReturnValueReady(returnValueHandle))
        {
            return false;
        }

        value = api_.Invoke(
            kGetScaleformMovieMethodReturnValueBool,
            { static_cast<std::uint64_t>(returnValueHandle) }) != 0;
        return true;
    }

    bool ScaleformNativeCalls::GetReturnValueInt(
        int returnValueHandle,
        int& value) const noexcept
    {
        value = 0;
        if (!IsReturnValueReady(returnValueHandle))
        {
            return false;
        }
        value = static_cast<int>(api_.Invoke(
            kGetScaleformMovieMethodReturnValueInt,
            { static_cast<std::uint64_t>(returnValueHandle) }));
        return true;
    }

    bool ApplyOriginalMinimapHealthArmorVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle) noexcept
    {
        ScaleformNativeCalls calls(api);
        return calls.CallBool(
            scaleformHandle, "SET_HEALTH_ARMOUR_BAR_VISIBLE", false);
    }

    bool ApplyOriginalMinimapUnderwaterVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle,
        int* abilityMethodReturnHandle) noexcept
    {
        ScaleformNativeCalls calls(api);
        const bool airHidden = calls.CallNoArgs(scaleformHandle, "HIDE_AIR_BAR");
        const bool abilityHidden = HideAbilityClip(
            calls, scaleformHandle, abilityMethodReturnHandle);
        return airHidden && abilityHidden;
    }

    bool ApplyOriginalMinimapLandVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle,
        int* abilityMethodReturnHandle) noexcept
    {
        ScaleformNativeCalls calls(api);
        const bool airHidden = calls.CallNoArgs(scaleformHandle, "HIDE_AIR_BAR");
        const bool abilityHidden = HideAbilityClip(
            calls, scaleformHandle, abilityMethodReturnHandle);
        return airHidden && abilityHidden;
    }

    bool ApplyOriginalMinimapAbilityVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle) noexcept
    {
        ScaleformNativeCalls calls(api);
        return HideAbilityClip(calls, scaleformHandle, nullptr);
    }

    bool ApplyOriginalMinimapAirBarHide(
        const ScriptHookVApi& api, int scaleformHandle) noexcept
    {
        return ApplyOriginalMinimapLandVisibilityOverride(api, scaleformHandle);
    }

}
