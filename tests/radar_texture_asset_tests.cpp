#include "gt4sr/radar_texture_asset.hpp"
#include "gt4sr/ring_geometry.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
namespace { bool Check(bool v,const char* m){if(!v)std::cerr<<"FAIL: "<<m<<std::endl;return v;} }
int main(){
 const std::filesystem::path fixturePath(GT4SR_TEST_PNG_PATH);
 gt4sr::assets::Rgba8Image image;
 if(!Check(gt4sr::assets::LoadPngRgba8(fixturePath.wstring(),image),"WIC decodes PNG fixture")||
    !Check(image.IsValid()&&image.width==4&&image.height==4,"decoded dimensions are retained")||
    !Check(image.HasUsableAlphaMask(),"transparent and visible alpha are retained")) return 1;
 gt4sr::assets::Rgba8Image ring; ring.width=101; ring.height=101; ring.pixels.resize(101u*101u*4u,0);
 for(int y=0;y<101;++y) for(int x=0;x<101;++x){const double dx=x-50.0,dy=y-50.0,r=std::sqrt(dx*dx+dy*dy);const std::size_t o=(static_cast<std::size_t>(y)*101+x)*4;ring.pixels[o]=0;ring.pixels[o+1]=0;ring.pixels[o+2]=0;ring.pixels[o+3]=((r>=30.0&&r<=34.0)||(r>=41.0&&r<=45.0))?255:0;}
 double inner=0.0,outer=0.0;
 if(!Check(ring.HasUsableAlphaMask(),"black concentric contours on transparency are valid regardless of RGB")||
    !Check(ring.TryMeasureAlphaRingBandRatios(inner,outer),"meter field is measured from the gap between source-alpha contours")||
    !Check(inner>0.65&&inner<0.72,"inner field boundary follows the outer edge of the inner contour")||
    !Check(outer>0.79&&outer<0.85,"outer field boundary follows the inner edge of the outer contour")) return 1;
 gt4sr::assets::Rgba8Image singleContour=ring;
 for(int y=0;y<101;++y) for(int x=0;x<101;++x){const double dx=x-50.0,dy=y-50.0,r=std::sqrt(dx*dx+dy*dy);if(r>34.0){const std::size_t o=(static_cast<std::size_t>(y)*101+x)*4;singleContour.pixels[o+3]=0;}}
 double rejectedInner=0.0,rejectedOuter=0.0;
 if(!Check(!singleContour.TryMeasureAlphaRingBandRatios(rejectedInner,rejectedOuter),
    "a single decorative contour is not mistaken for the meter field")) return 1;
 gt4sr::assets::Rgba8Image canonicalRadardisc;
 if(!Check(gt4sr::assets::LoadPngRgba8(
        std::filesystem::path(GT4SR_TEST_RADARDISC_PATH).wstring(),canonicalRadardisc),
        "WIC decodes the canonical packaged radardisc artwork")||
    !Check(canonicalRadardisc.width==256&&canonicalRadardisc.height==256,
        "canonical radardisc dimensions remain 256 by 256")||
    !Check(canonicalRadardisc.HasUsableAlphaMask(),
        "canonical black ring on transparency has a usable alpha silhouette")) return 1;
 double canonicalInner=0.0,canonicalOuter=0.0;
 gt4sr::radar::RingBandGeometry canonicalBand{};
 if(!Check(canonicalRadardisc.TryMeasureAlphaRingBandRatios(canonicalInner,canonicalOuter),
        "canonical radardisc alpha silhouette yields annular radius ratios")||
    !Check(canonicalInner>0.87&&canonicalInner<0.90&&canonicalOuter>0.94&&canonicalOuter<0.98,
        "canonical radardisc measures the transparent meter field between its two authored contours")||
    !Check(gt4sr::radar::BuildRingBandGeometryFromRatios(
        canonicalInner,canonicalOuter,canonicalBand),
        "canonical radardisc ratios convert into valid runtime ring geometry")||
    !Check(std::fabs(canonicalBand.innerRadius-canonicalInner)<0.000001&&
        std::fabs(canonicalBand.outerRadius-canonicalOuter)<0.000001&&
        std::fabs(canonicalBand.thickness-(canonicalOuter-canonicalInner))<0.000001,
        "runtime band preserves the measured canonical gap boundaries"))
    return 1;
 gt4sr::assets::Rgba8Image alternateRadardisc;
 if(!Check(gt4sr::assets::LoadPngRgba8(
        std::filesystem::path(GT4SR_TEST_ALTERNATE_RADARDISC_PATH).wstring(),alternateRadardisc),
        "WIC decodes the alternate TLAD radardisc artwork")||
    !Check(alternateRadardisc.width==256&&alternateRadardisc.height==256,
        "alternate TLAD radardisc dimensions remain 256 by 256")||
    !Check(alternateRadardisc.HasUsableAlphaMask(),
        "alternate TLAD radardisc has a usable alpha mask")) return 1;
 double alternateInner=0.0,alternateOuter=0.0;
 gt4sr::radar::RingBandGeometry alternateBand{};
 if(!Check(alternateRadardisc.TryMeasureAlphaRingBandRatios(alternateInner,alternateOuter),
        "alternate TLAD alpha contours yield a measurable annular meter field")||
    !Check(std::isfinite(alternateInner)&&std::isfinite(alternateOuter)&&
        alternateInner>0.0&&alternateOuter>alternateInner&&alternateOuter<1.0,
        "alternate TLAD meter field has ordered finite radii")||
    !Check(gt4sr::radar::BuildRingBandGeometryFromRatios(
        alternateInner,alternateOuter,alternateBand),
        "alternate TLAD alpha ratios convert into valid runtime ring geometry")) return 1;
 std::cout<<"TLAD alpha geometry: inner="<<alternateInner<<", outer="<<alternateOuter<<std::endl;
 gt4sr::assets::Rgba8Image blackRgb=ring; for(std::size_t i=0;i<blackRgb.pixels.size();i+=4){blackRgb.pixels[i]=0;blackRgb.pixels[i+1]=0;blackRgb.pixels[i+2]=0;}
 double inner2=0.0,outer2=0.0;
 if(!Check(blackRgb.TryMeasureAlphaRingBandRatios(inner2,outer2)&&inner2==inner&&outer2==outer,"RGB values do not affect measured geometry")) return 1;
 gt4sr::assets::Rgba8Image invalid;
 if(!Check(!gt4sr::assets::LoadPngRgba8(L"",invalid),"empty asset path is rejected")||!Check(!invalid.IsValid(),"failed load clears output")) return 1;
 std::cout<<"All radar texture asset tests passed."<<std::endl; return 0;
}
