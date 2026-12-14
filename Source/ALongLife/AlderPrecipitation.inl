// Distances in this file are metres in the east/south game frame. All pools
// belong to the scenery and are recycled, including after a weather change.
#include "AlderColdAir.inl"
#include "AlderPowder.inl"
struct FWeatherStamp {
    UProceduralMeshComponent* Mark=nullptr;
    double Born=-100.;
};
struct FWheelSpray : FWeatherStamp {
    FVector Origin=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    double Size=0.;
};
static constexpr int TyreCount=64,BootCount=28,PlumeCount=24;
FWeatherStamp TyreMarks[TyreCount],SnowPrints[BootCount],Splashes[32];
FWheelSpray Plumes[PlumeCount];
TArray<UProceduralMeshComponent*> Banks;
TArray<FVector> Drifts,BlackIceSpots;
double FrostDepth=0.,DrawnDepth=-1.,NextSpray=0.;
int32 TyreHead=0,SprayHead=0,BootHead=0,PlumeHead=0;
// Four close contacts share the same fixed decal/powder pool. Only the
// last contact positions are per player, and none go into the save.
struct FRouteMarks {
    FString Walker,Driver;
    FVector LastSole=FVector::ZeroVector,LastWheel[2]={FVector::ZeroVector,FVector::ZeroVector};
    double NextBurst=0.;
    bool Left=false;
};
FRouteMarks Routes[4];
bool bSnowSteps=false,bWeatherTraces=false,bBanksShown=false;
UMaterialInstanceDynamic *PowderTint=nullptr,*TraceTint=nullptr,*RippleTint=nullptr;
// All members of a pool share opacity and colour. Only transforms change.
UProceduralMeshComponent* WeatherMesh(const FBatch& Batch,float Opacity,UMaterialInstanceDynamic*& Tint){
    if(!Tint){
        const auto First=SkyMesh(Batch,Opacity);
        Tint=First.Tint;
        return First.Mesh;
    }
    auto* Result=Emit(Batch);
    Result->SetMaterial(Canvas,Tint);Result->SetCastShadow(false);
    return Result;
}
void ResetWeatherMarks(){
    ResetColdAir();
    SnowBatches.Reset();SnowRelief=nullptr;DrawnCuts.Empty();NextPowderUpdate=-1.;
    SnowFloor.Reset();PowderField.nodes.clear();
    PowderTint=TraceTint=RippleTint=nullptr;
    Banks.Reset();Drifts.Reset();BlackIceSpots.Reset();
    for(auto& Route:Routes)Route=FRouteMarks{};
    bSnowSteps=bWeatherTraces=bBanksShown=false;
    TyreHead=SprayHead=BootHead=PlumeHead=0;FrostDepth=NextSpray=0.;DrawnDepth=-1.;
    for(auto& K:TyreMarks)K=FWeatherStamp{};
    for(auto& K:SnowPrints)K=FWeatherStamp{};
    for(auto& K:Plumes)K=FWheelSpray{};
    for(auto& K:Splashes)K=FWeatherStamp{};
}
// The rules send these circles once, with the road network. Z holds radius.
// Do not place a second, independently randomized set of roadside obstacles.
void ReadWinter(const JPtr& World){
    auto Read=[&](const TCHAR* Key,TArray<FVector>& Dest){
        for(const auto& Entry:Array(World,Key)){
            const auto& A=Entry->AsArray();
            if(A.Num()==3&&A[2]->AsNumber()>0.)
                Dest.Add(FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber()));
        }
    };
    Read(TEXT("banks"),Drifts);Read(TEXT("ice"),BlackIceSpots);
}
void BuildWeatherMarks(){
    FRandomStream R(Seed^0x2151);
    FBatch Dunes;
    FVector Centre=FVector::ZeroVector;
    auto Flush=[&](){
        if(Dunes.Sections[Canvas].I.IsEmpty()&&Dunes.Sections[Ice].I.IsEmpty())return;
        auto* Mesh=Emit(Dunes);Mesh->SetCullDistance(28500.f);
        Mesh->SetCastShadow(false);Mesh->SetVisibility(false);Banks.Add(Mesh);
        Dunes=FBatch{};
    };
    BuildMounds();
    for(const FVector& Spot:BlackIceSpots){
        if((Centre-Spot).SizeSquared()>144.*144.||Dunes.Sections[Ice].P.Num()>9000)Flush();
        if(Dunes.Sections[Ice].P.IsEmpty())Centre=Spot;
        auto Surface=[&](FVector Delta,double H){
            const double X=Spot.X+Delta.X,Z=Spot.Y+Delta.Y;
            return FVector(X,Z,Ground(X,Z,true)+RoadHeight(X,Z)+H);
        };
        if(Spot.Z>9.){
            // The broad sheet behind the factory has a slushy margin. Break
            // up its reflection in strips across the wind and leave paired
            // scuffs where tyres have polished the middle of the apron.
            constexpr int Slices=43;
            FVector Prior[Slices],Next[Slices];
            for(FVector& V:Prior)V=Surface(FVector::ZeroVector,.027);
            for(int Ring=1;Ring<=6;++Ring){
                for(int I=0;I<Slices;++I){
                    const double A=I*(6.28318530718/Slices);
                    const double Irregular=.051*FMath::Sin(5.*A)+.035*FMath::Sin(9.*A+.6)+.018*FMath::Cos(17.*A);
                    const double Radius=Spot.Z*(Ring/6.)*(1.+Irregular+R.FRandRange(-.019f,.019f));
                    Next[I]=Surface({FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,0.},Ring==6?.018:.027);
                }
                for(int I=0;I<Slices;++I){
                    const int J=(I+1)%Slices;
                    const auto Hue=Ink(Ring==6?0x7B8C92:Ring==5?0x536771:0x394F5E)*R.FRandRange(.88f,1.f);
                    Dunes.Quad(Ice,Prior[I],Next[I],Next[J],Prior[J],FVector::UpVector,Hue);
                }
                for(int I=0;I<Slices;++I)Prior[I]=Next[I];
            }
            for(int Run=0;Run<6;++Run){
                const double Start=R.FRandRange(0.f,6.28f);
                for(double Offset:{-.735,.735}){
                    auto Scuff=[&](int Step,double Side){
                        const double T=Start+.058*Step;
                        const double Radius=5.1+Run*.99+Offset+.074*Side+.009*Step;
                        return Surface({Radius*FMath::Cos(T)+1.2*FMath::Cos(Start),
                            Radius*FMath::Sin(T)+1.6*FMath::Sin(Start),0.},.032+.0004*Run);
                    };
                    for(int I=0;I<36;++I)if(R.FRandRange(0.f,1.f)>.15f)
                        Dunes.Quad(Ice,Scuff(I,-1.),Scuff(I,1.),Scuff(I+1,1.),Scuff(I+1,-1.),
                            FVector::UpVector,Ink(0x77919F)*R.FRandRange(.72f,.98f));
                }
            }
            continue;
        }
        const FVector Crown=Surface(FVector::ZeroVector,.028);
        const double Phase=R.FRandRange(0.f,6.28f);
        FVector Edge[16],Shoulder[16];
        for(int I=0;I<16;++I){
            const double A=Phase+I*2.*PI/16.;
            const FVector Radial=FVector(FMath::Cos(A),FMath::Sin(A),0.)*Spot.Z;
            Edge[I]=Surface(Radial*R.FRandRange(.95f,1.05f),.017);
            Shoulder[I]=Surface(Radial*.79,.024);
        }
        for(int I=0;I<16;++I){
            const int J=(I+1)%16;
            Dunes.Face(Ice,Crown,Shoulder[I],Shoulder[J],FVector::UpVector,Ink(0x25394B)*R.FRandRange(.93f,1.f));
            Dunes.Quad(Ice,Shoulder[I],Edge[I],Edge[J],Shoulder[J],FVector::UpVector,Ink(0x506879)*R.FRandRange(.81f,1.f));
            if(I%5==1)Dunes.Face(Ice,Shoulder[I]+Lift(.003),Shoulder[J]+Lift(.003),
                FMath::Lerp(Shoulder[I],Crown,.063)+Lift(.003),FVector::UpVector,Ink(0xBEDEEA));
        }
    }
    Flush();
    Drifts.Reset();BlackIceSpots.Reset();
}
void StampTrail(FWeatherStamp& S,const FVector& Point,const FVector& Dir,double Length,double Width,bool Footprint){
    if(!S.Mark){
        FBatch Track;
        auto Strip=[&](double X,double Y,double W,double D,double Shear,uint32 Tint){
            Track.Quad(Canvas,{X-W,Y-D,0.},{X+W,Y-D+Shear,0.},{X+W,Y+D+Shear,0.},
                       {X-W,Y+D,0.},FVector::UpVector,Ink(Tint));
        };
        if(Footprint){
            // Separated heel and lugged sole, with a round toe.
            Strip(0.,.098,.047,.042,0.,0x4B6175);
            for(int I=0;I<5;++I)Strip(0.,.016-I*.031,I==4?.038:.054,.012,0.,0x60788B);
            Strip(0.,-.13,.024,.009,0.,0x8498A9);
        }else{
            for(double Side:{-1.,1.}){
                Strip(Side*.108,0.,.012,.5,0.,0xD5E4ED);
                for(int I=0;I<9;++I)
                    Strip(Side*.05,(I-4)/9.-Side*.016,.044,.036,Side*.032,0x35485B);
            }
        }
        S.Mark=WeatherMesh(Track,.72f,TraceTint);
        if(!S.Mark)return;
        S.Mark->SetCullDistance(7100.f);
    }
    const auto Floor=[&](const FVector& P){return double(Owner->GroundAt(-100.*P.Y,100.*P.X));};
    const double Span=Footprint?.24:Length;
    const double Pitch=FMath::Atan2(Floor(Point+Dir*(Span*.5))-Floor(Point-Dir*(Span*.5)),100.*Span);
    S.Born=SkyAge;
    S.Mark->SetWorldLocationAndRotation(FVector(-100.*Point.Y,100.*Point.X,Floor(Point)+1.9),
        FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(FMath::Atan2(Dir.X,-Dir.Y)),0.));
    S.Mark->SetWorldScale3D(FVector(Length,Width,1.));S.Mark->SetVisibility(true);
}
// First-person contacts come from the posed shoe, in Unreal centimetres.
void SnowFootprint(const FVector& Position,const FVector& Heading){
    if(!bSnowSteps)return;
    const FVector At(Position.Y*.01,-Position.X*.01,0.);
    const FVector Dir=FVector(Heading.Y,-Heading.X,0.).GetSafeNormal();
    StampTrail(SnowPrints[BootHead],At,Dir,1.,1.,true);
    BootHead=(BootHead+1)%BootCount;
}
void ScatterSnow(FVector At,const FVector& Velocity,double Strength){
    auto& S=Plumes[PlumeHead];PlumeHead=(PlumeHead+1)%PlumeCount;
    if(!S.Mark){
        FBatch Powder;
        FRandomStream R(Seed^PlumeHead);
        for(int I=0;I<15;++I){
            const FVector P(R.FRandRange(-.32f,.32f),R.FRandRange(-.29f,.29f),R.FRandRange(-.15f,.23f));
            const double W=R.FRandRange(.016f,.064f);
            const FVector Side(W,0.,0.),Back(0.,W,0.);
            const auto Tint=Ink(I%3?0xE2F0FD:0xADC3D1);
            for(const auto& Edge:{Side,Back}){
                const auto Normal=FVector::CrossProduct(Edge,FVector::UpVector).GetSafeNormal();
                Powder.Face(Canvas,P-Edge,P+Edge,P+Lift(W*1.6),Normal,Tint);
                Powder.Face(Canvas,P+Edge,P-Edge,P+Lift(W*1.6),-Normal,Tint);
            }
        }
        S.Mark=WeatherMesh(Powder,.64f,PowderTint);
        if(!S.Mark)return;
    }
    At.Z=.055+Owner->GroundAt(-100.*At.Y,100.*At.X)*.01;
    S.Origin=At;S.Velocity=Velocity;S.Size=Strength;S.Born=SkyAge;
    S.Mark->SetWorldLocation(Unreal(At)*100.);
    S.Mark->SetWorldScale3D(FVector(.28,.28,.28));S.Mark->SetVisibility(true);
}
void UpdateWeatherMarks(const JPtr& State,float Dt,const FVector& Eye,bool Sheltered){
    const bool Wet=Weather==TEXT("rain")||Weather==TEXT("storm");
    if(bBanksShown!=Winter){
        bBanksShown=Winter;
        for(auto& Group:SnowBatches)if(Group.Mesh)Group.Mesh->SetVisibility(Winter&&!Group.Hidden);
        for(auto& Route:Routes)Route=FRouteMarks{};
        for(auto* M:Banks)if(IsValid(M))M->SetVisibility(Winter);
        for(auto& S:TyreMarks)if(IsValid(S.Mark))S.Mark->SetVisibility(false);
    }
    UpdatePowder(State);
    bSnowSteps=Winter&&!Sheltered;
    if(!Winter&&!Wet&&!bWeatherTraces)return;
    bWeatherTraces=Wet||Winter;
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
                S.Mark=WeatherMesh(Wake,.39f,RippleTint);
            }
            if(!IsValid(S.Mark))continue;
            S.Born=SkyAge;
            const double Height=FMath::Max(WaterLevel,double(Owner->GroundAt(-100.*Z,100.*X))*.01);
            S.Mark->SetWorldLocation(Unreal(FVector(X,Z,Height+.016))*100.);
            S.Mark->SetWorldScale3D(FVector(.32,.32,.06));S.Mark->SetVisibility(true);
        }
    }
    for(auto& S:TyreMarks)if(IsValid(S.Mark)&&S.Mark->IsVisible()&&
        ((!Winter&&!Wet)||SkyAge-S.Born>(Winter?(Weather==TEXT("blizzard")?8.:25.):3.5)))S.Mark->SetVisibility(false);
    for(auto& S:SnowPrints)if(IsValid(S.Mark)&&S.Mark->IsVisible()&&
        (!Winter||SkyAge-S.Born>(Weather==TEXT("blizzard")?12.:32.)))S.Mark->SetVisibility(false);
    for(auto& S:Plumes){
        if(!IsValid(S.Mark)||!S.Mark->IsVisible())continue;
        const double Age=SkyAge-S.Born,Life=S.Velocity.Z/4.905;
        if(!Winter||Age>=Life){S.Mark->SetVisibility(false);continue;}
        const double Scale=S.Size*(.42+.85*FMath::Sin(PI*Age/Life))*(1.-Ease(.69,1.,Age/Life));
        S.Mark->SetWorldLocation(Unreal(S.Origin+S.Velocity*Age-Lift(4.905*Age*Age))*100.);
        S.Mark->SetWorldScale3D(FVector(Scale,Scale,Scale));
    }
    if(!Wet&&!Winter){
        for(auto& Route:Routes)Route=FRouteMarks{};
        return;
    }
    if(Dt<=0.)return;
    const FString Id=Str(Obj(State,TEXT("drive")),TEXT("id"));
    if(Id.IsEmpty()){
        Routes[0].Driver.Empty();
        // In first person, the actual planted foot supplies the contact.
        if(bSnowSteps&&Flag(State,TEXT("thirdPerson")))WalkTrail(Obj(State,TEXT("player")),Routes[0],TEXT("self"));
        else Routes[0].Walker.Empty();
    }else VehicleTrail(State,Id,Routes[0],false);
    int Next=1;
    for(const auto& V:Array(State,TEXT("friends"))){
        if(Next>=4)break;
        const auto Other=V->AsObject(),P=Obj(Other,TEXT("player")),Ride=Obj(Other,TEXT("drive"));
        const FString Name=Str(P,TEXT("id")),CarId=Str(Ride,TEXT("id"));
        if(Name.IsEmpty()||Name==TEXT("local"))continue;
        if(FMath::Square(Num(P,TEXT("x"))-Eye.Y*.01)+FMath::Square(Num(P,TEXT("z"))+Eye.X*.01)>34.*34.)continue;
        if(!CarId.IsEmpty()){
            if(CarId!=Id&&Str(Ride,TEXT("seat"))==TEXT("driver"))VehicleTrail(State,CarId,Routes[Next++],true);
        }else if(Winter)WalkTrail(P,Routes[Next++],Name);
    }
    for(;Next<4;++Next){Routes[Next].Driver.Empty();Routes[Next].Walker.Empty();}
}
void WalkTrail(const JPtr& P,FRouteMarks& Route,const FString& Name){
    Route.Driver.Empty();
    if(Flag(P,TEXT("riding"))||Flag(P,TEXT("swimming"))||Flag(P,TEXT("upstairs"))||
        !Str(P,TEXT("flat")).IsEmpty()||Num(P,TEXT("bus"))>0.||Flag(P,TEXT("tube"))||
        !Str(P,TEXT("boat")).IsEmpty()||Flag(P,TEXT("onLake"))||Num(P,TEXT("lift"))>.09){
        Route.Walker.Empty();return;
    }
    const FVector Here(Num(P,TEXT("x")),Num(P,TEXT("z")),0.);
    const double Step=(Here-Route.LastSole).Size();
    if(Name!=Route.Walker||Step>1.75){Route.LastSole=Here;Route.Walker=Name;return;}
    if(Step<(Flag(P,TEXT("sprinting"))?1.025:.78))return;
    const FVector Dir=(Here-Route.LastSole)/Step,Right(-Dir.Y,Dir.X,0.);
    const FVector At=Here-Dir*.19+Right*(Route.Left?-.102:.102);
    StampTrail(SnowPrints[BootHead],At,Dir,1.,1.,true);
    BootHead=(BootHead+1)%BootCount;Route.Left=!Route.Left;Route.LastSole=Here;
}
void VehicleTrail(const JPtr& State,const FString& Id,FRouteMarks& Route,bool Remote){
    Route.Walker.Empty();
    const auto* Rig=Rigs.Find(Id);
    JPtr Car=nullptr;
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Candidate=V->AsObject();
        if(Str(Candidate,TEXT("id"))==Id){Car=Candidate;break;}
    }
    if(!Rig||!Car||Flag(Car,TEXT("flipped"))){Route.Driver.Empty();return;}
    const FVector Centre(Num(Car,TEXT("x")),Num(Car,TEXT("z")),0.);
    const double Heading=Num(Car,TEXT("heading"));
    const FVector Front(FMath::Sin(Heading),-FMath::Cos(Heading),0.),Right(-Front.Y,Front.X,0.);
    const double IceLevel=Num(Car,TEXT("iceFactor")),Bank=Num(Car,TEXT("snowBank"));
    const double Speed=Num(Car,TEXT("speed")),Slip=Num(Car,TEXT("slip")),Steer=Num(Car,TEXT("steer"));
    const double Force=FMath::Clamp(.14+Num(Car,TEXT("snowDepth"))*.73+Bank*.52+
        FMath::Abs(Slip)*.09+FMath::Abs(Speed)*.026,0.,1.5)*(1.-IceLevel);
    const bool Spin=Num(Car,TEXT("throttle"))>.35&&Num(Car,TEXT("rpm"))>2100.;
    const bool Scatter=Winter&&SkyAge>=Route.NextBurst&&Force>.15&&(Spin||FMath::Abs(Speed)+FMath::Abs(Slip)>.72);
    if(Scatter)Route.NextBurst=SkyAge+(Remote?.17:.09)-.023*FMath::Min(1.,Force);
    const bool Single=Rig->Pivots.Find(TEXT("wheel_rb"))!=nullptr;
    for(int Axle=0;Axle<2;++Axle){
        // Front wheels throw powder when pushing into a drift or turning.
        if(Axle&&(!Scatter||(!Spin&&Bank<.07&&FMath::Abs(Steer)<.23)))break;
        for(int I=0;I<(Single?1:2);++I){
            const auto* Hub=Rig->Pivots.Find(Single?(Axle?TEXT("wheel_fb"):TEXT("wheel_rb")):
                Axle?(I?TEXT("wheel_fr"):TEXT("wheel_fl")):(I?TEXT("wheel_rr"):TEXT("wheel_rl")));
            if(!Hub)continue;
            const FVector Contact=Centre+Front*(Hub->X*.01)+Right*(Hub->Y*.01);
            if(Scatter){
                const double Side=Single?0.:(I?1.:-1.);
                const double Across=Side*(.68+Force)-Slip*.25+(Axle?Steer*.9:0.);
                const FVector Kick=Right*Across-Front*FMath::Clamp(Speed*.16,-2.8,2.8)+Lift(1.+1.81*Force);
                ScatterSnow(Contact,Kick,Force*(Single?.58:1.));
            }
            if(Axle||Winter)continue;
            FVector& Prev=Route.LastWheel[I];
            const double Length=(Contact-Prev).Size();
            if(Id!=Route.Driver||Length>4.||IceLevel>.64){Prev=Contact;continue;}
            if(Length<(Remote?1.37:.65))continue;
            StampTrail(TyreMarks[TyreHead],(Prev+Contact)*.5,(Contact-Prev)/Length,Length,Single?.39:1.,false);
            TyreHead=(TyreHead+1)%TyreCount;Prev=Contact;
        }
    }
    Route.Driver=Id;
}
