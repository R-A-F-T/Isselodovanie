#include "AlderSnowMask.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace AlderWiper;
    struct Pane {double Width,Height,Rake,Driver,Header=0.;};
    const Pane fleet[]={{81,54,32,-32.5},{82.5,43,56,-32.5,7},{83,44,58,-32.5,7},
        {84,49,75,-32.5,7},{90,53,34,-32.5},{88,56,65,-32.5,2},{88,42,89,32.5,8},
        {97,69,31,-42,21},{86,50,47,-40,8},{87,49,51,35}};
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
    std::puts("Wiper geometry and frost masks passed on 10 windscreens.");
}
