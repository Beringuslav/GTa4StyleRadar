#include "gt4sr/scaleform_runtime_probe.hpp"

#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"\n#include "gt4sr/meter_pixel_sampler.hpp"

#include <atomic>\n#include <algorithm>\n#include <cmath>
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

        bool IsGameplayRadarContext()
        {
            return g_api.Invoke(kIsPauseMenuActive,{})==0 &&
                g_api.Invoke(kIsRadarHidden,{})==0 &&
                g_api.Invoke(kIsMinimapRendering,{})!=0;
        }

        bool ReadHudColor(int index,radar::Rgba8& color)
        {
            int r=0,g=0,b=0,a=0;
            g_api.Invoke(0x7C9C91AB74A0360FULL,{
                std::uint64_t(index),
                std::uint64_t(reinterpret_cast<std::uintptr_t>(&r)),
                std::uint64_t(reinterpret_cast<std::uintptr_t>(&g)),
                std::uint64_t(reinterpret_cast<std::uintptr_t>(&b)),
                std::uint64_t(reinterpret_cast<std::uintptr_t>(&a))});
            if(r<0||r>255||g<0||g>255||b<0||b>255||a<0||a>255)return false;
            color={std::uint8_t(r),std::uint8_t(g),std::uint8_t(b),std::uint8_t(a)};
            return true;
        }

        void RunRadarStateSampler()
        {
            constexpr std::uint64_t playerIdHash=0x4F8644AF03D0E0D6ULL;
            constexpr std::uint64_t playerPedHash=0x43A66C31C68491C0ULL;
            constexpr std::uint64_t healthHash=0xEEF059FAD016D209ULL;
            constexpr std::uint64_t maxHealthHash=0x15D757606D170C3CULL;
            constexpr std::uint64_t armorHash=0x9483AF821605B1D8ULL;
            constexpr std::uint64_t maxArmorHash=0x92659B4CE1863CB3ULL;
            radar::Rgba8 green{},blue{},yellow{},red{},white{};
            const bool paletteReady=ReadHudColor(18,green)&&ReadHudColor(9,blue)&&
                ReadHudColor(12,yellow)&&ReadHudColor(6,red)&&ReadHudColor(0,white);
            bool logged=false;
            while(g_running.load(std::memory_order_acquire))
            {
                bool show=false;double h=0.0,a=0.0;radar::Rgba8 hc=green;
                if(paletteReady&&IsGameplayRadarContext())
                {
                    const auto player=g_api.Invoke(playerIdHash,{});
                    const auto ped=g_api.Invoke(playerPedHash,{player});
                    if(ped!=0)
                    {
                        const double health=double(std::int32_t(g_api.Invoke(healthHash,{ped})));
                        const double maxHealth=double(std::int32_t(g_api.Invoke(maxHealthHash,{ped})));
                        const double armor=double(std::int32_t(g_api.Invoke(armorHash,{ped})));
                        const double maxArmor=double(std::int32_t(g_api.Invoke(maxArmorHash,{player})));
                        if(std::isfinite(health)&&std::isfinite(maxHealth)&&std::isfinite(armor)&&
                           std::isfinite(maxArmor)&&maxHealth>0.0)
                        {
                            h=std::clamp(health/maxHealth,0.0,1.0);
                            a=maxArmor>0.0?std::clamp(armor/maxArmor,0.0,1.0):0.0;
                            hc=health<=25.0?red:green;show=true;
                        }
                    }
                }
                PublishRadarOverlayState(show,h,a,hc,blue,yellow,white);
                if(show&&!logged)
                {
                    AppendRuntimeLog(g_owner,
                        "[GTa4StyleRadar] gameplay_ring_overlay=active health_source=GET_ENTITY_HEALTH armor_source=GET_PED_ARMOUR ability_source=unresolved pause_menu_excluded=1\\r\\n");
                    logged=true;
                }
                g_api.Wait(50);
            }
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

            RunRadarStateSampler();\n
