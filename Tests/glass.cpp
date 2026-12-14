#include "AlderSnowMask.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main(){
    using namespace AlderWiper;
    struct Pane {double Width,Height,Rake,Driver,Header=0.;};
    const Pane fleet[]={{81,54,32,-32.5},{82.5,43,56,-32.5,7},{83,44,58,-32.5,7},
        {84,49,75,-32.5,7},{90,53,34,-32.5},{88,56,65,-32.5,2},{88,42,89,32.5,8},
        {97,69,31,-42,21},{86,50,47,-40,8},{87,52,51,35}};
    for(const Pane& pane:fleet){
        const double len=std::hypot(pane.Height,pane.Rake)*(1.-pane.Header/pane.Height)-4.;
        int wiped=0,stuck=0,impact=0,lifted=0;
        for(int i=0;i<=76;++i)for(int j=0;j<=32;++j){
            const double u=i/76.,v=j/32.;
            const double x=(2.*u-1.)*pane.Width*(.921-.126*v);
            const auto grain=Sample(u,v,x,len,pane.Width,.53);
            assert(Alpha(grain,{0,0,0,0,0,0})==0.);
            const double heavy=Alpha(grain,{1,1,0,0,0,0});
            double previous=heavy;
            for(int step=0;step<=20;++step){
                const double coat=Alpha(grain,{1,1,1,step*.05,0,0});
                assert(coat>=0.&&coat<=1.&&coat<=previous);
                previous=coat;
            }
            if(grain.FirstPass>1.){assert(previous==heavy);++stuck;}
            else if(grain.FirstPass<.98){
                assert(previous>0.); // rubber leaves ice on the glass
                assert(Alpha(grain,{1,0,1,1,0,0})==0.);
                ++wiped;
            }
            if(Impact(x-pane.Driver*.77,len*(v-.52),grain.Noise)>.5){
                ++impact;
                assert(Alpha(grain,{0,0,1,1,1,0})>.5);
                if(Alpha(grain,{0,0,1,1,1,1})<.03)++lifted;
            }
        }
        assert(wiped>1000&&stuck>360&&impact>12&&lifted>impact*.8);
        const auto sight=Sample(.5,.46,pane.Driver,len,pane.Width,.2);
        assert(sight.FirstPass>0.&&sight.FirstPass<.98);
        assert(Alpha(sight,{1,1,1,1,0,0})<.06);
    }
    const Crystal returnStroke{.35,.04,.47,.8};
    assert(Alpha(returnStroke,{0,0,1,1,1,.8,.6})>.95);
    assert(Alpha(returnStroke,{0,0,1,1,1,.8,.2})==0.);
    assert(Alpha(returnStroke,{0,0,1,1,1,.8,.6},47.,3.)==0.);
    // Both seats can reach the same slanted pane. Yawing backwards, looking
    // past the side frame or into the dash must not wipe the opposite side.
    Point3D touch{};
    for(double side:{-32.5,32.5}){
        const Point3D eye{17.,side,116.};
        assert(ProjectFinger(eye,{1.,0.,0.},92.,91.,54.,32.,141.,81.,touch));
        assert(touch.Y==side&&touch.Z==116.);
        assert(std::abs(touch.X-(92.-25.*32./54.))<1.e-6);
        assert(!ProjectFinger(eye,{-1.,0.,0.},92.,91.,54.,32.,141.,81.,touch));
        assert(!ProjectFinger(eye,{.6,side>0.?.8:-.8,0.},92.,91.,54.,32.,141.,81.,touch));
        assert(!ProjectFinger(eye,{.6,0.,-.8},92.,91.,54.,32.,141.,81.,touch));
    }
    Point3D a{1.,-7.,3.},b{1.,7.,3.};
    assert(FingerWeight({1.,0.,3.},a,b)==1.);
    assert(FingerWeight({1.,-11.,3.},a,b)==0.);
    assert(FingerWeight(a,a,a)==1.);
    assert(FingerFade(-.1)==0.&&FingerFade(7.)==1.&&FingerFade(20.)==0.);
    // The inside stroke can remove condensation and ice. Packed snow and
    // an exterior snowball are unaffected until the blade reaches them.
    const Coating inside{0.,.9,0.,0.,0.,0.};
    const Coating outside{.82,.9,0.,0.,0.,0.};
    assert(DrawnAlpha(returnStroke,inside,0.,0.,.78,1.)==0.);
    assert(DrawnAlpha(returnStroke,inside,0.,0.,.78,0.)>.2);
    assert(DrawnAlpha(returnStroke,outside,0.,0.,.78,1.)==.82*returnStroke.Pack);
    assert(DrawnAlpha(returnStroke,{0.,1.,0.,0.,1.,0.},0.,0.,.8,1.)>.95);
    std::puts("Wiper geometry and frost masks passed on 10 windscreens.");
}
