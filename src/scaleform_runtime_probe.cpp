#include "gt4sr/scaleform_runtime_probe.hpp"
#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/radar_meter_color.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"
#include "gt4sr/scaleform_native_calls.hpp"
#include "gt4sr/special_ability_meter_reader.hpp"
#include "gt4sr/blip_snapshot.hpp"
#include "gt4sr/bigmap_state_reader.hpp"
#include "gt4sr/minimap_component_controller.hpp"
#include "gt4sr/radar_layout.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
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
constexpr unsigned kMaximumEnableWaitFrames=600;
ScriptHookVApi g_api;
HMODULE g_owner=nullptr,g_scriptHookModule=nullptr;
std::atomic<bool> g_running{false},g_registrationAttempted{false};
std::atomic<std::uint32_t> g_renderViewportWidth{0},g_renderViewportHeight{0};
std::atomic<bool> g_scriptRegisterCallCompleted{false},g_scriptMainEntered{false};
std::atomic<bool> g_probeEnableDecisionResolved{false},g_probeEnabled{false};
// Keep original horizontal status artwork suppressed during gameplay even
// before radial-meter visual acceptance: those bars obstruct the circular radar.
constexpr bool kGameplayRingEnabled=true;
constexpr bool kOriginalMeterSuppressionEnabled=true;
int g_minimapScaleformHandle=0;
bool IsGameplayRadarContext() noexcept {
 return g_api.Invoke(kPause,{})==0&&g_api.Invoke(kPauseMenuState,{})==0&&
  g_api.Invoke(kRadarHidden,{})==0&&g_api.Invoke(kMinimapRendering,{})!=0;
}
bool RequestOrCheckMinimapScaleformLoaded(bool& requestAttempted,
 bool& requestAccepted,bool& previouslyLoaded,bool& handleFromNamedLookup,
 bool& namedLookupFound,int& namedLookupHandle,
 bool& namedLookupMatchesCachedHandle) noexcept {
 ScaleformNativeCalls calls(g_api);
 namedLookupFound=false;
 namedLookupHandle=0;
 namedLookupMatchesCachedHandle=false;

 // Prefer an already-loaded named minimap movie. If the game has loaded its
 // HUD movie, use that handle instead of requesting another instance.
 int discoveredHandle=0;
 if(calls.TryGetLoadedMovieHandleByName("minimap",discoveredHandle)) {
  namedLookupFound=true;
  namedLookupHandle=discoveredHandle;
  namedLookupMatchesCachedHandle=
   g_minimapScaleformHandle>0&&g_minimapScaleformHandle==discoveredHandle;
  g_minimapScaleformHandle=discoveredHandle;
  previouslyLoaded=true;
  handleFromNamedLookup=true;
  return true;
 }

 // The named lookup can miss before the game loads the movie. Keep a valid
 // cached request handle, or request once and validate it by handle.
 if(g_minimapScaleformHandle>0) {
  const bool loaded=calls.IsMovieLoaded(g_minimapScaleformHandle);
  if(loaded) {
   previouslyLoaded=true;
   return true;
  }
  if(previouslyLoaded) {
   g_minimapScaleformHandle=0;
   previouslyLoaded=false;
   handleFromNamedLookup=false;
  } else {
   return false;
  }
 }
 requestAttempted=true;
 requestAccepted=calls.TryRequestMovieHandle("minimap",g_minimapScaleformHandle);
 handleFromNamedLookup=false;
 const bool loaded=calls.IsMovieLoaded(g_minimapScaleformHandle);
 if(loaded)previouslyLoaded=true;
 return loaded;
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
 BigMapStateReader bigMapReader;
 const BigMapStateStatus bigMapResolution=bigMapReader.Initialize();
 MinimapComponentController minimapComponents;
 ULONGLONG lastMinimapComponentResolve=0,lastMinimapComponentDiagnostic=0;
 bool minimapComponentStatusLogged=false;
 bool expandedMapGeometryLogged=false;
 char bigMapInitLine[256]{};
 std::snprintf(bigMapInitLine,sizeof(bigMapInitLine),
  "[GTa4StyleRadar] bigmap_state_source=IS_BIGMAP_ACTIVE_expandedRadar_pointer status=%s signature=33_C0_0F_57_C0_wildcard_0D\r\n",
  BigMapStateStatusName(bigMapResolution));
 AppendRuntimeLog(g_owner,bigMapInitLine);
 SpecialAbilityMeterReader abilityMeterReader;
 radar::Rgba8 radarHealth{},radarArmor{},radarDamage{},lightBlue{},yellow{};
 radar::Rgba8 darkGreen{},darkBlue{},darkYellow{},darkRed{};
 bool paletteReady=false;
 const radar::Rgba8 separator{0,0,0,255};
 double h=0.0,a=0.0,third=0.0;
 radar::Rgba8 healthColor{},thirdColor{},healthTrough{},thirdTrough{};
 ULONGLONG lastMeterSample=0,lastPaletteSample=0;
 bool logged=false,callbackInvocationLogged=false,visibilityLogged=false,paletteLogged=false;
 ULONGLONG lastMeterDiagnostic=0;
 bool underwaterContext=false;
 double diveStartRemainingSeconds=0.0;
 std::uint64_t divePed=0;
 bool underwaterContextPrevious=false;
 bool playerPedAvailable=false;
 bool abilityReaderValid=false;
 bool minimapMovieLoaded=false,minimapMovieWasLoaded=false;
 int blipCatalogReturnHandle=0,blipSpriteCatalogCount=0;
 ULONGLONG blipCatalogRequestedAt=0,lastBlipCatalogRequest=0,lastBlipSnapshotDiagnostic=0;
 bool blipCatalogRequestLogged=false;
 bool minimapMovieRequestAttempted=false,minimapMovieRequestAccepted=false;
  bool minimapMovieHandleFromNamedLookup=false,minimapNamedLookupFound=false;
  bool minimapNamedLookupMatchesCachedHandle=false;
  int minimapNamedLookupHandle=0;
 ULONGLONG lastMinimapMovieProbe=0,lastMinimapMovieDiagnostic=0,lastRadarContextDiagnostic=0;
 int visibilityMovieHandle=0;
 bool visibilityContextKnown=false,lastAppliedUnderwater=false;
 int abilityVisibilityReturnHandle=0;
 ULONGLONG abilityVisibilityReturnRequestedAt=0;
 bool abilityVisibilityReturnLogged=false;
 while(g_running.load(std::memory_order_acquire)) {
  if(!callbackInvocationLogged&&WasRadarOverlayCallbackInvoked()) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] present_callback_invoked=1\r\n");
   callbackInvocationLogged=true;
  }
  const ULONGLONG now=GetTickCount64();
  bool bigMapActive=false;
  const bool bigMapStateValid=bigMapReader.Read(bigMapActive);
  if(!minimapComponents.IsAvailable()&&now-lastMinimapComponentResolve>=1000) {
   minimapComponents.Initialize();
   lastMinimapComponentResolve=now;
  }
  if(minimapComponents.IsAvailable()&&bigMapStateValid&&bigMapActive) {
   const double viewportWidth=double(g_renderViewportWidth.load(std::memory_order_acquire));
   const double viewportHeight=double(g_renderViewportHeight.load(std::memory_order_acquire));
   const RadarOverlayAssetStatus assetStatus=GetRadarOverlayAssetStatus();
   if(viewportWidth>0.0&&viewportHeight>0.0&&assetStatus.usable&&assetStatus.outerRadiusRatio>0.0) {
    radar::RadarArtworkLayout discLayout{};
    if(radar::BuildExpandedRadarArtworkLayout(viewportWidth,viewportHeight,
       -.003975,.022,.364,.460416666,assetStatus.outerRadiusRatio,discLayout)) {
     MinimapComponentLayout appliedLayout{};
     if(minimapComponents.ApplyExpanded(viewportWidth,viewportHeight,
        discLayout.centerX,discLayout.centerY,
        discLayout.radius*assetStatus.outerRadiusRatio,appliedLayout)&&!expandedMapGeometryLogged) {
      char geometryLine[640]{};
      const auto& snapshot=minimapComponents.Snapshot();
      std::snprintf(geometryLine,sizeof(geometryLine),
       "[GTa4StyleRadar] bigmap_component_override=applied mode=IS_BIGMAP_ACTIVE only_component=bigmap posX=%.6f posY=%.6f sizeX=%.6f sizeY=%.6f mask_unchanged=1 mask_posX=%.6f mask_posY=%.6f mask_sizeX=%.6f mask_sizeY=%.6f blur_unchanged=1 blur_posX=%.6f blur_posY=%.6f blur_sizeX=%.6f blur_sizeY=%.6f\r\n",
       appliedLayout.posX,appliedLayout.posY,appliedLayout.sizeX,appliedLayout.sizeY,
       snapshot.bigmapMask.posX,snapshot.bigmapMask.posY,snapshot.bigmapMask.sizeX,snapshot.bigmapMask.sizeY,
       snapshot.bigmapBlur.posX,snapshot.bigmapBlur.posY,snapshot.bigmapBlur.sizeX,snapshot.bigmapBlur.sizeY);
      AppendRuntimeLog(g_owner,geometryLine);
      expandedMapGeometryLogged=true;
     }
    }
   }
  } else {
   if(minimapComponents.IsAvailable())minimapComponents.Restore();
   expandedMapGeometryLogged=false;
  }
  if(minimapComponents.IsAvailable()&&!minimapComponentStatusLogged) {
   const auto& snapshot=minimapComponents.Snapshot();
   char componentLine[640]{};
   std::snprintf(componentLine,sizeof(componentLine),
    "[GTa4StyleRadar] minimap_component_array=available entries=%u bigmap=(%.6f,%.6f,%.6f,%.6f) bigmap_mask=(%.6f,%.6f,%.6f,%.6f) bigmap_blur=(%.6f,%.6f,%.6f,%.6f) pausemap_untouched=1\r\n",
    MinimapComponentController::EntryCount,
    snapshot.bigmap.posX,snapshot.bigmap.posY,snapshot.bigmap.sizeX,snapshot.bigmap.sizeY,
    snapshot.bigmapMask.posX,snapshot.bigmapMask.posY,snapshot.bigmapMask.sizeX,snapshot.bigmapMask.sizeY,
    snapshot.bigmapBlur.posX,snapshot.bigmapBlur.posY,snapshot.bigmapBlur.sizeX,snapshot.bigmapBlur.sizeY);
   AppendRuntimeLog(g_owner,componentLine);
   minimapComponentStatusLogged=true;
  }
  if(now-lastPaletteSample>=250) {
   paletteReady=ReadHudColor(25,radarHealth)&&ReadHudColor(26,radarArmor)&&
    ReadHudColor(27,radarDamage)&&ReadHudColor(10,lightBlue)&&
    ReadHudColor(12,yellow)&&ReadHudColor(20,darkGreen)&&
    ReadHudColor(11,darkBlue)&&ReadHudColor(14,darkYellow)&&
    ReadHudColor(8,darkRed);
   lastPaletteSample=now;
  }
  if(paletteReady&&!paletteLogged) {
   char paletteLine[512]{};
   std::snprintf(paletteLine,sizeof(paletteLine),
    "[GTa4StyleRadar] hud_palette=GET_HUD_COLOUR radar_health=%u,%u,%u,%u radar_armour=%u,%u,%u,%u radar_damage=%u,%u,%u,%u ability_yellow=%u,%u,%u,%u air_light_blue=%u,%u,%u,%u trough_dark_green=%u,%u,%u,%u trough_dark_blue=%u,%u,%u,%u trough_dark_yellow=%u,%u,%u,%u trough_dark_red=%u,%u,%u,%u\r\n",
    unsigned(radarHealth.r),unsigned(radarHealth.g),unsigned(radarHealth.b),unsigned(radarHealth.a),
    unsigned(radarArmor.r),unsigned(radarArmor.g),unsigned(radarArmor.b),unsigned(radarArmor.a),
    unsigned(radarDamage.r),unsigned(radarDamage.g),unsigned(radarDamage.b),unsigned(radarDamage.a),
    unsigned(yellow.r),unsigned(yellow.g),unsigned(yellow.b),unsigned(yellow.a),
    unsigned(lightBlue.r),unsigned(lightBlue.g),unsigned(lightBlue.b),unsigned(lightBlue.a),
    unsigned(darkGreen.r),unsigned(darkGreen.g),unsigned(darkGreen.b),unsigned(darkGreen.a),
    unsigned(darkBlue.r),unsigned(darkBlue.g),unsigned(darkBlue.b),unsigned(darkBlue.a),
    unsigned(darkYellow.r),unsigned(darkYellow.g),unsigned(darkYellow.b),unsigned(darkYellow.a),
    unsigned(darkRed.r),unsigned(darkRed.g),unsigned(darkRed.b),unsigned(darkRed.a));
   AppendRuntimeLog(g_owner,paletteLine);
   paletteLogged=true;
  }
  const bool gameplayContext=IsGameplayRadarContext();
  if(now-lastRadarContextDiagnostic>=1000) {
   const auto pauseState=g_api.Invoke(kPause,{});
   const auto pauseMenuState=g_api.Invoke(kPauseMenuState,{});
   const auto radarHidden=g_api.Invoke(kRadarHidden,{});
   const auto minimapRendering=g_api.Invoke(kMinimapRendering,{});
   const auto playerId=g_api.Invoke(kPlayerId,{});
   const auto playerPed=g_api.Invoke(kGetPlayerPed,{playerId});
   char contextLine[384]{};
   std::snprintf(contextLine,sizeof(contextLine),
    "[GTa4StyleRadar] startup_radar_context pause=%llu pause_menu_state=%llu radar_hidden=%llu minimap_rendering=%llu gameplay_context=%u player_ped_available=%u movie_request_attempted=%u movie_request_accepted=%u movie_handle=%d movie_loaded=%u bigmap_state_valid=%u bigmap_active=%u\\r\\n",
    static_cast<unsigned long long>(pauseState),
    static_cast<unsigned long long>(pauseMenuState),
    static_cast<unsigned long long>(radarHidden),
    static_cast<unsigned long long>(minimapRendering),
    gameplayContext?1U:0U,playerPed!=0?1U:0U,
    minimapMovieRequestAttempted?1U:0U,minimapMovieRequestAccepted?1U:0U,
    g_minimapScaleformHandle,minimapMovieLoaded?1U:0U,
    bigMapStateValid?1U:0U,bigMapActive?1U:0U);
   AppendRuntimeLog(g_owner,contextLine);
   lastRadarContextDiagnostic=now;
  }
  if(gameplayContext&&now-lastMinimapMovieProbe>=250) {
   minimapMovieLoaded=RequestOrCheckMinimapScaleformLoaded(
    minimapMovieRequestAttempted,minimapMovieRequestAccepted,minimapMovieWasLoaded,
    minimapMovieHandleFromNamedLookup,minimapNamedLookupFound,
    minimapNamedLookupHandle,minimapNamedLookupMatchesCachedHandle);
   lastMinimapMovieProbe=now;
  } else if(!gameplayContext) {
   minimapMovieLoaded=false;
  }
  if(gameplayContext&&now-lastMinimapMovieDiagnostic>=5000) {
   char movieLine[320]{};
   std::snprintf(movieLine,sizeof(movieLine),
    "[GTa4StyleRadar] minimap_scaleform_named_lookup_found=%u named_lookup_handle=%d named_lookup_matches_cached=%u handle_source=%s request_attempted=%u request_accepted=%u handle=%d handle_loaded=%u named_native=0x9743BCCF7CD6E1F6 request_native=0x11FE353CF9733E6F loaded_native=0x85F01B8D5B90570E active_game_movie_identity=unverified\r\n",
    minimapNamedLookupFound?1U:0U,minimapNamedLookupHandle,
    minimapNamedLookupMatchesCachedHandle?1U:0U,
    minimapMovieHandleFromNamedLookup?"named_loaded_lookup":"requested_handle",
    minimapMovieRequestAttempted?1U:0U,minimapMovieRequestAccepted?1U:0U,
    g_minimapScaleformHandle,minimapMovieLoaded?1U:0U);
   AppendRuntimeLog(g_owner,movieLine);
   lastMinimapMovieDiagnostic=now;
  }
  if(gameplayContext&&minimapMovieLoaded&&minimapMovieHandleFromNamedLookup) {
   // Query only the already-loaded movie found by name. A separately requested
   // Scaleform instance is not proven to be the game's active HUD movie.
   ScaleformNativeCalls blipCatalogCalls(g_api);
   if(blipCatalogReturnHandle>0) {
    int catalogCount=0;
    if(blipCatalogCalls.GetReturnValueInt(blipCatalogReturnHandle,catalogCount)) {
     blipCatalogReturnHandle=0;
     if(catalogCount>0&&catalogCount<=1000000) {
      blipSpriteCatalogCount=catalogCount;
      BlipSnapshot snapshot{};
      const bool complete=CollectAllBlips(g_api,blipSpriteCatalogCount,snapshot);
      if(now-lastBlipSnapshotDiagnostic>=5000) {
       const auto outOfCatalogCount=static_cast<unsigned long long>(
        std::count_if(snapshot.entries.begin(),snapshot.entries.end(),
         [](const BlipSnapshotEntry& entry){return !entry.spriteIdInCatalog;}));
       char blipLine[448]{};
       std::snprintf(blipLine,sizeof(blipLine),
        "[GTa4StyleRadar] blip_snapshot status=%s enumeration=%s catalog_sprite_count=%d active_blip_count=%d collected_blip_count=%llu out_of_catalog_sprite_count=%llu catalog_source=loaded_minimap_gfx_helper\r\n",
        BlipSnapshotStatusName(snapshot.status),
        BlipSnapshotEnumerationMethodName(snapshot.enumerationMethod),
        blipSpriteCatalogCount,snapshot.expectedActiveBlipCount,
        static_cast<unsigned long long>(snapshot.entries.size()),outOfCatalogCount);
       AppendRuntimeLog(g_owner,blipLine);
       lastBlipSnapshotDiagnostic=now;
      }
      (void)complete;
     } else if(!blipCatalogRequestLogged) {
      AppendRuntimeLog(g_owner,"[GTa4StyleRadar] blip_sprite_catalog=invalid_runtime_count\r\n");
      blipCatalogRequestLogged=true;
     }
    } else if(now>=blipCatalogRequestedAt&&now-blipCatalogRequestedAt>2000) {
     blipCatalogReturnHandle=0;
     if(!blipCatalogRequestLogged) {
      AppendRuntimeLog(g_owner,"[GTa4StyleRadar] blip_sprite_catalog=return_value_timeout\r\n");
      blipCatalogRequestLogged=true;
     }
    }
   }
   if(blipCatalogReturnHandle==0&&now-lastBlipCatalogRequest>=5000) {
    int returnHandle=0;
    if(blipCatalogCalls.CallNoArgsReturning(
       g_minimapScaleformHandle,"GET_ASSET_ARRAY_COUNT",returnHandle)&&returnHandle>0) {
     blipCatalogReturnHandle=returnHandle;
     blipCatalogRequestedAt=now;
     lastBlipCatalogRequest=now;
    } else {
     lastBlipCatalogRequest=now;
     if(!blipCatalogRequestLogged) {
      AppendRuntimeLog(g_owner,"[GTa4StyleRadar] blip_sprite_catalog=method_dispatch_unavailable\r\n");
      blipCatalogRequestLogged=true;
     }
    }
   }
  } else {
   // Do not inspect a requested-but-unidentified movie instance, or retain
   // a pending result after the game-owned named lookup is unavailable.
   blipCatalogReturnHandle=0;
  }
  bool visible=false;
  if(now-lastMeterSample>=50) {
   const auto player=g_api.Invoke(kPlayerId,{});
   const auto ped=g_api.Invoke(kGetPlayerPed,{player});
   playerPedAvailable=ped!=0;
   underwaterContext=false;
   if(ped!=0) {
     if(paletteReady&&gameplayContext) {
      const double health=double(std::int32_t(g_api.Invoke(kHealth,{ped})));
      const double maxHealth=double(std::int32_t(g_api.Invoke(kMaxHealth,{ped})));
      const double armor=double(std::int32_t(g_api.Invoke(kArmor,{ped})));
      const double maxArmor=double(std::int32_t(g_api.Invoke(kMaxArmor,{player})));
      if(std::isfinite(health)&&std::isfinite(maxHealth)&&std::isfinite(armor)&&
         std::isfinite(maxArmor)&&maxHealth>100.0) {
       h=std::clamp((health-100.0)/(maxHealth-100.0),0.0,1.0);
       a=maxArmor>0.0?std::clamp(armor/maxArmor,0.0,1.0):0.0;
       healthColor=radar::SelectHealthMeterColor(h,radarHealth,radarDamage);
       healthTrough=radar::SelectHealthMeterTroughColor(h,darkGreen,darkRed);
      }
     }
    underwaterContext=g_api.Invoke(kIsPedSwimmingUnderWater,{ped})!=0;
    if(underwaterContext) {
     const double remaining=double(g_api.InvokeFloat(
      kGetPlayerUnderwaterTimeRemaining,{player}));
     if(!underwaterContextPrevious||divePed!=ped||
        !std::isfinite(diveStartRemainingSeconds)||diveStartRemainingSeconds<=0.0) {
      diveStartRemainingSeconds=remaining;
      divePed=ped;
     }
     third=radar::NormalizeRemainingMeterToBaseline(
      remaining,diveStartRemainingSeconds);
    } else {
     diveStartRemainingSeconds=0.0;
     divePed=ped;
     SpecialAbilityMeter abilityMeter{};
     abilityReaderValid=abilityMeterReader.Read(static_cast<int>(player),abilityMeter);
     third=abilityReaderValid?abilityMeter.normalized:0.0;
    }
    if(underwaterContext)abilityReaderValid=false;
    underwaterContextPrevious=underwaterContext;
    thirdColor=underwaterContext?lightBlue:yellow;
    thirdTrough=underwaterContext
     ?radar::SelectAirMeterTroughColor(third,darkBlue,darkRed)
     :darkYellow;
   } else {
    underwaterContext=false;
    underwaterContextPrevious=false;
    abilityReaderValid=false;
    diveStartRemainingSeconds=0.0;
    divePed=0;
    h=0.0;
    a=0.0;
    third=0.0;
   }
   lastMeterSample=now;
  }
  visible=kGameplayRingEnabled&&ShouldPublishGameplayOverlay(paletteReady,gameplayContext,playerPedAvailable);
  // Reassert the original selective visibility controls during gameplay.
  // Underwater, hide air first (it runs the original rescale/handoff logic),
  // then hide ability if that handoff restored it. On land, reassert ability
  // visibility separately after the initial or surfacing handoff.
   if(kOriginalMeterSuppressionEnabled&&gameplayContext) {
    if(minimapMovieLoaded) {
     if(visibilityMovieHandle!=g_minimapScaleformHandle) {
      visibilityMovieHandle=g_minimapScaleformHandle;
      visibilityContextKnown=false;
      lastAppliedUnderwater=false;
      visibilityLogged=false;
      abilityVisibilityReturnHandle=0;
      abilityVisibilityReturnRequestedAt=0;
      abilityVisibilityReturnLogged=false;
     }
     bool thirdVisibilityQueued=false;
     if(!visibilityContextKnown) {
      thirdVisibilityQueued=underwaterContext
       ?ApplyOriginalMinimapUnderwaterVisibilityOverride(
          g_api,g_minimapScaleformHandle,&abilityVisibilityReturnHandle)
       :ApplyOriginalMinimapLandVisibilityOverride(
          g_api,g_minimapScaleformHandle,&abilityVisibilityReturnHandle);
      if(abilityVisibilityReturnHandle>0)
       abilityVisibilityReturnRequestedAt=now;
      if(thirdVisibilityQueued) {
       lastAppliedUnderwater=underwaterContext;
       visibilityContextKnown=true;
      }
     } else if(underwaterContext) {
      thirdVisibilityQueued=ApplyOriginalMinimapUnderwaterVisibilityOverride(
       g_api,g_minimapScaleformHandle);
      if(thirdVisibilityQueued)lastAppliedUnderwater=true;
     } else if(lastAppliedUnderwater) {
      abilityVisibilityReturnHandle=0;
      abilityVisibilityReturnRequestedAt=0;
      abilityVisibilityReturnLogged=false;
      thirdVisibilityQueued=ApplyOriginalMinimapLandVisibilityOverride(
       g_api,g_minimapScaleformHandle,&abilityVisibilityReturnHandle);
      if(abilityVisibilityReturnHandle>0)
       abilityVisibilityReturnRequestedAt=now;
      if(thirdVisibilityQueued)lastAppliedUnderwater=false;
     } else {
      thirdVisibilityQueued=ApplyOriginalMinimapAbilityVisibilityOverride(
       g_api,g_minimapScaleformHandle);
     }
     const bool healthArmorQueued=ApplyOriginalMinimapHealthArmorVisibilityOverride(
      g_api,g_minimapScaleformHandle);
     if(!abilityVisibilityReturnLogged&&abilityVisibilityReturnHandle>0) {
      ScaleformNativeCalls returnCalls(g_api);
      bool methodResult=false;
      if(returnCalls.GetReturnValueBool(abilityVisibilityReturnHandle,methodResult)) {
       char returnLine[320]{};
       std::snprintf(returnLine,sizeof(returnLine),
        "[GTa4StyleRadar] ability_visibility_method_return=ready method=SET_ABILITY_BAR_VISIBLE value=%u return_handle=%d active_game_movie_identity=unverified\r\n",
        methodResult?1U:0U,abilityVisibilityReturnHandle);
       AppendRuntimeLog(g_owner,returnLine);
       abilityVisibilityReturnLogged=true;
      } else if(now>=abilityVisibilityReturnRequestedAt&&
                now-abilityVisibilityReturnRequestedAt>=2000) {
       char returnLine[256]{};
       std::snprintf(returnLine,sizeof(returnLine),
        "[GTa4StyleRadar] ability_visibility_method_return=timeout return_handle=%d active_game_movie_identity=unverified\r\n",
        abilityVisibilityReturnHandle);
       AppendRuntimeLog(g_owner,returnLine);
       abilityVisibilityReturnLogged=true;
      }
     }
     if((thirdVisibilityQueued||healthArmorQueued)&&!visibilityLogged) {
      char visibilityLine[384]{};
      std::snprintf(visibilityLine,sizeof(visibilityLine),
       "[GTa4StyleRadar] original_minimap_meters=method_dispatch_accepted suppression_enabled=1 scaleform_handle=%d handle_origin=REQUEST_SCALEFORM_MOVIE handle_loaded=1 health_armour_method_dispatch=%u third_method_dispatch=%u underwater=%u active_game_movie_identity=unverified active_movie_visual_effect=unverified\r\n",
       g_minimapScaleformHandle,healthArmorQueued?1U:0U,thirdVisibilityQueued?1U:0U,underwaterContext?1U:0U);
      AppendRuntimeLog(g_owner,visibilityLine);
      visibilityLogged=true;
     }
    } else {
     // Reset visibility state while no valid requested movie is loaded. The
     // request helper replaces a previously loaded handle if it becomes stale.
     visibilityMovieHandle=0;
     visibilityContextKnown=false;
     lastAppliedUnderwater=false;
    }
   }
