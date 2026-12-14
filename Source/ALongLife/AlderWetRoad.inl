// A small, reusable light pool paints wet surfaces underneath actual brakes.
// No extra shadow maps, captures or light components on parked vehicles.
UPointLightComponent* WetStops[4]={};
void WetReflections(const JPtr& State){
    int32 UsedStops=0;
    if(State&&(Weather==TEXT("rain")||Weather==TEXT("storm"))){
        const auto Observer=Obj(State,TEXT("player"));
        const double EyeX=Num(Observer,TEXT("x")),EyeZ=Num(Observer,TEXT("z"));
        struct FBrakePair {
            double Range=32.*32.;
            FVector LampAt[2];
        };
        FBrakePair Close[2];
        auto Consider=[&](const JPtr& Car,bool TrafficCar){
            if(!Flag(Car,TEXT("braking"))||
                (Num(Car,TEXT("impactEnd"))<0.&&Num(Car,TEXT("dent"))>.46))return;
            const double X=Num(Car,TEXT("x")),Z=Num(Car,TEXT("z"));
            const double DistSq=FMath::Square(X-EyeX)+FMath::Square(Z-EyeZ);
            if(DistSq>=Close[1].Range)return;
            double Rear=0.,Span=0.;
            if(TrafficCar){
                Rear=.5*Num(Car,TEXT("d"));Span=.36*Num(Car,TEXT("w"));
            }else{
                const auto D=CabinLayout(Str(Car,TEXT("model")));
                Rear=D.HalfLength*.01;Span=D.HalfWidth*.0072;
            }
            const double H=Num(Car,TEXT("heading")),Si=FMath::Sin(H),Co=FMath::Cos(H);
            FBrakePair Pair;
            Pair.Range=DistSq;
            for(int I=0;I<2;++I){
                const double Offset=I==0?-Span:Span;
                const double East=X-(Rear+.16)*Si+Offset*Co,South=Z+(Rear+.16)*Co+Offset*Si;
                Pair.LampAt[I]=FVector(-100.*South,100.*East,Owner->GroundAt(-100.*South,100.*East)+48.);
            }
            if(DistSq<Close[0].Range){Close[1]=Close[0];Close[0]=Pair;}
            else Close[1]=Pair;
        };
        for(const auto& V:Array(State,TEXT("vehicles")))Consider(V->AsObject(),false);
        for(const auto& V:Array(State,TEXT("traffic")))Consider(V->AsObject(),true);
        for(const auto& Pair:Close){
            if(Pair.Range>=32.*32.)continue;
            for(const auto& Point:Pair.LampAt){
                auto*& Glow=WetStops[UsedStops++];
                if(!Glow){
                    Glow=Make<UPointLightComponent>();Glow->SetCastShadows(false);
                    Glow->SetIntensityUnits(ELightUnits::Candelas);
                    Glow->SetLightColor(Ink(0xFF2C14),false);
                    Glow->SetAttenuationRadius(181.f);
                    Glow->SetSourceRadius(8.f);
                }
                Glow->SetWorldLocation(Point);
                Glow->SetIntensity(float(4.6*(1.-Pair.Range/(32.*32.))));
                Glow->SetVisibility(true);
            }
        }
    }
    for(int I=UsedStops;I<4;++I)if(WetStops[I])WetStops[I]->SetVisibility(false);
}
