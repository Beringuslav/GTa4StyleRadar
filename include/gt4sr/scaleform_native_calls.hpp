#pragma once

#include "gt4sr/scripthookv_api.hpp"

namespace gt4sr::runtime
{
    class ScaleformNativeCalls
    {
    public:
        explicit ScaleformNativeCalls(const ScriptHookVApi& api) noexcept
            : api_(api)
        {
        }

        // Returns true only when BEGIN_SCALEFORM_MOVIE_METHOD accepts the call.
        // This does not prove that the handle is the active game-owned HUD movie.
        bool CallNoArgs(int scaleformHandle, const char* methodName) const noexcept;
        bool CallBool(
            int scaleformHandle,
            const char* methodName,
            bool value) const noexcept;

    private:
        bool Begin(int scaleformHandle, const char* methodName) const noexcept;

        const ScriptHookVApi& api_;
    };
}
