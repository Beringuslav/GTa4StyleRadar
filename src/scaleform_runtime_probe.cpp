#include "gt4sr/scaleform_runtime_probe.hpp"
#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/radar_meter_color.hpp"
#include "gt4sr/scaleform_native_calls.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
namespace gt4sr::runtime {
namespace {
constexpr std::uint64_t kPause=0xB0034A223497FFCBULL;
constexpr std::uint64_t kRadarHidden=0x157F93B036700462ULL;
constexpr std::uint64_t kMinimapRendering=0xAF754F20EB5CD51AULL;
constexpr std::uint64_t kPauseMenuState=0x272ACD84970869C5ULL;
constexpr std::uint64_t kPlayerId=0x4F8644AF03D0E0D6ULL;
constexpr std::uint64_t kGetPlayerPed=0x43A66C31C68491C0ULL;
constexpr std::uint64_t kHealth=0xEEF059FAD016D209ULL;
constexpr std::uint64_t kMaxHealth=0x15D757606D170C3CULL;
constexpr std::uint64_t kArmor=0x9483AF821605B1D8ULL;
constexpr std::uint64_t kMaxArmor=0x92659B4CE1863CB3ULL;
constexpr std::uint64_t kHudColor=0x7C9C91AB74A0360FULL;
constexpr std::uint64_t kIsPedSwimmingUnderWater=0xC024869A53992F34ULL;
constexpr std::uint64_t kGetPlayerUnderwaterTimeRemaining=0xA1FCF8E6AF40B731ULL;
constexpr std::uint64_t kRequestScaleformMovie=0x11FE353CF9733E6FULL;
constexpr std::uint64_t kHasScaleformMovieLoaded=0xDF6E5987D2B4D140ULL;
constexpr unsigned kMaximumEnableWaitFrames=600;
ScriptHookVApi g_api;
HMODULE g_owner=nullptr,g_scriptHookModule=nullptr;
std::atomic<bool> g_running{false},g_registrationAttempted{false};
std::atomic<bool> g_scriptRegisterCallCompleted{false},g_scriptMainEntered{false};
std::atomic<bool> g_probeEnableDecisionResolved{false},g_probeEnabled{false};
int g_minimapScaleformHandle=0;
ULONGLONG g_lastMinimapScaleformRequest=0;
bool IsGameplayRadarContext() noexcept {
 return g_api.Invoke(kPause,{})==0&&g_api.Invoke(kPauseMenuState,{})==0&&
  g_api.Invoke(kRadarHidden,{})==0&&g_api.Invoke(kMinimapRendering,{})!=0;
}
bool IsMinimapScaleformLoaded(ULONGLONG now) noexcept {
 const bool loaded=g_minimapScaleformHandle>0&&
  g_api.Invoke(kHasScaleformMovieLoaded,{std::uint64_t(g_minimapScaleformHandle)})!=0;
 if(loaded)return true;
 const bool shouldRequest=ShouldRequestScaleformMovie(
  g_minimapScaleformHandle,false,now,g_lastMinimapScaleformRequest,1000);
 // A positive but unloaded handle is stale; clear it so the next request can
 // recover after minimap rebuilds, pause transitions or respawn.
 if(g_minimapScaleformHandle>0)g_minimapScaleformHandle=0;
 if(!shouldRequest)return false;
 static char movieName[]="minimap";
 g_minimapScaleformHandle=std::int32_t(g_api.Invoke(kRequestScaleformMovie,{
  std::uint64_t(reinterpret_cast<std::uintptr_t>(movieName))}));
 g_lastMinimapScaleformRequest=now;
 return g_minimapScaleformHandle>0&&
  g_api.Invoke(kHasScaleformMovieLoaded,{std::uint64_t(g_minimapScaleformHandle)})!=0;
}
bool ReadHudColor(int index,radar::Rgba8& color) noexcept {
 int r=0,g=0,b=0,a=0;
 g_api.Invoke(kHudColor,{std::uint64_t(index),
  std::uint64_t(reinterpret_cast<std::uintptr_t>(&r)),
  std::uint64_t(reinterpret_cast<std::uintptr_t>(&g)),
  std::uint64_t(reinterpret_cast<std::uintptr_t>(&b)),
  std::uint64_t(reinterpret_cast<std::uintptr_t>(&a))});
 if(r<0||r>255||g<0||g>255||b<0||b>255||a<=0||a>255)return false;
 color={std::uint8_t(r),std::uint8_t(g),std::uint8_t(b),std::uint8_t(a)};
 return true;
}
void RunRadarStateSampler() {
 radar::Rgba8 green{},blue{},lightBlue{},yellow{},red{};
 bool paletteReady=false;
 const radar::Rgba8 separator{0,0,0,255};
 double h=0.0,a=0.0,third=0.0,diveBaselineSeconds=0.0;
 radar::Rgba8 healthColor{},thirdColor{};
 ULONGLONG lastMeterSample=0,lastPaletteSample=0;
 bool logged=false,callbackInvocationLogged=false,visibilityLogged=false;
 bool underwaterContext=false,lastUnderwaterContext=false;
 while(g_running.load(std::memory_order_acquire)) {
  if(!callbackInvocationLogged&&WasRadarOverlayCallbackInvoked()) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] present_callback_invoked=1\r\n");
   callbackInvocationLogged=true;
  }
  const ULONGLONG now=GetTickCount64();
  if(now-lastPaletteSample>=250) {
   paletteReady=ReadHudColor(18,green)&&ReadHudColor(9,blue)&&
    ReadHudColor(10,lightBlue)&&ReadHudColor(12,yellow)&&
    ReadHudColor(6,red);
   lastPaletteSample=now;
  }
  const bool gameplayContext=IsGameplayRadarContext();
  const bool visible=paletteReady&&gameplayContext;
  if(visible&&now-lastMeterSample>=50) {
   const auto player=g_api.Invoke(kPlayerId,{});
   const auto ped=g_api.Invoke(kGetPlayerPed,{player});
   underwaterContext=false;
   if(ped!=0) {
    const double health=double(std::int32_t(g_api.Invoke(kHealth,{ped})));
    const double maxHealth=double(std::int32_t(g_api.Invoke(kMaxHealth,{ped})));
    const double armor=double(std::int32_t(g_api.Invoke(kArmor,{ped})));
    const double maxArmor=double(std::int32_t(g_api.Invoke(kMaxArmor,{player})));
    if(std::isfinite(health)&&std::isfinite(maxHealth)&&std::isfinite(armor)&&
       std::isfinite(maxArmor)&&maxHealth>100.0) {
     h=std::clamp((health-100.0)/(maxHealth-100.0),0.0,1.0);
     a=maxArmor>0.0?std::clamp(armor/maxArmor,0.0,1.0):0.0;
     healthColor=radar::SelectHealthMeterColor(h,green,red);
    }

    underwaterContext=g_api.Invoke(kIsPedSwimmingUnderWater,{ped})!=0;
    const bool underwater=underwaterContext;
    if(underwater) {
     const double remaining=double(g_api.InvokeFloat(
      kGetPlayerUnderwaterTimeRemaining,{player}));
     if(std::isfinite(remaining)&&remaining>=0.0) {
      if(diveBaselineSeconds<=0.0||remaining>diveBaselineSeconds+0.05)
       diveBaselineSeconds=remaining;
      third=diveBaselineSeconds>0.0
       ?std::clamp(remaining/diveBaselineSeconds,0.0,1.0):0.0;
     } else third=0.0;
     thirdColor=radar::SelectAirMeterColor(third,lightBlue,red);
    } else {
     diveBaselineSeconds=0.0;
     third=0.0; // No fabricated land value: the verified native path has no continuous getter.
     thirdColor=yellow;
    }
    lastMeterSample=now;
   }
  }
  // Reassert the movie's own selective visibility controls every gameplay
  // frame. The original controller can restore these clips during its normal
  // update path, so a 750 ms timer leaves visible windows between requests.
  if(gameplayContext&&IsMinimapScaleformLoaded(now)) {
   const bool hideAir=underwaterContext||lastUnderwaterContext;
   const bool queued=ApplyOriginalMinimapMeterVisibilityOverride(
    g_api,g_minimapScaleformHandle,hideAir);
   lastUnderwaterContext=underwaterContext;
   if(queued&&!visibilityLogged) {
    AppendRuntimeLog(g_owner,"[GTa4StyleRadar] original_minimap_meters=visibility_override_queued methods=SET_HEALTH_ARMOUR_BAR_VISIBLE(false),HIDE_AIR_BAR(underwater_or_just_surfaced),SET_ABILITY_BAR_VISIBLE(false) reapply=each_gameplay_frame active_movie_visual_effect=unverified\\r\\n");
    visibilityLogged=true;
   }
  }
  PublishRadarOverlayState(visible,h,a,third,healthColor,blue,thirdColor,separator);
  if(visible&&!logged) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] gameplay_ring_overlay=directional_three_segment_visual_test_candidate segment_layout=health_right_armor_bottom_ability_left health_fill=top_to_bottom armor_fill=right_to_left ability_and_oxygen_fill=top_to_bottom color_source=GET_HUD_COLOUR health_source=GET_ENTITY_HEALTH armor_source=GET_PED_ARMOUR special_ability_source=temporary_68_percent_preview underwater_air_source=IS_PED_SWIMMING_UNDER_WATER+GET_PLAYER_UNDERWATER_TIME_REMAINING_relative_dive_baseline original_meter_visibility=scaleform_clip_override_requested pause_gate=IS_PAUSE_MENU_ACTIVE+GET_PAUSE_MENU_STATE+fresh_script_snapshot\r\n");
   logged=true;
  }
  g_api.Wait(0);
 }
}
void ScriptMain() {
 if(!g_running.load(std::memory_order_acquire))return;
 if(!g_scriptMainEntered.exchange(true,std::memory_order_acq_rel))
  AppendRuntimeLog(g_owner,"[GTa4StyleRadar] scripthookv_script_main=entered\r\n");
 bool resolved=false;
 for(unsigned i=0;i<kMaximumEnableWaitFrames&&g_running.load(std::memory_order_acquire);++i) {
  resolved=g_probeEnableDecisionResolved.load(std::memory_order_acquire);
  if(resolved)break;
  g_api.Wait(0);
 }
 if(!g_running.load(std::memory_order_acquire))return;
 if(!resolved||!g_probeEnabled.load(std::memory_order_acquire)) {
  AppendRuntimeLog(g_owner,"[GTa4StyleRadar] gameplay_ring_overlay=disabled_runtime_not_enabled\r\n");
  return;
 }
 RunRadarStateSampler();
}
}
bool RegisterScaleformProbe(HMODULE owner) noexcept {
 if(!owner)return false;
 if(g_registrationAttempted.load(std::memory_order_acquire))
  return g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
 HMODULE module=GetModuleHandleW(L"ScriptHookV.dll");
 if(!module)return false;
 bool expected=false;
 if(!g_registrationAttempted.compare_exchange_strong(expected,true,std::memory_order_acq_rel))
  return g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
 g_owner=owner;g_scriptHookModule=module;
 if(!g_api.Resolve(module)) {
  g_registrationAttempted.store(false,std::memory_order_release);
  g_owner=nullptr;g_scriptHookModule=nullptr;g_minimapScaleformHandle=0;g_lastMinimapScaleformRequest=0;g_api={};return false;
 }
 if(g_api.HasPresentCallbackApi())RegisterRadarOverlayCallback(g_api);
 g_running.store(true,std::memory_order_release);
 g_api.Register(owner,&ScriptMain);
 g_scriptRegisterCallCompleted.store(true,std::memory_order_release);
 return true;
}
void UnregisterScaleformProbe(HMODULE owner) noexcept {
 if(!owner||owner!=g_owner)return;
 g_running.store(false,std::memory_order_release);
 UnregisterRadarOverlayCallback(g_api);
 if(g_scriptRegisterCallCompleted.exchange(false,std::memory_order_acq_rel)&&
    g_scriptHookModule&&GetModuleHandleW(L"ScriptHookV.dll")==g_scriptHookModule)
  g_api.Unregister(owner);
 g_scriptMainEntered.store(false,std::memory_order_release);
 g_registrationAttempted.store(false,std::memory_order_release);
 g_owner=nullptr;g_scriptHookModule=nullptr;g_api={};
}
void SetScaleformProbeEnabled(bool enabled) noexcept {
 g_probeEnabled.store(enabled,std::memory_order_release);
 g_probeEnableDecisionResolved.store(true,std::memory_order_release);
}
ScaleformProbeStatus GetScaleformProbeStatus() noexcept {
 ScaleformProbeStatus s{};
 s.scriptHookModuleFound=g_scriptHookModule!=nullptr;
 s.requiredExportsResolved=g_api.IsComplete();
 s.resolvedExportMask=g_api.ResolvedExportMask();
 s.scriptRegisterCallCompleted=g_scriptRegisterCallCompleted.load(std::memory_order_acquire);
 s.scriptMainEntered=g_scriptMainEntered.load(std::memory_order_acquire);
 s.presentCallbackRegistrationRequested=IsRadarOverlayCallbackRegistrationRequested();
 s.presentCallbackInvoked=WasRadarOverlayCallbackInvoked();
 s.probeEnableDecisionResolved=g_probeEnableDecisionResolved.load(std::memory_order_acquire);
 s.probeEnabled=g_probeEnabled.load(std::memory_order_acquire);
 return s;
}
}