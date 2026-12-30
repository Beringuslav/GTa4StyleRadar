#pragma once

#include "gt4sr/scripthookv_api.hpp"

#include <cstdint>
#include <initializer_list>

namespace gt4sr::runtime
{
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

    // Reapply the original minimap's own child-clip visibility controls. This
    // does not replace the movie or disable its meter value-update logic.
    bool ApplyOriginalMinimapMeterVisibilityOverride(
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
