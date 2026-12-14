// Three world-space vapour streams. Their particles recycle as the viewer
// moves across the map, so distant cottages do not add a per-house tick.
struct FSteamStack {
    FSkyBank Plume[4];
    FVector Mouth=FVector::ZeroVector;
    bool Active=false,Low=false;
};
FSteamStack StreetSteam[3];
double NextSteamScan=0.;
void UpdateSteam(const JPtr& State,const FVector& Eye)
{
    if(!IsValid(VapourMaterial()))return;
    if(SkyAge>=NextSteamScan){
        NextSteamScan=SkyAge+.41;
        struct FChimney {
            FVector Position=FVector::ZeroVector;
            double Distance=1.e12;
            bool Low=false;
        };
        FChimney Nearest[3];
        auto Consider=[&](FVector Point,bool Low){
            const auto World=Unreal(Point)*100.;
            const double Gap=(World-Eye).SizeSquared();
            if(Gap>FMath::Square(Low?5100.:12600.)||Gap>=Nearest[2].Distance)return;
            int Slot=2;
            while(Slot>0&&Gap<Nearest[Slot-1].Distance){Nearest[Slot]=Nearest[Slot-1];--Slot;}
            Nearest[Slot]={World,Gap,Low};
        };
        if(Winter){
            Consider(Foot(25.,62.9,.118),true);
            Consider(Foot(339.,-107.,.118),true);
            Consider(Foot(163.,-67.,.118),true);
            for(const auto& House:Buildings){
                if(House.Type!=TEXT("cottage")||FMath::Abs(House.X-Eye.Y*.01)>141.||
                   FMath::Abs(House.Y+Eye.X*.01)>141.)continue;
                Consider(CottageRoofPoint(House,true,0.),false);
            }
        }
        if(Flag(Obj(State,TEXT("town")),TEXT("garageHeat")))Consider(Foot(-109.,60.,4.7),false);
        Consider(Foot(23.,349.,3.55),false);
        for(int I=0;I<3;I++){
            auto& Stack=StreetSteam[I];
            Stack.Active=Nearest[I].Distance<1.e12;
            Stack.Mouth=Nearest[I].Position;
            Stack.Low=Nearest[I].Low;
        }
    }
    const double Clock=Num(State,TEXT("elapsed"));
    const double Wind=(Weather==TEXT("blizzard")?3.5:Weather==TEXT("storm")?2.65:.56)+
        .17*FMath::Sin(Clock*.73)+.25*FMath::Sin(Clock*.29);
    for(auto& Stack:StreetSteam){
        if(!Stack.Active){
            for(auto& Cloud:Stack.Plume)SnowOpacity(Cloud,0.);
            continue;
        }
        const bool Low=Stack.Low;
        const double RadiusSq=(Stack.Mouth-Eye).SizeSquared();
        const double Fade=1.-Ease(FMath::Square(Low?2900.:9000.),FMath::Square(Low?4900.:12300.),RadiusSq);
        for(int K=0;K<4;K++){
            auto& Cloud=Stack.Plume[K];
            if(!IsValid(Cloud.Mesh)){
                FBatch Steam;
                FRandomStream R(Seed^(K*13));
                for(int B=0;B<5;B++){
                    const double Width=.18+.035*B;
                    Steam.Blob(Canvas,{R.FRandRange(-.16f,.16f),R.FRandRange(-.18f,.18f),B*.135},
                        {Width,Width*.95,.36},Ink(0xB2BABE),8,5,.25f,B*.5f);
                }
                Cloud=SkyMesh(Steam,.0f);
            }
            const double T=FMath::Fmod(Clock*(Low?.56:.35)+K*.25+FMath::Abs(Stack.Mouth.X)*.00317,1.);
            const double Density=Fade*Ease(0.,.12,T)*(1.-Ease(.26,1.,T));
            if(!SnowOpacity(Cloud,(Low?.115:.17)*Density))continue;
            const double Height=(Low?103.:327.)*T,Scale=(Low?.39:.43)+(Low?1.12:2.41)*T;
            const double Drift=Height*Wind*FMath::Sqrt(T);
            const double Flutter=Height*.09*FMath::Sin(Clock*.86+K);
            Cloud.Mesh->SetWorldLocation(Stack.Mouth+FVector(-.13*Drift+Flutter,Drift,Height));
            Cloud.Mesh->SetWorldScale3D(FVector(Scale,Scale*(1.+Wind*.26),Scale));
            const FLinearColor Day=Low?Ink(0xC0D3E5):Ink(0x999CA8);
            Cloud.Tint->SetVectorParameterValue(TEXT("Color"),Day*float(.72+.28*WeatherLight));
        }
    }
}
