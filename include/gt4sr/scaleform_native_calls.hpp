#pragma once

#include "gt4sr/scripthookv_api.hpp"

#include <cstdint>
#include <initializer_list>

namespace gt4sr::runtime
{
    // A movie can be unloaded/rebuilt while gameplay continues. Retry the
    // request after the cooldown when there is no handle or the old handle is stale.
    inline bool ShouldRequestScaleformMovie(
        std::int32_t handle,
        bool isLoaded,
        std::uint64_t nowMilliseconds,
        std::uint64_t lastRequestMilliseconds,
        std::uint64_t retryIntervalMilliseconds) noexcept
    {
        if (handle > 0 && isLoaded)
        {
            return false;
        }
        return nowMilliseconds >= lastRequestMilliseconds &&
            nowMilliseconds - lastRequestMilliseconds >= retryIntervalMilliseconds;
    }

    enum class ScaleformParameterType : std::uint8_t
    {
        Boolean,
        Integer,
        Float
    };

    struct ScaleformParameter
    {
        ScaleformParameterType type = ScaleformParameterType::Integer;
        std::uint64_t bits = 0;

        static ScaleformParameter Boolean(bool value) noexcept;
        static ScaleformParameter Integer(std::int32_t value) noexcept;
        static ScaleformParameter Float(float value) noexcept;
    };

    // Hide only the original health/armour artwork. Ability and air clips stay
    // alive so their game-fed Scaleform values can be sampled without mutation.
    bool ApplyOriginalMinimapHealthArmorVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle) noexcept;

    class ScaleformNativeCalls
    {
    public:
        explicit ScaleformNativeCalls(const ScriptHookVApi& api) noexcept
            : api_(api)
        {
        }

        // A successful BEGIN means only that the native accepted the request.
        // It does not prove that the handle is the active game-owned HUD movie.
        bool Call(
            int scaleformHandle,
            const char* methodName,
            std::initializer_list<ScaleformParameter> parameters) const noexcept;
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
