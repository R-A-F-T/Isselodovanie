{
    auto& Layer=Extra.Glasswork;
    const bool Cold=Winter&&IceState&&!Flag(Car,TEXT("flipped"));
    const double Pack=Cold?Num(IceState,TEXT("roof")):0.;
    const double HoodSnow=Cold?Num(IceState,TEXT("hood")):0.;
    auto Deposit=[&](UProceduralMeshComponent* Cap,double Amount,double Height){
        if(!Cap)return;
        Cap->SetVisibility(Amount>.035);
        if(Amount<=.035)return;
        Cap->SetRelativeLocation(FVector(0,0,Height));
        Cap->SetRelativeScale3D(FVector(1.,1.,.34+.85*Amount));
    };
    Deposit(Layer.Roof,Pack,D.Roof-1.);
    Deposit(Layer.Bonnet,HoodSnow,2.1);
    const double EdgeIce=Cold?Num(IceState,TEXT("side")):0.;
    const bool NearGlass=Cold&&DistSq<55.*55.;
    if(NearGlass){
        // Vapour is unlit. Match the snow colour to the surrounding light.
        const double HourAngle=FMath::Clamp((Num(State,TEXT("hour"),12.)-12.)/9.4,-1.,1.)*PI;
        const double Daylight=Ease(-.13,.14,FMath::Cos(HourAngle));
        if(FMath::Abs(Layer.DayTint-Daylight)>.018){
            const float Sunlight=float(Daylight*.74);
            const FLinearColor Hue(.095f+Sunlight,.14f+Sunlight,.20f+Sunlight);
            if(Layer.Flakes)Layer.Flakes->SetVectorParameterValue(TEXT("Color"),Hue);
            if(Layer.Frost)Layer.Frost->SetVectorParameterValue(TEXT("Color"),Hue);
            Layer.DayTint=Daylight;
        }
    }
    const double WindowDrop=Num(Car,TEXT("windowOpen"));
    if(Layer.Frost){
        for(auto* Sidelight:Layer.Side)if(Sidelight)Sidelight->SetVisibility(NearGlass&&EdgeIce>.012&&WindowDrop<.90);
        if(NearGlass)Layer.Frost->SetScalarParameterValue(TEXT("Opacity"),float(EdgeIce*(1.-WindowDrop)));
    }
    if(Layer.Film){
        const AlderWiper::Coating Frost{Num(IceState,TEXT("screen")),Num(IceState,TEXT("ice")),
            Num(IceState,TEXT("clear")),Num(IceState,TEXT("reach")),Num(IceState,TEXT("splat")),Num(IceState,TEXT("pass")),Num(IceState,TEXT("low"))};
        const bool Visible=NearGlass&&(Frost.Snow>.009||Frost.Ice>.016||Frost.Splat>.009);
        Layer.Film->SetVisibility(Visible);
        if(!Visible)Layer.NextPaint=-1.;
        else if(Clock>=Layer.NextPaint||Clock+.5<Layer.NextPaint){
            const double XLimit=D.HalfWidth*.67;
            const double CentreX=FMath::Clamp(200.*Num(IceState,TEXT("hitX"),.5)-100.,-XLimit,XLimit);
            const double CentreZ=FMath::Clamp(200.*Num(IceState,TEXT("hitY"),.66),D.WindHeight+9.,Layer.TopGlass-8.);
            const double Readings[]={Frost.Snow,Frost.Ice,Frost.Cleared,Frost.MaxArc,Frost.Splat,
                Frost.SplatArc,Frost.SplatMin,CentreX,CentreZ};
            bool Dirty=Layer.NextPaint<0.;
            for(int32 I=0;I<9;++I)if(FMath::Abs(Layer.Cached[I]-Readings[I])>.012)Dirty=true;
            if(Dirty){
                for(int32 I=0;I<9;++I)Layer.Cached[I]=Readings[I];
                auto& S=Layer.Pane;
                for(int32 I=0;I<Layer.Field.Num();++I){
                    const FVector& G=Layer.Field[I];
                    const auto& Vertex=S.P[I*2];
                    const double Amount=AlderWiper::Alpha({G.X,G.Y,G.Z,Layer.Noise[I]},Frost,
                        Vertex.Y-CentreX,Vertex.Z-CentreZ);
                    S.C[I*2].A=S.C[I*2+1].A=uint8(255.*Amount);
                }
                // Topology and collision stay fixed. Only send a new colour
                // stream when a blade, the heater or precipitation changes it.
                Layer.Film->UpdateMeshSection(0,S.P,S.N,S.UV,S.C,S.T);
            }
            Layer.NextPaint=Clock+(bActive?.029:.35);
        }
    }
}
