#include "gt4sr/scaleform_native_calls.hpp"

#include <cstdint>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::uint64_t kBeginScaleformMovieMethod = 0xF6E48914C7A8694EULL;
        constexpr std::uint64_t kScaleformMovieMethodAddParamBool = 0xC58424BA936EB458ULL;
        constexpr std::uint64_t kEndScaleformMovieMethod = 0xC6796A8FFA375E53ULL;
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

    bool ScaleformNativeCalls::CallNoArgs(
        int scaleformHandle,
        const char* methodName) const noexcept
    {
        if (!Begin(scaleformHandle, methodName))
        {
            return false;
        }

        // END_SCALEFORM_MOVIE_METHOD returns void.
        api_.Invoke(kEndScaleformMovieMethod, {});
        return true;
    }

    bool ScaleformNativeCalls::CallBool(
        int scaleformHandle,
        const char* methodName,
        bool value) const noexcept
    {
        if (!Begin(scaleformHandle, methodName))
        {
            return false;
        }

        api_.Invoke(
            kScaleformMovieMethodAddParamBool,
            { static_cast<std::uint64_t>(value ? 1 : 0) });
        api_.Invoke(kEndScaleformMovieMethod, {});
        return true;
    }
}