PublishRadarOverlayState(visible,h,a,third,healthColor,radarArmor,thirdColor,separator,
 healthTrough,darkBlue,thirdTrough,underwaterContext,
 bigMapActive,bigMapStateValid,radarDamage);
   if(now-lastMeterDiagnostic>=5000) {
    const double abilityReaderValue=abilityReaderValid?third:0.0;
    char meterLine[512]{};
    std::snprintf(meterLine,sizeof(meterLine),
     "[GTa4StyleRadar] meter_snapshot visible=%u health=%.4f armor=%.4f third=%.4f third_source=%s ability_reader_mode=%s ability_reader_status=%s ability_reader_valid=%u ability_reader_value=%.4f underwater=%u player_ped_available=%u\r\n",
     visible?1U:0U,h,a,third,underwaterContext?"per_dive_remaining_breath":"native_special_ability_struct",
     SpecialAbilityAccessModeName(abilityMeterReader.GetAccessMode()),
     SpecialAbilityReaderStatusName(abilityMeterReader.GetStatus()),abilityReaderValid?1U:0U,
     abilityReaderValue,underwaterContext?1U:0U,playerPedAvailable?1U:0U);
    AppendRuntimeLog(g_owner,meterLine);
    const RadarOverlayAssetStatus renderStatus=GetRadarOverlayAssetStatus();
    const ULONGLONG lastRenderAt=renderStatus.lastRenderAttemptAtMs;
    const ULONGLONG renderAge=lastRenderAt>0&&now>=lastRenderAt?now-lastRenderAt:0;
    char renderLine[512]{};
    std::snprintf(renderLine,sizeof(renderLine),
     "[GTa4StyleRadar] radar_renderer_init_attempted=%u initialized=%u ring_geometry_valid=%u render_plan_valid=%u render_attempted=%u render_success=%u last_render_attempt_age_ms=%llu\r\n",
     renderStatus.rendererInitializationAttempted?1U:0U,
     renderStatus.rendererInitialized?1U:0U,
     renderStatus.ringGeometryValid?1U:0U,
     renderStatus.renderPlanValid?1U:0U,
     renderStatus.renderAttempted?1U:0U,
     renderStatus.renderSucceeded?1U:0U,
     static_cast<unsigned long long>(renderAge));
    AppendRuntimeLog(g_owner,renderLine);
    lastMeterDiagnostic=now;
   }
  if(!minimapComponents.IsAvailable()&&!minimapComponentStatusLogged&&now-lastMinimapComponentDiagnostic>=5000) {
   char componentLine[256]{};
   std::snprintf(componentLine,sizeof(componentLine),
    "[GTa4StyleRadar] minimap_component_array=unavailable status=%s\r\n",
    MinimapComponentController::StatusName(minimapComponents.Status()));
   AppendRuntimeLog(g_owner,componentLine);
   minimapComponentStatusLogged=true;
   lastMinimapComponentDiagnostic=now;
  }
  if(!kGameplayRingEnabled&&!logged) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] gameplay_ring_overlay=disabled_by_development_gate original_minimap_map_and_unrelated_hud_preserved=1 original_meter_suppression=enabled\r\n");
   logged=true;
  }
  if(visible&&!logged) {
   AppendRuntimeLog(g_owner,"[GTa4StyleRadar] gameplay_ring_overlay=directional_three_segment_visual_test_candidate segment_layout=health_left_armor_bottom_ability_and_oxygen_right health_fill=top_to_bottom armor_fill=right_to_left ability_and_oxygen_fill=top_to_bottom color_source=GET_HUD_COLOUR health_source=GET_ENTITY_HEALTH armor_source=GET_PED_ARMOUR special_ability_source=native_primary_special_ability_structure_reader_on_land underwater_air_source=GET_PLAYER_UNDERWATER_TIME_REMAINING_over_dive_start_baseline original_meter_visibility=not_verified original_meter_method_dispatch=tracked_separately pause_gate=IS_PAUSE_MENU_ACTIVE+GET_PAUSE_MENU_STATE+fresh_script_snapshot\r\n");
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
  g_owner=nullptr;g_scriptHookModule=nullptr;g_minimapScaleformHandle=0;g_api={};return false;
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
 g_owner=nullptr;g_scriptHookModule=nullptr;g_minimapScaleformHandle=0;g_api={};
}
void SetScaleformProbeEnabled(bool enabled) noexcept {
 g_probeEnabled.store(enabled,std::memory_order_release);
 g_probeEnableDecisionResolved.store(true,std::memory_order_release);
}
void PublishRadarViewportSize(std::uint32_t width,std::uint32_t height) noexcept {
 if(width>0&&height>0) {
  g_renderViewportWidth.store(width,std::memory_order_release);
  g_renderViewportHeight.store(height,std::memory_order_release);
 }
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