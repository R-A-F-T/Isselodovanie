#include "AlderDriveSound.h"
#include "AlderIma.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace AlderDriveSound;

struct Clip {
    std::vector<std::int16_t> pcm;
    explicit Clip(const std::string& name){
        std::ifstream in("Content/Audio/"+name+".wav",std::ios::binary);
        assert(in);
        const std::vector<std::uint8_t> data(std::istreambuf_iterator<char>(in),{});
        pcm.resize(AlderIma::SampleCount(data.data(),int(data.size())));
        assert(pcm.size()>Rate/4);
        assert(AlderIma::Decode(data.data(),int(data.size()),pcm.data(),int(pcm.size())));
    }
    float Read(double& head,double speed)const{
        assert(std::isfinite(head)&&head>=0.&&head<pcm.size()&&speed>=.48&&speed<2.);
        const auto i=std::size_t(head);
        const auto j=i+1<pcm.size()?i+1:0;
        const float sample=pcm[i]+float(head-i)*(pcm[j]-pcm[i]);
        head+=speed;
        if(head>=pcm.size())head-=pcm.size();
        return sample/32768.f;
    }
};

int main(){
    const Clip idle("classic"),mid("zhiguli"),high("rev"),coast("overrun");
    const FVoice lada{3370.f,4350.f,2.f,true};
    const FVoice skyline{3100.f,4650.f,3.f,false,false,true};
    FEngine motor;
    const auto play=[&](const FVoice& voice,int n,float cabin=1.f){
        double power=0.;
        for(int i=0;i<n;++i){
            const auto v=motor.Render(voice,idle,mid,high,coast,cabin,.27f,.12f,false);
            assert(std::isfinite(v)&&std::abs(v)<.5f);
            power+=v*v;
        }
        return std::sqrt(power/n);
    };
    auto level=[&](int gear,float rpm,float gas,float cabin){
        motor.Track({rpm,gas,10.f,0.f,gear,true},lada,true,false);
        play(lada,Rate/2,cabin);
        return play(lada,2*Rate,cabin);
    };
    const double first=level(1,4500,1,1);
    const double fifth=level(5,4500,1,1);
    const double cruise=level(5,2500,.05f,1);
    assert(first>.012&&first<.043&&fifth<first*.80&&cruise<fifth);
    assert(level(1,4500,1,0)>first);
    // Standstill, reverse and repeated copies of one network frame are silent
    // at the selector. A hard 1-2 upshift should chatter just once.
    assert(!motor.Track({850,0,0,0,0,true},lada,false,false).bShift);
    assert(!motor.Track({2100,1,1,0,-1,true},lada,false,false).bShift);
    assert(!motor.Track({4800,1,7,0,1,true},lada,false,false).bShift);
    play(lada,Rate);
    const FTelemetry second{3250,1,7,0,2,true};
    const auto change=motor.Track(second,lada,false,false);
    assert(change.bShift&&change.bRasp&&!change.bLift);
    assert(!motor.Track(second,lada,false,false).bShift);
    play(lada,Rate/8);
    assert(!motor.Crunch&&motor.Change&&motor.Rev<3250.f);
    play(lada,Rate);
    assert(!motor.Change&&!motor.Lock&&std::abs(motor.Rev-3250.f)<2.f);
    assert(!motor.Track({2300,.15f,7,0,3,true},lada,false,false).bRasp);
    // Switching seats must clear old shift and turbo state.
    motor.Track({4800,1,19,0,2,true},skyline,true,false);
    assert(!motor.Change&&!motor.BlowLock);
    play(skyline,Rate);
    assert(motor.Boost>.8f);
    assert(motor.Track({4400,0,19,0,2,true},skyline,false,false).bLift);
    assert(!motor.Track({4300,0,19,0,2,true},skyline,false,false).bLift);
    motor.Track({},lada,true,true);
    motor.Track({850,0,0,0,0,true},lada,false,true);
    assert(motor.Starter==Rate);
    play(lada,Rate);
    assert(!motor.Starter);
    std::printf("Drive audio passed. First %.4f, fifth %.4f, overrun %.4f RMS.\n",first,fifth,cruise);
}
