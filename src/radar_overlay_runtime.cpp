#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/d3d11_ring_renderer.hpp"
#include "gt4sr/ring_geometry.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"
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
std::atomic<std::uint32_t> healthRatio{0},armorRatio{0},thirdSegmentRatio{0},healthColor{0},armorColor{0},abilityColor{0},separatorColor{0};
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
void OnPresent(void* opaque) noexcept{
 if(!registrationRequested.load(std::memory_order_acquire))return;
 callbackInvoked.store(true,std::memory_order_release);
 const std::uint64_t nowMs=GetTickCount64();
 const std::uint64_t publishedAt=statePublishedAtMs.load(std::memory_order_acquire);
 if(!IsOverlayStateFresh(nowMs,publishedAt,kMaximumOverlayStateAgeMs)||
    !visible.load(std::memory_order_acquire)||!opaque)return;
 auto* chain=static_cast<IDXGISwapChain*>(opaque); DXGI_SWAP_CHAIN_DESC sd{};
 if(FAILED(chain->GetDesc(&sd))||!sd.OutputWindow||!sd.BufferDesc.Width||!sd.BufferDesc.Height)return;
 ComPtr<ID3D11Device> device;
 if(FAILED(chain->GetDevice(__uuidof(ID3D11Device),reinterpret_cast<void**>(device.GetAddressOf())))||!device)return;
 if(rendererDevice.Get()!=device.Get()){renderer.Reset();rendererDevice=device;initAttempted=false;}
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
 const double radius=std::min(w*vp.Width,h*vp.Height)*.5*kDiscToMapRadiusScale;
 if(!std::isfinite(radius)||radius<12.0)return;
 radar::RingBandGeometry band{};if(!radar::BuildRingBandGeometry(kMeterFieldRadius,kMeterFieldRadius,band))return;
 const double hv=double(healthRatio.load(std::memory_order_relaxed))/10000.0;
 const double av=double(armorRatio.load(std::memory_order_relaxed))/10000.0;
 const double tv=double(thirdSegmentRatio.load(std::memory_order_relaxed))/10000.0;
 // The third segment is air underwater; special ability remains unresolved.
 radar::RingRenderPlan plan{};
 if(!radar::BuildRingRenderPlan(band,{hv,av,tv},{1.0,1.0,1.0},.022,plan))return;
 radar::D3D11RingRenderStyle style{};
 style.meterColors={Unpack(healthColor.load()),Unpack(armorColor.load()),Unpack(abilityColor.load())};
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
 renderer.Reset();rendererDevice.Reset();initAttempted=false;
 {std::lock_guard<std::mutex> lock(maskImageMutex);maskImage={};}
 discArtworkAvailable.store(false,std::memory_order_release);
 visible.store(false,std::memory_order_release);
 statePublishedAtMs.store(0,std::memory_order_release);
}
void PublishRadarOverlayState(bool show,double h,double a,double third,const radar::Rgba8& hc,const radar::Rgba8& ac,const radar::Rgba8& yc,const radar::Rgba8& oc) noexcept{
 const auto ratio=[](double v) noexcept -> std::uint32_t{return std::isfinite(v)?std::uint32_t(std::lround(std::clamp(v,0.0,1.0)*10000.0)):0;};
 healthRatio.store(ratio(h),std::memory_order_relaxed);armorRatio.store(ratio(a),std::memory_order_relaxed);thirdSegmentRatio.store(ratio(third),std::memory_order_relaxed);
 healthColor.store(Pack(hc),std::memory_order_relaxed);armorColor.store(Pack(ac),std::memory_order_relaxed);
 abilityColor.store(Pack(yc),std::memory_order_relaxed);separatorColor.store(Pack(oc),std::memory_order_relaxed);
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
}