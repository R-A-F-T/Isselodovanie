#include "AlderLandscape.h"
#include "AlderLook.h"
#include "Engine/TextureCube.h"
#include "AlderGeometry.h"
#include "AlderSnowSurface.h"
#include "AlderKeepsakes.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "FileMediaSource.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"

using namespace AlderGeo;
namespace
{
using JPtr=TSharedPtr<FJsonObject>;
double Num(const JPtr& O,const TCHAR* K,double Default=0){double Out=Default;if(O)O->TryGetNumberField(K,Out);return Out;}
FString Str(const JPtr& O,const TCHAR* K){FString V;if(O)O->TryGetStringField(K,V);return V;}
bool Flag(const JPtr& O,const TCHAR* K){bool B=false;if(O)O->TryGetBoolField(K,B);return B;}
JPtr Obj(const JPtr& O,const TCHAR* K){if(!O)return nullptr;const TSharedPtr<FJsonObject>* J=nullptr;return O->TryGetObjectField(K,J)&&J?*J:nullptr;}
const TArray<TSharedPtr<FJsonValue>>& Array(const JPtr& O,const TCHAR* K){
    static const TArray<TSharedPtr<FJsonValue>> Empty;const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
    return O&&O->TryGetArrayField(K,Items)&&Items?*Items:Empty;
}
double Ease(double A,double B,double X){double T=FMath::Clamp((X-A)/(B-A),0.,1.);return T*T*(3.-2.*T);}
double Dune(double X,double Y){return FMath::PerlinNoise2D(FVector2D(X,Y));}
// Keep in step with tract.js. The first two shorelines live in the detailed
// central patch. Each rural lake has a gently sloping accessible beach.
struct FShore { double X,Y,RX,RY; };
constexpr FShore Shores[]={{-48,14,32,24},{67,-41,49,9},
    {660,880,145,112},{-1320,-75,138,80},{1230,-690,148,122}};
double LakeRadius(double X,double Y) {
    double Best=100.;
    for(const FShore& L:Shores){
        if(FMath::Abs(X-L.X)>L.RX*2.7||FMath::Abs(Y-L.Y)>L.RY*2.7)continue;
        Best=FMath::Min(Best,FMath::Square((X-L.X)/L.RX)+FMath::Square((Y-L.Y)/L.RY));
    }
    return FMath::Sqrt(Best);
}
// A cell is picked from its centre, including for contact queries. Alternate
// 12 m prairie cells and 6 m cuttings share straight edges at their borders.
bool FinePlot(double X,double Y) {
    return LakeRadius(X,Y)<2.21 || (X>=-1260&&X<=480&&FMath::Abs(Y+455.)<135.);
}
constexpr double WaterLevel=-.6,DeckZ=1.86;
double GradedSite(double X,double Y,double W,double D,double Edge){
    return 1.-Ease(0.,Edge,FMath::Max(FMath::Abs(X)-W,FMath::Abs(Y)-D));
}
#include "AlderChannel.inl"
double Upland(double X,double Y){
    // Long ridges run at an angle to the highway. Shorter folds break up
    // the skylines. Earthworks leave the runway and truck yards level.
    const double Range=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
    const double Ridge=FMath::Sin(.0077*X+.0033*Y)*FMath::Cos(.0062*Y-.0019*X);
    const double Fold=FMath::Cos(.014*Y-.0092*X)+.52*FMath::Sin(.019*X+.018*Y);
    double Level=1.65+Ease(144.,438.,Range)*(8.4+5.25*Ridge+1.93*Fold+
                    2.64*Dune(X*.0037,Y*.0037)+.52*Dune(X*.0153+12.,Y*.0147));
    if(X<820.&&X> -10.&&Y> -330.&&Y<140.)
        Level=FMath::Lerp(Level,1.65,GradedSite(X-406.,Y+94.,278.,97.,130.));
    // The old brick street continues south of the runway apron. Blend
    // both ends of each district into the rolling terrain past the curbs.
    if(X>85.&&X<568.&&Y> -139.&&Y<131.)
        Level=FMath::Lerp(Level,1.65,GradedSite(X-322.,Y+4.,186.,74.,51.));
    if(X> -207.&&X< -19.&&Y> -206.&&Y<146.)
        Level=FMath::Lerp(Level,1.65,GradedSite(X+113.,Y+30.,57.,138.,36.));
    if(X> -160.&&X<160.&&Y>198.&&Y<522.)
        Level=FMath::Lerp(Level,4.35,GradedSite(X+10.,Y-349.,57.,60.,90.));
    if(X<-1430.&&Y> -350.&&Y< -22.)
        Level=FMath::Lerp(Level,10.5,GradedSite(X+1570.,Y+186.,64.,57.,88.));
    if(X>1430.&&Y>690.&&Y<1060.)
        Level=FMath::Lerp(Level,10.,GradedSite(X-1644.,Y-865.,50.,63.,120.));
    const double L=LakeRadius(X,Y);
    if(Range>300.&&L<1.96){
        const double Bank=WaterLevel+FMath::Clamp((L-1.)*7.,-1.6,1.);
        Level=FMath::Lerp(Bank,Level,Ease(1.11,1.96,L));
    }
    if(X>=-1260.&&X<=480.&&FMath::Abs(Y+455.)<124.){
        const double Bed=(1.-Ease(38.,124.,FMath::Abs(Y+455.)))*
            Ease(-1260.,-1156.,X)*(1.-Ease(290.,480.,X));
        Level=FMath::Lerp(Level,6.65,Bed);
    }
    // Fold the distant plateau into the route. Keep graded yards, lakes and rail embankments intact.
    const double RailStrip=Ease(-1380.,-1260.,X)*(1.-Ease(480.,600.,X))*(1.-Ease(96.,160.,FMath::Abs(Y+455.)));
    Level+=Ease(500.,940.,Range)*(1.-GradedSite(X+1570.,Y+186.,76.,68.,105.))*
           (1.-GradedSite(X-1644.,Y-865.,59.,69.,100.))*Ease(1.38,2.4,L)*(1.-RailStrip)*
           (7.2*FMath::Cos(.008*X-.006*Y)+3.6*FMath::Sin(.013*Y+.004*X));
    // The clinic entrance and six stair flights need one flat foundation.
    // Follow the lakeside contour on the access road and taper out at shore.
    if(X>522.&&X<632.&&Y>712.&&Y<800.)
        Level=FMath::Lerp(Level,1.65,GradedSite(X-577.,Y-756.,23.,12.,32.)*Ease(1.,1.08,L));
    Level=FMath::Lerp(Level,8.,GradedSite(X+404.,Y-1046.,40.,35.,65.));
    Level=FMath::Lerp(Level,5.5,GradedSite(X+325.,Y+180.,35.,34.,47.));
    Level=FMath::Lerp(Level,8.,GradedSite(X+360.,Y-990.,23.,18.,45.));
    if(X< -1210.&&X> -1390.&&Y> -44.&&Y<140.)Level=FMath::Lerp(Level,1.58,GradedSite(X+1320.,Y-46.,25.,23.,44.)*Ease(1.,1.16,L));
    return GradeKamenka(X,Y,Level);
}
double Terrain(double X,double Y) {
    const double Edge=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
    if(Edge>=144.){
        // Collapse a midpoint on a fine / coarse boundary onto the coarse
        // edge. This also keeps wheel and reed roots on the rendered face.
        if(FMath::Abs(FMath::Fmod(FMath::Abs(X),12.)-6.)<.00001&&
           FMath::Abs(FMath::Fmod(FMath::Abs(Y),12.))<.00001&&
           FinePlot(X,Y-6.)!=FinePlot(X,Y+6.))
            return .5*(Upland(X-6.,Y)+Upland(X+6.,Y));
        if(FMath::Abs(FMath::Fmod(FMath::Abs(Y),12.)-6.)<.00001&&
           FMath::Abs(FMath::Fmod(FMath::Abs(X),12.))<.00001&&
           FinePlot(X-6.,Y)!=FinePlot(X+6.,Y))
            return .5*(Upland(X,Y-6.)+Upland(X,Y+6.));
        return Upland(X,Y);
    }
    const double Fold=Dune(X*.016+33.,Y*.016-18.)*2.7 + Dune(X*.045-14.,Y*.045+9.)*.60 + Dune(X*.12,Y*.12)*.17;
    const double Crest=FMath::Max(0.,-.59*X+.32*Y-26.)*.092;
    const double Court=GradedSite(X+35.,Y-79.,53.,35.,21.);
    const double Rural=Ease(10.,45.,-X)*(1.-Ease(92.,133.,Edge))*(1.-Court);
    // Level the garage courts and timber plots before applying the bank
    // profile, leaving the mill pond, beach and height query in agreement.
    const double WestLots=GradedSite(X+113.,Y+30.,57.,138.,36.);
    const double Shelf=1.65+Rural*(Fold+Crest)*(1.-WestLots);
    const double BankEnd=1.15-.055*Ease(107.,120.,X);
    return FMath::Lerp(WaterLevel-1.6,Shelf,Ease(.91,BankEnd,LakeRadius(X,Y)));
}
double SurfaceHeight(double X,double Y){
    const bool Outer=FMath::Max(FMath::Abs(X),FMath::Abs(Y))>=144.;
    const double Step=Outer?(FinePlot(FMath::FloorToDouble(X/12.)*12.+6.,
                                      FMath::FloorToDouble(Y/12.)*12.+6.)?6.:12.):36./13.;
    const double X0=FMath::FloorToDouble((X+144.)/Step)*Step-144.,Y0=FMath::FloorToDouble((Y+144.)/Step)*Step-144.;
    const double U=(X-X0)/Step,V=(Y-Y0)/Step,A=Terrain(X0,Y0),C=Terrain(X0+Step,Y0+Step);
    return V<=U?A+(Terrain(X0+Step,Y0)-A)*(U-V)+(C-A)*V:A+(C-A)*U+(Terrain(X0,Y0+Step)-A)*(V-U);
}
// Shared by the visible planks and the foot-height query. Distances from
// each shoreline run -X at the mill lake and -Y on the eastern channel.
double PierHeight(bool West,double Distance){
    const double Shore=West?SurfaceHeight(-13.5,17.):SurfaceHeight(62.,-29.);
    return FMath::Lerp(Shore+.115,.54,Ease(West?.25:1.55,5.75,Distance));
}
double Ground(double X,double Y,bool Winter){
    const double Natural=SurfaceHeight(X,Y);
    if(Winter&&FMath::Abs(X+610.)<6.&&FMath::Abs(Y-804.-5.*FMath::Sin((X+520.)*.042))<15.)
        return FMath::Max(Natural,KamenkaDeck-2.13);
    if(X>=-20.&&X<=-13.5&&FMath::Abs(Y-17.)<1.)return FMath::Max(Natural,PierHeight(true,-13.5-X));
    if(Y>=-35.5&&Y<=-29.&&FMath::Abs(X-62.)<1.)return FMath::Max(Natural,PierHeight(false,-29.-Y));
    if(X>=35.0 && X<=43.0 && Y>=-53. && Y<=-29.)return FMath::Max(Natural,DeckZ);
    if(X>=35.&&X<=43.&&Y> -29.&&Y< -24.5)return FMath::Lerp(Natural,DeckZ,Ease(-24.5,-29.,Y));
    if(X>=35.&&X<=43.&&Y< -53.&&Y> -57.5)return FMath::Lerp(Natural,DeckZ,Ease(-57.5,-53.,Y));
    return Winter && LakeRadius(X,Y)<1.01?FMath::Max(Natural,WaterLevel+.055):Natural;
}
FVector Foot(double X,double Y,double DZ=0) {return FVector(X,Y,SurfaceHeight(X,Y)+DZ);}
double SegDist(FVector2D P,FVector2D A,FVector2D B) {FVector2D D=B-A;double T=FMath::Clamp(FVector2D::DotProduct(P-A,D)/FMath::Max(D.SizeSquared(),.00001),0.,1.);return (P-A-T*D).Size();}
struct FRoad { FVector2D A,B;double W;bool Ring; };
struct FBuilding { double X,Y,W,D,H; FString Type; };
struct FSite {FString Id,Kind,Sub;FVector2D P;};
struct FBeast {USceneComponent* Root=nullptr;UProceduralMeshComponent* Torso=nullptr;UProceduralMeshComponent* Legs[4]={};float Phase=0;bool Ready=false;};
struct FVehicleRig {USceneComponent* Root=nullptr;TMap<FString,USceneComponent*> Parts;TMap<FString,FVector> Pivots;TArray<USpotLightComponent*> Lamps;FString Model;};
struct FMatter {UMaterialInstanceDynamic* M=nullptr;bool Generated=false;};
static FLinearColor Hue(int S,float V=1){return Base(S)*V;}

void Cabin(FBatch& B,FVector P,double W,double D,double H,bool Mill,bool Town)
{
    const int Wall=Mill?Oxide:(Town?Concrete:Wood);
    const double E=H*.79,Pitch=H*.21;
    const FLinearColor Tone=Hue(Wall);
    B.Box(Concrete,P+Lift(.22),FVector(W+.22,D+.22,.44),Hue(Concrete,.76));
    B.Box(Wall,P+Lift(E*.5),FVector(W,D,E),Tone);
    for(const double Sign:{-1.,1.}){
        FVector A=P+FVector(-W*.54,Sign*D*.52,E),M=P+FVector(0,Sign*D*.52,E+Pitch),C=P+FVector(W*.54,Sign*D*.52,E);
        B.Face(Wall,A,M,C,FVector(0,Sign,0),Tone*.92);
        FVector A1=P+FVector(Sign*W*.55,-D*.55,E-.05),A2=P+FVector(Sign*W*.55,D*.55,E-.05);
        FVector B1=P+FVector(0,-D*.55,E+Pitch+.16),B2=P+FVector(0,D*.55,E+Pitch+.16);
        B.Quad(Mill?Rust:Zinc,A1,A2,B2,B1,FVector(Sign,0,1),Hue(Mill?Rust:Zinc,Mill?.86f:.72f));
        for(double K=-D*.5;K<D*.5;K+=.68) B.Rod(Zinc,A1+FVector(0,K+D*.55,.018),B1+FVector(0,K+D*.55,.018),.025,.025,4,Hue(Zinc,.74));
        B.Rod(Zinc,A1,A2,.085,.085,6,Hue(Zinc,.71));
        for(double Y=-D*.36;Y<D*.42;Y+=2.15){
            FVector Win=P+FVector(Sign*(W*.5+.035),Y,E*.57);
            B.Box(Glass,Win,FVector(.085,1.20,.93),Hue(Glass));
            B.Box(Board,Win+Lift(-.51),FVector(.18,1.40,.11),Hue(Board,.92));
            for(double DZ:{-.45,.45,0.})B.Box(Zinc,Win+FVector(Sign*.046,0,DZ),FVector(.05,1.26,.05),Hue(Zinc));
            for(double Dy:{-.60,0.,.60})B.Box(Zinc,Win+FVector(Sign*.046,Dy,0),FVector(.05,.06,.95),Hue(Zinc));
        }
    }
    const FVector Door=P+FVector(-W*.25,D*.5+.045,1.03);
    B.Box(Town?Oxide:Board,Door,FVector(1.05,.10,2.06),Hue(Town?Oxide:Board,.8));
    B.Box(Glass,Door+FVector(0,.075,.35),FVector(.64,.035,.43),Hue(Glass));
    B.Box(Zinc,Door+FVector(.4,.1,-.03),FVector(.14,.08,.04),Hue(Zinc));
    B.Box(Concrete,Door+FVector(0,.40,-.98),FVector(1.42,.82,.16),Hue(Concrete));
    B.Rod(Rust,P+FVector(W*.24,-D*.23,E*.8),P+FVector(W*.24,-D*.23,H+1.25),.14,.14,9,Hue(Rust,.72));
    if(!Town && !Mill){
        for(double Z=.46;Z<E;Z+=.27)B.Box(Bark,P+FVector(0,D*.5+.01,Z),FVector(W,.03,.021),Hue(Bark,.8));
    }else{
        for(double X=-W*.48;X<W*.5;X+=.44)B.Box(Mill?Zinc:Wood,P+FVector(X,D*.5+.015,E*.51),FVector(.028,.042,E*.98),Hue(Mill?Zinc:Wood,.86));
    }
}
void Boulder(FBatch& B,FVector P,double S,FRandomStream& R,bool Banded)
{
    constexpr int N=8;FVector V[4][N];const double Az=R.FRandRange(0,6.2),RX=S*R.FRandRange(.8,1.45),RY=S*R.FRandRange(.52,1.02),H=S*R.FRandRange(.32,.68);
    double LowerDiff[N];for(double& A:LowerDiff)A=R.FRandRange(.87,1.12);
    for(int K=0;K<4;K++)for(int I=0;I<N;I++){
        double T=Az+2.*PI*I/N+.10*(K&1),Width=LowerDiff[I]*(K==0?.72:K==1?1.0:K==2?.85:.54);
        const double X=FMath::Cos(T)*RX*Width,Y=FMath::Sin(T)*RY*Width;
        V[K][I]=P+FVector(X,Y,H*(-.25+.39*K)+.11*X+.055*Y+R.FRandRange(-.08,.08)*H);
    }
    for(int I=0;I<N;I++){
        int J=(I+1)%N;for(int K=0;K<3;K++){
            FVector A=V[K][I],C=V[K+1][J];const FVector Out=(A+C)*.5-P; int L=Rock;
            B.Quad(L,A,V[K][J],C,V[K+1][I],Out,Hue(L,R.FRandRange(.77,.99)));
            if(Banded&&K==1){const FVector Right=Out.GetSafeNormal()*.006;
                FVector L0=FMath::Lerp(A,V[K+1][I],.38)+Right,L1=FMath::Lerp(V[K][J],C,.42)+Right;
                B.Quad(Seam,L0,L1,L1+Lift(.034*S),L0+Lift(.026*S),Out,Hue(Seam,.81));}
        }
        B.Face(Rock,V[3][I],V[3][J],P+Lift(H*1.04),FVector::UpVector,Hue(Rock,R.FRandRange(.90,1.04)));
    }
}
void Spruce(FBatch& B,FVector P,double H,FRandomStream& R)
{
    const double Radius=H*R.FRandRange(.119,.163),Az=R.FRandRange(0.,6.25);
    FVector Top=P+FVector(R.FRandRange(-.18,.18),R.FRandRange(-.18,.18),H);
    B.Rod(Bark,P,Top,H*.018,.028,5,Hue(Bark,.79));
    // Each tier has drooping individual boughs with pointed sprays and visible gaps.
    for(int K=0;K<7;K++){
        double F=.16+K*.111,Reach=Radius*(1.-F)*1.32;FVector Hub=FMath::Lerp(P,Top,F);
        for(int J=0;J<6;J++){
            double T=Az+K*.71+2*PI*J/6.+R.FRandRange(-.10,.10);
            FVector D(FMath::Cos(T),FMath::Sin(T),0),S(-D.Y,D.X,0);
            double L=Reach*R.FRandRange(.81,1.18);FVector E=Hub+D*L-Lift(H*.095);
            FVector Ridge=Hub+D*(L*.58)-Lift(H*.022),Left=Hub+D*(L*.59)+S*(L*.30)-Lift(H*.105),Right=Hub+D*(L*.59)-S*(L*.30)-Lift(H*.105);
            int Mat=(J+K)%4?Pine:Needles;FLinearColor Shade=Hue(Mat,R.FRandRange(.80,1.06));
            B.Face(Mat,Hub+Lift(H*.074),Ridge,Left,FVector::UpVector+D*.4,Shade);
            B.Face(Mat,Hub+Lift(H*.074),Right,Ridge,FVector::UpVector+D*.4,Shade);
            B.Face(Mat,Left,Ridge,E,FVector::UpVector+D*.4,Shade);
            B.Face(Mat,Ridge,Right,E,FVector::UpVector+D*.4,Shade);
        }
    }
    B.Rod(Needles,FMath::Lerp(P,Top,.85),Top,.19*Radius,.002,5,Hue(Needles,.8));
}
// Exposed silver birch twigs curve away from the crown, then turn down.
// Each overlapping spray has a folded ridge and broken edges. The outer
// tips carry the warm sunlit colour, the underside stays olive in shade.
void LeafSpray(FBatch& B,const FVector& Node,double R,double Az,const FLinearColor& Tint,int Count,bool Detailed)
{
    const FVector Peak=Node+Lift(R*.62);
    for(int K=0;K<Count;K++){
        const double A=Az+K*2.39996;
        const FVector Axis(FMath::Cos(A),FMath::Sin(A),0),S(-Axis.Y,Axis.X,0);
        const double Reach=R*(.91+.24*FMath::Cos(A*4.28));
        const double Rise=R*(.041+.42*FMath::Sin(A*2.7));
        const FVector Bend=Node+Axis*(Reach*.72)+Lift(Rise);
        const FVector Tip=Node+Axis*(Reach*1.04)+Lift(Rise-R*(.81+.38*FMath::Cos(A*7.26)));
        const FVector Span=S*(R*(.243+.075*FMath::Sin(A*13.4)));
        const FVector Ridge=K%3?Peak:Node+Lift(R*.15);
        const FVector Out=Axis+FVector::UpVector;
        const FLinearColor Tone=Tint*float(.88+.21*FMath::Sin(A*5.13));
        B.Face(Alder,Ridge,Bend-Span,Bend+Span,Out,Tone*1.16f);
        if(!Detailed){
            B.Face(Alder,Bend-Span,Bend+Span,Tip,Axis,Tone*.86f);
            continue;
        }
        const FVector Cleft=FMath::Lerp(Bend,Tip,.54)+Axis*(R*.17);
        B.Face(Alder,Bend-Span,Bend+Span,Cleft,Axis,Tone*.91f);
        B.Face(Alder,Bend-Span,Cleft,Tip-Span*.42,Axis,Tone*.82f);
        B.Face(Alder,Bend+Span,Cleft,Tip+Span*.73+Lift(R*.19),Axis,Tone*.74f);
        for(double Side:{-1.,1.}){
            const FVector SideTip=Tip+Span*(Side*.99)+Lift(R*(.26+.26*Side));
            const FVector Mid=Bend+Span*(Side*.40)+Axis*(.23*R);
            B.Face(Alder,Bend+Span*Side,Ridge,Mid,Out,Tone*1.21f);
            B.Face(Alder,Mid,Bend+Span*Side,SideTip,Axis,Tone*.93f);
            B.Face(Alder,Mid,SideTip,Tip+Lift(R*.33),Axis,Tone*.73f);
            const FVector Twig=FMath::Lerp(Mid,SideTip,.63);
            B.Face(Alder,Twig,Twig+Span*(Side*.55),SideTip+Span*(Side*.57)-Lift(R*.31),Axis,Tone*1.05f);
        }
    }
}

void PaperBirch(FBatch& B,FVector P,double H,FRandomStream& R,bool Yard=false)
{
    FVector Bend=P+FVector(R.FRandRange(-.3,.3),R.FRandRange(-.3,.3),H*.55);
    FVector Top=P+FVector(R.FRandRange(-.8,.8),R.FRandRange(-.7,.7),H);
    B.Rod(Birch,P,Bend,H*.016,H*.012,6,Hue(Birch));B.Rod(Birch,Bend,Top,H*.012,.025,6,Hue(Birch));
    auto Trunk=[&](double F){return F<.55? FMath::Lerp(P,Bend,F/.55) : FMath::Lerp(Bend,Top,(F-.55)/.45);};
    for(int K=0;K<8;K++){
        const double F=R.FRandRange(.06,.68);
        const FVector Spot=Trunk(F);
        const double R0=H*(.016-F*.009);
        B.Rod(Bark,Spot,Spot+Lift(.04+K%3*.033),R0*1.045,R0*1.025,5,Hue(Bark,.63));
    }
    const double Angle=R.FRandRange(0.,6.);
    // The local stream controls foliage only. Changing detail never displaces
    // a rock, a tree or a collision capsule elsewhere in this world seed.
    FRandomStream Detail(179+int(Angle*1937.));
    const FLinearColor Tint=FMath::Lerp(Ink(0x567437),Ink(0x96AE45),Detail.FRand());
    const int Arms=Yard?15:8;
    for(int K=0;K<Arms;K++){
        const double F=.315+K*.595/Arms,Az=Angle+K*2.41;
        const double Reach=H*(.281-.187*F)*(K<8?R.FRandRange(.83f,1.27f):Detail.FRandRange(.83f,1.27f));
        const FVector Hub=Trunk(F),Axis(FMath::Cos(Az),FMath::Sin(Az),0),Side(-Axis.Y,Axis.X,0);
        const FVector V=Axis*Reach+Lift(H*(.168+.042*FMath::Sin(Az*3.1)));
        const FVector Elbow=Hub+V*.53-Lift(H*.023),End=Hub+V;
        B.Rod(Birch,Hub,Elbow,H*.007,.032,4,Hue(Birch,.87));B.Rod(Bark,Elbow,End,.04,.01,4,Hue(Bark));
        const FLinearColor Shade=Tint*(K<8?R.FRandRange(.77f,1.17f):Detail.FRandRange(.77f,1.17f));
        const double Size=H*((Yard?.116:.14)-.045*F);
        LeafSpray(B,End,Size,Az,Shade,Yard?9:6,Yard||K%3==0);
        if(Yard){
            for(double Sign:{-1.,1.}){
                const FVector Fork=Elbow+Side*(Sign*Size*.68)+Lift(H*Detail.FRandRange(.052f,.13f))+Axis*(Reach*.21);
                B.Rod(Bark,Elbow,Fork,.025,.006,3,Hue(Bark,.75));
                LeafSpray(B,Fork,Size*.68,Az+Sign,Shade*.91f,7,true);
            }
        }
    }
    LeafSpray(B,Top,H*.106,Angle,Tint*1.11f,8,true);
}
// Two-sided leaf material and vertex tints give these small silhouettes depth without alpha cards.
void GroundPlant(FBatch& Batch,const FVector& Root,FRandomStream& R,bool Fern)
{
    const double Height=Fern?R.FRandRange(.26f,.49f):R.FRandRange(.14f,.38f);
    const double Rotation=R.FRandRange(0.f,2.f*PI);
    const FLinearColor Tint=Fern?FMath::Lerp(Ink(0x50684A),Ink(0x728459),R.FRand())
                                 :FMath::Lerp(Ink(0x697249),Ink(0xA79A68),R.FRand());
    const int Count=Fern?5:R.RandRange(4,7);
    for(int Blade=0;Blade<Count;++Blade){
        const double Angle=Rotation+Blade*(2.*PI/Count)+R.FRandRange(-.22f,.22f);
        const FVector Along(FMath::Cos(Angle),FMath::Sin(Angle),0),Across(-Along.Y,Along.X,0);
        const double H=Height*R.FRandRange(.75f,1.12f);
        const double Reach=H*(Fern?1.19:R.FRandRange(.32f,.78f)),Width=H*(Fern?.075:.072);
        const FVector Start=Root+Along*.025,Knee=Start+Along*(Reach*.48)+Lift(H*(Fern?.83:.70));
        const FVector Tip=Start+Along*Reach+Lift(H*(Fern?.64:1.));
        const FVector FaceNormal=FVector::UpVector+Along*.44;
        const FLinearColor Shade=Tint*R.FRandRange(.87f,1.1f);
        Batch.Face(Reeds,Start,Knee-Across*Width,Knee+Across*Width,FaceNormal,Shade*.80f);
        Batch.Face(Reeds,Knee-Across*Width,Tip,Knee+Across*Width,FaceNormal,Shade);
        if(Fern) for(int Pair=0;Pair<2;++Pair){
            const FVector Rib=FMath::Lerp(Knee,Tip,Pair*.44);
            for(double Side:{-1.,1.}){
                const FVector LeafTip=Rib+Across*(Side*H*(.27-.085*Pair))+Along*(H*.17)+Lift(H*.045);
                Batch.Face(Reeds,Rib-Along*(H*.13),LeafTip,Rib+Along*(H*.17),FaceNormal,Shade*(.91f+.08f*Pair));
            }
        }
    }
}
}
class FAlderScenery
{
public:
    AAlderLandscape* Owner;
    FMatter Palette[SurfaceCount];
    TArray<FRoad> Roads;
    TArray<FBuilding> Buildings;
    TArray<FSite> Sites;
    TArray<UActorComponent*> Owned;
    TMap<FString,FVehicleRig> Rigs;
    TMap<FString,UProceduralMeshComponent*> LooseItems;
    TArray<FVector> SolidTrees;
    TSet<int32> WinchTrees;
    void TreeTrunk(const FVector& At){WinchTrees.Add(SolidTrees.Add(At));}
    TMap<FString,FBeast> Beasts;
    UProceduralMeshComponent *Lake=nullptr,*IceCap=nullptr,*MillWheel=nullptr;
    UPointLightComponent* Lamp=nullptr;
    FString Season,Weather;
    TArray<UProceduralMeshComponent*> BirchGroves;
    int32 Seed=0;float WheelAngle=0,SkyClock=-1.f,WeatherTime=0;
    float WeatherLight=1.f,FogDensity=.014f;
    bool Winter=false;
    explicit FAlderScenery(AAlderLandscape* A):Owner(A){}
    template<typename T> T* Make(USceneComponent* Parent=nullptr){
        T* C=NewObject<T>(Owner);Owner->AddInstanceComponent(C);C->SetupAttachment(Parent?Parent:Owner->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);C->RegisterComponent();Owned.Add(C);return C;
    }
    void Reset(){
        for(int I=Owned.Num()-1;I>=0;--I)if(IsValid(Owned[I]))Owned[I]->DestroyComponent();
        Owned.Reset();Sites.Reset();Roads.Reset();Buildings.Reset();Beasts.Reset();BirchGroves.Reset();
        PhotoBoard=nullptr;PhotoLayout.Empty();for(auto& StopLight:WetStops)StopLight=nullptr;
        SnowFigures=FFigures{};SnowGames=FSnowGames{};ResetSky();ResetFleet();ResetTown();ResetLeisure();ResetBoat();ResetNature();ResetEstate();ResetClub();ResetYard();ResetPastimes();ResetBody();ResetFriends();ResetTract();
        Rigs.Reset();LooseItems.Reset();SolidTrees.Reset();WinchTrees.Reset();
        Season.Empty();Weather.Empty();Lake=IceCap=MillWheel=nullptr;Lamp=nullptr;Winter=false;SkyClock=-1.f;WeatherTime=0.f;WheelAngle=0.f;
    }
    UProceduralMeshComponent* Emit(const FBatch& B,USceneComponent* Parent=nullptr,FVector P=FVector::ZeroVector){
        auto* Mesh=Make<UProceduralMeshComponent>(Parent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetRelativeLocation(Unreal(P)*100.); B.Install(Mesh,[this](int S)->UMaterialInterface*{return Palette[S].M;});return Mesh;
    }
    void Materials(){
        Owner->RuntimeMaterials.Reset();
        UMaterialInterface* Fallback=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        for(int S=0;S<SurfaceCount;S++){
            FString Name=TEXT("M_Alder_");Name+=Family(S);
            FString Path=FString::Printf(TEXT("/Game/Alder/Surfaces/%s.%s"),*Name,*Name);
            UMaterialInterface* Authored=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn);
            auto* M=UMaterialInstanceDynamic::Create(Authored?Authored:Fallback,Owner);
            Owner->RuntimeMaterials.Add(M);Palette[S]={M,Authored!=nullptr}; if(M)M->SetVectorParameterValue(TEXT("Color"),Authored?FLinearColor::White:Base(S));
        }
    }
    void ReadMap(const JPtr& World){
        ReadResidents(World);
        ReadWinter(World);
        for(const auto& V:Array(World,TEXT("roads"))){JPtr J=V->AsObject();Roads.Add({{Num(J,TEXT("x1")),Num(J,TEXT("z1"))},{Num(J,TEXT("x2")),Num(J,TEXT("z2"))},Num(J,TEXT("width")),Flag(J,TEXT("ring"))});}
        for(const auto& V:Array(World,TEXT("obstacles"))){JPtr J=V->AsObject();Buildings.Add({Num(J,TEXT("x")),Num(J,TEXT("z")),Num(J,TEXT("w")),Num(J,TEXT("d")),Num(J,TEXT("h")),Str(J,TEXT("kind"))});}
        for(const auto& V:Array(World,TEXT("sites"))){JPtr J=V->AsObject();Sites.Add({Str(J,TEXT("id")),Str(J,TEXT("kind")),Str(J,TEXT("subtype")),{Num(J,TEXT("x")),Num(J,TEXT("z"))}});}
    }
    bool CanGrow(double X,double Y,double M,bool GroundCover=false)const{
        if(ReserveTract(X,Y,M))return false;
        if((FMath::Abs(X+404.)<30.+M&&FMath::Abs(Y-1046.)<24.+M)||
           (FMath::Abs(X+325.)<25.+M&&FMath::Abs(Y+180.)<24.+M)||
           (FMath::Abs(X-312.)<18.+M&&FMath::Abs(Y+179.)<23.+M)||
           (FMath::Abs(X+610.)<7.+M&&FMath::Abs(Y-804.)<26.+M))return false;
        if(TownPaving(X,Y,M))return false;
        if(LeisurePaving(X,Y,M))return false;
        if(LakeRadius(X,Y)<1.07||RuralReserve(X,Y,M))return false;
        if(!GroundCover&&OnFootpath(X,Y,M+.51))return false;
        if(FMath::Abs(Y+455.)<6.+M&&X>=-1160.&&X<=438.)return false;
        if((X>=40 && X<=117 && Y>=-124 && Y<=-54) || (X>=-36 && X<=37 && Y>=42 && Y<=98))return false;
        for(int RoadIndex:NearbyRoads(X,Y)){
            const FRoad& R=Roads[RoadIndex];
            const double Gap=(R.W==16.?8.75:R.W>=9.?5.1:R.W*.5)+M;
            if(X<FMath::Min(R.A.X,R.B.X)-Gap || X>FMath::Max(R.A.X,R.B.X)+Gap ||
               Y<FMath::Min(R.A.Y,R.B.Y)-Gap || Y>FMath::Max(R.A.Y,R.B.Y)+Gap)continue;
            if(SegDist({X,Y},R.A,R.B)<Gap)return false;
        }
        for(const FBuilding& B:Buildings)if(FMath::Abs(X-B.X)<B.W*.5+M&&FMath::Abs(Y-B.Y)<B.D*.5+M)return false;
        for(const FSite& S:Sites){
            if(S.Kind==TEXT("vehicle"))continue; // moving cars must not change a tree's location when reloading
            const double Gap=S.Kind==TEXT("monument")?20.:S.Kind==TEXT("camp")?12.:
                (S.Kind==TEXT("banya")||S.Kind==TEXT("tennis"))?6.:(GroundCover?2.5:4.);
            if((S.P-FVector2D(X,Y)).SizeSquared()<FMath::Square(Gap+M))return false;
        }
        return true;
    }
    void Land(){
        FarFields();
        constexpr int Tiles=8,Cells=13;
        constexpr double Size=36.,Step=Size/Cells;
        const FSite* Camp=Sites.FindByPredicate([](const FSite& S){return S.Kind==TEXT("camp");});
        const FVector2D Clearing=Camp?Camp->P:FVector2D(0,69);
        TArray<FVector2D> Verges[Tiles*Tiles];
        FRandomStream VergeR(Seed^0x4F212E);
        for(const FRoad& Road:Roads){
            if(Road.Ring)continue;
            const FVector2D V=Road.B-Road.A,Along=V.GetSafeNormal(),Across(-Along.Y,Along.X);
            for(double D=.65;D<V.Size();){
                const FVector2D Middle=Road.A+D*Along;
                const bool NearCamp=(Middle-Clearing).SizeSquared()<FMath::Square(35.);
                for(double Side:{-1.,1.}){
                    const FVector2D Centre=Middle+Across*(Side*(Road.W*.39+VergeR.FRandRange(.65f,2.1f)));
                    const int TX=FMath::FloorToInt((Centre.X+144.)/Size),TY=FMath::FloorToInt((Centre.Y+144.)/Size);
                    if(TX>=0&&TX<Tiles&&TY>=0&&TY<Tiles)Verges[TX*Tiles+TY].Add(Centre);
                }
                D+=NearCamp?VergeR.FRandRange(.85f,1.8f):VergeR.FRandRange(2.6f,5.1f);
            }
        }
        for(int TX=0;TX<Tiles;TX++)for(int TY=0;TY<Tiles;TY++){
            FBatch Surface,Grove,Deciduous;FRandomStream R(int32(uint32(Seed)+uint32(TX)*419u+uint32(TY)*619u));
            const double SX=-144.+TX*Size,SY=-144.+TY*Size;
            auto N=[&](double X,double Y){return FVector(Terrain(X-.25,Y)-Terrain(X+.25,Y),Terrain(X,Y-.25)-Terrain(X,Y+.25),.5).GetSafeNormal();};
            for(int IX=0;IX<Cells;IX++)for(int IY=0;IY<Cells;IY++){
                double X=SX+IX*Step,Y=SY+IY*Step;
                if(LeisurePit(X,Y)||GarageVoid(Surface,X,Y,Step))continue;
                FVector A=Foot(X,Y),B=Foot(X+Step,Y),C=Foot(X+Step,Y+Step),D=Foot(X,Y+Step);
                double CX=X+Step*.5,CY=Y+Step*.5,Noise=Dune(CX*.08,CY*.08);
                int Mat=LakeRadius(CX,CY)<1.09||Noise>.40?Rock:Soil;
                const float Damp=float(Ease(-.37,.46,Dune(CX*.035,CY*.041)));
                const FLinearColor Turf=FMath::Lerp(Ink(0x5C6B3F),Ink(0x9E935C),Damp);
                FLinearColor Col=(Mat==Rock?Hue(Rock,.92f):Turf)*float(.89+.21*Noise+.16*Dune(CX*.021,CY*.021));
                const FVector NA=N(X,Y),NB=N(X+Step,Y),NC=N(X+Step,Y+Step),ND=N(X,Y+Step);
                Surface.Face(Mat,A,B,C,FVector::UpVector,Col,NA,NB,NC);
                Surface.Face(Mat,A,C,D,FVector::UpVector,Col,NA,NC,ND);
            }
            // Vary stand density, and keep the skyline above the forest open from the arrival clearing.
            for(int I=0;I<13;I++){
                double X=SX+R.FRandRange(0,Size),Y=SY+R.FRandRange(0,Size);
                if(!CanGrow(X,Y,1.05))continue;
                double Patch=Dune(X*.032+13.,Y*.032),H=R.FRandRange(6.6,13.8);
                if((X>31&&Y< -48&&R.FRand()<.73)||(Patch<-.45&&R.FRand()<.52))continue;
                TreeTrunk(FVector(X,Y,FMath::Max(.16,H*.018)));
                if(Patch>.02&&R.FRand()<.67)PaperBirch(Deciduous,Foot(X,Y),H*.85,R);
                else Spruce(Grove,Foot(X,Y),H,R);
            }
            for(int I=0;I<25;I++){
                double X=SX+R.FRandRange(0,Size),Y=SY+R.FRandRange(0,Size);
                if(!CanGrow(X,Y,I<5?1.5:.35))continue;
                if(I<5){const double Radius=R.FRandRange(.42,1.78);Boulder(Grove,Foot(X,Y,-.07),Radius,R,I<3);SolidTrees.Add(FVector(X,Y,Radius*.7));}
                else {
                    FVector P=Foot(X,Y);const double Blade=R.FRandRange(.20,.87);
                    for(int J=0;J<6;J++){
                        double Az=R.FRandRange(0,6.28),Len=R.FRandRange(.2,.7)*Blade;
                        FVector D(FMath::Cos(Az),FMath::Sin(Az),0),S(-D.Y,D.X,0),End=P+D*Len+Lift(Blade);
                        Grove.Face(Reeds,P-S*.035,P+S*.035,End,D+FVector::UpVector,Hue(Reeds,R.FRandRange(.72,1.08)));
                    }
                }
            }
            // Share the existing tile's opaque, non-colliding Reeds section. Separate RNG preserves trees and props.
            FRandomStream CoverR(int32((uint32(Seed)^0x19D72u)+uint32(TX)*431u+uint32(TY)*659u));
            const bool NearCamp=(FVector2D(SX+Size*.5,SY+Size*.5)-Clearing).SizeSquared()<FMath::Square(39.);
            int Budget=NearCamp?168:90;
            auto Patch=[&](FVector2D Centre,bool Verge){
                const int Count=CoverR.RandRange(2,5);
                const bool FernPatch=CoverR.FRand()<(Verge?.12f:.25f);
                for(int K=0;K<Count&&Budget>0;++K){
                    const double X=Centre.X+CoverR.FRandRange(-.88f,.88f),Y=Centre.Y+CoverR.FRandRange(-.88f,.88f);
                    const bool Fern=FernPatch&&K%2==0;
                    if(!CanGrow(X,Y,Fern?.75:.4,true)||Terrain(X,Y)<WaterLevel+.32||Dune(X*.08,Y*.08)>.40)continue;
                    GroundPlant(Grove,Foot(X,Y,-.018),CoverR,Fern);
                    --Budget;
                }
            };
            for(const FVector2D& Centre:Verges[TX*Tiles+TY])Patch(Centre,true);
            for(int K=0;K<(NearCamp?52:24)&&Budget>0;++K){
                const FVector2D Centre(SX+CoverR.FRandRange(0.f,Size),SY+CoverR.FRandRange(0.f,Size));
                Patch(Centre,false);
            }
            Emit(Surface)->SetCullDistance(150000.f);
            if(!Grove.Sections[Bark].I.IsEmpty()||!Grove.Sections[Rock].I.IsEmpty()||!Grove.Sections[Reeds].I.IsEmpty())
                Emit(Grove)->SetCullDistance(52000.f);
            if(!Deciduous.Sections[Birch].I.IsEmpty()){
                auto* Trees=Emit(Deciduous);
                Trees->SetCullDistance(52000.f);
                BirchGroves.Add(Trees);
            }
        }
    }
    void Paths(){
        TractRoads();
        FBatch Liquid,Frozen;
        for(const FShore& L:Shores)for(int I=0;I<112;I++){
            double A=2*PI*I/112.,D=2*PI*(I+1)/112.;
            auto P=[&](double Ang,double Scale){return FVector(L.X+FMath::Cos(Ang)*L.RX*Scale,L.Y+FMath::Sin(Ang)*L.RY*Scale, WaterLevel);};
            FVector Centre(L.X,L.Y,WaterLevel);
            Liquid.Face(Water,Centre,P(A,1.025),P(D,1.025),FVector::UpVector,Hue(Water));
            Frozen.Face(Ice,Centre+Lift(.055),P(A,1.025)+Lift(.055),P(D,1.025)+Lift(.055),FVector::UpVector,Hue(Ice));
            if(I%8!=0)Liquid.Quad(Foam,P(A,.976)+Lift(.006),P(D,.976)+Lift(.006),P(D,.980)+Lift(.006),P(A,.983)+Lift(.006),FVector::UpVector,Hue(Foam,.76));
        }
        Lake=Emit(Liquid);Lake->SetCastShadow(false);IceCap=Emit(Frozen);IceCap->SetHiddenInGame(true);
    }
    void Inscription(FString Words,FVector P,FRotator Rot,float Size){
        auto* T=Make<UTextRenderComponent>();T->SetRelativeLocation(Unreal(P)*100.);
        T->SetRelativeRotation(Rot);T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetCullDistance(14000.f);T->SetWorldSize(Size);T->SetTextRenderColor(FColor(234,216,176));T->SetText(FText::FromString(Words));T->SetCastShadow(false);
    }
    void Bridge(FBatch& B){
        const double X=39,S=-29,N=-53,Z=DeckZ;
        B.Box(Concrete,FVector(X,N,Z-.71),FVector(8.7,1.35,1.44),Hue(Concrete));
        B.Box(Concrete,FVector(X,S,Z-.71),FVector(8.7,1.35,1.44),Hue(Concrete));
        for(double K=N;K<S;K+=.43)
            B.Box(Board,FVector(X,K+.2,Z-.12),FVector(8.12,.42,.24),Hue(Board,.69+.1*(1+FMath::Sin(K))));
        for(double Edge:{-4.1,4.1}){
            const double Side=X+Edge;
            B.Box(Rust,FVector(Side,(N+S)/2.,Z-.26),FVector(.28,S-N+.55,.69),Hue(Rust,.8));
            // Six triangular through-truss bays, gusset plates and running steel angle.
            for(int I=0;I<=6;I++){
                double Y=N+(S-N)*I/6,Height=(I==0||I==6?1.:3.52);
                FVector BaseP(Side,Y,Z+.1),TopP(Side,Y,Z+Height);
                B.Rod(Rust,BaseP,TopP,.135,.135,4,Hue(Rust));
                B.Box(Rust,BaseP+Lift(.11),FVector(.22,.46,.39),Hue(Rust,.84));
                if(I<6){
                    const double NextH=(I==5?1.:3.52),NextY=Y+4.;
                    B.Rod(Rust,TopP,FVector(Side,NextY,Z+NextH),.17,.17,4,Hue(Rust,1.04));
                    B.Rod(Rust,BaseP,FVector(Side,NextY,Z+NextH),.096,.096,4,Hue(Rust,.92));
                    B.Rod(Rust,TopP,FVector(Side,NextY,Z+.13),.082,.082,4,Hue(Rust,.8));
                }
            }
            for(double H:{.52,1.05})B.Rod(Zinc,FVector(Side,N,Z+H),FVector(Side,S,Z+H),.044,.044,6,Hue(Zinc,.74));
        }
        for(const double Y:{N+4.,N+12.,N+20.}) B.Rod(Rust,FVector(X-4.1,Y,Z+3.53),FVector(X+4.1,Y,Z+3.53),.14,.14,4,Hue(Rust));
        for(const double Y:{-60.,-29.})for(const double SG:{-1.,1.}) {
            FVector P=Foot(X+SG*4.4,Y);B.Rod(Zinc,P,P+Lift(2),.10,.10,6,Hue(Zinc));B.Box(Canvas,P+Lift(1.7),FVector(.34,.24,.31),Hue(Canvas));}
        B.Box(Oxide,FVector(X-4.33,-28.3,Z+.52),FVector(.77,.85,1.21),Hue(Oxide));
        B.Box(Oxide,FVector(X+4.85,-29.,Z+1.6),FVector(1.74,.11,.84),Hue(Oxide,.8));
        Inscription(TEXT("р. УЙ"),FVector(X+4.85,-28.92,Z+1.64),FRotator(0,180,0),15);
    }
    void MillWorks(FBatch& B){
        // A belt-driven timber mill and its rusted penstock occupy the north bank of the mill road.
        FVector BaseP=Foot(-37.,-31.);const double R=2.40;FVector Centre(-42.28,-30.8,BaseP.Z+R-.05);
        FBatch W;for(double X:{-.48,.48})for(int I=0;I<24;I++){
            double A=I*2*PI/24.,T=(I+1)*2*PI/24.;
            FVector P(X,R*FMath::Cos(A),R*FMath::Sin(A)),Q(X,R*FMath::Cos(T),R*FMath::Sin(T));
            W.Rod(Oxide,P,Q,.14,.14,5,Hue(Oxide));if(I%3==0)W.Rod(Board,FVector(X,0,0),P,.096,.096,4,Hue(Board,.77));
            if(X>0 && I%2==0)W.Rod(Board,P,FVector(-.58,P.Y,P.Z),.17,.17,4,Hue(Board));
        }
        W.Rod(Rust,FVector(-.95,0,0),FVector(.95,0,0),.19,.19,8,Hue(Rust));MillWheel=Emit(W,nullptr,Centre);
        // A downhill, three-section penstock delivers to the upstream side of the wheel.
        const FVector Mouth(Centre.X-.31,Centre.Y-2.32,Centre.Z+.64);
        FVector A=Foot(-47.,-38.,1.65), D=Foot(-62.,-48.,3.38);
        A.Z=FMath::Max(A.Z,Mouth.Z+.55); D.Z=FMath::Max(D.Z,A.Z+1.20);
        const FVector Elbow(-44.1,-35.8,A.Z-.21);
        B.Rod(Oxide,D,A,.74,.74,12,Hue(Oxide));
        B.Rod(Oxide,A,Elbow,.74,.65,12,Hue(Oxide));
        B.Rod(Oxide,Elbow,Mouth,.65,.38,12,Hue(Oxide));
        auto Pier=[&](FVector P,double Radius){
            // Reach the underside of the pipe from the sampled ground, including on the higher bank.
            const double Bottom=Foot(P.X,P.Y,-.12).Z, Top=P.Z-Radius+.06;
            const double Height=FMath::Max(.24,Top-Bottom);
            B.Box(Concrete,FVector(P.X,P.Y,Top-Height*.5),FVector(1.43,1.53,Height),Hue(Concrete));
            B.Box(Zinc,FVector(P.X,P.Y,Top-.015),FVector(1.48,1.15,.095),Hue(Zinc,.84));
        };
        for(int I=0;I<=9;I++){
            const FVector P=FMath::Lerp(A,D,I/9.);
            B.Rod(Rust,P,P+(D-A).GetSafeNormal()*.11,.786,.786,12,Hue(Rust,.78));
            if(I%3==0)Pier(P,.74);
        }
        B.Rod(Rust,Elbow,Elbow+(Mouth-Elbow).GetSafeNormal()*.13,.695,.695,12,Hue(Rust,.85));
        Pier(Elbow,.65);
        const FVector Lip=Mouth+(Mouth-Elbow).GetSafeNormal()*.20;
        B.Rod(Zinc,Mouth,Lip,.406,.406,12,Hue(Zinc,.8));
        B.Quad(Foam,Lip+FVector(-.19,0,-.12),Lip+FVector(.19,0,-.12),
               Lip+FVector(.17,.43,-.50),Lip+FVector(-.17,.43,-.50),FVector(0,1,1),Hue(Foam,.65));

        for(int I=0;I<7;I++){
            double Y=-35.6+I;
            B.Box(Concrete,FVector(-43.3,Y,Centre.Z-1.42),FVector(2.24,.88,.36),Hue(Concrete));
            B.Box(Foam,FVector(-43.33,Y,Centre.Z-1.21),FVector(1.25,.84,.025),Hue(Foam,.72));
        }
        // Three small stepped sluices stand in the lake margin. Keep the trails and the mill approach clear.
        const double Left=-53.25, Span=3.45, Upstream=-9.2, Run=1.48, Bed=WaterLevel-.34;
        const double Crest[]={WaterLevel+1.10,WaterLevel+.71,WaterLevel+.34,WaterLevel+.04};
        // A shallow tailrace fans out into the three bays. The existing mill road crosses above its culvert.
        const FVector2D Race[]={{-43.33,-27.85},{-43.65,-27.3},{-44.85,-22.0},{-45.5,-18.4},
                                {-47.1,-13.75},{Left+Span*1.5,-11.3},{Left+Span*1.5,Upstream}};
        const double Width[]={.55,.56,.63,.70,.79,.92,(3.*Span-.21)*.5};
        auto RaceLevel=[&](int I){
            if(I==0)return Centre.Z-1.19;
            if(I>=5)return Crest[0]+.04;
            const double T=(Race[I].Y-Race[0].Y)/(Upstream-Race[0].Y);
            return FMath::Max(Foot(Race[I].X,Race[I].Y,.035).Z,FMath::Lerp(Centre.Z-1.19,Crest[0]+.04,T));};
        auto Edge=[&](int I,double Side){return FVector(Race[I].X+Width[I]*Side,Race[I].Y,RaceLevel(I));};
        for(int I=0;I<6;I++){
            if(I==1){
                // The pipe crown remains below the actual terrain along the whole crossing.
                for(int Segment=0;Segment<6;Segment++){
                    auto Under=[&](double T){double X=FMath::Lerp(Race[1].X,Race[2].X,T),Y=FMath::Lerp(Race[1].Y,Race[2].Y,T);
                        return Foot(X,Y,-.50);};
                    B.Rod(Concrete,Under(Segment/6.),Under((Segment+1)/6.),.40,.40,10,Hue(Concrete,.78));
                }
                continue;
            }
            B.Quad(Water,Edge(I,-1),Edge(I,1),Edge(I+1,1),Edge(I+1,-1),FVector::UpVector,Hue(Water,.91));
            for(double Side:{-1.,1.}){
                const FVector P=Edge(I,Side),Q=Edge(I+1,Side);
                B.Quad(Concrete,P-Lift(.23),Q-Lift(.23),Q+Lift(.09),P+Lift(.09),FVector(Side,0,0),Hue(Concrete,.86));
                B.Rod(Concrete,P+Lift(.10),Q+Lift(.10),.075,.075,4,Hue(Concrete,.90));
            }
        }
        for(int Bay=0;Bay<3;Bay++){
            const double L=Left+Bay*Span+.16, H=Left+(Bay+1)*Span-.16;
            for(int Tread=0;Tread<3;Tread++){
                const double Z0=Upstream+Run*Tread,Z1=Z0+Run,Top=Crest[Tread],Next=Crest[Tread+1];
                B.Box(Concrete,FVector((L+H)*.5,(Z0+Z1)*.5,(Top+Bed)*.5),
                      FVector(H-L,Run,Top-Bed),Hue(Concrete,.85f+.045f*Tread));
                // Leave exposed stone along the sides; water falls over each nosing into the lower pool.
                const double LX=L+.12,RX=H-.12,Skin=.035;
                B.Quad(Water,FVector(LX,Z0,Top+Skin),FVector(RX,Z0,Top+Skin),
                       FVector(RX,Z1,Top+Skin),FVector(LX,Z1,Top+Skin),FVector::UpVector,Hue(Water,1.10));
                B.Quad(Foam,FVector(LX,Z1,Top+Skin),FVector(RX,Z1,Top+Skin),
                       FVector(RX,Z1+.14,Next+Skin),FVector(LX,Z1+.14,Next+Skin),FVector(0,1,.2),Hue(Foam,.80));
            }
        }
        for(int Divider=0;Divider<=3;Divider++){
            const double PX=Left+Span*Divider, Tail=Upstream+Run*3.;
            B.Box(Concrete,FVector(PX,(Upstream+Tail)*.5,(Crest[1]+.28+Bed)*.5),FVector(.29,Tail-Upstream+.36,Crest[1]+.28-Bed),Hue(Concrete));
            B.Box(Concrete,FVector(PX,Upstream+.46,(Crest[0]+.33+Bed)*.5),FVector(.39,1.62,Crest[0]+.33-Bed),Hue(Concrete));
            B.Box(Oxide,FVector(PX,Upstream+.28,Crest[0]+.39),FVector(.48,.62,.14),Hue(Oxide));
        }
        // A narrow service walk and two courses of handrail follow the outside of the weir.
        const double CatX=Left-.54, CatZ=WaterLevel+1.35, StartZ=Upstream-.95, EndZ=Upstream+4.92;
        B.Box(Board,FVector(CatX,(StartZ+EndZ)*.5,CatZ),FVector(1.04,EndZ-StartZ,.18),Hue(Board,.84));
        for(int I=0;I<=4;I++){
            const double Z=FMath::Lerp(StartZ,EndZ,I/4.);
            B.Rod(Rust,FVector(CatX-.42,Z,CatZ+.09),FVector(CatX-.42,Z,CatZ+1.04),.054,.054,6,Hue(Rust));
        }
        for(double Level:{.54,1.04})
            B.Rod(Zinc,FVector(CatX-.42,StartZ,CatZ+Level),FVector(CatX-.42,EndZ,CatZ+Level),.038,.038,6,Hue(Zinc,.76));
        B.Box(Oxide,BaseP+FVector(-.3,4.58,2.7),FVector(5.4,.11,.86),Hue(Oxide,.70));
        Inscription(TEXT("ГИДРОУЗЕЛ  07"),BaseP+FVector(-.3,4.66,2.74),FRotator(0,180,0),24);
    }
    void SiteProp(const FSite& S, FBatch& Static){
        const FVector P=Foot(S.P.X,S.P.Y); const FString& Kind=S.Kind;
        if(Kind==TEXT("fish")){
            if(S.Id.StartsWith(TEXT("tract-lake-")))return;
            const bool West=S.Id==TEXT("dock");
            auto Pier=[&](double D,double Across){
                const double Z=PierHeight(West,D);
                return West?FVector(-13.5-D,17.+Across,Z):FVector(62.+Across,-29.-D,Z);
            };
            for(int I=0;I<26;++I){
                const double A=I*.25,B=A+.242;
                const FLinearColor Grain=Hue(Board,.73+.06*(I%4));
                Static.Quad(Board,Pier(A,-1),Pier(A,1),Pier(B,1),Pier(B,-1),FVector::UpVector,Grain);
                for(double Side:{-1.,1.}){
                    const FVector Start=Pier(A,Side),End=Pier(B,Side);
                    Static.Quad(Board,Start,End,End-Lift(.11),Start-Lift(.11),Start-Pier(A,0),Grain*.76);
                    if(I%6==1){
                        const FVector Post=Pier(A,Side*.925);
                        Static.Rod(Bark,Post-Lift(3.8),Post+Lift(.38),.096,.08,7,Hue(Bark));
                    }
                }
            }
        }else if(Kind==TEXT("store")){
            Static.Box(Concrete,P+FVector(0,1.25,1.65),FVector(8.7,3.8,3.3),Hue(Concrete,.84));
            Static.Box(Glass,P+FVector(-1.9,-.70,1.25),FVector(2.5,.10,2.25),Hue(Glass,1.18));
            Static.Box(Glass,P+FVector(1.9,-.70,1.25),FVector(1.65,.10,2.25),Hue(Glass,1.18));
            Static.Box(Oxide,P+FVector(0,-.82,2.75),FVector(8.9,.22,.52),Ink(0xEEE8DE));
            Static.Box(Alder,P+FVector(0,-.94,2.75),FVector(8.4,.08,.14),Ink(0x249150));
            for(double X:{-4.1,4.1})Static.Box(Rust,P+FVector(X,-.96,2.75),FVector(.16,.10,.53),Ink(0xE74336));
            Inscription(TEXT("ФАСОЛЬ"),P+FVector(0,-1.08,2.79),FRotator(0,0,0),34);
            Inscription(TEXT("24 ЧАСА"),P+FVector(0,-1.09,2.18),FRotator(0,0,0),17);
        }else if(Kind==TEXT("dealer")){Showroom(Static,P);
        }else if(Kind==TEXT("garage")){
            // The bay has no invisible end wall. Width and depth match tract.js.
            for(double Side:{-1.,1.}){
                const FVector Wall=P+FVector(Side*4.1,0,1.68);
                Static.Box(Concrete,Wall,FVector(.2,7.,3.36),Ink(0xB99277));
                for(double Y=-3.;Y<=3.;Y+=1.5)
                    Static.Box(Oxide,Wall+FVector(0,Y,0),FVector(.25,.11,3.37),Ink(0x575F62));
                Static.Box(Oxide,P+FVector(0,Side*3.47,3.05),FVector(8.35,.20,.63),Ink(0x275474));
                Inscription(TEXT("АВТОСЕРВИС"),P+FVector(0,Side*3.59,3.05),FRotator(0,Side>0?180:0,0),24);
            }
            Static.Box(Zinc,P+Lift(3.43),FVector(8.9,7.36,.18),Ink(0x64676D));
        }else if(Kind==TEXT("banya")||Kind==TEXT("tennis")){
            PastimeProp(S,Static);
        }else if(Kind==TEXT("monument")){
            Monument(Static,P);
        }else if(Kind==TEXT("sign")){
            const FVector Sign=P+FVector(6,0,0);
            for(double X:{-1.6,1.6})Static.Rod(Zinc,Sign+FVector(X,0,0),Sign+FVector(X,0,4.4),.065,.065,8,Hue(Zinc));
            Static.Box(Oxide,Sign+Lift(3.6),FVector(4.5,.12,1.4),Ink(0x174F78));
            Inscription(TEXT("А-310  ЧЕЛЯБИНСК"),Sign+FVector(0,.075,3.87),FRotator(0,180,0),22);
            Inscription(TEXT("ТРОИЦК   /   ЦЕНТР"),Sign+FVector(0,.075,3.35),FRotator(0,180,0),22);
            SolidTrees.Add(FVector(Sign.X-1.6,Sign.Y,.1));SolidTrees.Add(FVector(Sign.X+1.6,Sign.Y,.1));
        }else if(Kind==TEXT("vehicle")){
            if(P.X*P.X+P.Y*P.Y<180.*180.)ImportVehicle(S,P);
        }
    }
    // Both the editor baker and the playable valley call the same geometry builders.
    void AttachLandmark(const TCHAR* Name, const FBatch& Batch, bool bBake)
    {
        const FString Id(Name);
        const FString AssetPath=FString::Printf(TEXT("/Game/Alder/Landmarks/SM_%s.SM_%s"),Name,Name);
        UStaticMesh* Asset=bBake ? nullptr : LoadObject<UStaticMesh>(nullptr,*AssetPath,nullptr,LOAD_NoWarn);
        if(Asset)
        {
            auto* Component=Make<UStaticMeshComponent>();
            Component->SetStaticMesh(Asset);
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            // A mesh only exports its nonempty sections. The section ID survives in the slot name.
            for(int32 Surface=0;Surface<SurfaceCount;++Surface)
            {
                const FName SlotName(*FString::Printf(TEXT("Surface_%d"),Surface));
                const int32 Slot=Component->GetMaterialIndex(SlotName);
                if(Slot!=INDEX_NONE && Palette[Surface].M)Component->SetMaterial(Slot,Palette[Surface].M);
            }
            return;
        }
        auto* Source=Emit(Batch);
        if(bBake)Source->ComponentTags.Add(FName(*(FString(TEXT("AlderBake_"))+Id)));
    }

