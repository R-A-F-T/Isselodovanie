// Steam is released at a world-space point. It expands after the vehicle
// moves away. The fixed pool is shared between nearby cars and players.
#include "AlderStreetSteam.inl"
struct FColdPuff {
    FSkyBank Cloud;
    FVector Origin=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    double Born=-9.,Life=.9;
    bool Mouth=false;double Load=1.;
};
static constexpr int ColdPuffCount=16;
FColdPuff ColdPuffs[ColdPuffCount];
int ColdHead=0;
double NextBreath=0.,NextPipe=0.;
void ResetColdAir(){
    ColdHead=0;NextBreath=NextPipe=NextSteamScan=0.;
    for(auto& Stack:StreetSteam)Stack=FSteamStack{};
    for(auto& Puff:ColdPuffs)Puff=FColdPuff{};
}
void ColdCloud(const FVector& Origin,const FVector& Velocity,bool Mouth,double Vapor=1.){
    auto& Puff=ColdPuffs[ColdHead];
    ColdHead=(ColdHead+1)%ColdPuffCount;
    if(!IsValid(Puff.Cloud.Mesh)){
        FBatch Patches;
        const FLinearColor Steam=Ink(0xB1C2D3);
        for(int I=0;I<5;++I){
            const FVector Offset(.042*FMath::Cos(4.*I),.063*FMath::Sin(4.5*I),.019*I);
            Patches.Blob(Canvas,Offset,{.11,.082,.062},Steam,7,4,.21f,I*.32f);
        }
        Puff.Cloud=SkyMesh(Patches,0.f);
        if(!IsValid(Puff.Cloud.Mesh))return;
        Puff.Cloud.Mesh->SetCullDistance(4800.f);
    }
    Puff.Origin=Origin;Puff.Velocity=Velocity;Puff.Mouth=Mouth;
    Puff.Load=Vapor;Puff.Life=Mouth?.89:1.32+.35*Vapor;Puff.Born=SkyAge;
    Puff.Cloud.Mesh->SetVisibility(true);
}
void ColdAir(const JPtr& State,const FVector& Eye,bool Sheltered){
    UpdateSteam(State,Eye);
    const double Temp=Num(State,TEXT("temperature"),-12.);
    const bool Cold=Winter&&Temp<2.&&!Flag(State,TEXT("preview"));
    const auto Person=Obj(State,TEXT("player"));
    const auto Ride=Str(Obj(State,TEXT("drive")),TEXT("id"));
    if(Cold&&SkyAge>=NextBreath&&!Sheltered&&Ride.IsEmpty()&&!Flag(Person,TEXT("swimming"))){
        const double Heading=Num(Person,TEXT("heading"));
        const FVector Along(FMath::Cos(Heading),FMath::Sin(Heading),0);
        const bool Sprint=Flag(Person,TEXT("sprinting"));
        const double Pace=Sprint?415.:Flag(Person,TEXT("moving"))?180.:0.;
        const bool Third=Flag(State,TEXT("thirdPerson"));
        const double X=Num(Person,TEXT("x")),Z=Num(Person,TEXT("z"));
        const FVector Mouth=Third?Unreal(Foot(X,Z,1.52))*100.:Eye-Lift(12.);
        ColdCloud(Mouth+Along*22.,Along*(34.+Pace)+FVector(1.,-7.,11.),true);
        NextBreath=SkyAge+(Sprint?1.17:Flag(Person,TEXT("moving"))?2.36:3.72);
    }
    if(Cold&&SkyAge>=NextPipe){
        NextPipe=SkyAge+.145;
        for(const auto& V:Array(State,TEXT("vehicles"))){
            const auto Car=V->AsObject();
            if(!Flag(Car,TEXT("ignition"))||Num(Car,TEXT("starter"))>.16)continue;
            const auto Id=Str(Car,TEXT("id")),Model=Str(Car,TEXT("model"));
            if(Model==TEXT("bike")||Model==TEXT("camper")||Flag(Car,TEXT("flipped")))continue;
            const double Speed=Num(Car,TEXT("speed")),Heading=Num(Car,TEXT("heading"));
            const double X=Num(Car,TEXT("x")),Z=Num(Car,TEXT("z"));
            if(FMath::Square(-Z*100.-Eye.X)+FMath::Square(X*100.-Eye.Y)>FMath::Square(3600.))continue;
            // Saved cars default to ignition on. Only an occupied or moving
            // vehicle is actually running, even if it is parked at the curb.
            if(Ride!=Id&&FMath::Abs(Speed)<.21){
                bool Occupied=false;
                for(const auto& Guest:Array(State,TEXT("friends")))
                    if(Str(Obj(Guest->AsObject(),TEXT("drive")),TEXT("id"))==Id){Occupied=true;break;}
                if(!Occupied)continue;
            }
            const auto D=CabinLayout(Model);
            const FVector Facing(FMath::Cos(Heading),FMath::Sin(Heading),0.);
            const FVector Side(-Facing.Y,Facing.X,0.);
            const FVector Rear=FVector(-100.*Z,100.*X,0.)-Facing*(D.HalfLength+3.)-Side*(D.HalfWidth*.61);
            const FVector Pipe=Rear+Lift(Owner->GroundAt(Rear.X,Rear.Y)+(D.Van||D.Niva?43.:26.));
            const double SpeedOut=53.+FMath::Clamp(Num(Car,TEXT("rpm"))*.01,0.,65.);
            const double FogLoad=.92+.57*(1.-Num(Car,TEXT("engineHeat")))+.2*Num(Car,TEXT("throttle"));
            const double Pulse=1.+.081*FMath::Sin(SkyAge*19.);
            ColdCloud(Pipe,Facing*(Speed*27.-SpeedOut*Pulse)+FVector(4.,3.,21.),false,FogLoad);
            if((Model==TEXT("e39")||Model==TEXT("w140")||Model==TEXT("bmw"))&&Ride==Id)
                ColdCloud(Pipe+Side*11.,Facing*(Speed*27.-SpeedOut)+FVector(1.,9.,24.),false,FogLoad*.76);
        }
    }
    for(auto& Puff:ColdPuffs){
        auto* Mark=Puff.Cloud.Mesh;
        if(!IsValid(Mark)||!Mark->IsVisible()||!IsValid(Puff.Cloud.Tint))continue;
        const double Age=SkyAge-Puff.Born,T=Age/Puff.Life;
        if(!Cold||T>=1.||(Puff.Mouth&&(Sheltered||!Ride.IsEmpty()))){Mark->SetVisibility(false);continue;}
        const double Gust=Weather==TEXT("blizzard")?97.:20.;
        const double Scale=(Puff.Mouth?.56:Puff.Load)*(.25+2.45*T);
        Mark->SetWorldLocation(Puff.Origin+Puff.Velocity*Age+FVector(-4.,Gust,6.)*(Age*Age));
        Mark->SetWorldScale3D(FVector(Scale,Scale,Scale*.81));
        const double Fade=Ease(0.,.11,T)*(1.-Ease(.26,1.,T));
        const double Density=FMath::Clamp((2.-Temp)*.061,.12,1.);
        Puff.Cloud.Tint->SetScalarParameterValue(TEXT("Opacity"),float(Fade*Density*(Puff.Mouth?.068:.145*Puff.Load)));
    }
}
