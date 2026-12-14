#include "AlderWinterFM.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main(){
    using namespace AlderWinterFM;
    constexpr int Rate=24000;
    double peak=0.,power[2]={},difference=0.;
    for(int i=0;i<70*Rate;++i){
        const double t=double(i)/Rate;
        const double signal=Sample(t);
        assert(std::isfinite(signal));
        if(peak<std::abs(signal))peak=std::abs(signal);
        power[i/(35*Rate)]+=signal*signal;
        if(i%719==0){
            assert(signal==Sample(t)); // no resets when joining mid-song
            difference+=std::abs(signal-Sample(t+35.));
        }
    }
    assert(peak<.4&&difference>35.);
    for(const double p:power){
        const double rms=std::sqrt(p/(35.*Rate));
        assert(rms>.018&&rms<.09);
    }
    assert(Sample(70.)==Sample(0.));
    auto Level=[](double hz){
        FReceiver radio;
        double sum=0.;
        for(int i=0;i<24000;++i){
            const double speech=.37*std::sin(TwoPi*hz*i/12000.);
            const double heard=radio.Voice(float(speech));
            if(i>=12000)sum+=heard*heard;
        }
        return std::sqrt(sum/12000.);
    };
    const double band=Level(900.);
    assert(Level(64.)<band*.52&&Level(5300.)<band*.55);
    assert(Level(0.)>.004&&Level(0.)<.012); // squelch hiss
    std::puts("Winter radio loop, mix level and voice filtering passed.");
}
