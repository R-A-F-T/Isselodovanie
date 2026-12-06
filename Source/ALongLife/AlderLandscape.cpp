#include "AlderLandscape.h"
#include "AlderGeometry.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Components/DirectionalLightComponent.h"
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
double LakeRadius(double X,double Y) {
    return FMath::Min(FMath::Sqrt(FMath::Square((X+48)/32.)+FMath::Square((Y-14)/24.)),
                      FMath::Sqrt(FMath::Square((X-67)/49.)+FMath::Square((Y+41)/9.)));
}
constexpr double WaterLevel=-.6,DeckZ=1.86;
double Terrain(double X,double Y) {
    const double Distance=FMath::Sqrt(X*X+Y*Y);
    const double Fold=Dune(X*.016+33.,Y*.016-18.)*2.7 + Dune(X*.045-14.,Y*.045+9.)*.60 + Dune(X*.12,Y*.12)*.17;
    const double Crest=FMath::Max(0.,-.59*X+.32*Y-26.)*.092;
    const double Rim=Ease(128.,216.,Distance)*(8.+11.*Dune(X*.011,Y*.011));
    const double Shelf=1.56+Fold+Crest+Rim;
    const double L=LakeRadius(X,Y);
    return FMath::Lerp(WaterLevel-1.6, Shelf, Ease(.91,1.15,L));
}
// Match the actual terrain triangles (36-m tiles, 13 cells), not the analytic
// height between their vertices. Roads and vehicles must sit on rendered ground.
double SurfaceHeight(double X,double Y){
    constexpr double Step=36./13.;
    const double X0=FMath::FloorToDouble((X+144.)/Step)*Step-144.,Y0=FMath::FloorToDouble((Y+144.)/Step)*Step-144.;
    const double U=(X-X0)/Step,V=(Y-Y0)/Step,A=Terrain(X0,Y0),C=Terrain(X0+Step,Y0+Step);
    return V<=U?A+(Terrain(X0+Step,Y0)-A)*(U-V)+(C-A)*V:A+(C-A)*U+(Terrain(X0,Y0+Step)-A)*(V-U);
}
double Ground(double X,double Y,bool Winter){
    const double Natural=SurfaceHeight(X,Y);
    if(X>=35.0 && X<=43.0 && Y>=-53. && Y<=-29.)return FMath::Max(Natural,DeckZ);
    if(X>=35.&&X<=43.&&Y> -29.&&Y< -24.5)return FMath::Lerp(Natural,DeckZ,Ease(-24.5,-29.,Y));
    if(X>=35.&&X<=43.&&Y< -53.&&Y> -57.5)return FMath::Lerp(Natural,DeckZ,Ease(-57.5,-53.,Y));
    return Winter && LakeRadius(X,Y)<1.01?FMath::Max(Natural,WaterLevel+.055):Natural;
}
FVector Foot(double X,double Y,double DZ=0) {return FVector(X,Y,Terrain(X,Y)+DZ);}
double SegDist(FVector2D P,FVector2D A,FVector2D B) {FVector2D D=B-A;double T=FMath::Clamp(FVector2D::DotProduct(P-A,D)/FMath::Max(D.SizeSquared(),.00001),0.,1.);return (P-A-T*D).Size();}
struct FRoad { FVector2D A,B;double W; };
struct FBuilding { double X,Y,W,D,H; };
struct FSite {FString Id,Kind,Sub;FVector2D P;int Note=-1;};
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
void PaperBirch(FBatch& B,FVector P,double H,FRandomStream& R)
{
    FVector Bend=P+FVector(R.FRandRange(-.3,.3),R.FRandRange(-.3,.3),H*.55);
    FVector Top=P+FVector(R.FRandRange(-.8,.8),R.FRandRange(-.7,.7),H);
    B.Rod(Birch,P,Bend,H*.016,H*.012,6,Hue(Birch));B.Rod(Birch,Bend,Top,H*.012,.025,6,Hue(Birch));
    for(int K=0;K<8;K++){
        double F=R.FRandRange(.06,.68);FVector Spot=F<.55? FMath::Lerp(P,Bend,F/.55) : FMath::Lerp(Bend,Top,(F-.55)/.45);
        const double R0=H*(.016-F*.009);
        B.Rod(Bark,Spot,Spot+Lift(.04+K%3*.033),R0*1.045,R0*1.025,5,Hue(Bark,.63));
    }
    const double Angle=R.FRandRange(0.,6.);
    for(int K=0;K<8;K++){
        double F=.39+K*.068,Az=Angle+K*2.41,Reach=H*(.21-.10*F)*R.FRandRange(.83,1.27);
        FVector Hub=FMath::Lerp(P,Top,F),V(FMath::Cos(Az)*Reach,FMath::Sin(Az)*Reach,H*.14);
        FVector Elbow=Hub+V*.53-Lift(H*.023),End=Hub+V;
        B.Rod(Birch,Hub,Elbow,H*.007,.032,4,Hue(Birch,.87));B.Rod(Bark,Elbow,End,.04,.01,4,Hue(Bark));
        B.Blob(Alder,End+Lift(H*.045),FVector(Reach*.60,Reach*.49,H*.09),Hue(Alder,R.FRandRange(.77,1.17)),6,3,.18,Az);
    }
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
    double HomeWidth=4.7,HomeDepth=4.9,HomeSetback=3.;
    TArray<FSite> Sites;
    TArray<UActorComponent*> Owned;
    TMap<int,UProceduralMeshComponent*> Notes;
    TMap<FString,UProceduralMeshComponent*> Resources;
    TMap<FString,USceneComponent*> Vehicles;
    TMap<FString,UStaticMeshComponent*> SteeringWheels;
    TMap<FString,FVehicleRig> Rigs;
    TMap<FString,UProceduralMeshComponent*> LooseItems;
    TArray<FVector> SolidTrees;
    UProceduralMeshComponent* HeldItem=nullptr;
    FString HeldType;
    TMap<FString,FBeast> Beasts;
    UProceduralMeshComponent *Lake=nullptr,*IceCap=nullptr,*Wheel=nullptr,*Gate=nullptr,*Home=nullptr,*Cellar=nullptr,*SnowLeaves=nullptr;
    UInstancedStaticMeshComponent* Rain=nullptr;
    UPointLightComponent* Lamp=nullptr;
    FString LastPlot,Season,Weather;
    TArray<UProceduralMeshComponent*> BirchGroves;
    int32 Seed=0;uint32 Iter=0;float WheelAngle=0,SkyClock=-1.f,WeatherTime=0;
    float WeatherLight=1.f,FogDensity=.014f;
    bool Winter=false;
    explicit FAlderScenery(AAlderLandscape* A):Owner(A){}
    template<typename T> T* Make(USceneComponent* Parent=nullptr){
        T* C=NewObject<T>(Owner);Owner->AddInstanceComponent(C);C->SetupAttachment(Parent?Parent:Owner->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);C->RegisterComponent();Owned.Add(C);return C;
    }
    void Reset(){
        for(int I=Owned.Num()-1;I>=0;--I)if(IsValid(Owned[I]))Owned[I]->DestroyComponent();
        Owned.Reset();Sites.Reset();Roads.Reset();Buildings.Reset();Notes.Reset();Resources.Reset();Vehicles.Reset();SteeringWheels.Reset();Beasts.Reset();BirchGroves.Reset();
        Rigs.Reset();LooseItems.Reset();SolidTrees.Reset();HeldItem=nullptr;HeldType.Reset();
        LastPlot.Empty();Season.Empty();Weather.Empty();Lake=IceCap=Wheel=Gate=Home=Cellar=SnowLeaves=nullptr;Rain=nullptr;Lamp=nullptr;Winter=false;SkyClock=-1.f;
    }
    UProceduralMeshComponent* Emit(const FBatch& B,USceneComponent* Parent=nullptr,FVector P=FVector::ZeroVector){
        auto* Mesh=Make<UProceduralMeshComponent>(Parent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetRelativeLocation(Unreal(P)*100.); B.Install(Mesh,[this](int S)->UMaterialInterface*{return Palette[S].M;});return Mesh;
    }
    void Materials(){
        UMaterialInterface* Fallback=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        for(int S=0;S<SurfaceCount;S++){
            FString Name=TEXT("M_Alder_");Name+=Family(S);
            FString Path=FString::Printf(TEXT("/Game/Alder/Surfaces/%s.%s"),*Name,*Name);
            UMaterialInterface* Authored=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn);
            auto* M=UMaterialInstanceDynamic::Create(Authored?Authored:Fallback,Owner);
            Palette[S]={M,Authored!=nullptr}; if(M)M->SetVectorParameterValue(TEXT("Color"),Authored?FLinearColor::White:Base(S));
        }
    }
    void ReadMap(const JPtr& World){
        const JPtr Shell=Obj(World,TEXT("homeShell"));HomeWidth=Num(Shell,TEXT("width"),4.7);HomeDepth=Num(Shell,TEXT("depth"),4.9);HomeSetback=Num(Shell,TEXT("setback"),3.);
        for(const auto& V:Array(World,TEXT("roads"))){JPtr J=V->AsObject();Roads.Add({{Num(J,TEXT("x1")),Num(J,TEXT("z1"))},{Num(J,TEXT("x2")),Num(J,TEXT("z2"))},Num(J,TEXT("width"))});}
        for(const auto& V:Array(World,TEXT("obstacles"))){JPtr J=V->AsObject();Buildings.Add({Num(J,TEXT("x")),Num(J,TEXT("z")),Num(J,TEXT("w")),Num(J,TEXT("d")),Num(J,TEXT("h"))});}
        for(const auto& V:Array(World,TEXT("sites"))){JPtr J=V->AsObject();Sites.Add({Str(J,TEXT("id")),Str(J,TEXT("kind")),Str(J,TEXT("subtype")),{Num(J,TEXT("x")),Num(J,TEXT("z"))},int(Num(J,TEXT("noteIndex"),-1))});}
    }
    bool CanGrow(double X,double Y,double M,bool GroundCover=false)const{
        if(LakeRadius(X,Y)<1.07)return false;
        for(const FRoad& R:Roads)if(SegDist({X,Y},R.A,R.B)<R.W*(GroundCover?.39:.50)+M)return false;
        for(const FBuilding& B:Buildings)if(FMath::Abs(X-B.X)<B.W*.5+M&&FMath::Abs(Y-B.Y)<B.D*.5+M)return false;
        for(const FSite& S:Sites){
            if(GroundCover&&S.Kind==TEXT("camp")){
                // Leave the actual canvas, its guy lines, the sign and the drum accessible.
                const FVector2D Offset=FVector2D(X,Y)-S.P;
                if((FMath::Abs(Offset.X+4.1)<1.65+M&&FMath::Abs(Offset.Y-.4)<3.35+M)
                    ||(Offset-FVector2D(3.1,-2.)).SizeSquared()<FMath::Square(1.15+M)
                    ||(Offset-FVector2D(-2.1,1.4)).SizeSquared()<FMath::Square(.45+M))return false;
                continue;
            }
            const double Gap=S.Kind==TEXT("monument")?20.:S.Kind==TEXT("lore")?1.8:S.Kind==TEXT("plot")?7.:S.Kind==TEXT("camp")?7.5:3.;
            if((S.P-FVector2D(X,Y)).SizeSquared()<FMath::Square(Gap+M))return false;
        }
        return true;
    }
    void Land(){
        // Lower-resolution skirt beyond the exploration bounds, fine ground and tiled groves inside.
        FBatch Rim;
        constexpr int Slices=112,Rings=6;
        for(int K=0;K<Rings;K++)for(int I=0;I<Slices;I++){
            auto Ridge=[&](int R,int J){
                double A=2*PI*(J%Slices)/Slices;
                double Inner=142./FMath::Max(FMath::Abs(FMath::Cos(A)),FMath::Abs(FMath::Sin(A)));
                double Rad=Inner+R*(R==1?23.:R==2?38.:R==3?62.:R==4?88.:R==5?134.:152.);
                double X=Rad*FMath::Cos(A),Y=Rad*FMath::Sin(A);
                double H=Terrain(X,Y)+(R>1?(R*.8+3.)*(5.2+5.*Dune(X*.006,Y*.006)+2.6*Dune(X*.024,Y*.024)):0);
                return FVector(X,Y,H);};
            FVector A=Ridge(K,I),B=Ridge(K,I+1),C=Ridge(K+1,I+1),D=Ridge(K+1,I);
            int Mat=(K>2?Rock:Soil);Rim.Quad(Mat,A,B,C,D,FVector::UpVector,Hue(Mat,.75+.10*K));
        }
        Emit(Rim);
        constexpr int Tiles=8,Cells=13;
        constexpr double Size=36.,Step=Size/Cells;
        const FSite* Camp=Sites.FindByPredicate([](const FSite& S){return S.Kind==TEXT("camp");});
        const FVector2D Clearing=Camp?Camp->P:FVector2D(0,69);
        TArray<FVector2D> Verges[Tiles*Tiles];
        FRandomStream VergeR(Seed^0x4F212E);
        for(const FRoad& Road:Roads){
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
            FBatch Surface,Grove,Deciduous;FRandomStream R(Seed+TX*419+TY*619);
            const double SX=-144.+TX*Size,SY=-144.+TY*Size;
            auto N=[&](double X,double Y){return FVector(Terrain(X-.25,Y)-Terrain(X+.25,Y),Terrain(X,Y-.25)-Terrain(X,Y+.25),.5).GetSafeNormal();};
            for(int IX=0;IX<Cells;IX++)for(int IY=0;IY<Cells;IY++){
                double X=SX+IX*Step,Y=SY+IY*Step;
                FVector A=Foot(X,Y),B=Foot(X+Step,Y),C=Foot(X+Step,Y+Step),D=Foot(X,Y+Step);
                double CX=X+Step*.5,CY=Y+Step*.5,Noise=Dune(CX*.08,CY*.08);
                int Mat=LakeRadius(CX,CY)<1.09||Noise>.40?Rock:Soil;
                FLinearColor Col=Hue(Mat,.88+.17*Noise+.13*Dune(CX*.021,CY*.021));
                const FVector NA=N(X,Y),NB=N(X+Step,Y),NC=N(X+Step,Y+Step),ND=N(X,Y+Step);
                Surface.Face(Mat,A,B,C,FVector::UpVector,Col,NA,NB,NC);
                Surface.Face(Mat,A,C,D,FVector::UpVector,Col,NA,NC,ND);
            }
            // Vary stand density, and keep the skyline above the forest open from the arrival clearing.
            for(int I=0;I<21;I++){
                double X=SX+R.FRandRange(0,Size),Y=SY+R.FRandRange(0,Size);
                if(!CanGrow(X,Y,1.05))continue;
                double Patch=Dune(X*.032+13.,Y*.032),H=R.FRandRange(6.6,13.8);
                if((X>31&&Y< -48&&R.FRand()<.73)||(Patch<-.45&&R.FRand()<.52))continue;
                SolidTrees.Add(FVector(X,Y,FMath::Max(.16,H*.018)));
                if(Patch>.02&&R.FRand()<.67)PaperBirch(Deciduous,Foot(X,Y),H*.85,R);
                else Spruce(Grove,Foot(X,Y),H,R);
            }
            for(int I=0;I<25;I++){
                double X=SX+R.FRandRange(0,Size),Y=SY+R.FRandRange(0,Size);
                if(!CanGrow(X,Y,.35))continue;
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
            FRandomStream CoverR((Seed^0x19D72)+TX*431+TY*659);
            const bool NearCamp=(FVector2D(SX+Size*.5,SY+Size*.5)-Clearing).SizeSquared()<FMath::Square(39.);
            int Budget=NearCamp?110:42;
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
            for(int K=0;K<(NearCamp?27:5)&&Budget>0;++K){
                const FVector2D Centre(SX+CoverR.FRandRange(0.f,Size),SY+CoverR.FRandRange(0.f,Size));
                Patch(Centre,false);
            }
            Emit(Surface);
            if(!Grove.Sections[Bark].I.IsEmpty()||!Grove.Sections[Rock].I.IsEmpty()||!Grove.Sections[Reeds].I.IsEmpty())Emit(Grove);
            if(!Deciduous.Sections[Birch].I.IsEmpty())BirchGroves.Add(Emit(Deciduous));
        }
    }
    void Paths(){
        FBatch B;
        for(const FRoad& R:Roads){
            const FVector2D V=R.B-R.A,U=V.GetSafeNormal(),Side(-U.Y,U.X);const int N=FMath::Max(1,FMath::CeilToInt(V.Size()/(R.W>=9?.7:1.75)));
            for(int K=0;K<N;K++){
                FVector2D A=R.A+V*(double(K)/N),D=R.A+V*(double(K+1)/N);
                if((A.X>34&&A.X<44&&A.Y< -27&&A.Y> -55)||LakeRadius(A.X,A.Y)<.985)continue;
                auto P=[&](FVector2D C,double L){C+=Side*L;return FVector(C.X,C.Y,SurfaceHeight(C.X,C.Y)+.10);};
                if(R.W>=9){
                    for(int Lane=0;Lane<18;Lane++){const double L=-5.1+10.2*Lane/18.,H=-5.1+10.2*(Lane+1)/18.;B.Quad(Rock,P(A,L),P(A,H),P(D,H),P(D,L),FVector::UpVector,Ink(0x7B786E));}
                    for(int Lane=0;Lane<14;Lane++){const double L=-3.6+7.2*Lane/14.,H=-3.6+7.2*(Lane+1)/14.;B.Quad(Rust,P(A,L)+Lift(.02),P(A,H)+Lift(.02),P(D,H)+Lift(.02),P(D,L)+Lift(.02),FVector::UpVector,Ink(0x252A2D));}
                    for(double Line:{-3.35,3.35})B.Quad(Paper,P(A,Line-.055)+Lift(.04),P(A,Line+.055)+Lift(.04),P(D,Line+.055)+Lift(.04),P(D,Line-.055)+Lift(.04),FVector::UpVector,Ink(0xE2DFCB));
                    if(K%12<7)B.Quad(Paper,P(A,-.065)+Lift(.04),P(A,.065)+Lift(.04),P(D,.065)+Lift(.04),P(D,-.065)+Lift(.04),FVector::UpVector,Ink(0xE5DFBA));
                    if(K%22==0)for(double Sign:{-1.,1.}){const FVector Post=P(A,Sign*5.25);B.Rod(Concrete,Post,Post+Lift(.9),.07,.06,6,Ink(0xDDD9C9));B.Box(Oxide,Post+Lift(.7),FVector(.15,.16,.18),Ink(0x9E3D2F));}
                    continue;
                }
                B.Quad(Trail,P(A,-R.W*.39),P(A,R.W*.39),P(D,R.W*.39),P(D,-R.W*.39),FVector::UpVector,Hue(Trail,.73+.06*(K%3)));
                // Ruts catch dark silt through rain; grass is left along each track's edge.
                if(R.W>=5)for(double Sign:{-1.,1.}){
                    const double O=R.W*.24*Sign;
                    B.Quad(Soil,P(A,O-.08)+Lift(.012),P(A,O+.08)+Lift(.012),P(D,O+.08)+Lift(.012),P(D,O-.08)+Lift(.012),FVector::UpVector,Hue(Soil,.74));
                }
            }
        }
        Emit(B);
        FBatch Liquid,Frozen;const FVector2D C[]={{-48,14},{67,-41}},Radii[]={{32,24},{49,9}};
        for(int L=0;L<2;L++)for(int I=0;I<112;I++){
            double A=2*PI*I/112.,D=2*PI*(I+1)/112.;
            auto P=[&](double Ang,double Scale){return FVector(C[L].X+FMath::Cos(Ang)*Radii[L].X*Scale,C[L].Y+FMath::Sin(Ang)*Radii[L].Y*Scale, WaterLevel);};
            FVector Centre(C[L].X,C[L].Y,WaterLevel);
            Liquid.Face(Water,Centre,P(A,1.025),P(D,1.025),FVector::UpVector,Hue(Water));
            Frozen.Face(Ice,Centre+Lift(.055),P(A,1.025)+Lift(.055),P(D,1.025)+Lift(.055),FVector::UpVector,Hue(Ice));
            if(I%8!=0)Liquid.Quad(Foam,P(A,.976)+Lift(.006),P(D,.976)+Lift(.006),P(D,.980)+Lift(.006),P(A,.983)+Lift(.006),FVector::UpVector,Hue(Foam,.76));
        }
        Lake=Emit(Liquid);Lake->SetCastShadow(false);IceCap=Emit(Frozen);IceCap->SetHiddenInGame(true);
    }
    void Inscription(FString Words,FVector P,FRotator Rot,float Size){
        auto* T=Make<UTextRenderComponent>();T->SetRelativeLocation(Unreal(P)*100.);
        T->SetRelativeRotation(Rot);T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(Size);T->SetTextRenderColor(FColor(234,216,176));T->SetText(FText::FromString(Words));T->SetCastShadow(false);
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
        // Gate mesh coordinates are local to the hinge; Yaw opens it towards the guard hut.
        FBatch Arm;Arm.Box(Board,FVector(3.82,0,0),FVector(7.64,.15,.23),Hue(Board));
        for(int I=0;I<8;I++)Arm.Box(Rust,FVector(.62+I*.9,0,0),FVector(.39,.17,.244),Hue(Rust,1.05));
        Gate=Emit(Arm,nullptr,FVector(X-3.85,-28.3,Z+.95));
        B.Box(Oxide,FVector(X-4.33,-28.3,Z+.52),FVector(.77,.85,1.21),Hue(Oxide));
        B.Box(Oxide,FVector(X+4.85,-29.,Z+1.6),FVector(1.74,.11,.84),Hue(Oxide,.8));
        Inscription(TEXT("PONT  07"),FVector(X+4.85,-28.92,Z+1.64),FRotator(0,180,0),15);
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
        W.Rod(Rust,FVector(-.95,0,0),FVector(.95,0,0),.19,.19,8,Hue(Rust));Wheel=Emit(W,nullptr,Centre);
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
        Inscription(TEXT("ALDER  /  HYDRO"),BaseP+FVector(-.3,4.66,2.74),FRotator(0,180,0),24);
        FBatch Town;FVector P=Foot(62,-82); double Tank=6.9;
        for(double X:{-1.24,1.24})for(double Y:{-1.24,1.24}){
            Town.Rod(Rust,P+FVector(X*1.35,Y*1.35,0),P+FVector(X,Y,Tank),.12,.12,4,Hue(Rust,.76));
            Town.Rod(Rust,P+FVector(-X*1.27,Y*1.27,.4),P+FVector(X,Y,Tank-.3),.062,.062,4,Hue(Rust,.8));
        }
        Town.Rod(Oxide,P+Lift(Tank),P+Lift(Tank+3.1),2.42,2.42,18,Hue(Oxide));
        Town.Rod(Zinc,P+Lift(Tank+3.10),P+Lift(Tank+3.84),2.49,.12,18,Hue(Zinc));
        for(int I=0;I<4;I++)Town.Rod(Rust,P+Lift(Tank+.12+I*.91),P+Lift(Tank+.19+I*.91),2.455,2.455,18,Hue(Rust,.75));
        Emit(Town);
    }
    void SiteProp(const FSite& S, FBatch& Static,FRandomStream& R){
        const FVector P=Foot(S.P.X,S.P.Y); const FString& Kind=S.Kind;FBatch Prop;
        if(Kind==TEXT("resource")){
            if(S.Sub==TEXT("wood")){
                for(int I=0;I<5;I++){FVector A(-1.+I*.37,-.91+R.FRandRange(-.3,.3),.19+I%2*.20),B=A+FVector(.56+R.FRandRange(-.38,.38),1.69,.06);
                    Prop.Rod(Bark,A,B,.16,.135,7,Hue(Bark));Prop.Rod(Board,B,B+(B-A).GetSafeNormal()*.022,.121,.121,7,Hue(Board));
                    if(I%2==0)Prop.Rod(Bark,FMath::Lerp(A,B,.58),FMath::Lerp(A,B,.58)+FVector(.42,.12,.19),.056,.016,5,Hue(Bark));}
            }else if(S.Sub==TEXT("workshop")){
                for(int J=0;J<3;J++)for(int I=0;I<4-J/2;I++)Prop.Box(Board,FVector((I-1.6)*.31,0,.13+J*.21),FVector(.285,2.1-.12*(I%3),.15),Hue(Board,.77+.045*I));
                for(double Y:{-.83,.77})Prop.Box(Zinc,FVector(0,Y,.53),FVector(1.11,.062,.047),Hue(Zinc,.79));
            }else if(S.Sub==TEXT("stone")){
                for(int I=0;I<6;I++)Boulder(Prop,FVector(R.FRandRange(-.94,.94),R.FRandRange(-.71,.71),.0),R.FRandRange(.30,.72),R,true);
            }else if(S.Sub==TEXT("reeds")){
                for(int I=0;I<29;I++){FVector F(R.FRandRange(-.83,.83),R.FRandRange(-.62,.62),.01);FVector E=F+FVector(R.FRandRange(-.16,.16),R.FRandRange(-.14,.2),R.FRandRange(.69,1.52));
                    Prop.Rod(Reeds,F,E,.019,.012,4,Hue(Reeds));if(I%3==0)Prop.Rod(Bark,E-Lift(.26),E,.043,.039,6,Hue(Bark,.71));}
            }else if(S.Sub==TEXT("thicket")||S.Sub==TEXT("food")){
                for(int I=0;I<8;I++){
                    FVector F(R.FRandRange(-.84,.84),R.FRandRange(-.75,.75),.03);
                    if(I%2==0){Prop.Rod(Bark,F,F+Lift(.40),.030,.018,4,Hue(Bark));Prop.Blob(Alder,F+Lift(.37),FVector(.23,.18,.19),Hue(Alder,.8),6,3,.14,R.FRand());}
                    else {Prop.Rod(Paper,F,F+Lift(.12),.027,.023,5,Hue(Paper));Prop.Blob(Canvas,F+Lift(.115),FVector(.104,.095,.044),Hue(Canvas,.72),7,3,.04);}
                }
            }else{
                Prop.Box(Oxide,Lift(.33),FVector(1.13,.77,.62),Hue(Oxide,.82));Prop.Box(Board,Lift(.66),FVector(1.22,.84,.09),Hue(Board));
                for(double X:{-.39,.39})Prop.Box(Zinc,FVector(X,0,.69),FVector(.066,.84,.034),Hue(Zinc));
                Prop.Box(Paper,FVector(.12,.401,.38),FVector(.27,.025,.13),Hue(Paper));
            }
            Resources.Add(S.Id,Emit(Prop,nullptr,P));
        }else if(Kind==TEXT("lore")){
            Prop.Box(Wood,Lift(.17),FVector(.61,.43,.32),Hue(Wood,.82),.25);
            Prop.Box(Canvas,FVector(0,0,.354),FVector(.32,.23,.041),Hue(Canvas,.72),-.18);
            Prop.Box(Paper,FVector(.07,.012,.381),FVector(.19,.16,.016),Hue(Paper),.17);
            Notes.Add(S.Note,Emit(Prop,nullptr,P));
        }else if(Kind==TEXT("plot")){
            for(double X:{-2.,2.})for(double Y:{-1.85,1.85}){
                FVector Q=Foot(P.X+X,P.Y+Y);Static.Rod(Board,Q,Q+Lift(.64),.046,.034,5,Hue(Board));
                Static.Rod(Canvas,Q+Lift(.51),Q+Lift(.61),.051,.045,5,Hue(Canvas));}
            Static.Box(Board,P+FVector(2,1.85,.56),FVector(.69,.09,.38),Hue(Board));
        }else if(Kind==TEXT("fish")){
            const bool West=S.Id==TEXT("dock");for(int I=0;I<14;I++){
                FVector D=West?FVector(-I*.36,.0,.0):FVector(0,-I*.36,0);
                FVector Q(P.X+D.X,P.Y+D.Y,WaterLevel+.32);
                if(I<4)Q.Z=FMath::Lerp(P.Z+.09,WaterLevel+.32,I/4.);
                Static.Box(Board,Q,West?FVector(.342,2.11,.16):FVector(2.11,.342,.16),Hue(Board,.75+.05*(I%4)));
                if(I%4==1)for(double SG:{-1.,1.}){FVector End=Q+(West?FVector(0,SG*.87,0):FVector(SG*.87,0,0));Static.Rod(Bark,End-Lift(1.9),End+Lift(.40),.104,.094,6,Hue(Bark));}
            }
        }else if(Kind==TEXT("bench")){
            Static.Box(Board,P+Lift(.98),FVector(2.1,.89,.16),Hue(Board));
            for(double X:{-.77,.77})for(double Y:{-.30,.30})Static.Box(Oxide,P+FVector(X,Y,.46),FVector(.09,.10,.95),Hue(Oxide));
            Static.Box(Rust,P+FVector(.58,-.06,1.10),FVector(.26,.26,.23),Hue(Rust));Static.Box(Zinc,P+FVector(-.42,.09,1.09),FVector(.38,.17,.07),Hue(Zinc));
        }else if(Kind==TEXT("water")){
            for(int I=0;I<9;I++){double A=I*2*PI/9.;Boulder(Static,P+FVector(FMath::Cos(A)*.92,FMath::Sin(A)*.72,-.06),R.FRandRange(.25,.55),R,true);}
            Static.Box(Water,P+Lift(.025),FVector(1.5,1.08,.04),Hue(Water));
            Static.Rod(Oxide,P+FVector(1.05,0,.17),P+FVector(.45,0,.45),.09,.09,8,Hue(Oxide));
        }else if(Kind==TEXT("camp")){
            FVector T=Foot(P.X-4.1,P.Y+.4);const FVector A=T+FVector(-1.5,-1.7,.06),B=T+FVector(1.5,-1.7,.06),C=T+FVector(-1.5,1.7,.06),D=T+FVector(1.5,1.7,.06);
            FVector Ridge1=T+FVector(-.21,-1.7,1.94),Ridge2=T+FVector(-.21,1.7,1.94);
            Static.Quad(Canvas,A,C,Ridge2,Ridge1,FVector(-1,0,1),Hue(Canvas,.96));Static.Quad(Canvas,B,Ridge1,Ridge2,D,FVector(1,0,1),Hue(Canvas,.85));
            Static.Face(Canvas,A,B,Ridge1,FVector(0,-1,0),Hue(Canvas,.77));
            Static.Face(Canvas,C,C+FVector(1.02,0,0),Ridge2,FVector(0,1,0),Hue(Canvas,.85));
            Static.Face(Canvas,D,Ridge2,D-FVector(.95,0,0),FVector(0,1,0),Hue(Canvas,.79));
            for(auto Tip:{Ridge1,Ridge2}){double Sign=Tip.Y>T.Y?1.:-1.; Static.Rod(Bark,Tip-Lift(1.9),Tip+Lift(.08),.039,.035,6,Hue(Bark));Static.Rod(Paper,Tip,Tip+FVector(0,Sign*1.5,-1.84),.011,.011,4,Hue(Paper));}
            FVector Pole=Foot(P.X+3.1,P.Y-2.);Static.Rod(Bark,Pole,Pole+Lift(3.41),.12,.08,6,Hue(Bark));Static.Box(Oxide,Pole+Lift(2.75),FVector(2.12,.14,.56),Hue(Oxide,.75));
            Inscription(TEXT("BIEF  07"),Pole+FVector(0,.08,2.79),FRotator(0,180,0),16);
            Static.Rod(Oxide,P+FVector(-2.1,1.4,0),P+FVector(-2.1,1.4,.85),.32,.32,10,Hue(Oxide));
        }else if(Kind==TEXT("town")){
            Static.Box(Rust,P+FVector(1.5,0,.63),FVector(1.6,1.1,1.15),Hue(Rust,.70));
            Static.Box(Zinc,P+FVector(1.5,0,1.29),FVector(1.75,1.2,.12),Hue(Zinc,.91));
        }else if(Kind==TEXT("store")){
            Static.Box(Concrete,P+FVector(0,1.25,1.65),FVector(8.7,3.8,3.3),Hue(Concrete,.84));
            Static.Box(Glass,P+FVector(-1.9,-.70,1.25),FVector(2.5,.10,2.25),Hue(Glass,1.18));
            Static.Box(Glass,P+FVector(1.9,-.70,1.25),FVector(1.65,.10,2.25),Hue(Glass,1.18));
            Static.Box(Oxide,P+FVector(0,-.82,2.75),FVector(8.9,.22,.52),Ink(0xEEE8DE));
            Static.Box(Alder,P+FVector(0,-.94,2.75),FVector(8.4,.08,.14),Ink(0x249150));
            for(double X:{-4.1,4.1})Static.Box(Rust,P+FVector(X,-.96,2.75),FVector(.16,.10,.53),Ink(0xE74336));
            Inscription(TEXT("ФАСОЛЬ"),P+FVector(0,-1.08,2.79),FRotator(0,180,0),34);
            Inscription(TEXT("24 ЧАСА"),P+FVector(0,-1.09,2.18),FRotator(0,180,0),17);
        }else if(Kind==TEXT("garage")){
            Static.Box(Rust,P+FVector(0,.5,1.65),FVector(8.4,6.5,3.3),Hue(Rust,.58));
            Static.Box(Zinc,P+FVector(0,-2.83,1.45),FVector(5.8,.18,2.75),Hue(Zinc,.70));
            for(double X=-2.3;X<2.6;X+=.75)Static.Box(Oxide,P+FVector(X,-2.95,1.45),FVector(.06,.05,2.55),Hue(Oxide,.86));
            Inscription(TEXT("АВТОСЕРВИС"),P+FVector(0,-3.06,3.15),FRotator(0,180,0),24);
        }else if(Kind==TEXT("banya")){
            Static.Box(Bark,P+Lift(1.25),FVector(5.8,4.7,2.5),Hue(Bark,.89));
            for(double Z=.28;Z<2.5;Z+=.31)Static.Box(Board,P+FVector(0,-2.37,Z),FVector(5.8,.08,.25),Hue(Board,.78));
            Static.Box(Board,P+FVector(0,-2.43,1.0),FVector(1.25,.12,2.0),Hue(Board,.61));
            Static.Rod(Oxide,P+FVector(1.7,.7,2.2),P+FVector(1.7,.7,4.1),.18,.18,8,Hue(Oxide));
            Static.Rod(Wood,P+FVector(-2.2,-2.8,.15),P+FVector(-2.2,-2.8,1.0),.55,.50,12,Hue(Wood));
            Inscription(TEXT("БАНЯ"),P+FVector(0,-2.58,2.32),FRotator(0,180,0),20);
        }else if(Kind==TEXT("tennis")){
            Static.Box(Alder,P+Lift(.86),FVector(2.74,1.52,.12),Ink(0x285A55));
            for(double X:{-1.08,1.08})for(double Y:{-.58,.58})Static.Box(Zinc,P+FVector(X,Y,.42),FVector(.08,.08,.84),Hue(Zinc));
            Static.Box(Canvas,P+Lift(1.02),FVector(.06,1.66,.35),Ink(0xE5E0D0));
            for(double Y=-.76;Y<.8;Y+=.18)Static.Box(Zinc,P+FVector(0,Y,1.02),FVector(.07,.012,.34),Hue(Zinc));
            Static.Rod(Oxide,P+FVector(1.65,-.25,.76),P+FVector(1.65,-.25,1.18),.13,.11,10,Ink(0xA83A32));
        }else if(Kind==TEXT("monument")){
            Monument(Static,P);
        }else if(Kind==TEXT("sign")){
            const FVector Sign=P+FVector(6,0,0);
            for(double X:{-1.6,1.6})Static.Rod(Zinc,Sign+FVector(X,0,0),Sign+FVector(X,0,4.4),.065,.065,8,Hue(Zinc));
            Static.Box(Oxide,Sign+Lift(3.6),FVector(4.5,.12,1.4),Ink(0x174F78));
            Inscription(TEXT("А-310  ЧЕЛЯБИНСК"),Sign+FVector(0,.075,3.87),FRotator(0,180,0),22);
            Inscription(TEXT("ТРОИЦК   /   40"),Sign+FVector(0,.075,3.35),FRotator(0,180,0),22);
            SolidTrees.Add(FVector(Sign.X-1.6,Sign.Y,.1));SolidTrees.Add(FVector(Sign.X+1.6,Sign.Y,.1));
        }else if(Kind==TEXT("vehicle")){
            if(ImportVehicle(S,P))return;
            if(S.Sub==TEXT("lada")){
                auto* BodyAsset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Alder/Vehicles/Lada2107/SM_LadaBody.SM_LadaBody"));
                auto* WheelAsset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Alder/Vehicles/Lada2107/SM_LadaSteering.SM_LadaSteering"));
                if(!BodyAsset||!WheelAsset){UE_LOG(LogTemp,Error,TEXT("Lada 2107 imported body or steering wheel is missing"));return;}
                auto* Body=Make<UStaticMeshComponent>();
                Body->SetStaticMesh(BodyAsset);
                Body->SetRelativeLocation(Unreal(P)*100.);
                Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Body->SetCastShadow(false);
                auto* Steering=Make<UStaticMeshComponent>(Body);
                Steering->SetStaticMesh(WheelAsset);
                // Original GLB pivot, converted from metres/Y-up to centimetres/Z-up.
                Steering->SetRelativeLocation(FVector(62.224227,-32.533056,81.067276));
                Steering->SetRelativeRotation(FRotator(-20.10499,0,0));
                Steering->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Steering->SetCastShadow(false);
                Vehicles.Add(S.Id,Body);SteeringWheels.Add(S.Id,Steering);
                return;
            }
            const bool Van=S.Sub==TEXT("uaz"),Niva=S.Sub==TEXT("niva");
            const double L=Van?4.45:(Niva?3.75:4.15),W=Van?1.95:1.75,H=Van?2.05:(Niva?1.62:1.42);
            const int Paint=S.Sub==TEXT("lada")?Oxide:(Niva?Alder:Canvas);const FLinearColor C=S.Sub==TEXT("lada")?Ink(0x8B3431):(Niva?Ink(0x496E4E):Ink(0xD4C8A3));
            const FLinearColor Rubber=Ink(0x171A1C),Trim=Ink(0x262B2C),Cabin=Ink(0x25272A),Seat=Ink(Van?0x51483B:0x2D2A29);
            const double Front=-L*.5,Rear=L*.5,WheelZ=.45,WheelR=Van?.36:.31;

            // Separate floor, sills, bonnet and boot leave a real hollow passenger compartment.
            Prop.Box(Rust,FVector(0,0,.34),FVector(W*.88,L*.90,.18),Cabin);
            Prop.Box(Paint,FVector(-W*.43,0,.65),FVector(.16,L*.86,.55),C*.86);
            Prop.Box(Paint,FVector( W*.43,0,.65),FVector(.16,L*.86,.55),C*.93);
            if(Van){
                Prop.Box(Paint,FVector(0,.15,1.02),FVector(W*.91,L*.70,1.25),C*.94);
                Prop.Box(Paint,FVector(0,Front+.42,.79),FVector(W*.91,.72,.82),C);
            }else{
                Prop.Box(Paint,FVector(0,Front+L*.15,.78),FVector(W*.88,L*.30,.42),C);
                Prop.Box(Paint,FVector(0,Rear-L*.11,.73),FVector(W*.87,L*.22,.35),C*.88);
                // Door skins with visible shut lines and handles.
                for(double X:{-W*.475,W*.475}){
                    Prop.Box(Paint,FVector(X,.05,.89),FVector(.075,L*.43,.70),C*(X<0?.90:1.));
                    Prop.Box(Zinc,FVector(X*1.012,-.03,1.04),FVector(.035,.18,.035),Trim);
                    Prop.Box(Rust,FVector(X*1.018,-L*.17,.91),FVector(.025,.025,.66),Trim);
                    Prop.Box(Rust,FVector(X*1.018, L*.18,.91),FVector(.025,.025,.66),Trim);
                }
            }

            // Four actual wheels rather than a single axle-shaped cylinder.
            for(double Y:{-L*.31,L*.31})for(double X:{-W*.49,W*.49}){
                Prop.Rod(Rust,FVector(X-W*.055,Y,WheelZ),FVector(X+W*.055,Y,WheelZ),WheelR,WheelR,14,Rubber);
                Prop.Rod(Zinc,FVector(X-W*.061,Y,WheelZ),FVector(X+W*.061,Y,WheelZ),WheelR*.48,WheelR*.48,10,Hue(Zinc,.74));
            }

            // Cabin frame: pillars and roof surround transparent glass instead of a solid block.
            const double RoofZ=H,WindY=Van?Front+.72:-L*.12,BackY=Van?Rear-.35:L*.28;
            Prop.Box(Paint,FVector(0,(WindY+BackY)*.5,RoofZ),FVector(W*.89,BackY-WindY+.20,.13),C*.80);
            for(double X:{-W*.42,W*.42})for(double Y:{WindY,BackY})
                Prop.Rod(Paint,FVector(X,Y,.94),FVector(X,Y,RoofZ),.055,.055,6,C*.78);
            Prop.Box(Glass,FVector(0,WindY-.018,(RoofZ+.98)*.5),FVector(W*.77,.045,RoofZ-.99),Hue(Glass,1.16));
            Prop.Box(Glass,FVector(0,BackY+.018,(RoofZ+1.00)*.5),FVector(W*.77,.045,RoofZ-1.01),Hue(Glass,.91));
            for(double X:{-W*.435,W*.435}){
                const double Mid=(WindY+BackY)*.5,Span=BackY-WindY-.10;
                Prop.Box(Glass,FVector(X,Mid,(RoofZ+1.02)*.5),FVector(.045,Span,RoofZ-1.04),Hue(Glass,1.04));
                Prop.Rod(Paint,FVector(X,Mid,.98),FVector(X,Mid,RoofZ),.045,.045,5,C*.75);
            }

            // Visible interior: four seats, dashboard, transmission tunnel and steering wheel.
            const double FrontSeatY=Van?-.12:-.18,RearSeatY=Van?.72:.55;
            Prop.Box(Rust,FVector(0,.16,.53),FVector(.30,L*.42,.23),Cabin*.92);
            for(double X:{-W*.23,W*.23})for(double Y:{FrontSeatY,RearSeatY}){
                Prop.Box(Canvas,FVector(X,Y,.70),FVector(W*.30,.46,.18),Seat);
                Prop.Box(Canvas,FVector(X,Y+.17,1.00),FVector(W*.30,.15,.61),Seat*.86);
                Prop.Box(Canvas,FVector(X,Y+.18,1.34),FVector(W*.18,.12,.17),Seat*.82);
            }
            Prop.Box(Rust,FVector(0,WindY+.20,1.02),FVector(W*.78,.25,.25),Cabin);
            Prop.Box(Glass,FVector(-W*.23,WindY+.055,1.11),FVector(.36,.035,.13),Ink(0x47535A));
            Prop.Rod(Zinc,FVector(-W*.23,WindY+.20,1.06),FVector(-W*.23,WindY+.38,1.25),.025,.025,7,Trim);
            const FVector Hub(-W*.23,WindY+.39,1.27);
            for(int I=0;I<12;I++){
                const double A=2.*PI*I/12.,B=2.*PI*(I+1)/12.;
                Prop.Rod(Rust,Hub+FVector(FMath::Cos(A)*.16,0,FMath::Sin(A)*.16),Hub+FVector(FMath::Cos(B)*.16,0,FMath::Sin(B)*.16),.018,.018,5,Rubber);
            }
            for(double A:{0.,2.094,4.188})Prop.Rod(Rust,Hub,Hub+FVector(FMath::Cos(A)*.14,0,FMath::Sin(A)*.14),.014,.014,5,Rubber);

            // Grille, headlights, bumpers, mirrors and number plates make each silhouette readable.
            Prop.Box(Zinc,FVector(0,Front-.055,.63),FVector(W*.80,.09,.15),Hue(Zinc,.83));
            Prop.Box(Rust,FVector(0,Front-.105,.78),FVector(W*.50,.035,.20),Trim);
            for(double X:{-W*.31,W*.31})Prop.Rod(Glass,FVector(X,Front-.13,.77),FVector(X,Front-.16,.77),.115,.115,12,Ink(0xF5E7BA));
            for(double X:{-W*.32,W*.32})Prop.Box(Oxide,FVector(X,Rear+.06,.74),FVector(.22,.045,.18),Ink(0xB62D27));
            Prop.Box(Paper,FVector(0,Front-.16,.55),FVector(.42,.025,.13),Ink(0xE2E0D4));
            for(double X:{-W*.56,W*.56})Prop.Box(Rust,FVector(X,WindY+.04,1.18),FVector(.17,.18,.08),Trim);
            Vehicles.Add(S.Id,Emit(Prop,nullptr,P));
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
        // These calls also spawn the separate moving gate, wheel, and sign components.
        Bridge(Trestle);
        MillWorks(Headworks);
        const FBuilding* Mill=Buildings.FindByPredicate([](const FBuilding& H){return H.X==-37. && H.Y==-31.;});
        // The editor's transient preview does not load a survival save or a valley map.
        const FBuilding DefaultMill={-37.,-31.,10.,9.,5.};
        const FBuilding& H=Mill ? *Mill : DefaultMill;
        Cabin(Headworks,Foot(H.X,H.Y),H.W,H.D,H.H,true,false);
        AttachLandmark(TEXT("Trestle"),Trestle,bBake);
        AttachLandmark(TEXT("Headworks"),Headworks,bBake);
    }

    void District(){
        FBatch Static;FRandomStream R(Seed+1245);
        for(const auto& H:Buildings)
            if(H.X!=-37. || H.Y!=-31.)Cabin(Static,Foot(H.X,H.Y),H.W,H.D,H.H,false,H.X>30&&H.Y< -40);
        Landmarks(false);
        for(const auto& S:Sites)SiteProp(S,Static,R);
        // Long folded shield outcrops and white quartz bands on the western escarpment.
        for(int I=0;I<40;I++){double X=-94.-R.FRandRange(0,21),Y=-100+I*5.+R.FRandRange(-3,3);
            if(CanGrow(X,Y,2.))Boulder(Static,Foot(X,Y,-.45),R.FRandRange(2.7,5.9),R,true);}
        // Telephone line climbing out of the basin, with a working cable sag between poles.
        FVector Prev=FVector::ZeroVector;
        for(int I=0;I<11;I++){double X=I<5?22.+I*4.05:38.2+(I-4)*5.50,Y=32.-I*11.7;
            FVector P=Foot(X,Y);if(LakeRadius(X,Y)<1.02)continue;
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
        Emit(Static);
        Lamp=Make<UPointLightComponent>();Lamp->SetRelativeLocation(Unreal(Foot(35.1,-28.3,2.25))*100.);
        Lamp->SetAttenuationRadius(560);Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetIntensity(12.f);Lamp->SetLightColor(Ink(0xF5A965));Lamp->SetCastShadows(false);
        Rain=Make<UInstancedStaticMeshComponent>();Rain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);Rain->SetCastShadow(false);
        UMaterialInterface* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(auto* Precip=UMaterialInstanceDynamic::Create(Basic,Owner)){Precip->SetVectorParameterValue(TEXT("Color"),Ink(0xD4E1DD));Rain->SetMaterial(0,Precip);}
        for(int I=0;I<100;I++)Rain->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.011,.011,.11)));
        Rain->SetHiddenInGame(true);
    }
    void House(const FString& Plot,bool HasCellar){
        if(!Home||LastPlot!=Plot){
            if(Home)Home->SetHiddenInGame(true);
            if(Cellar)Cellar->SetHiddenInGame(true);
            Home=Cellar=nullptr;LastPlot=Plot;if(Plot.IsEmpty())return;
            const FSite* S=Sites.FindByPredicate([&](const FSite& A){return A.Id==Plot;});if(!S)return;
            FVector P=Foot(S->P.X,S->P.Y-HomeSetback);FBatch H,C;
            Cabin(H,P,HomeWidth,HomeDepth,3.55,false,false);
            H.Box(Board,P+FVector(0,2.92,.17),FVector(4.96,1.18,.27),Hue(Board));
            for(double X:{-2.16,2.16})H.Rod(Board,P+FVector(X,3.32,.26),P+FVector(X,3.32,2.70),.08,.08,5,Hue(Board));
            H.Quad(Zinc,P+FVector(-2.48,2.44,2.99),P+FVector(2.48,2.44,2.99),P+FVector(2.48,3.55,2.74),P+FVector(-2.48,3.55,2.74),FVector::UpVector,Hue(Zinc));
            FVector Hatch=Foot(S->P.X+2.9,S->P.Y-1.0);C.Box(Concrete,Hatch+Lift(.18),FVector(1.21,1.68,.37),Hue(Concrete));
            C.Box(Board,Hatch+Lift(.39),FVector(1.16,1.57,.14),Hue(Board));
            for(double Y:{-.51,.51})C.Box(Oxide,Hatch+FVector(0,Y,.475),FVector(1.10,.10,.04),Hue(Oxide));
            for(double X:{-.22,.22})C.Rod(Zinc,Hatch+FVector(X,0,.46),Hatch+FVector(X,0,.57),.028,.028,5,Hue(Zinc));
            C.Rod(Zinc,Hatch+FVector(-.22,0,.57),Hatch+FVector(.22,0,.57),.028,.028,5,Hue(Zinc));
            Home=Emit(H);Cellar=Emit(C);
        }
        if(Cellar)Cellar->SetHiddenInGame(!HasCellar);
    }
    FBeast MakeBeast(const FString& Kind);
    void Wildlife(const JPtr& State,float Dt);
    void Climate(const FString& Now,const FString& Front,double Hour,float DeltaSeconds);
    void WeatherFX(const JPtr& State,float Dt);
    void Update(const JPtr& State,float Dt);
    bool ImportVehicle(const FSite& Site,const FVector& P);
    void UpdateVehicles(const JPtr& State,float Dt);
    UProceduralMeshComponent* ItemMesh(const FString& Item,USceneComponent* Parent=nullptr);
    void UpdateItems(const JPtr& State);
    void Monument(FBatch& B,const FVector& P);
};
AAlderLandscape::AAlderLandscape()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("DistrictOrigin"));SetRootComponent(Origin);
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LowSun"));Sun->SetupAttachment(Origin);
    Sun->SetMobility(EComponentMobility::Movable);Sun->bAtmosphereSunLight=true;Sun->SetCastShadows(false);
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
    Grade->Settings.bOverride_BloomIntensity=true;Grade->Settings.BloomIntensity=.24f;
    Grade->Settings.bOverride_VignetteIntensity=true;Grade->Settings.VignetteIntensity=.16f;
    Grade->Settings.bOverride_MotionBlurAmount=true;Grade->Settings.MotionBlurAmount=.08f;
}
AAlderLandscape::~AAlderLandscape()=default;
void AAlderLandscape::Build(const TSharedPtr<FJsonObject>& World,int32 Seed)
{
    if(!World)return;
    if(!Scenery)Scenery=MakeShared<FAlderScenery>(this);else Scenery->Reset();
    Scenery->Seed=Seed;Scenery->Materials();Scenery->ReadMap(World);
    Scenery->Land();Scenery->Paths();Scenery->District();
    Scenery->Climate(TEXT("spring"),TEXT("clear"),8.,0.f);
}
void AAlderLandscape::Sync(const TSharedPtr<FJsonObject>& State,float Dt){if(Scenery)Scenery->Update(State,FMath::Max(0.f,Dt));}
float AAlderLandscape::GroundAt(float X,float Y)const{return float(100.*Ground(Y*.01,-X*.01,Scenery&&Scenery->Winter));}

#include "AlderWildlife.inl"
#include "AlderVehicles.inl"
#include "AlderWeather.inl"
#include "AlderLandmarkEntry.inl"
