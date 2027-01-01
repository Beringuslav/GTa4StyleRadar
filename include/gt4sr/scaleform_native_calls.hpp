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

    // Preserve the modified MINIMAP.as split visibility semantics:
    // this setter affects health/armour, not the ability group.
    bool ApplyOriginalMinimapHealthArmorVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle) noexcept;

    // Underwater, HIDE_AIR_BAR performs Rockstar's rescale/handoff logic; then
    // clear the multiplayer-visibility gate and hide the ability clip it may
    // have restored. Reapply while submerged.
    bool ApplyOriginalMinimapUnderwaterVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle,
        int* abilityMethodReturnHandle = nullptr) noexcept;

    // On land, run the original air-hide/rescale handoff, clear the separate
    // multiplayer-visibility gate, then hide ability as in the modified
    // MINIMAP.as contextual meter logic.
    bool ApplyOriginalMinimapLandVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle,
        int* abilityMethodReturnHandle = nullptr) noexcept;
    bool ApplyOriginalMinimapAbilityVisibilityOverride(
        const ScriptHookVApi& api, int scaleformHandle) noexcept;

    bool ApplyOriginalMinimapAirBarHide(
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
        // Uses HAS_SCALEFORM_MOVIE_LOADED(handle), not the HUD-component variant.
        bool IsMovieLoaded(int scaleformHandle) const noexcept;
        // Requests the ordinary shared movie handle; the returned handle must
        // still pass HAS_SCALEFORM_MOVIE_LOADED before method dispatch.
        bool TryRequestMovieHandle(
            const char* scaleformName, int& scaleformHandle) const noexcept;
        // Finds an already-loaded named movie and validates its returned handle.
        // The native writes the handle through an int* output argument.
        bool TryGetLoadedMovieHandleByName(
            const char* scaleformName, int& scaleformHandle) const noexcept;
        bool Call(
            int scaleformHandle,
            const char* methodName,
            std::initializer_list<ScaleformParameter> parameters) const noexcept;
        bool CallNoArgs(int scaleformHandle, const char* methodName) const noexcept;
        bool CallNoArgsReturning(
            int scaleformHandle, const char* methodName,
            int& returnValueHandle) const noexcept;
        bool CallBool(
            int scaleformHandle,
            const char* methodName,
            bool value) const noexcept;
        // Queues a Boolean method and attempts to obtain its asynchronous
        // result handle. True means dispatch was accepted; a zero result handle
        // only means that no asynchronous result is available to poll.
        bool CallBoolReturning(
            int scaleformHandle,
            const char* methodName,
            bool value,
            int& returnValueHandle) const noexcept;
        bool IsReturnValueReady(int returnValueHandle) const noexcept;
        bool GetReturnValueBool(
            int returnValueHandle,
            bool& value) const noexcept;
        bool GetReturnValueInt(
            int returnValueHandle,
            int& value) const noexcept;

    private:
        bool Begin(int scaleformHandle, const char* methodName) const noexcept;

        const ScriptHookVApi& api_;
    };
}
