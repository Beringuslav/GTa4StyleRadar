#include "gt4sr/scaleform_runtime_probe.hpp"

#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"

#include <atomic>
#include <cstdint>
#include <sstream>

namespace gt4sr::runtime
{
    namespace
    {
        constexpr std::uint64_t kRequestScaleformMovie = 0x11FE353CF9733E6FULL;
        constexpr std::uint64_t kHasScaleformMovieLoaded = 0x85F01B8D5B90570EULL;
        constexpr char kMinimapMovieName[] = "minimap";
        constexpr unsigned kMaximumApprovalWaitFrames = 600;
        constexpr unsigned kMaximumLoadWaitFrames = 600;

        ScriptHookVApi g_api;
        HMODULE g_owner = nullptr;
        HMODULE g_scriptHookModule = nullptr;
        std::atomic<bool> g_running{ false };
        std::atomic<bool> g_scriptThreadRegistered{ false };
        std::atomic<bool> g_approvalResolved{ false };
        std::atomic<bool> g_approvedBuild{ false };
        std::atomic<bool> g_movieRequestCompleted{ false };
        std::atomic<int> g_movieHandle{ 0 };
        std::atomic<bool> g_movieLoaded{ false };
        std::atomic<bool> g_loadTimedOut{ false };

        void ScriptMain()
        {
            if (!g_running.load(std::memory_order_acquire))
            {
                return;
            }

            bool approvalResolved = false;
            for (unsigned frame = 0;
                 frame < kMaximumApprovalWaitFrames &&
                 g_running.load(std::memory_order_acquire);
                 ++frame)
            {
                approvalResolved = g_approvalResolved.load(std::memory_order_acquire);
                if (approvalResolved)
                {
                    break;
                }
                g_api.Wait(0);
            }

            if (!g_running.load(std::memory_order_acquire))
            {
                return;
            }

            if (!approvalResolved ||
                !g_approvedBuild.load(std::memory_order_acquire))
            {
                AppendRuntimeLog(
                    g_owner,
                    "[GTa4StyleRadar] minimap_scaleform_probe=disabled_unapproved_build; hud_unchanged=1\r\n");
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
                << " hud_methods_called=0 hud_unchanged=1\r\n";
            AppendRuntimeLog(g_owner, log.str());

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
        g_owner = owner;
        g_scriptHookModule = GetModuleHandleW(L"ScriptHookV.dll");

        if (owner == nullptr || g_scriptHookModule == nullptr)
        {
            return false;
        }

        if (!g_api.Resolve(g_scriptHookModule))
        {
            return false;
        }

        g_running.store(true, std::memory_order_release);
        g_api.Register(owner, &ScriptMain);
        g_scriptThreadRegistered.store(true, std::memory_order_release);
        return true;
    }

    void UnregisterScaleformProbe(HMODULE owner) noexcept
    {
        if (owner == nullptr || owner != g_owner)
        {
            return;
        }

        g_running.store(false, std::memory_order_release);

        if (g_scriptThreadRegistered.exchange(false, std::memory_order_acq_rel) &&
            g_scriptHookModule != nullptr &&
            GetModuleHandleW(L"ScriptHookV.dll") == g_scriptHookModule)
        {
            g_api.Unregister(owner);
        }

        g_owner = nullptr;
        g_scriptHookModule = nullptr;
        g_api = {};
    }

    void SetScaleformProbeApproval(bool approved) noexcept
    {
        g_approvedBuild.store(approved, std::memory_order_release);
        g_approvalResolved.store(true, std::memory_order_release);
    }

    ScaleformProbeStatus GetScaleformProbeStatus() noexcept
    {
        ScaleformProbeStatus status{};
        status.scriptHookModuleFound = g_scriptHookModule != nullptr;
        status.requiredExportsResolved = g_api.IsComplete();
        status.scriptThreadRegistered =
            g_scriptThreadRegistered.load(std::memory_order_acquire);
        status.approvalResolved =
            g_approvalResolved.load(std::memory_order_acquire);
        status.approvedBuild =
            g_approvedBuild.load(std::memory_order_acquire);
        status.movieRequestCompleted =
            g_movieRequestCompleted.load(std::memory_order_acquire);
        status.movieHandle = g_movieHandle.load(std::memory_order_acquire);
        status.movieLoaded = g_movieLoaded.load(std::memory_order_acquire);
        status.loadTimedOut = g_loadTimedOut.load(std::memory_order_acquire);
        return status;
    }
}
