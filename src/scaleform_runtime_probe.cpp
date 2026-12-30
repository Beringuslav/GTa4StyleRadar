#include "gt4sr/scaleform_runtime_probe.hpp"

#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/scaleform_native_calls.hpp"

#include <atomic>
#include <cstdint>
#include <sstream>
#include <string>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::uint64_t kRequestScaleformMovie = 0x11FE353CF9733E6FULL;
        constexpr std::uint64_t kHasScaleformMovieLoaded = 0x85F01B8D5B90570EULL;
        constexpr std::uint64_t kIsPauseMenuActive = 0xB0034A223497FFCBULL;
        constexpr std::uint64_t kIsRadarHidden = 0x157F93B036700462ULL;
        constexpr std::uint64_t kIsMinimapRendering = 0xAF754F20EB5CD51AULL;
        constexpr char kMinimapMovieName[] = "minimap";
        constexpr unsigned kMaximumProbeEnableWaitFrames = 600;
        constexpr unsigned kMaximumLoadWaitFrames = 600;

        ScriptHookVApi g_api;
        HMODULE g_owner = nullptr;
        HMODULE g_scriptHookModule = nullptr;
        std::atomic<bool> g_running{ false };
        std::atomic<bool> g_registrationAttempted{ false };
        std::atomic<bool> g_scriptRegisterCallCompleted{ false };
        std::atomic<bool> g_scriptMainEntered{ false };
        std::atomic<bool> g_probeEnableDecisionResolved{ false };
        std::atomic<bool> g_probeEnabled{ false };
        std::atomic<bool> g_movieRequestCompleted{ false };
        std::atomic<int> g_movieHandle{ 0 };
        std::atomic<bool> g_movieLoaded{ false };
        std::atomic<bool> g_loadTimedOut{ false };

        std::wstring GetProbeConfigPath(HMODULE module)
        {
            wchar_t pathBuffer[32768]{};
            constexpr DWORD bufferLength = static_cast<DWORD>(
                sizeof(pathBuffer) / sizeof(pathBuffer[0]));
            const DWORD length = GetModuleFileNameW(module, pathBuffer, bufferLength);
            if (length == 0 || length >= bufferLength)
            {
                return {};
            }

            std::wstring path(pathBuffer, length);
            const std::size_t separator = path.find_last_of(L"\\/");
            if (separator == std::wstring::npos)
            {
                return {};
            }

            path.resize(separator + 1);
            path += L"GTa4StyleRadar.ini";
            return path;
        }

        bool IsVisibilityProbeEnabled(HMODULE module)
        {
            const std::wstring path = GetProbeConfigPath(module);
            if (path.empty())
            {
                return false;
            }

            return GetPrivateProfileIntW(
                L"ScaleformProbe", L"EnableVisibilityTest", 0, path.c_str()) != 0;
        }

        bool IsGameplayRadarContext()
        {
            const bool pauseMenuActive = g_api.Invoke(kIsPauseMenuActive, {}) != 0;
            const bool radarHidden = g_api.Invoke(kIsRadarHidden, {}) != 0;
            const bool minimapRendering = g_api.Invoke(kIsMinimapRendering, {}) != 0;
            return !pauseMenuActive && !radarHidden && minimapRendering;
        }

        void RunVisibilityProbe(int handle)
        {
            if (!IsVisibilityProbeEnabled(g_owner))
            {
                AppendRuntimeLog(g_owner,
                    "[GTa4StyleRadar] scaleform_visibility_probe=disabled_by_default; hud_unchanged=1\r\n");
                return;
            }

            bool gameplayContextReady = false;
            for (unsigned frame = 0;
                 frame < kMaximumLoadWaitFrames &&
                 g_running.load(std::memory_order_acquire);
                 ++frame)
            {
                if (IsGameplayRadarContext())
                {
                    gameplayContextReady = true;
                    break;
                }
                g_api.Wait(0);
            }

            if (!gameplayContextReady)
            {
                AppendRuntimeLog(g_owner,
                    "[GTa4StyleRadar] scaleform_visibility_probe=skipped_no_gameplay_radar_context; hud_unchanged=1\r\n");
                return;
            }

            const ScaleformNativeCalls calls(g_api);
            const bool hideAccepted = calls.CallNoArgs(handle, "HIDE_HEALTH_ARMOUR");
            if (!hideAccepted)
            {
                AppendRuntimeLog(g_owner,
                    "[GTa4StyleRadar] scaleform_visibility_probe=method_rejected hide=HIDE_HEALTH_ARMOUR; hud_unchanged=1\r\n");
                return;
            }

            bool interrupted = false;
            for (unsigned frame = 0; frame < 60; ++frame)
            {
                g_api.Wait(0);
                if (!g_running.load(std::memory_order_acquire) ||
                    !IsGameplayRadarContext())
                {
                    interrupted = true;
                    break;
                }
            }

            // Restore the original clip even if the gameplay context changed
            // during the brief diagnostic window.
            bool showAccepted = calls.CallNoArgs(handle, "SHOW_HEALTH_ARMOUR");
            bool fallbackAccepted = false;
            if (!showAccepted)
            {
                fallbackAccepted = calls.CallBool(
                    handle, "SET_HEALTH_ARMOUR_BAR_VISIBLE", true);
            }

            std::ostringstream log;
            log << "[GTa4StyleRadar] scaleform_visibility_probe=completed"
                << " hide_begin_accepted=1"
                << " show_begin_accepted=" << (showAccepted ? 1 : 0)
                << " fallback_show_begin_accepted=" << (fallbackAccepted ? 1 : 0)
                << " interrupted=" << (interrupted ? 1 : 0)
                << " meter_value_methods_called=0\r\n";
            AppendRuntimeLog(g_owner, log.str());
        }

        void ScriptMain()
        {
            if (!g_running.load(std::memory_order_acquire))
            {
                return;
            }

            if (!g_scriptMainEntered.exchange(true, std::memory_order_acq_rel))
            {
                AppendRuntimeLog(
                    g_owner,
                    "[GTa4StyleRadar] scripthookv_script_main=entered\r\n");
            }

            bool probeEnableDecisionResolved = false;
            for (unsigned frame = 0;
                 frame < kMaximumProbeEnableWaitFrames &&
                 g_running.load(std::memory_order_acquire);
                 ++frame)
            {
                probeEnableDecisionResolved = g_probeEnableDecisionResolved.load(std::memory_order_acquire);
                if (probeEnableDecisionResolved)
                {
                    break;
                }
                g_api.Wait(0);
            }

            if (!g_running.load(std::memory_order_acquire))
            {
                return;
            }

            if (!probeEnableDecisionResolved ||
                !g_probeEnabled.load(std::memory_order_acquire))
            {
                AppendRuntimeLog(
                    g_owner,
                    "[GTa4StyleRadar] minimap_scaleform_probe=runtime_probe_not_enabled; hud_unchanged=1\r\n");
                return;
            }

            const std::uint64_t rawHandle = g_api.Invoke(
                kRequestScaleformMovie,
                { static_cast<std::uint64_t>(
                    reinterpret_cast<std::uintptr_t>(kMinimapMovieName)) });

            const int handle = static_cast<int>(rawHandle & 0xFFFFFFFFULL);
            g_movieHandle.store(handle, std::memory_order_release);
            g_movieRequestCompleted.store(true, std::memory_order_release);

            if (handle <= 0)
            {
                AppendRuntimeLog(
                    g_owner,
                    "[GTa4StyleRadar] minimap_scaleform_request=failed; hud_unchanged=1\r\n");
                return;
            }

            bool loaded = false;
            for (unsigned frame = 0;
                 frame < kMaximumLoadWaitFrames &&
                 g_running.load(std::memory_order_acquire);
                 ++frame)
            {
                loaded = g_api.Invoke(
                    kHasScaleformMovieLoaded,
                    { static_cast<std::uint64_t>(handle) }) != 0;

                if (loaded)
                {
                    break;
                }

                g_api.Wait(0);
            }

            g_movieLoaded.store(loaded, std::memory_order_release);
            g_loadTimedOut.store(!loaded, std::memory_order_release);

            std::ostringstream log;
            log << "[GTa4StyleRadar] minimap_scaleform_handle=" << handle
                << " loaded=" << (loaded ? 1 : 0)
                << " active_movie_identity=unverified"
                << " meter_methods_called_before_optional_probe=0 hud_unchanged_before_optional_probe=1\r\n";
            AppendRuntimeLog(g_owner, log.str());

            if (loaded)
            {
                RunVisibilityProbe(handle);
            }

            // Keep the registered script thread available for a later, separately
            // validated Scaleform method adapter. No native calls occur while idle.
            while (g_running.load(std::memory_order_acquire))
            {
                g_api.Wait(1000);
            }
        }
    }

    bool RegisterScaleformProbe(HMODULE owner) noexcept
    {
        if (owner == nullptr)
        {
            return false;
        }

        if (g_registrationAttempted.load(std::memory_order_acquire))
        {
            return g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
        }

        HMODULE scriptHookModule = GetModuleHandleW(L"ScriptHookV.dll");
        if (scriptHookModule == nullptr)
        {
            return false;
        }

        bool expected = false;
        if (!g_registrationAttempted.compare_exchange_strong(
            expected, true, std::memory_order_acq_rel, std::memory_order_acquire))
        {
            return g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
        }

        g_owner = owner;
        g_scriptHookModule = scriptHookModule;

        if (!g_api.Resolve(g_scriptHookModule))
        {
            return false;
        }

        g_running.store(true, std::memory_order_release);
        g_api.Register(owner, &ScriptMain);
        // scriptRegister returns void. This records that the SDK call returned;
        // ScriptMain separately logs when Script Hook V actually invokes it.
        g_scriptRegisterCallCompleted.store(true, std::memory_order_release);
        return true;
    }

    void UnregisterScaleformProbe(HMODULE owner) noexcept
    {
        if (owner == nullptr || owner != g_owner)
        {
            return;
        }

        g_running.store(false, std::memory_order_release);

        if (g_scriptRegisterCallCompleted.exchange(false, std::memory_order_acq_rel) &&
            g_scriptHookModule != nullptr &&
            GetModuleHandleW(L"ScriptHookV.dll") == g_scriptHookModule)
        {
            g_api.Unregister(owner);
        }

        g_scriptMainEntered.store(false, std::memory_order_release);
        g_registrationAttempted.store(false, std::memory_order_release);
        g_owner = nullptr;
        g_scriptHookModule = nullptr;
        g_api = {};
    }

    void SetScaleformProbeEnabled(bool enabled) noexcept
    {
        g_probeEnabled.store(enabled, std::memory_order_release);
        g_probeEnableDecisionResolved.store(true, std::memory_order_release);
    }

    ScaleformProbeStatus GetScaleformProbeStatus() noexcept
    {
        ScaleformProbeStatus status{};
        status.scriptHookModuleFound = g_scriptHookModule != nullptr;
        status.requiredExportsResolved = g_api.IsComplete();
        status.resolvedExportMask = g_api.ResolvedExportMask();
        status.scriptRegisterCallCompleted =
            g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
        status.scriptMainEntered =
            g_scriptMainEntered.load(std::memory_order_acquire);
        status.probeEnableDecisionResolved =
            g_probeEnableDecisionResolved.load(std::memory_order_acquire);
        status.probeEnabled =
            g_probeEnabled.load(std::memory_order_acquire);
        status.movieRequestCompleted =
            g_movieRequestCompleted.load(std::memory_order_acquire);
        status.movieHandle = g_movieHandle.load(std::memory_order_acquire);
        status.movieLoaded = g_movieLoaded.load(std::memory_order_acquire);
        status.loadTimedOut = g_loadTimedOut.load(std::memory_order_acquire);
        return status;
    }
}
