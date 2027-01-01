#pragma once
#include "gt4sr/meter_pixel_sampler.hpp"
#include "gt4sr/scripthookv_api.hpp"
#include "gt4sr/radar_texture_asset.hpp"
#include <cstdint>
namespace gt4sr::runtime {
 struct RadarOverlayAssetStatus {
  bool usable=false;
  bool alphaMaskUsable=false;
  bool alphaRingGeometryMeasured=false;
  double innerRadiusRatio=0.0;
  double outerRadiusRatio=0.0;
  bool rendererInitializationAttempted=false;
  bool rendererInitialized=false;
  bool ringGeometryValid=false;
  bool renderPlanValid=false;
  bool renderAttempted=false;
  bool renderSucceeded=false;
  std::uint64_t lastRenderAttemptAtMs=0;
 };
 RadarOverlayAssetStatus GetRadarOverlayAssetStatus() noexcept;
 bool RegisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept;
 void UnregisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept;
 void PublishRadarOverlayState(bool visible,double health,double armor,double thirdSegment,
  const radar::Rgba8& healthColor,const radar::Rgba8& armorColor,
  const radar::Rgba8& abilityColor,const radar::Rgba8& separatorColor,
  const radar::Rgba8& healthTroughColor,const radar::Rgba8& armorTroughColor,
  const radar::Rgba8& thirdTroughColor,bool underwaterContext,
  bool bigMapActive,bool bigMapStateValid,
  const radar::Rgba8& airWarningColor) noexcept;
 void SetRadarWaveEffectEnabled(bool enabled) noexcept;
void SetRadarOverlayMaskImage(assets::Rgba8Image&& image, bool hasDiscArtwork) noexcept;
void SetRadarOverlayBackingImage(assets::Rgba8Image&& image) noexcept;
 bool IsRadarOverlayCallbackRegistrationRequested() noexcept;
 bool WasRadarOverlayCallbackInvoked() noexcept;
}