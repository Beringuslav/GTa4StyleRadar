#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/radar_layout.hpp"
#include "gt4sr/d3d11_ring_renderer.hpp"
#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"
#include "gt4sr/radar_meter_color.hpp"
#include "gt4sr/scaleform_runtime_probe.hpp"
#include <Windows.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <utility>
#include <cstdint>
namespace gt4sr::runtime {
namespace {
using Microsoft::WRL::ComPtr;
std::atomic<bool> registrationRequested{false},callbackInvoked{false},visible{false},waveEffectEnabled{true},discArtworkAvailable{false};
std::atomic<bool> bigMapActive{false},bigMapStateValid{false};
std::atomic<bool> alphaMaskUsable{false},alphaRingGeometryMeasured{false};
std::atomic<bool> rendererInitializationAttempted{false},rendererInitialized{false};
std::atomic<bool> ringGeometryValid{false},renderPlanValid{false},renderAttempted{false},renderSucceeded{false};
std::atomic<std::uint64_t> lastRenderAttemptAtMs{0};
std::atomic<std::uint32_t> healthRatio{0},armorRatio{0},thirdSegmentRatio{0},healthColor{0},armorColor{0},abilityColor{0},separatorColor{0},airWarningColor{0},healthTroughColor{0},armorTroughColor{0},thirdTroughColor{0};
std::atomic<bool> underwaterMeterActive{false};
std::atomic<std::uint64_t> statePublishedAtMs{0};
radar::D3D11RingRenderer renderer;
std::mutex maskImageMutex;
assets::Rgba8Image maskImage;
assets::Rgba8Image backingArtworkImage;
ComPtr<ID3D11Device> rendererDevice;
std::uint64_t nextRendererInitializationAttemptAtMs=0;
constexpr std::uint64_t kRendererInitializationRetryIntervalMs=2000;
std::atomic<double> innerRadiusRatio{0.0},outerRadiusRatio{0.0};
std::uint32_t Pack(const radar::Rgba8& c) noexcept{return std::uint32_t(c.r)|(std::uint32_t(c.g)<<8)|(std::uint32_t(c.b)<<16)|(std::uint32_t(c.a)<<24);}
radar::Rgba8 Unpack(std::uint32_t c) noexcept{return {std::uint8_t(c),std::uint8_t(c>>8),std::uint8_t(c>>16),std::uint8_t(c>>24)};}

void OnPresent(void* opaque) noexcept{
 if(!registrationRequested.load(std::memory_order_acquire))return;
 callbackInvoked.store(true,std::memory_order_release);
 const std::uint64_t nowMs=GetTickCount64();
 const std::uint64_t publishedAt=statePublishedAtMs.load(std::memory_order_acquire);
 const bool stateFresh=IsOverlayStateFresh(nowMs,publishedAt,kMaximumOverlayStateAgeMs);
 const bool gameplayVisible=visible.load(std::memory_order_acquire);
 const bool useExpandedRadar=bigMapStateValid.load(std::memory_order_acquire)&&
  bigMapActive.load(std::memory_order_acquire);
 const bool hasDiscArtwork=discArtworkAvailable.load(std::memory_order_acquire);
 if(!ShouldRenderMaskedOverlay(stateFresh,gameplayVisible,hasDiscArtwork)||!opaque) {
  return;
 }
 ringGeometryValid.store(false,std::memory_order_release);
 renderPlanValid.store(false,std::memory_order_release);
 renderAttempted.store(false,std::memory_order_release);
 renderSucceeded.store(false,std::memory_order_release);
 auto* chain=static_cast<IDXGISwapChain*>(opaque); DXGI_SWAP_CHAIN_DESC sd{};
 if(FAILED(chain->GetDesc(&sd))||!sd.OutputWindow||!sd.BufferDesc.Width||!sd.BufferDesc.Height)return;
 PublishRadarViewportSize(sd.BufferDesc.Width,sd.BufferDesc.Height);
 ComPtr<ID3D11Device> device;
 if(FAILED(chain->GetDevice(__uuidof(ID3D11Device),reinterpret_cast<void**>(device.GetAddressOf())))||!device)return;
 if(rendererDevice.Get()!=device.Get()){
  renderer.Reset();rendererDevice=device;nextRendererInitializationAttemptAtMs=0;
  rendererInitializationAttempted.store(false,std::memory_order_release);
  rendererInitialized.store(false,std::memory_order_release);
  ringGeometryValid.store(false,std::memory_order_release);
  renderPlanValid.store(false,std::memory_order_release);
  renderAttempted.store(false,std::memory_order_release);
  renderSucceeded.store(false,std::memory_order_release);
  lastRenderAttemptAtMs.store(0,std::memory_order_release);
 }
 ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(context.GetAddressOf());if(!context)return;
 if(!renderer.IsInitialized()){
  if(!IsRendererInitializationRetryDue(nowMs,nextRendererInitializationAttemptAtMs))return;
  std::lock_guard<std::mutex> lock(maskImageMutex);
  if(!maskImage.HasUsableAlphaMask())return;
  rendererInitializationAttempted.store(true,std::memory_order_release);
  nextRendererInitializationAttemptAtMs=nowMs+kRendererInitializationRetryIntervalMs;
  const assets::Rgba8Image* backing=backingArtworkImage.IsValid()?&backingArtworkImage:nullptr;
  const bool initialized=renderer.Initialize(device.Get(),context.Get(),maskImage,backing);
  rendererInitialized.store(initialized,std::memory_order_release);
  if(!initialized)return;
 }
 ComPtr<ID3D11Texture2D> back;
 if(FAILED(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(back.GetAddressOf())))||!back)return;
 ComPtr<ID3D11RenderTargetView> target;
 if(FAILED(device->CreateRenderTargetView(back.Get(),nullptr,target.GetAddressOf()))||!target)return;
 UINT n=1;D3D11_VIEWPORT vp{};context->RSGetViewports(&n,&vp);
 if(n!=1||!std::isfinite(vp.Width)||!std::isfinite(vp.Height)||vp.Width<=0||vp.Height<=0)return;
 // Keep separate frontend anchors for the two gameplay HUD radar states.
 // The pause-menu map is deliberately not part of this selection.
 const double innerRadius=innerRadiusRatio.load(std::memory_order_acquire);
 const double outerRadius=outerRadiusRatio.load(std::memory_order_acquire);
 radar::RadarArtworkLayout artworkLayout{};
 bool layoutBuilt=false;
 if(useExpandedRadar) {
  // User-provided expanded bigmap bounds: x=-.003975, y=.022,
  // w=.364, h=.460416666. The disc's leftmost edge is anchored to the
  // viewport's left edge; keep the artwork circular and the small radar untouched.
  layoutBuilt=radar::BuildExpandedRadarArtworkLayout(
   vp.Width,vp.Height,-.003975,.022,.364,.460416666,outerRadius,artworkLayout);
 } else {
  // User-provided minimap_mask bounds: x=.020, y=.032, w=.111, h=.159.
  layoutBuilt=radar::BuildGta4HdRadarArtworkLayout(
   vp.Width,vp.Height,.020,.032,.111,.159,outerRadius,artworkLayout);
 }
 if(!layoutBuilt)return;
 const double cx=artworkLayout.centerX,cy=artworkLayout.centerY;
 const double radius=artworkLayout.radius;
 if(!std::isfinite(innerRadius)||!std::isfinite(outerRadius)||
    outerRadius<=0.0||outerRadius>1.0||radius<12.0)return;
 radar::RingBandGeometry band{};
 const bool geometryValid=radar::BuildRingBandGeometryFromRatios(innerRadius,outerRadius,band);
 ringGeometryValid.store(geometryValid,std::memory_order_release);
 if(!geometryValid)return;
 const double hv=double(healthRatio.load(std::memory_order_relaxed))/10000.0;
 const double av=double(armorRatio.load(std::memory_order_relaxed))/10000.0;
 const bool airContext=underwaterMeterActive.load(std::memory_order_acquire);
 const radar::Rgba8 baseThirdColor=Unpack(abilityColor.load(std::memory_order_relaxed));
 const radar::Rgba8 airWarning=Unpack(airWarningColor.load(std::memory_order_relaxed));
 const double publishedThird=
  double(thirdSegmentRatio.load(std::memory_order_relaxed))/10000.0;
 // The third segment is driven by the native special-ability reader on
 // land and by the per-dive oxygen source underwater. Never sample the
 // original rectangular ability bar from the back buffer.
 const double tv=publishedThird;
 const radar::Rgba8 renderedThirdColor=airContext
  ?radar::SelectAirMeterColor(tv,baseThirdColor,airWarning)
  :baseThirdColor;
 radar::RingRenderPlan plan{};
 const bool planValid=radar::BuildRingRenderPlan(band,{hv,av,tv},{1.0,1.0,1.0},.022,plan);
 renderPlanValid.store(planValid,std::memory_order_release);
 if(!planValid)return;
 radar::D3D11RingRenderStyle style{};
 style.meterColors={
  Unpack(healthColor.load(std::memory_order_relaxed)),
  Unpack(armorColor.load(std::memory_order_relaxed)),
  renderedThirdColor
 };
 // Each empty track uses its own dark HUD-palette counterpart. The third
 // track changes between dark yellow (ability) and dark blue (oxygen), and
 // follows the dark-red warning state when the corresponding fill is red.
 style.emptyMeterColors={
  Unpack(healthTroughColor.load(std::memory_order_relaxed)),
  Unpack(armorTroughColor.load(std::memory_order_relaxed)),
  Unpack(thirdTroughColor.load(std::memory_order_relaxed))
 };
 style.separatorColor=Unpack(separatorColor.load());
 style.discTint={255,255,255,255};
 radar::D3D11RingRenderSettings settings{};
 settings.centerX=cx;settings.centerY=cy;
 settings.pixelsPerUnit=radius;settings.discTextureRadius=1.0;
 settings.horizontalScale=1.0;
 settings.elapsedSeconds=double(GetTickCount64())/1000.0;
 settings.enableWaveEffect=waveEffectEnabled.load(std::memory_order_acquire);
 settings.subdivisionsAcrossBand=48;settings.subdivisionsPerFullCircle=256;
 renderAttempted.store(true,std::memory_order_release);
 lastRenderAttemptAtMs.store(nowMs,std::memory_order_release);
 renderSucceeded.store(renderer.Render(target.Get(),plan,style,settings),std::memory_order_release);
}
}
bool RegisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept{
 if(!api.HasPresentCallbackApi())return false;
 bool expected=false;if(!registrationRequested.compare_exchange_strong(expected,true,std::memory_order_acq_rel))return true;
 callbackInvoked.store(false,std::memory_order_release);
 api.RegisterPresentCallback(&OnPresent);return true;
}
void UnregisterRadarOverlayCallback(const ScriptHookVApi& api) noexcept{
 if(registrationRequested.exchange(false,std::memory_order_acq_rel))api.UnregisterPresentCallback(&OnPresent);
 renderer.Reset();rendererDevice.Reset();nextRendererInitializationAttemptAtMs=0;
 rendererInitializationAttempted.store(false,std::memory_order_release);
 rendererInitialized.store(false,std::memory_order_release);
 ringGeometryValid.store(false,std::memory_order_release);
 renderPlanValid.store(false,std::memory_order_release);
 renderAttempted.store(false,std::memory_order_release);
 renderSucceeded.store(false,std::memory_order_release);
 lastRenderAttemptAtMs.store(0,std::memory_order_release);
 {std::lock_guard<std::mutex> lock(maskImageMutex);maskImage={};backingArtworkImage={};}
 discArtworkAvailable.store(false,std::memory_order_release);
 alphaMaskUsable.store(false,std::memory_order_release);
 alphaRingGeometryMeasured.store(false,std::memory_order_release);
 innerRadiusRatio.store(0.0,std::memory_order_release);
 outerRadiusRatio.store(0.0,std::memory_order_release);
 bigMapActive.store(false,std::memory_order_release);
 bigMapStateValid.store(false,std::memory_order_release);
 visible.store(false,std::memory_order_release);
 statePublishedAtMs.store(0,std::memory_order_release);
}
void PublishRadarOverlayState(bool show,double h,double a,double third,const radar::Rgba8& hc,const radar::Rgba8& ac,const radar::Rgba8& yc,const radar::Rgba8& oc,const radar::Rgba8& htc,const radar::Rgba8& atc,const radar::Rgba8& ttc,bool isUnderwater,bool isBigMap,bool isBigMapStateValid,const radar::Rgba8& airWarning) noexcept{
 const auto ratio=[](double v) noexcept -> std::uint32_t{return std::isfinite(v)?std::uint32_t(std::lround(std::clamp(v,0.0,1.0)*10000.0)):0;};
 healthRatio.store(ratio(h),std::memory_order_relaxed);armorRatio.store(ratio(a),std::memory_order_relaxed);thirdSegmentRatio.store(ratio(third),std::memory_order_relaxed);
 healthColor.store(Pack(hc),std::memory_order_relaxed);armorColor.store(Pack(ac),std::memory_order_relaxed);
 abilityColor.store(Pack(yc),std::memory_order_relaxed);separatorColor.store(Pack(oc),std::memory_order_relaxed);
 airWarningColor.store(Pack(airWarning),std::memory_order_relaxed);
 healthTroughColor.store(Pack(htc),std::memory_order_relaxed);
 armorTroughColor.store(Pack(atc),std::memory_order_relaxed);
 thirdTroughColor.store(Pack(ttc),std::memory_order_relaxed);
 underwaterMeterActive.store(isUnderwater,std::memory_order_release);
 bigMapActive.store(isBigMap,std::memory_order_release);
 bigMapStateValid.store(isBigMapStateValid,std::memory_order_release);
 statePublishedAtMs.store(GetTickCount64(),std::memory_order_release);
 visible.store(show,std::memory_order_release);
}
void SetRadarWaveEffectEnabled(bool enabled) noexcept{waveEffectEnabled.store(enabled,std::memory_order_release);}
void SetRadarOverlayBackingImage(assets::Rgba8Image&& image) noexcept{
 std::lock_guard<std::mutex> lock(maskImageMutex);
 backingArtworkImage=image.IsValid()?std::move(image):assets::Rgba8Image{};
}
void SetRadarOverlayMaskImage(assets::Rgba8Image&& image,bool hasDiscArtwork) noexcept{
 const bool hasAlphaMask=hasDiscArtwork&&image.HasUsableAlphaMask();
 double inner=0.0,outer=0.0;
 const bool geometryMeasured=hasAlphaMask&&image.TryMeasureAlphaRingBandRatios(inner,outer);
 const bool usableArtwork=hasAlphaMask&&geometryMeasured;
 std::lock_guard<std::mutex> lock(maskImageMutex);maskImage=std::move(image);
 innerRadiusRatio.store(usableArtwork?inner:0.0,std::memory_order_release);
 outerRadiusRatio.store(usableArtwork?outer:0.0,std::memory_order_release);
 discArtworkAvailable.store(usableArtwork,std::memory_order_release);
 alphaMaskUsable.store(hasAlphaMask,std::memory_order_release);
 alphaRingGeometryMeasured.store(geometryMeasured,std::memory_order_release);
}
bool IsRadarOverlayCallbackRegistrationRequested() noexcept{return registrationRequested.load(std::memory_order_acquire);}
bool WasRadarOverlayCallbackInvoked() noexcept{return callbackInvoked.load(std::memory_order_acquire);}
RadarOverlayAssetStatus GetRadarOverlayAssetStatus() noexcept{
 return {
  discArtworkAvailable.load(std::memory_order_acquire),
  alphaMaskUsable.load(std::memory_order_acquire),
  alphaRingGeometryMeasured.load(std::memory_order_acquire),
  innerRadiusRatio.load(std::memory_order_acquire),
  outerRadiusRatio.load(std::memory_order_acquire),
  rendererInitializationAttempted.load(std::memory_order_acquire),
  rendererInitialized.load(std::memory_order_acquire),
  ringGeometryValid.load(std::memory_order_acquire),
  renderPlanValid.load(std::memory_order_acquire),
  renderAttempted.load(std::memory_order_acquire),
  renderSucceeded.load(std::memory_order_acquire),
  lastRenderAttemptAtMs.load(std::memory_order_acquire)
 };
}
}