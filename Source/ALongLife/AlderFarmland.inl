// Rural land use is part of the vegetation mask. Planted parcels are laid
// out on a 6 m lattice so the same points carry stalks at either detail level.
enum ECrop { Stubble, Wheat, Sunflower };
struct FParcel {int West,North,East,South;ECrop Crop;};
inline static constexpr FParcel Parcels[]={
    {-162,420,-12,552,Wheat},{12,426,132,540,Sunflower},{-162,294,-60,408,Stubble},
    {-648,354,-528,486,Sunflower},{-510,348,-342,474,Wheat},{-654,138,-528,282,Stubble},
    {-1740,-108,-1584,102,Wheat},{-1740,120,-1626,252,Stubble},
    {-858,1074,-690,1212,Sunflower},{-852,930,-702,1044,Wheat},
    {708,-1572,912,-1446,Wheat},{714,-1716,912,-1608,Stubble},
    {-780,-966,-558,-858,Stubble},{-510,-960,-348,-816,Wheat},
    {-840,-558,-678,-480,Sunflower},{150,438,294,582,Stubble}
};
static const FParcel* FarmAt(double X,double Y,double M=0.){
    for(const auto& Field:Parcels)
        if(X>=Field.West-M&&X<Field.East+M&&Y>=Field.North-M&&Y<Field.South+M)return &Field;
    return nullptr;
}
inline static constexpr double TruckYards[][2]={{0.,349.},{-1570.,-186.}};
static double TruckApron(double X,double Y){
    for(const auto& P:TruckYards)
        if(X>=P[0]-51.&&X<=P[0]-10.&&FMath::Abs(Y-P[1])<31.)return .038;
    return 0.;
}
static bool RuralReserve(double X,double Y,double M){
    if(FarmAt(X,Y,M))return true;
    if(X> -705.-M&&X< -429.+M&&Y>766.-M&&Y<840.+M)return true;
    if(FMath::Abs(X-577.)<20.+M&&FMath::Abs(Y-757.)<11.+M)return true;
    for(const auto& P:TruckYards)
        if(X>=P[0]-54.-M&&X<=P[0]+M&&FMath::Abs(Y-P[1])<51.+M)return true;
    if(X>3.-M&&X<37.+M&&Y>297.-M&&Y<407.+M)return true;
    return WoodlandPath(X,Y,M);
}
TArray<UProceduralMeshComponent*> StandingGrain;
static constexpr int CropTiles=5;
UProceduralMeshComponent* CloseCrop[2][CropTiles][CropTiles]={};
UProceduralMeshComponent* Wings[8][2]={};
FVector LastCropView=FVector(1.e6,1.e6,0);
bool CropVisible=false,MeadowSnow=false;
void ResetFarms(){
    StandingGrain.Reset();
    for(auto& Column:Meadow)for(auto& Cell:Column)Cell=nullptr;
    for(auto& Kind:CloseCrop)for(auto& Column:Kind)for(auto& Cell:Column)Cell=nullptr;
    for(auto& Pair:Wings)for(auto& Wing:Pair)Wing=nullptr;
    CropVisible=false;LastCropView=FVector(1.e6,1.e6,0);
}
void GrainHead(FBatch& B,const FVector& Root,FRandomStream& R,bool Flower){
    const double H=Flower?R.FRandRange(1.33f,1.96f):R.FRandRange(.76f,1.18f);
    const FVector End=Root+FVector(R.FRandRange(.015f,.16f),R.FRandRange(-.1f,.13f),H);
    if(!Flower){
        const auto Straw=FMath::Lerp(Ink(0xB59043),Ink(0xE2C275),R.FRand());
        const FVector Grain=End+FVector(.047,.01,.17);
        const FVector S(.014,.007,0);
        B.Face(Reeds,Root-S,Root+S,End,FVector::UpVector,Straw*.81f);
        B.Face(Reeds,Root,FVector(.134,.13,.61)+Root,Root+Lift(.38),FVector::UpVector,Straw*.92f);
        B.Face(Reeds,End-S*1.6,End+S*1.6,Grain,FVector::UpVector,Straw*1.11f);
        B.Face(Reeds,Grain-FVector(0,.014,.028),Grain+FVector(0,.014,-.028),End,FVector::UpVector,Straw);
        return;
    }
    const FVector Stem(.018,.014,0);
    B.Quad(Reeds,Root-Stem,Root+Stem,End+Stem,End-Stem,FVector::UpVector,Ink(0x5D6A31));
    for(int K=0;K<5;K++){
        const double A=2.39*K+End.X;
        const FVector Axis(FMath::Cos(A),FMath::Sin(A),0),S(-Axis.Y*.091,Axis.X*.091,0);
        const FVector Node=FMath::Lerp(Root,End,.26+.123*K);
        const auto Tip=Node+Axis*.42-Lift(.116);
        B.Quad(Reeds,Node,Node+Axis*.22-S+Lift(.068),Tip,Node+Axis*.22+S+Lift(.068),
               FVector::UpVector,Ink(K%2?0x687D34:0x425D2D));
    }
    const double Yaw=R.FRandRange(-.44f,.56f);
    const FVector Normal(FMath::Cos(Yaw),FMath::Sin(Yaw),.34);
    const FVector Across(-Normal.Y,Normal.X,0),Up(-.34*Normal.X,-.34*Normal.Y,1.);
    const FLinearColor Yellow=FMath::Lerp(Ink(0xEDA220),Ink(0xFFCE29),R.FRand());
    auto Ray=[&](double K){const double A=K*PI/6.;return Across*FMath::Cos(A)+Up*FMath::Sin(A);};
    for(int K=0;K<12;++K){
        const FVector A=End+Ray(K)*.114,C=End+Ray(K+1)*.114;
        B.Face(Reeds,End+Normal*.027,A,C,Normal,Ink(K%2?0x543B21:0x624522));
        B.Face(Reeds,A,C,End+Ray(K+.5)*(.191+.011*(K%3))-Normal*.014,Normal,Yellow);
    }
}
void BuildCropTiles(){
    // Only the nearest 30 by 30 m need real ears of wheat or articulated
    // seed heads. Recycle the same opaque meshes as the player crosses rows.
    for(int Kind=0;Kind<2;++Kind)for(int X=0;X<CropTiles;++X)for(int Y=0;Y<CropTiles;++Y){
        FBatch B;FRandomStream R(Seed^(481+X*794+Y*2033+Kind*654));
        const int N=Kind?6:14;
        for(int I=0;I<N;++I)for(int J=0;J<N;++J){
            const double U=(I+.5)*6./N-3.,V=(J+.5)*6./N-3.;
            GrainHead(B,FVector(U+R.FRandRange(-.12f,.12f),V+R.FRandRange(-.13f,.13f),-.094),R,Kind==1);
        }
        auto* Patch=Emit(B);Patch->SetVisibility(false);Patch->SetCastShadow(false);
        CloseCrop[Kind][X][Y]=Patch;
    }
}
// Shared exclusion for distant rows, close crop tiles and rigid hay rolls.
// Field polygons can be split by new road segments, including slip roads.
bool CropClearance(double X,double Y,double M)const{
    for(const int I:NearbyRoads(X,Y)){
        const auto& R=Roads[I];
        if(SegDist({X,Y},R.A,R.B)<(R.W==16.?8.75:R.W>=9.?5.1:R.W*.5)+M)return false;
    }
    for(const auto& H:Buildings)
        if(FMath::Abs(H.X-X)<H.W*.5+M&&FMath::Abs(H.Y-Y)<H.D*.5+M)return false;
    return true;
}
void CropRows(FBatch& B,const FParcel& Field,FRandomStream& R){
    const bool Flower=Field.Crop==Sunflower;
    // Broadleaf clumps and slender straw, open on both sides. A lower
    // strip of stubble follows the furrow between the taller plants.
    for(int X=Field.West;X<Field.East;X+=6)for(int Y=Field.North;Y<Field.South;Y+=6){
        if(!CropClearance(X+3.,Y+3.,4.32))continue;
        const bool Edge=X==Field.West||X==Field.East-6||Y==Field.North||Y==Field.South-6;
        const int N=Edge?4:2;
        for(int K=0;K<N;++K){
            const double U=X+(K+.5)*6./N;
            const double Height=Flower?1.17:.66;
            const auto Shade=(Flower?Ink(0x6E822E):Ink(0xD6AF53))*R.FRandRange(.78f,1.08f);
            const auto A=Foot(U,Y,-.07),C=Foot(U,Y+6.,-.07);
            const int Clumps=Edge?7:4;
            const double Gap=6./Clumps;
            for(int J=0;J<Clumps;++J){
                const auto P=FMath::Lerp(A,C,(J+R.FRandRange(.26f,.73f))/Clumps);
                const FVector BasePoint=P+FVector(R.FRandRange(-.21f,.31f),0,0);
                const auto Node=BasePoint+FVector(.18,.067,Height*R.FRandRange(.83f,1.31f));
                const FVector Span(R.FRandRange(-.42f,.38f),.61*Gap,0);
                B.Face(Reeds,BasePoint-Span,BasePoint+Span,Node,FVector(1,0,1),Shade);
                B.Face(Reeds,BasePoint+FVector(-.13,-.29,.06),Node-Span*.5,Node+Span*.49,
                       FVector(1,0,1),Shade*.92f);
                if(Flower){
                    const FVector H(.04,0,.156),W(0,.19,0);
                    B.Quad(Reeds,Node-H,Node-W,Node+H,Node+W,FVector(1,0,1),Ink(0xE9A61D));
                }else if(Edge)B.Face(Reeds,Node-FVector(.08,.38,.08),Node+FVector(.12,.37,-.07),
                             Node+FVector(.15,0,.24),FVector::UpVector,Ink(0xE4C16C));
            }
        }
    }
}
void HayRoll(FBatch& B,double X,double Y,double Az){
    if(!CropClearance(X,Y,1.35))return;
    const auto P=Foot(X,Y,.68);
    const FVector Axis(FMath::Cos(Az),FMath::Sin(Az),0);
    B.Rod(Reeds,P-Axis*.66,P+Axis*.66,.74,.74,14,Ink(0xCAA357));
    for(double Sign:{-1.,1.}){
        const FVector End=P+Axis*(.66*Sign);
        for(int J=0;J<5;++J){
            const auto Q=End+Axis*(J*.004*Sign);
            B.Rod(Reeds,Q,Q+Axis*(.004*Sign),.66-J*.13,.66-J*.13,12,Ink(J%2?0xC09955:0xD8B66C));
        }
        const auto Band=P+Axis*(Sign*.43);
        B.Rod(Reeds,Band,Band+Axis*.025,.745,.745,12,Ink(0x816340));
    }
    SolidTrees.Add(FVector(X,Y,.77));
}
void Cropland(){
    FRandomStream R(Seed^0x75991ABB);
    for(const auto& Field:Parcels){
        FBatch Rows;
        if(Field.Crop==Stubble){
            for(int X=Field.West;X<Field.East;X+=6)for(int Y=Field.North;Y<Field.South;Y+=12){
                const double U=X+.55,V=Y+12.;
                if(!CropClearance(U,Y+6.,6.1))continue;
                Rows.Quad(Trail,Foot(U,Y,.047),Foot(U,V,.047),Foot(U+.54,V,.047),
                          Foot(U+.54,Y,.047),FVector::UpVector,Ink(0xB79450));
            }
            for(int K=0;K<13;++K){
                const double X=R.FRandRange(Field.West+7.f,Field.East-7.f);
                const double Y=Field.North+(K+.5)*(Field.South-Field.North)/13.;
                HayRoll(Rows,X,Y,R.FRandRange(-.3f,.23f));
            }
        }else CropRows(Rows,Field,R);
        auto* Mesh=Emit(Rows);Mesh->SetCastShadow(Field.Crop==Stubble);Mesh->SetCullDistance(46500.f);
        if(Field.Crop!=Stubble){Mesh->SetVisibility(false);StandingGrain.Add(Mesh);}
    }
    BuildCropTiles();
    for(int I=0;I<8;++I)for(int K=0;K<2;++K){
        FBatch B;
        const double S=K?1.:-1.;
        const FLinearColor Colour=Ink(I%3?0xE0B747:0xE6E0BD);
        B.Quad(Reeds,FVector(0,-.021,0),FVector(S*.049,-.041,.006),FVector(S*.034,.016,0),
            FVector(0,.021,0),FVector::UpVector,Colour);
        B.Face(Reeds,FVector(0,.021,0),FVector(S*.032,.035,0),FVector(S*.034,.008,0),FVector::UpVector,Colour*.69f);
        auto* Wing=Emit(B);Wing->SetVisibility(false);Wing->SetCastShadow(false);Wings[I][K]=Wing;
    }
}
void FieldLife(const FVector& Position,double Time,double Hour,bool Rain){
    const bool Ripe=Season==TEXT("summer")||Season==TEXT("autumn");
    const bool Changed=CropVisible!=Ripe;
    if(Changed){
        CropVisible=Ripe;
        for(auto* Mesh:StandingGrain)Mesh->SetVisibility(Ripe);
    }
    if(Changed||MeadowSnow!=Winter||(Position-LastCropView).SizeSquared()>8.){
        LastCropView=Position;MeadowSnow=Winter;MeadowAround(Position);
        const int U=FMath::FloorToInt(Position.X/6.),V=FMath::FloorToInt(Position.Y/6.);
        for(int I=U-2;I<=U+2;++I)for(int J=V-2;J<=V+2;++J){
            const int A=(I+CropTiles*100)%CropTiles,D=(J+CropTiles*100)%CropTiles;
            const double X=I*6.+3.,Y=J*6.+3.;
            const auto* Field=FarmAt(X,Y);
            for(int K=0;K<2;++K){
                auto* Mesh=CloseCrop[K][A][D];
                if(!Mesh)continue;
                const bool Show=Ripe&&Field&&Field->Crop==(K?Sunflower:Wheat)&&CropClearance(X,Y,4.32);
                if(Mesh->IsVisible()!=Show)Mesh->SetVisibility(Show);
                if(!Show)continue;
                const double HeightX=SurfaceHeight(X+3.,Y)-SurfaceHeight(X-3.,Y);
                const double HeightY=SurfaceHeight(X,Y-3.)-SurfaceHeight(X,Y+3.);
                Mesh->SetRelativeLocationAndRotation(Unreal(Foot(X,Y))*100.,
                    FRotator(FMath::RadiansToDegrees(FMath::Atan(HeightY/6.)),0.,-FMath::RadiansToDegrees(FMath::Atan(HeightX/6.))));
            }
        }
    }
    const bool Flight=!Winter&&!Rain&&Hour>7.5&&Hour<20.5;
    for(int I=0;I<8;++I){
        // Fixed swarms in world cells. The nearest instance wraps at the
        // far edge of its cell, never relative to camera heading.
        const double U=I*17.03,V=I*11.41;
        const double X=U+27.*FMath::FloorToDouble((Position.X-U)/27.+.5)+FMath::Sin(Time*1.8+I*3.)*1.3;
        const double Y=V+27.*FMath::FloorToDouble((Position.Y-V)/27.+.5)+FMath::Cos(Time*1.13+I*2.)*1.42;
        const bool Show=Flight&&(FarmAt(X,Y)||CanGrow(X,Y,.1,true));
        for(int K=0;K<2;++K){
            auto* Wing=Wings[I][K];if(!Wing)continue;
            if(Show!=Wing->IsVisible())Wing->SetVisibility(Show);
            if(Show)Wing->SetRelativeLocationAndRotation(Unreal(Foot(X,Y,(FarmAt(X,Y)?1.91:.86)+.42*FMath::Cos(I+Time*2.7)))*100.,
                FRotator(0.,I*37.+Time*73.,(K?1.:-1.)*(24.+43.*FMath::Sin(51.*Time+I))));
        }
    }
}
#include "AlderRoadside.inl"
