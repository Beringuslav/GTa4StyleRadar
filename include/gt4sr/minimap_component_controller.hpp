#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace gt4sr::runtime {
struct MinimapComponentLayout { double posX=0.0,posY=0.0,sizeX=0.0,sizeY=0.0; };
inline bool BuildExpandedBigmapComponentLayout(
 double viewportWidth,double viewportHeight,double originalPosX,double originalPosY,
 double originalSizeX,double originalSizeY,double discCenterX,double discCenterY,
 double discRadius,MinimapComponentLayout& output) noexcept {
 output={};
 if(!std::isfinite(viewportWidth)||!std::isfinite(viewportHeight)||
    !std::isfinite(originalPosX)||!std::isfinite(originalPosY)||
    !std::isfinite(originalSizeX)||!std::isfinite(originalSizeY)||
    !std::isfinite(discCenterX)||!std::isfinite(discCenterY)||
    !std::isfinite(discRadius)||viewportWidth<=0.0||viewportHeight<=0.0||
    originalSizeX<=0.0||originalSizeY<=0.0||discRadius<=0.0)return false;
 const double widthPixels=originalSizeX*viewportWidth;
 const double heightPixels=originalSizeY*viewportHeight;
 const double diagonal=std::hypot(widthPixels,heightPixels);
 const double diameter=discRadius*2.0;
 if(!std::isfinite(diagonal)||diagonal<=0.0||!std::isfinite(diameter)||diameter<=0.0)return false;
 const double scale=std::min(1.0,diameter/diagonal);
 MinimapComponentLayout candidate{};
 candidate.sizeX=originalSizeX*scale;
 candidate.sizeY=originalSizeY*scale;
 candidate.posX=discCenterX/viewportWidth-candidate.sizeX*0.5;
 candidate.posY=1.0-discCenterY/viewportHeight-candidate.sizeY*0.5;
 if(!std::isfinite(candidate.posX)||!std::isfinite(candidate.posY)||
    !std::isfinite(candidate.sizeX)||!std::isfinite(candidate.sizeY)||
    candidate.sizeX<=0.0||candidate.sizeY<=0.0)return false;
 output=candidate;return true;
}
struct MinimapComponentSnapshot { MinimapComponentLayout bigmap{},bigmapMask{},bigmapBlur{}; };
enum class MinimapComponentStatus { NotInitialized,Available,PatternUnavailable,PatternAmbiguous,TargetInvalid,ComponentsInvalid,WriteFailed };
class MinimapComponentController {
public:
 static constexpr unsigned EntryCount=11;
 ~MinimapComponentController();
 bool Initialize() noexcept;
 bool IsAvailable() const noexcept;
 bool ApplyExpanded(double viewportWidth,double viewportHeight,double discCenterX,double discCenterY,
  double discRadius,MinimapComponentLayout& applied) noexcept;
 void Restore() noexcept;
 const MinimapComponentSnapshot& Snapshot() const noexcept;
 MinimapComponentStatus Status() const noexcept;
 static const char* StatusName(MinimapComponentStatus status) noexcept;
private:
 std::uintptr_t arrayAddress_=0,bigmapAddress_=0;
 MinimapComponentStatus status_=MinimapComponentStatus::NotInitialized;
 MinimapComponentLayout originalBigmap_{},lastApplied_{};
 MinimapComponentSnapshot snapshot_{};
 bool applied_=false;
};
}
