#include "gt4sr/scaleform_runtime_probe.hpp"
#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/radar_meter_color.hpp"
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
constexpr unsigned kMaximumEnableWaitFrames=600;
ScriptHookVApi g_api;
HMODULE g_owner=nullptr,g_scriptHookModule=nullptr;
std::atomic<bool> g_running{false},g_registrationAttempted{false};
std::atomic<bool> g_scriptRegisterCallCompleted{false},g_scriptMainEntered{false};
std::atomic<bool> g_probeEnableDecisionResolved{false},g_probeEnabled{false};
bool IsGameplayRadarContext() noexcept {
 return g_api.Invoke(kPause,{})==0&&g_api.Invoke(kPauseMenuState,{})==0&&
  g_api.Invoke(kRadarHidden,{})==0&&g_api.Invoke(kMinimapRendering,{})!=0;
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
 radar::Rgba8 green{},blue{},yellow{},red{};
 const bool paletteReady=ReadHudColor(18,green)&&ReadHudColor(9,blue)&&
  ReadHudColor(12,yellow)&&ReadHudColor(6,red);
 green.a=blue.a=yellow.a=red.a=255;
 const radar::Rgba8 black{0,0,0,255};
 double h=0.0,a=0.0;radar::Rgba8 healthColor=green,thirdColor=yellow;
 ULONGLONG lastMeterSample=0;bool logged=false,callbackInvocationLogged=false;
 while(g_running.load(std::memory_order_acquire)) {
  if(!callbackInvocationLogged&&WasRadarOverlayCallbackInvoked()) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] present_callback_invoked=1\r\n");
   callbackInvocationLogged=true;
  }
  const bool visible=paletteReady&&IsGameplayRadarContext();
  const ULONGLONG now=GetTickCount64();
  if(visible&&now-lastMeterSample>=50) {
   const auto player=g_api.Invoke(kPlayerId,{});
   const auto ped=g_api.Invoke(kGetPlayerPed,{player});
   if(ped!=0) {
    // Keep the third segment empty until the target HUD's original ability/air
    // update path is verified. Remaining breath seconds are not a normalized
    // meter value, and no observed or guessed capacity is used.

    const double health=double(std::int32_t(g_api.Invoke(kHealth,{ped})));
    const double maxHealth=double(std::int32_t(g_api.Invoke(kMaxHealth,{ped})));
    const double armor=double(std::int32_t(g_api.Invoke(kArmor,{ped})));
    const double maxArmor=double(std::int32_t(g_api.Invoke(kMaxArmor,{player})));
    if(std::isfinite(health)&&std::isfinite(maxHealth)&&std::isfinite(armor)&&
       std::isfinite(maxArmor)&&maxHealth>100.0) {
     h=std::clamp((health-100.0)/(maxHealth-100.0),0.0,1.0);
     a=maxArmor>0.0?std::clamp(armor/maxArmor,0.0,1.0):0.0;
     // User-supplied MINIMAP.as switches to HUD_COLOUR_RED at normalized
     // values <= 25. h is the runtime's normalized 0..1 adaptation.
     healthColor=radar::SelectHealthMeterColor(h,green,red);
    }
    lastMeterSample=now;
   }
  }
  PublishRadarOverlayState(visible,h,a,0.0,healthColor,blue,thirdColor,black);
  if(visible&&!logged) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] gameplay_ring_overlay=radial_three_segment_visual_test_candidate segment_layout=health_left_armor_bottom_ability_right fill_mode=radial wave_profile=48_columns_two_sine_components armor_wave_direction=left_to_right disc_radius_scale=1.25 health_source=GET_ENTITY_HEALTH armor_source=GET_PED_ARMOUR special_ability_source=unresolved underwater_air_source=unresolved low_health_warning_color=HUD_COLOUR_RED_at_normalized_25 original_meters_unchanged=1 pause_gate=IS_PAUSE_MENU_ACTIVE+GET_PAUSE_MENU_STATE+fresh_script_snapshot\r\n");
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
  g_owner=nullptr;g_scriptHookModule=nullptr;g_api={};return false;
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