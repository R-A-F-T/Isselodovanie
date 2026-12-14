#pragma once
#include <cmath>

// Centimetres on the sloping pane. The pivots, rubber endpoints, snow
// field and droplets use the same coordinates on left- and right-hand cars.
namespace AlderWiper
{
constexpr double Rest=.04, Travel=1.67;
inline double Pivot(double HalfWidth,double Sign){return .4*Sign*HalfWidth-(HalfWidth>95.?21.:26.);}
inline double Reach(double Height){return Height>63.?62.:Height-1.;}
inline double Limit(double V){return V<0.?0.:V>1.?1.:V;}
inline double Smooth(double V){V=Limit(V);return V*V*(3.-2.*V);}

struct Crystal {
    double FirstPass,Frost,Pack,Noise;
};
struct Coating {
    double Snow,Ice,Cleared,MaxArc,Splat,SplatArc,SplatMin=0.;
};

// Sample once when the car is created. For every position store the first
// fraction of a stroke where either blade touches it. Values above 1 are
// outside the swept arcs. This leaves an untouched wedge between the arms.
inline Crystal Sample(double U,double V,double Across,double Height,double HalfWidth,double Grain)
{
    const double Up=Height*V;
    double Hit=2.;
    for(int Blade=0;Blade<2;++Blade){
        const double X=Across-Pivot(HalfWidth,Blade?1.:-1.);
        const double Radius=std::sqrt(X*X+Up*Up);
        const double Angle=std::atan2(Up,X);
        if(Angle<Rest||Angle>Rest+Travel||Radius<12.||Radius>Reach(Height))continue;
        const double First=(Angle-Rest)/Travel;
        if(First<Hit)Hit=First;
    }
    const double Side=std::abs(U*2.-1.);
    const double Seal=Side>std::abs(V*2.-1.)?Side:std::abs(V*2.-1.);
    const double Haze=Smooth((Seal-.61+(Grain-.5)*.24)*2.65);
    const double Rib=.5+.5*std::cos(Side*53.+V*13.+std::sin(V*31.)*3.);
    const double Frost=.034+Haze*(.45+.36*Grain+.16*Rib);
    const double Lip=Smooth((.17-V+.04*std::sin(U*38.)+.08*(Grain-.5))*9.);
    const double Pack=.42+.39*Grain+.31*Lip+.29*Haze;
    return {Hit,Frost,Pack,Grain};
}
// Fresh snowball marks move with the hit point and only fade where a
// blade has actually passed *since* impact. DX and DY are centimetres.
inline double Impact(double DX,double DY,double Grain)
{
    return Smooth((1.1-.72*(DX*DX/144.+DY*DY/121.)+(Grain-.5)*.94)*1.6);
}
inline double Alpha(const Crystal& Grain,const Coating& C,double DX=0.,double DY=0.)
{
    const double Contact=Smooth((C.MaxArc-Grain.FirstPass)*75.);
    const double Snow=C.Snow*Grain.Pack*(1.-Contact*C.Cleared);
    double Mark=0.;
    if(C.Splat>.001){
        const double Hit=Smooth((C.SplatArc-Grain.FirstPass)*60.)*Smooth((Grain.FirstPass-C.SplatMin)*60.);
        Mark=C.Splat*Impact(DX,DY,Grain.Noise)*(1.-Hit);
    }
    return Limit(Snow+Grain.Frost*C.Ice+Mark);
}
}
