#include "gt4sr/minimap_component_controller.hpp"
#include "gt4sr/bigmap_state_reader.hpp"
#include "gt4sr/build_identity.hpp"
#include "gt4sr/pattern_scan.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstring>
namespace gt4sr::runtime {
namespace {
struct MinimapData {
 char name[100]; float posX,posY,sizeX,sizeY; char alignX,alignY,padding[2];
};
static_assert(sizeof(MinimapData)==0x78,"Unexpected frontend minimap entry size");
static_assert(offsetof(MinimapData,posX)==100,"Unexpected frontend minimap posX offset");
static_assert(offsetof(MinimapData,alignX)==116,"Unexpected frontend minimap alignment offset");
constexpr std::size_t kEntryBytes=sizeof(MinimapData)*MinimapComponentController::EntryCount;
using Entries=std::array<MinimapData,MinimapComponentController::EntryCount>;
bool ReadEntries(std::uintptr_t address,Entries& entries) noexcept {
 SIZE_T bytes=0;
 return address&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),
  entries.data(),kEntryBytes,&bytes)&&bytes==kEntryBytes;
}
bool Plausible(const MinimapData& e) noexcept {
 if(e.name[0]=='\0'||!std::memchr(e.name,'\0',sizeof(e.name)))return false;
 return std::isfinite(e.posX)&&std::isfinite(e.posY)&&std::isfinite(e.sizeX)&&std::isfinite(e.sizeY)&&
  std::abs(e.posX)<=2.0f&&std::abs(e.posY)<=2.0f&&e.sizeX>=0.0f&&e.sizeX<=2.0f&&e.sizeY>=0.0f&&e.sizeY<=2.0f;
}
int Find(const Entries& entries,const char* name) noexcept {
 for(std::size_t i=0;i<entries.size();++i)if(_stricmp(entries[i].name,name)==0)return int(i);
 return -1;
}
MinimapComponentLayout Layout(const MinimapData& e) noexcept {return {e.posX,e.posY,e.sizeX,e.sizeY};}
bool Same(const MinimapComponentLayout& a,const MinimapComponentLayout& b) noexcept {
 constexpr double e=0.000001;
 return std::abs(a.posX-b.posX)<=e&&std::abs(a.posY-b.posY)<=e&&
  std::abs(a.sizeX-b.sizeX)<=e&&std::abs(a.sizeY-b.sizeY)<=e;
}
bool Writable(DWORD p) noexcept {
 const DWORD b=p&0xFFu;
 return b==PAGE_READWRITE||b==PAGE_WRITECOPY||b==PAGE_EXECUTE_READWRITE||b==PAGE_EXECUTE_WRITECOPY;
}
}
MinimapComponentController::~MinimapComponentController(){Restore();}
bool MinimapComponentController::Initialize() noexcept {
 if(IsAvailable())return true;
 if(applied_&&arrayAddress_&&bigmapAddress_)return false;
 arrayAddress_=bigmapAddress_=0;status_=MinimapComponentStatus::NotInitialized;
 static constexpr std::uint8_t bytes[]={
  0x48,0x8D,0x54,0x24,0x38,0x41,0xB8,0x64,0x00,0x00,0x00,
  0x48,0x8B,0x48,0x08,0x48,0x8D,0x05,0,0,0,0
 };
 constexpr BytePatternView pattern{bytes,"xxxxxxxxxxxxxxxxxx????",sizeof(bytes)};
 const auto scan=ScanMainModuleText(pattern);
 if(!scan.valid||scan.matchCount==0){status_=MinimapComponentStatus::PatternUnavailable;return false;}
 if(!scan.IsUnique()){status_=MinimapComponentStatus::PatternAmbiguous;return false;}
 PeSectionView text{};PeImageIdentity identity{};
 if(!ReadMainModuleSection(".text",text)||!ReadMainModuleIdentity(identity)){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 constexpr std::size_t displacement=18,required=displacement+sizeof(std::int32_t);
 if(scan.firstOffset>text.size||required>text.size-scan.firstOffset){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 const auto* match=text.data+scan.firstOffset;std::uintptr_t target=0;
 if(!ResolveRipRelativeTarget(match,text.size-scan.firstOffset,displacement,
  reinterpret_cast<std::uintptr_t>(match),target)){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 HMODULE main=GetModuleHandleW(nullptr);PeSectionView data{};
 if(!main||!FindPeSection(reinterpret_cast<const std::uint8_t*>(main),identity.sizeOfImage,".data",data)||
  (data.characteristics&0x80000000u)==0){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 const auto begin=reinterpret_cast<std::uintptr_t>(data.data);
 if(target<begin||target-begin>data.size||kEntryBytes>data.size-(target-begin)){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 MEMORY_BASIC_INFORMATION mi{};
 if(!VirtualQuery(reinterpret_cast<const void*>(target),&mi,sizeof(mi))||mi.State!=MEM_COMMIT||
  mi.Type!=MEM_IMAGE||mi.AllocationBase!=main||!Writable(mi.Protect)){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 const auto regionEnd=reinterpret_cast<std::uintptr_t>(mi.BaseAddress)+mi.RegionSize;
 if(target>regionEnd||kEntryBytes>regionEnd-target){
  status_=MinimapComponentStatus::TargetInvalid;return false;
 }
 Entries entries{};
 if(!ReadEntries(target,entries)){status_=MinimapComponentStatus::TargetInvalid;return false;}
 for(const auto& e:entries)if(!Plausible(e)){status_=MinimapComponentStatus::ComponentsInvalid;return false;}
 const int bi=Find(entries,"bigmap"),mask=Find(entries,"bigmap_mask"),blur=Find(entries,"bigmap_blur");
 if(bi<0||mask<0||blur<0||entries[bi].sizeX<=0||entries[bi].sizeY<=0||
  entries[mask].sizeX<=0||entries[mask].sizeY<=0||entries[blur].sizeX<=0||entries[blur].sizeY<=0){
  status_=MinimapComponentStatus::ComponentsInvalid;return false;
 }
 arrayAddress_=target;bigmapAddress_=target+std::uintptr_t(bi)*sizeof(MinimapData);
 originalBigmap_=Layout(entries[bi]);snapshot_.bigmap=originalBigmap_;
 snapshot_.bigmapMask=Layout(entries[mask]);snapshot_.bigmapBlur=Layout(entries[blur]);
 status_=MinimapComponentStatus::Available;return true;
}
bool MinimapComponentController::IsAvailable() const noexcept {
 return status_==MinimapComponentStatus::Available&&arrayAddress_&&bigmapAddress_;
}
bool MinimapComponentController::ApplyExpanded(double vw,double vh,double cx,double cy,double radius,
 MinimapComponentLayout& applied) noexcept {
 applied={};if(!IsAvailable())return false;
 MinimapComponentLayout target{};
 if(!BuildExpandedBigmapComponentLayout(vw,vh,originalBigmap_.posX,originalBigmap_.posY,
  originalBigmap_.sizeX,originalBigmap_.sizeY,cx,cy,radius,target))return false;
 Entries entries{};if(!ReadEntries(arrayAddress_,entries)){status_=MinimapComponentStatus::TargetInvalid;return false;}
 const int index=Find(entries,"bigmap");if(index<0){status_=MinimapComponentStatus::ComponentsInvalid;return false;}
 if(!Same(Layout(entries[index]),target)){
  const float values[4]={float(target.posX),float(target.posY),float(target.sizeX),float(target.sizeY)};
  SIZE_T written=0;
  if(!WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(bigmapAddress_+offsetof(MinimapData,posX)),
   values,sizeof(values),&written)||written!=sizeof(values)){status_=MinimapComponentStatus::WriteFailed;return false;}
 }
 lastApplied_=target;applied_=true;applied=target;return true;
}
void MinimapComponentController::Restore() noexcept {
 if(!applied_||!arrayAddress_||!bigmapAddress_)return;
 Entries entries{};
 if(ReadEntries(arrayAddress_,entries)){
  const int index=Find(entries,"bigmap");
  if(index>=0&&Same(Layout(entries[index]),lastApplied_)){
   const float values[4]={float(originalBigmap_.posX),float(originalBigmap_.posY),
    float(originalBigmap_.sizeX),float(originalBigmap_.sizeY)};
   SIZE_T written=0;
   if(!WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(bigmapAddress_+offsetof(MinimapData,posX)),
    values,sizeof(values),&written)||written!=sizeof(values))status_=MinimapComponentStatus::WriteFailed;
  }
 }
 applied_=false;
}
const MinimapComponentSnapshot& MinimapComponentController::Snapshot() const noexcept{return snapshot_;}
MinimapComponentStatus MinimapComponentController::Status() const noexcept{return status_;}
const char* MinimapComponentController::StatusName(MinimapComponentStatus s) noexcept {
 switch(s){
 case MinimapComponentStatus::NotInitialized:return "not_initialized";
 case MinimapComponentStatus::Available:return "available";
 case MinimapComponentStatus::PatternUnavailable:return "pattern_unavailable";
 case MinimapComponentStatus::PatternAmbiguous:return "pattern_ambiguous";
 case MinimapComponentStatus::TargetInvalid:return "target_invalid";
 case MinimapComponentStatus::ComponentsInvalid:return "components_invalid";
 case MinimapComponentStatus::WriteFailed:return "write_failed";
 default:return "unknown";
 }
}
}
