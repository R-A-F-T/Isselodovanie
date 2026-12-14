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

// Coordinates in vehicle-local centimetres. The rendered pane tapers towards
// the roof and the rake differs for every car, including right-hand drive.
struct Point3D {double X,Y,Z;};
inline bool ProjectFinger(Point3D Eye,Point3D Ray,double Base,double Bottom,double Rise,
                          double Rake,double Top,double HalfWidth,Point3D& Contact)
{
    const double Den=Ray.X*Rise+Ray.Z*Rake;
    if(Ray.X<=.05||Den<1.e-5||Top<=Bottom)return false;
    const double Distance=((Base-Eye.X)*Rise+(Bottom-Eye.Z)*Rake)/Den;
    if(!(Distance>9.&&Distance<91.))return false;
    Contact={Eye.X+Ray.X*Distance,Eye.Y+Ray.Y*Distance,Eye.Z+Ray.Z*Distance};
    const double V=(Contact.Z-Bottom)/(Top-Bottom);
    return V>=0.&&V<=1.&&std::abs(Contact.Y)<=HalfWidth*(.921-.126*V);
}
// Distance to the entire stroke in pane space so the line stays continuous
// when guests get fewer pose snapshots than local rendered frames.
inline double FingerWeight(Point3D P,Point3D A,Point3D B)
{
    const double DX=B.X-A.X,DY=B.Y-A.Y,DZ=B.Z-A.Z;
    const double Len=DX*DX+DY*DY+DZ*DZ;
    const double U=Len>1.e-8?Limit(((P.X-A.X)*DX+(P.Y-A.Y)*DY+(P.Z-A.Z)*DZ)/Len):0.;
    const double X=P.X-A.X-DX*U,Y=P.Y-A.Y-DY*U,Z=P.Z-A.Z-DZ*U;
    return Smooth((9.61-(X*X+Y*Y+Z*Z))/8.64);
}
inline double FingerFade(double Age)
{
    return Age<0.?0.:1.-Smooth((Age-7.)/13.);
}
inline double DrawnAlpha(const Crystal& Grain,Coating C,double DX,double DY,double Fog,double Clean)
{
    const double Damp=Limit(Fog)*(.31+.62*Limit(Grain.Frost)+.042*Grain.Noise)*(1.-Clean);
    C.Ice*=1.-Clean;
    const double Exterior=Alpha(Grain,C,DX,DY);
    return Exterior+(1.-Exterior)*Damp;
}
}
