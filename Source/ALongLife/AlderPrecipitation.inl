// Distances in this file are metres in the east/south game frame. All pools
// belong to the scenery and are recycled, including after a weather change.
struct FWeatherStamp {
    UProceduralMeshComponent* Mark=nullptr;
    double Born=-100.;
};
FWeatherStamp TyreMarks[46],Splashes[32];
TArray<UProceduralMeshComponent*> Banks;
double FrostDepth=0.,DrawnDepth=-1.,NextSpray=0.;
int32 TyreHead=0,SprayHead=0;
FVector PreviousTrack=FVector::ZeroVector;
FString PreviousDriver;
void ResetWeatherMarks(){
    Banks.Reset();PreviousDriver.Empty();PreviousTrack=FVector::ZeroVector;
    TyreHead=SprayHead=0;FrostDepth=NextSpray=0.;DrawnDepth=-1.;
    for(auto& K:TyreMarks)K=FWeatherStamp{};
    for(auto& K:Splashes)K=FWeatherStamp{};
}
void BuildWeatherMarks(){
    FRandomStream R(Seed^0x2151);
    // Wind-packed ridges have a steep ploughed face, shallow field side and
    // short gaps for culverts. Keep the centre of each junction clear.
    FBatch Dunes;
    auto Flush=[&](){
        if(Dunes.Sections[Canvas].I.IsEmpty())return;
        auto* Mesh=Emit(Dunes);Mesh->SetCullDistance(23500.f);
        Mesh->SetCastShadow(false);Mesh->SetVisibility(false);Banks.Add(Mesh);
        Dunes=FBatch{};
    };
    for(const FRoad& Link:Roads){
        const FVector2D V=Link.B-Link.A;
        const double Len=V.Size();
        if(Link.W<6.||Len<17.)continue;
        const FVector2D D=V/Len,N(-D.Y,D.X);
        for(double Side:{-1.,1.})for(double M=6.;M<Len-10.;M+=R.FRandRange(11.f,22.f)){
            if(R.FRand()<.24f)continue;
            const double Width=R.FRandRange(.62f,1.3f),H=R.FRandRange(.16f,.48f),Run=FMath::Min(Len-M-5.,double(R.FRandRange(5.f,12.f)));
            FVector Prev[4]={};
            for(int32 I=0;I<=7;++I){
                const double T=I/7.,Ridge=H*FMath::Sin(T*PI)*R.FRandRange(.79f,1.12f);
                const FVector2D C=Link.A+D*(M+T*Run)+N*(Side*(Link.W*.5+.37+R.FRandRange(-.1f,.12f)));
                FVector Row[4];
                for(int32 J=0;J<4;++J){
                    const FVector2D Pt=C+N*(Side*Width*(J==0?0.:J==1?.18:J==2?.48:1.));
                    Row[J]=Foot(Pt.X,Pt.Y,J==0||J==3?-.065:Ridge*(J==1?.92:1.));
                    if(I&&J)Dunes.Quad(Canvas,Prev[J-1],Prev[J],Row[J],Row[J-1],FVector::UpVector,Ink(J==1?0xB5C4D2:J==2?0xE0E9EC:0xCFDCE4));
                }
                for(int32 J=0;J<4;++J)Prev[J]=Row[J];
            }
        }
        if(Dunes.Sections[Canvas].P.Num()>8000)Flush();
    }
    Flush();
}
void UpdateWeatherMarks(const JPtr& State,float Dt,const FVector& Eye,bool Sheltered){
    const bool Wet=Weather==TEXT("rain")||Weather==TEXT("storm");
    for(auto* M:Banks)if(IsValid(M)&&M->IsVisible()!=(FrostDepth>.46))M->SetVisibility(FrostDepth>.46);
    if(!IsValid(VapourMaterial()))return;
    for(auto& S:Splashes){
        if(!IsValid(S.Mark))continue;
        const double Age=(SkyAge-S.Born)*2.7;
        if(!Wet||Age>=1.){if(S.Mark->IsVisible())S.Mark->SetVisibility(false);continue;}
        S.Mark->SetWorldScale3D(FVector(.32+Age,.32+Age,.06+FMath::Sin(PI*Age)));
    }
    if(Wet&&SkyAge>=NextSpray){
        NextSpray=SkyAge+.025;
        FRandomStream R(Seed ^ int32(FMath::Fmod(SkyAge*130.,300001.)));
        for(int I=0;I<(Weather==TEXT("storm")?3:2);++I){
            const double A=R.FRandRange(-3.14f,3.14f),Radius=R.FRandRange(Sheltered?4.8f:1.2f,9.2f);
            const double X=Eye.Y*.01+Radius*FMath::Cos(A),Z=-Eye.X*.01+Radius*FMath::Sin(A);
            bool Covered=false;
            for(const auto& B:Buildings)if(FMath::Abs(B.X-X)<B.W*.5&&FMath::Abs(B.Y-Z)<B.D*.5){Covered=true;break;}
            if(Covered)continue;
            auto& S=Splashes[SprayHead++%32];SprayHead%=32;
            if(!S.Mark){
                FBatch Wake;
                for(int Seg=0;Seg<11;++Seg){
                    const double Theta=2.*PI*Seg/11.;
                    const FVector U(FMath::Cos(Theta),FMath::Sin(Theta),0.),V(-U.Y,U.X,0.);
                    Wake.Box(Canvas,U*.129,FVector(.009,.065,.001),Ink(0xB5CCDB),Theta);
                    if(Seg%2==0)Wake.Face(Canvas,U*.07-V*.014,U*.07+V*.014,U*.102+Lift(R.FRandRange(.035f,.09f)),U,Ink(0xDCE2E6));
                }
                S.Mark=SkyMesh(Wake,.39f).Mesh;
            }
            if(!IsValid(S.Mark))continue;
            S.Born=SkyAge;
            const double Height=FMath::Max(WaterLevel,double(Owner->GroundAt(-100.*Z,100.*X))*.01);
            S.Mark->SetWorldLocation(Unreal(FVector(X,Z,Height+.016))*100.);
            S.Mark->SetWorldScale3D(FVector(.32,.32,.06));S.Mark->SetVisibility(true);
        }
    }
    for(auto& S:TyreMarks)if(IsValid(S.Mark)&&S.Mark->IsVisible()&&
        ((!Winter&&!Wet)||SkyAge-S.Born>(Winter?25.:3.5)))S.Mark->SetVisibility(false);
    const FString Id=Str(Obj(State,TEXT("drive")),TEXT("id"));
    if(Id.IsEmpty()||(!Wet&&!Winter)||Dt<=0.){PreviousDriver.Empty();return;}
    const auto P=Obj(State,TEXT("player"));
    const double X=Num(P,TEXT("x")),Z=Num(P,TEXT("z"));
    const FVector Here(X,Z,0.);
    const double Length=(Here-PreviousTrack).Size();
    if(Id!=PreviousDriver||Length>4.){PreviousTrack=Here;PreviousDriver=Id;return;}
    if(Length<.63)return;
    const FVector Mid=(PreviousTrack+Here)*.5,Dir=(Here-PreviousTrack)/Length;
    PreviousTrack=Here;
    auto& S=TyreMarks[TyreHead];TyreHead=(TyreHead+1)%46;
    if(!S.Mark){
        FBatch Pair;
        for(double Y:{-.72,.72})for(int I=0;I<9;++I){
            const double Along=I/9.-.445;
            for(double Side:{-1.,1.})Pair.Box(Canvas,FVector(Y+.042*Side,Along,0.),FVector(.094,.082,.002),Ink(0x354152),Side*.23);
        }
        S.Mark=SkyMesh(Pair,.47f).Mesh;
    }
    if(!IsValid(S.Mark))return;
    S.Born=SkyAge;
    const double Height=Owner->GroundAt(-100.*Mid.Y,100.*Mid.X);
    const double Pitch=FMath::Atan2(Owner->GroundAt(-100.*Z,100.*X)-Height,50.*Length);
    S.Mark->SetWorldLocationAndRotation(FVector(-100.*Mid.Y,100.*Mid.X,Height+1.6),
        FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(FMath::Atan2(Dir.X,-Dir.Y)),0.));
    S.Mark->SetWorldScale3D(FVector(Length,1.,1.));S.Mark->SetVisibility(true);
}
