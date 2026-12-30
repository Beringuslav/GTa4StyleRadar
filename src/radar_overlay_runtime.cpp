#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/d3d11_ring_renderer.hpp"
#include "gt4sr/d3d11_pixel_readback.hpp"
#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"
#include "gt4sr/radar_meter_color.hpp"
#include <Windows.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <limits>
#include <vector>
#include <utility>
#include <cstdint>
namespace gt4sr::runtime {
namespace {
using Microsoft::WRL::ComPtr;
std::atomic<bool> registrationRequested{false},callbackInvoked{false},visible{false},waveEffectEnabled{true},discArtworkAvailable{false};
std::atomic<std::uint32_t> healthRatio{0},armorRatio{0},thirdSegmentRatio{0},healthColor{0},armorColor{0},abilityColor{0},separatorColor{0},airWarningColor{0};
std::atomic<bool> underwaterMeterActive{false};
std::atomic<std::uint32_t> sampledAbilityRatio{0};
std::atomic<bool> sampledAbilityValid{false};
std::atomic<std::uint64_t> statePublishedAtMs{0};
radar::D3D11RingRenderer renderer;
std::mutex maskImageMutex;
assets::Rgba8Image maskImage;
ComPtr<ID3D11Device> rendererDevice;
bool initAttempted=false;
// Measured from the user's 256x256 radardisc asset: the connected central
// white field reaches approximately 0.736 of the texture radius. Keep this
// normalized ratio independent of the PNG's pixel dimensions.
constexpr double kMeterFieldRadius = 0.736;
constexpr double kDiscToMapRadiusScale = 1.0 / kMeterFieldRadius;
constexpr double kDiscHorizontalScale = 1.12;
constexpr double kDiscRightOffset = 0.045;
std::uint32_t Pack(const radar::Rgba8& c) noexcept{return std::uint32_t(c.r)|(std::uint32_t(c.g)<<8)|(std::uint32_t(c.b)<<16)|(std::uint32_t(c.a)<<24);}
radar::Rgba8 Unpack(std::uint32_t c) noexcept{return {std::uint8_t(c),std::uint8_t(c>>8),std::uint8_t(c>>16),std::uint8_t(c>>24)};}

struct ThirdMeterReadbackState {
 radar::D3D11PixelReadback readback;
 std::vector<std::uint8_t> pixels;
 std::uint64_t frameId=0,lastAcceptedFrameId=0;
 std::size_t cropSize=0,cropLeft=0,cropTop=0;
 std::uint64_t candidateKey=0;
 bool hasCandidate=false;
 bool hasAnchor=false;
 std::size_t anchorColumn=0,anchorRow=0;
 unsigned stableFrames=0,missingFrames=0;
 double value=0.0;
 bool hasValue=false;
};
ThirdMeterReadbackState thirdMeterReadback;

void ResetThirdMeterReadback() noexcept {
 thirdMeterReadback.readback.Reset();
 thirdMeterReadback.pixels.clear();
 thirdMeterReadback.frameId=0;
 thirdMeterReadback.lastAcceptedFrameId=0;
 thirdMeterReadback.cropSize=0;
 thirdMeterReadback.cropLeft=thirdMeterReadback.cropTop=0;
 thirdMeterReadback.candidateKey=0;
 thirdMeterReadback.hasCandidate=false;
 thirdMeterReadback.hasAnchor=false;
 thirdMeterReadback.anchorColumn=thirdMeterReadback.anchorRow=0;
 thirdMeterReadback.stableFrames=0;
 thirdMeterReadback.missingFrames=0;
 thirdMeterReadback.value=0.0;
 thirdMeterReadback.hasValue=false;
}

bool UpdateThirdMeterSample(
 ID3D11Device* device,ID3D11DeviceContext* context,ID3D11Texture2D* source,
 double centerX,double centerY,double mapRadius,
 const radar::MeterColorCandidate* candidates,std::size_t candidateCount,
 double& normalizedValue) noexcept {
 normalizedValue=0.0;
 const auto returnCurrentValue=[&]() noexcept {
  const bool fresh=thirdMeterReadback.hasValue&&radar::IsMeterPixelSampleFresh(
   thirdMeterReadback.frameId,thirdMeterReadback.lastAcceptedFrameId,30);
  if(!fresh)thirdMeterReadback.hasValue=false;
  normalizedValue=thirdMeterReadback.hasValue?thirdMeterReadback.value:0.0;
  return thirdMeterReadback.hasValue;
 };
 if(!device||!context||!source||!std::isfinite(centerX)||!std::isfinite(centerY)||
    !std::isfinite(mapRadius)||mapRadius<=0.0||candidates==nullptr||
    candidateCount==0||candidateCount>8)return returnCurrentValue();
 for(std::size_t i=0;i<candidateCount;++i)
  if(candidates[i].color.a==0)return returnCurrentValue();
 D3D11_TEXTURE2D_DESC desc{};source->GetDesc(&desc);
 const double diameter=mapRadius*2.0;
 if(!std::isfinite(diameter)||diameter<16.0||
    diameter>static_cast<double>(std::numeric_limits<UINT>::max()))return returnCurrentValue();
 const std::size_t cropSize=static_cast<std::size_t>(std::llround(diameter));
 if(cropSize==0||cropSize>desc.Width||cropSize>desc.Height||
    cropSize>std::numeric_limits<std::size_t>::max()/cropSize/4)return returnCurrentValue();
 const double leftValue=centerX-static_cast<double>(cropSize)*0.5;
 const double topValue=centerY-static_cast<double>(cropSize)*0.5;
 if(leftValue<0.0||topValue<0.0)return returnCurrentValue();
 const std::size_t left=static_cast<std::size_t>(std::floor(leftValue));
 const std::size_t top=static_cast<std::size_t>(std::floor(topValue));
 if(left>desc.Width-cropSize||top>desc.Height-cropSize)return returnCurrentValue();

 if(thirdMeterReadback.cropSize!=cropSize||
    thirdMeterReadback.cropLeft!=left||thirdMeterReadback.cropTop!=top) {
  thirdMeterReadback.readback.Reset();
  thirdMeterReadback.pixels.clear();
  thirdMeterReadback.cropSize=cropSize;
  thirdMeterReadback.cropLeft=left;
  thirdMeterReadback.cropTop=top;
  thirdMeterReadback.frameId=0;
  thirdMeterReadback.lastAcceptedFrameId=0;
  thirdMeterReadback.hasAnchor=false;
  thirdMeterReadback.stableFrames=0;
  thirdMeterReadback.missingFrames=0;
  thirdMeterReadback.value=0.0;
  thirdMeterReadback.hasValue=false;
 }
 // Key the entire candidate palette. Underwater air uses both its
 // normal light-blue fill and the original low-air red warning fill.
 std::uint64_t key=14695981039346656037ULL;
 key^=static_cast<std::uint64_t>(candidateCount);
 key*=1099511628211ULL;
 for(std::size_t i=0;i<candidateCount;++i) {
  key^=Pack(candidates[i].color);
  key*=1099511628211ULL;
 }
 if(!thirdMeterReadback.hasCandidate||thirdMeterReadback.candidateKey!=key) {
  thirdMeterReadback.candidateKey=key;
  thirdMeterReadback.hasCandidate=true;
  thirdMeterReadback.hasAnchor=false;
  thirdMeterReadback.stableFrames=0;
  thirdMeterReadback.missingFrames=0;
  thirdMeterReadback.lastAcceptedFrameId=0;
  thirdMeterReadback.value=0.0;
  thirdMeterReadback.hasValue=false;
 }
 const std::size_t requiredBytes=cropSize*cropSize*4;
 if(thirdMeterReadback.pixels.size()!=requiredBytes) {
  try { thirdMeterReadback.pixels.resize(requiredBytes); }
  catch(...) { return returnCurrentValue(); }
 }

 radar::D3D11ReadbackResult readbackResult{};
 if(thirdMeterReadback.readback.TryReadback(context,
    thirdMeterReadback.pixels.data(),cropSize*4,requiredBytes,readbackResult) &&
    readbackResult.width==cropSize&&readbackResult.height==cropSize&&
    readbackResult.frameId<=thirdMeterReadback.frameId&&
    thirdMeterReadback.frameId-readbackResult.frameId<=30) {
  const radar::PixelBufferView image{
   thirdMeterReadback.pixels.data(),readbackResult.width,readbackResult.height,
   readbackResult.rowPitchBytes,readbackResult.channelOrder};
  const std::size_t maximumFillWidth=std::clamp<std::size_t>(
   static_cast<std::size_t>(std::llround(43.0*static_cast<double>(cropSize)/142.0)),
   1,cropSize);
  const std::size_t minimumMatches=std::max<std::size_t>(2,(cropSize*2)/142);
  const radar::MeterPixelSampleConfig config{
   {0,0,cropSize,cropSize},maximumFillWidth,minimumMatches,20,2};
  radar::MeterPixelSample sample{};
  if(radar::SampleHorizontalMeter(image,config,candidates,candidateCount,sample)) {
   if(sample.matchedPixelCount==0) {
    if(thirdMeterReadback.hasAnchor&&thirdMeterReadback.stableFrames>=3) {
     if(radar::AdvanceMissingMeterSampleCount(thirdMeterReadback.missingFrames,3)) {
      thirdMeterReadback.value=0.0;
      thirdMeterReadback.hasValue=true;
      thirdMeterReadback.lastAcceptedFrameId=readbackResult.frameId;
     }
    }
   } else {
    thirdMeterReadback.missingFrames=0;
    if(sample.fillHeight>=2&&sample.confidence>=0.45&&
       sample.rawRunWidth<=maximumFillWidth+4) {
     const auto withinTwo=[](std::size_t a,std::size_t b) noexcept {
      return a>b?a-b<=2:b-a<=2;
     };
     const bool sameAnchor=thirdMeterReadback.hasAnchor&&
      withinTwo(sample.fillStartColumn,thirdMeterReadback.anchorColumn)&&
      withinTwo(sample.fillStartRow,thirdMeterReadback.anchorRow);
     if(sameAnchor) {
      if(thirdMeterReadback.stableFrames<1000)++thirdMeterReadback.stableFrames;
     } else {
      thirdMeterReadback.anchorColumn=sample.fillStartColumn;
      thirdMeterReadback.anchorRow=sample.fillStartRow;
      thirdMeterReadback.hasAnchor=true;
      thirdMeterReadback.stableFrames=1;
     }
     if(thirdMeterReadback.stableFrames>=3) {
      thirdMeterReadback.value=sample.normalizedValue;
      thirdMeterReadback.hasValue=true;
      thirdMeterReadback.lastAcceptedFrameId=readbackResult.frameId;
     }
    }
   }
  }
 }

 const D3D11_BOX box{
  static_cast<UINT>(left),static_cast<UINT>(top),0,
  static_cast<UINT>(left+cropSize),static_cast<UINT>(top+cropSize),1};
 thirdMeterReadback.readback.Queue(device,context,source,box,++thirdMeterReadback.frameId);
 return returnCurrentValue();
}

void OnPresent(void* opaque) noexcept{
 if(!registrationRequested.load(std::memory_order_acquire)) {
  sampledAbilityValid.store(false,std::memory_order_release);
  return;
 }
 sampledAbilityValid.store(false,std::memory_order_release);
 callbackInvoked.store(true,std::memory_order_release);
 const std::uint64_t nowMs=GetTickCount64();
 const std::uint64_t publishedAt=statePublishedAtMs.load(std::memory_order_acquire);
 const bool stateFresh=IsOverlayStateFresh(nowMs,publishedAt,kMaximumOverlayStateAgeMs);
 const bool gameplayVisible=visible.load(std::memory_order_acquire);
 const bool hasDiscArtwork=discArtworkAvailable.load(std::memory_order_acquire);
 if(!ShouldRenderMaskedOverlay(stateFresh,gameplayVisible,hasDiscArtwork)||!opaque) {
  if(thirdMeterReadback.cropSize!=0)ResetThirdMeterReadback();
  sampledAbilityValid.store(false,std::memory_order_release);
  return;
 }
 auto* chain=static_cast<IDXGISwapChain*>(opaque); DXGI_SWAP_CHAIN_DESC sd{};
 if(FAILED(chain->GetDesc(&sd))||!sd.OutputWindow||!sd.BufferDesc.Width||!sd.BufferDesc.Height)return;
 ComPtr<ID3D11Device> device;
 if(FAILED(chain->GetDevice(__uuidof(ID3D11Device),reinterpret_cast<void**>(device.GetAddressOf())))||!device)return;
 if(rendererDevice.Get()!=device.Get()){
  renderer.Reset();rendererDevice=device;initAttempted=false;ResetThirdMeterReadback();
 }
 ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(context.GetAddressOf());if(!context)return;
 if(!renderer.IsInitialized()){
  if(initAttempted)return;
  std::lock_guard<std::mutex> lock(maskImageMutex);
  if(!maskImage.HasUsableDiscMask())return;
  initAttempted=true;
  if(!renderer.Initialize(device.Get(),context.Get(),maskImage))return;
 }
 ComPtr<ID3D11Texture2D> back;
 if(FAILED(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(back.GetAddressOf())))||!back)return;
 ComPtr<ID3D11RenderTargetView> target;
 if(FAILED(device->CreateRenderTargetView(back.Get(),nullptr,target.GetAddressOf()))||!target)return;
 UINT n=1;D3D11_VIEWPORT vp{};context->RSGetViewports(&n,&vp);
 if(n!=1||!std::isfinite(vp.Width)||!std::isfinite(vp.Height)||vp.Width<=0||vp.Height<=0)return;
 // User-provided gameplay minimap_mask: align L/B, pos .020/.032, size .111/.159.
 constexpr double x=.020,y=.032,w=.111,h=.159;
 const double cx=(x+w*.5)*vp.Width,cy=(1.0-y-h*.5)*vp.Height;
 const double mapRadius=std::min(w*vp.Width,h*vp.Height)*.5;
 const double radius=mapRadius*kDiscToMapRadiusScale;
 if(!std::isfinite(mapRadius)||!std::isfinite(radius)||radius<12.0)return;
 radar::RingBandGeometry band{};if(!radar::BuildRingBandGeometry(kMeterFieldRadius,kMeterFieldRadius,band))return;
 const double hv=double(healthRatio.load(std::memory_order_relaxed))/10000.0;
 const double av=double(armorRatio.load(std::memory_order_relaxed))/10000.0;
 const bool airContext=underwaterMeterActive.load(std::memory_order_acquire);
 const radar::Rgba8 baseThirdColor=Unpack(abilityColor.load(std::memory_order_relaxed));
 const radar::Rgba8 airWarning=Unpack(airWarningColor.load(std::memory_order_relaxed));
 const double publishedThird=
  double(thirdSegmentRatio.load(std::memory_order_relaxed))/10000.0;
 double sampledAbility=0.0;
 bool hasAbilitySample=false;
 if(airContext) {
  if(thirdMeterReadback.cropSize!=0)ResetThirdMeterReadback();
 } else {
  const radar::MeterColorCandidate abilityCandidate{baseThirdColor};
  hasAbilitySample=UpdateThirdMeterSample(
   device.Get(),context.Get(),back.Get(),vp.TopLeftX+cx,vp.TopLeftY+cy,
   mapRadius,&abilityCandidate,1,sampledAbility);
 }
 if(airContext||!hasAbilitySample) {
  sampledAbilityValid.store(false,std::memory_order_release);
 } else {
  sampledAbilityRatio.store(static_cast<std::uint32_t>(
   std::lround(std::clamp(sampledAbility,0.0,1.0)*10000.0)),
   std::memory_order_relaxed);
  sampledAbilityValid.store(true,std::memory_order_release);
 }
 const double tv=airContext?publishedThird:
  (hasAbilitySample?sampledAbility:publishedThird);
 const radar::Rgba8 renderedThirdColor=airContext
  ?radar::SelectAirMeterColor(tv,baseThirdColor,airWarning)
  :baseThirdColor;
 radar::RingRenderPlan plan{};
 if(!radar::BuildRingRenderPlan(band,{hv,av,tv},{1.0,1.0,1.0},.022,plan))return;
 radar::D3D11RingRenderStyle style{};
 style.meterColors={Unpack(healthColor.load()),Unpack(armorColor.load()),renderedThirdColor};
 style.separatorColor=Unpack(separatorColor.load());
 style.discTint={0,0,0,discArtworkAvailable.load(std::memory_order_acquire)?std::uint8_t(180):std::uint8_t(0)};
 radar::D3D11RingRenderSettings settings{};
 settings.centerX=cx+radius*kDiscRightOffset;settings.centerY=cy;
 settings.pixelsPerUnit=radius;settings.discTextureRadius=1.0;
 settings.horizontalScale=kDiscHorizontalScale;
 settings.elapsedSeconds=double(GetTickCount64())/1000.0;
 settings.enableWaveEffect=waveEffectEnabled.load(std::memory_order_acquire);
 settings.subdivisionsAcrossBand=48;settings.subdivisionsPerFullCircle=256;
 renderer.Render(target.Get(),plan,style,settings);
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
 renderer.Reset();rendererDevice.Reset();initAttempted=false;ResetThirdMeterReadback();
 {std::lock_guard<std::mutex> lock(maskImageMutex);maskImage={};}
 discArtworkAvailable.store(false,std::memory_order_release);
 sampledAbilityRatio.store(0,std::memory_order_relaxed);
 sampledAbilityValid.store(false,std::memory_order_release);
 visible.store(false,std::memory_order_release);
 statePublishedAtMs.store(0,std::memory_order_release);
}
void PublishRadarOverlayState(bool show,double h,double a,double third,const radar::Rgba8& hc,const radar::Rgba8& ac,const radar::Rgba8& yc,const radar::Rgba8& oc,bool isUnderwater,const radar::Rgba8& airWarning) noexcept{
 const auto ratio=[](double v) noexcept -> std::uint32_t{return std::isfinite(v)?std::uint32_t(std::lround(std::clamp(v,0.0,1.0)*10000.0)):0;};
 healthRatio.store(ratio(h),std::memory_order_relaxed);armorRatio.store(ratio(a),std::memory_order_relaxed);thirdSegmentRatio.store(ratio(third),std::memory_order_relaxed);
 healthColor.store(Pack(hc),std::memory_order_relaxed);armorColor.store(Pack(ac),std::memory_order_relaxed);
 abilityColor.store(Pack(yc),std::memory_order_relaxed);separatorColor.store(Pack(oc),std::memory_order_relaxed);
 airWarningColor.store(Pack(airWarning),std::memory_order_relaxed);
 underwaterMeterActive.store(isUnderwater,std::memory_order_release);
 statePublishedAtMs.store(GetTickCount64(),std::memory_order_release);
 visible.store(show,std::memory_order_release);
}
void SetRadarWaveEffectEnabled(bool enabled) noexcept{waveEffectEnabled.store(enabled,std::memory_order_release);}
void SetRadarOverlayMaskImage(assets::Rgba8Image&& image,bool hasDiscArtwork) noexcept{
 std::lock_guard<std::mutex> lock(maskImageMutex);maskImage=std::move(image);
 discArtworkAvailable.store(hasDiscArtwork,std::memory_order_release);
}
bool IsRadarOverlayCallbackRegistrationRequested() noexcept{return registrationRequested.load(std::memory_order_acquire);}
bool WasRadarOverlayCallbackInvoked() noexcept{return callbackInvoked.load(std::memory_order_acquire);}
bool GetRadarOverlayAbilitySample(double& normalizedValue) noexcept {
 normalizedValue=0.0;
 if(!sampledAbilityValid.load(std::memory_order_acquire))return false;
 normalizedValue=double(sampledAbilityRatio.load(std::memory_order_relaxed))/10000.0;
 return true;
}
}