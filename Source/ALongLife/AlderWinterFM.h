#pragma once
#include <cmath>
#include <cstdint>

// All radio voices share the host clock. A late arrival hears the same
// phrase at the same instant, without shipping a second audio stream.
namespace AlderWinterFM
{
constexpr double TwoPi=6.283185307179586;
constexpr double Eighth=35./128.; // one 16-bar section between news breaks
inline double Gate(double Age,double Length,double Attack,double Release)
{
    if(Age<=0.||Age>=Length)return 0.;
    const double Tail=Length-Age;
    return (Age<Attack?Age/Attack:1.)*(Tail<Release?Tail/Release:1.);
}
inline double White(std::uint32_t N)
{
    N=(N^(N>>16))*0x7feb352du;
    N=(N^(N>>15))*0x846ca68bu;
    return (N^(N>>16))/2147483648.-1.;
}

// "Последний трамвай" and "Белая линия", original instrumental sketches.
// Picked eighth-note bass, two slightly detuned strings, palm-muted chord
// stabs, a dotted delay and a drum machine. No long-running phase counters.
inline float Sample(double Seconds)
{
    static constexpr double Roots[]={82.407,65.406,73.416,61.735,82.407,49.,73.416,55.,
                              73.416,58.270,65.406,55.,58.270,65.406,73.416,55.};
    static constexpr double Pick[][8]={
        {329.628,0,493.883,440.,0,391.995,0,293.665},
        {0,391.995,0,329.628,0,293.665,261.626,0},
        {293.665,0,369.994,440.,0,369.994,0,293.665},
        {246.942,0,293.665,0,369.994,0,293.665,246.942},
        {440.,293.665,0,0,349.228,0,293.665,0},
        {0,233.082,293.665,0,349.228,293.665,0,0},
        {329.628,0,391.995,0,0,329.628,293.665,0},
        {0,261.626,329.628,0,440.,0,329.628,0}
    };
    const double Time=std::fmod(Seconds,70.);
    const int Index=int(Time/Eighth), Cell=Index%8, Bar=Index/8;
    const int Section=Bar/16;
    const double Age=Time-Index*Eighth;
    const double Root=Roots[Section*8+(Bar%8)];
    const bool Refrain=Bar%16>=8;
    const double Freq=Root*(Cell==7?1.5:Cell==3&&Refrain?2.:1.);
    const double Bass=TwoPi*Freq*Age;
    const double Fade=Gate(Age,Eighth,.0035,.063);
    double Mix=(Cell%2?.054:.072)*Fade*(std::sin(Bass)+.41*std::sin(2.*Bass)+.17*std::sin(3.*Bass));
    auto Guitar=[](int Slot,double T){
        const int Measure=Slot/8;
        const double Note=Pick[(Measure/16)*4+Measure%4][Slot%8];
        if(Note<=0.||Measure%16<2)return 0.;
        const double Phase=TwoPi*Note*T;
        const double Env=Gate(T,Eighth,.004,Eighth-.004);
        return (Measure%16>=8?.032:.026)*Env*(std::sin(Phase)+.7*std::sin(Phase*1.004)+.27*std::sin(2.*Phase));
    };
    Mix+=Guitar(Index,Age)+.33*Guitar((Index+253)%256,Age);
    if(Refrain&&(Cell==1||Cell==4||Cell==7)){
        const double Chord=TwoPi*Root*4.*Age;
        Mix+=.021*Gate(Age,.20,.004,.19)*(std::sin(Chord)+std::sin(Chord*1.5)+.37*std::sin(Chord*2.013));
    }
    const double Hiss=White(std::uint32_t(Time*24000.));
    if(Cell%4==0||(Cell==3&&Bar%2))Mix+=.083*Gate(Age,.21,.003,.19)*std::sin(TwoPi*(96.-138.*Age)*Age);
    if(Cell%4==2||(Cell==7&&Bar%8==7)){
        const double Drum=Gate(Age,.14,.002,.138);
        Mix+=Drum*Drum*(.071*Hiss+.032*std::sin(TwoPi*184.*Age));
    }
    Mix+=.023*Hiss*Gate(Age,Cell%2?.066:.032,.001,.064);
    return float(Mix);
}

// 12 kHz incoming mono voice. Two-pole voice band, gentle saturation,
// squelch opening and a quiet noise floor. State survives packet boundaries.
struct FReceiver {
    float DC=0.f,Low=0.f,Smoothed=0.f,Burst=1.f,Fade=0.f;
    std::uint32_t Random=23567u;
    float Voice(float V){
        DC+=.135f*(V-DC);
        Low+=.69f*(V-DC-Low);
        Smoothed+=.67f*(Low-Smoothed);
        const float Driven=Smoothed*1.62f;
        const float Hiss=float(White(Random++))*(.012f+.056f*Burst);
        Burst*=.994f;
        Fade+=.05f*(1.f-Fade);
        return Fade*(Driven/(1.f+.96f*std::abs(Driven))+Hiss);
    }
};
}