    void Landmarks(bool bBake)
    {
        FBatch Trestle,Headworks;
        // These calls also spawn the separate waterwheel and sign components.
        Bridge(Trestle);
        MillWorks(Headworks);
        const FBuilding* Mill=Buildings.FindByPredicate([](const FBuilding& H){return H.X==-37. && H.Y==-31.;});
        // The editor's transient preview does not load a survival save or a valley map.
        const FBuilding DefaultMill={-37.,-31.,10.,9.,5.,TEXT("house")};
        const FBuilding& H=Mill ? *Mill : DefaultMill;
        Cabin(Headworks,Foot(H.X,H.Y),H.W,H.D,H.H,true,false);
        AttachLandmark(TEXT("Trestle"),Trestle,bBake);
        AttachLandmark(TEXT("Headworks"),Headworks,bBake);
    }

    void District(){
        FBatch Static,Windows[3];FRandomStream R(int32(uint32(Seed)+1245u));
        for(const auto& H:Buildings){
            if(H.X==-37. && H.Y==-31.)continue;
            if(H.Type==TEXT("house")||H.Type==TEXT("shed"))
                Cabin(Static,Foot(H.X,H.Y),H.W,H.D,H.H,false,H.X>30&&H.Y< -40);
            else TractBuilding(H,Windows[H.X< -1000?1:H.Y< -720?2:0]);
        }
        Landmarks(false);
        for(const auto& S:Sites)SiteProp(S,Static);
        BuildLeisure(Static);BuildWinterStops();BuildFord();
        TownWeather(Windows);RoadsideLights();BuildTown();
        // Long folded shield outcrops and white quartz bands on the western escarpment.
        for(int I=0;I<40;I++){double X=-94.-R.FRandRange(0,21),Y=-100+I*5.+R.FRandRange(-3,3);
            if(CanGrow(X,Y,5.)){
                const double Radius=R.FRandRange(2.7,5.9);
                Boulder(Static,Foot(X,Y,-.45),Radius,R,true);SolidTrees.Add(FVector(X,Y,Radius*.81));
            }
        }
        // Telephone line climbing out of the basin, with a working cable sag between poles.
        FVector Prev=FVector::ZeroVector;
        for(int I=0;I<11;I++){double X=I<5?22.+I*4.05:38.2+(I-4)*5.50,Y=32.-I*11.7;
            FVector P=Foot(X,Y);if(!CanGrow(X,Y,.32))continue;
            SolidTrees.Add(FVector(X,Y,.15));
            Static.Rod(Bark,P,P+FVector(.13,0,5.7),.155,.09,8,Hue(Bark));
            FVector Top=P+FVector(.13,0,5.37);Static.Box(Board,Top,FVector(1.58,.13,.14),Hue(Board,.82));
            for(double Off:{-.61,.61}){
                Static.Rod(Glass,Top+FVector(Off,0,.05),Top+FVector(Off,0,.23),.065,.086,6,Hue(Glass,1.2));
                if(!Prev.IsNearlyZero())for(int K=0;K<6;K++){
                    auto Cable=[&](double T){return FMath::Lerp(Prev,Top,T)+FVector(Off,0,.23-.68*4*T*(1-T));};
                    Static.Rod(Zinc,Cable(K/6.),Cable((K+1)/6.),.022,.022,4,Hue(Zinc,.46));}
            }
            Prev=Top;
        }
        Emit(Static)->SetCullDistance(83000.f);
        Lamp=Make<UPointLightComponent>();Lamp->SetRelativeLocation(Unreal(Foot(35.1,-28.3,2.25))*100.);
        Lamp->SetAttenuationRadius(560);Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetIntensity(12.f);Lamp->SetLightColor(Ink(0xF5A965));Lamp->SetCastShadows(false);
        BuildSky();
    }
#include "AlderNature.inl"
#include "AlderBoat.inl"
#include "AlderTract.inl"
#include "AlderYard.inl"
#include "AlderEstate.inl"
#include "AlderPastimes.inl"
#include "AlderLeisure.inl"
#include "AlderTown.inl"
#include "AlderClub.inl"
#include "AlderBody.inl"
#include "AlderSky.inl"
#include "AlderPrecipitation.inl"
#include "AlderFriends.inl"
#include "AlderWinterLife.inl"
#include "AlderWinterStops.inl"
#include "AlderSnowFort.inl"
#include "AlderAlbum.inl"
#include "AlderWetRoad.inl"
    FBeast MakeBeast(const FString& Kind);
    void Wildlife(const JPtr& State,float Dt);
    void Climate(const FString& Now,const FString& Front,double Hour,float DeltaSeconds);
    void WeatherFX(const JPtr& State,float Dt);
    void Update(const JPtr& State,float Dt);
    bool ImportVehicle(const FSite& Site,const FVector& P);
    void UpdateVehicles(const JPtr& State,float Dt);
    UProceduralMeshComponent* ItemMesh(const FString& Item,int32 Count,bool bOpen,USceneComponent* Parent=nullptr);
    void UpdateItems(const JPtr& State);
    void Monument(FBatch& B,const FVector& P);
};
AAlderLandscape::AAlderLandscape()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("DistrictOrigin"));SetRootComponent(Origin);
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LowSun"));Sun->SetupAttachment(Origin);
    Sun->SetMobility(EComponentMobility::Movable);Sun->bAtmosphereSunLight=true;Sun->SetCastShadows(true);Sun->DynamicShadowDistanceMovableLight=3300.f;Sun->DynamicShadowCascades=1;
    Sky=CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyBounce"));Sky->SetupAttachment(Origin);
    Sky->SetMobility(EComponentMobility::Movable);Sky->SetRealTimeCaptureEnabled(false);Sky->SetIntensity(1.f);
    Atmosphere=CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("ShieldSky"));Atmosphere->SetupAttachment(Origin);
    Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("RiverMist"));Fog->SetupAttachment(Origin);
    Fog->SetFogDensity(.018f);Fog->SetFogHeightFalloff(.19f);Fog->SetFogMaxOpacity(.92f);
    Fog->SetStartDistance(220.f);Fog->bEnableVolumetricFog=false;
    Grade=CreateDefaultSubobject<UPostProcessComponent>(TEXT("DistrictGrade"));Grade->SetupAttachment(Origin);
    Grade->bUnbound=true;Grade->Priority=10.f;Grade->BlendWeight=1.f;
    // At manual EV100 zero the renderer scales luminance by 2^ExposureBias.
    // A fixed reference keeps the first outdoor frame and dark sky independent of metering history.
    Grade->Settings.bOverride_AutoExposureMethod=true;Grade->Settings.AutoExposureMethod=AEM_Manual;
    Grade->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Grade->Settings.AutoExposureApplyPhysicalCameraExposure=false;
    Grade->Settings.bOverride_AutoExposureBias=true;Grade->Settings.AutoExposureBias=0.f;
    Grade->Settings.bOverride_AutoExposureBiasCurve=true;Grade->Settings.AutoExposureBiasCurve=nullptr;
}
void AAlderLandscape::SetIndieLook(bool bEnabled)
{
    if(bLookApplied&&bIndieLook==bEnabled)return;
    bIndieLook=bEnabled;
    bLookApplied=true;
    auto* Dome=bEnabled?LoadObject<UTextureCube>(nullptr,
        TEXT("/Game/Alder/Surfaces/T_Alder_Overcast1.T_Alder_Overcast1"),nullptr,LOAD_NoWarn):nullptr;
    bSkyProbe=Dome!=nullptr;
    Sky->SourceType=Dome?SLS_SpecifiedCubemap:SLS_CapturedScene;
    Sky->SetCubemap(Dome);
    Sky->SetLowerHemisphereColor(bEnabled?FLinearColor(.57f,.55f,.59f):FLinearColor::Black);
    auto& Post=Grade->Settings;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=bEnabled?FVector4(.99,.986,1.,.88):FVector4(1.,.96,.98,.955);
    Post.bOverride_ColorContrast=true;Post.ColorContrast=FVector4(1.,1.,1.,bEnabled?1.045:1.035);
    Post.bOverride_BloomIntensity=true;Post.BloomIntensity=bEnabled?.198f:.36f;
    Post.bOverride_BloomThreshold=true;Post.BloomThreshold=bEnabled?1.65f:1.15f;
    Post.bOverride_LensFlareIntensity=true;Post.LensFlareIntensity=bEnabled?0.f:.13f;
    Post.bOverride_ScreenSpaceReflectionIntensity=true;Post.ScreenSpaceReflectionIntensity=bEnabled?36.f:64.f;
    Post.bOverride_ScreenSpaceReflectionQuality=true;Post.ScreenSpaceReflectionQuality=35.f;
    Post.bOverride_ScreenSpaceReflectionMaxRoughness=true;Post.ScreenSpaceReflectionMaxRoughness=.46f;
    Post.bOverride_VignetteIntensity=true;Post.VignetteIntensity=bEnabled?.18f:.16f;
    Post.bOverride_FilmGrainIntensity=true;Post.FilmGrainIntensity=bEnabled?.10f:0.f;
    Post.bOverride_MotionBlurAmount=true;Post.MotionBlurAmount=bEnabled?0.f:.08f;
    // Regrade the paused scene without stepping weather, wheels or particles.
    if(Scenery&&Scenery->SkyClock>=0.f){
        const double CurrentHour=Scenery->SkyClock;
        Scenery->SkyClock=48.f;
        Scenery->Climate(Scenery->Season,Scenery->Weather,CurrentHour,0.f);
    }
}
AAlderLandscape::~AAlderLandscape()=default;
void AAlderLandscape::EndPlay(const EEndPlayReason::Type Reason){
    if(EstatePlayer)EstatePlayer->Close();
    Super::EndPlay(Reason);
}
void AAlderLandscape::Build(const TSharedPtr<FJsonObject>& World,int32 Seed)
{
    if(!World)return;
    if(!bLookApplied)SetIndieLook(true);
    if(!Scenery)Scenery=MakeShared<FAlderScenery>(this);else Scenery->Reset();
    Scenery->Seed=Seed;Scenery->Materials();Scenery->ReadMap(World);
    Scenery->Land();Scenery->Paths();Scenery->District();
    Scenery->Climate(TEXT("winter"),TEXT("snow"),17.7,0.f);
}
void AAlderLandscape::Sync(const TSharedPtr<FJsonObject>& State,float Dt){if(Scenery){Scenery->Update(State,FMath::Max(0.f,Dt));Scenery->UpdatePrints(State);Scenery->WetReflections(State);}}
float AAlderLandscape::GroundAt(float X,float Y)const{
    const double East=Y*.01,South=-X*.01;
    const double Top=Ground(East,South,Scenery&&Scenery->Winter);
    return float(100.*(Top+(Scenery?Scenery->RoadHeight(East,South):0.)));
}

#include "AlderWildlife.inl"
#include "AlderVehicles.inl"
#include "AlderWeather.inl"
#include "AlderLandmarkEntry.inl"
