#pragma once
#include "gt4sr/meter_pixel_sampler.hpp"
#include "gt4sr/scripthookv_api.hpp"
namespace gt4sr::runtime {
 bool RegisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept;
 void UnregisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept;
 void PublishRadarOverlayState(bool visible,double health,double armor,
  const radar::Rgba8& healthColor,const radar::Rgba8& armorColor,
  const radar::Rgba8& abilityColor,const radar::Rgba8& outlineColor) noexcept;
 void SetRadarWaveEffectEnabled(bool enabled) noexcept;
 bool IsRadarOverlayCallbackRegistered() noexcept;
}