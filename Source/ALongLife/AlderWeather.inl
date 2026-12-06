void FAlderScenery::Climate(const FString& SeasonNow,const FString& Front,double Hour,float DeltaSeconds){
    Winter=SeasonNow==TEXT("winter");bool Wet=Front==TEXT("rain")||Front==TEXT("snow"),Mist=Front==TEXT("fog");
    bool Changed=SeasonNow!=Season||Front!=Weather;
    double Solar=FMath::Sin((Hour-6.)*PI/12.),Day=Ease(-.13,.14,Solar);
    const bool FirstLight=SkyClock<0.f;
    const float TargetLight=Wet?.55f:Mist?.70f:1.f;
    const float TargetFog=(Mist?.075f:Wet?.040f:.014f)*(Winter?1.12f:1.f);
    const float OldLight=WeatherLight,OldFog=FogDensity;
    WeatherLight=FirstLight?TargetLight:FMath::FInterpTo(WeatherLight,TargetLight,DeltaSeconds,.65f);
    FogDensity=FirstLight?TargetFog:FMath::FInterpTo(FogDensity,TargetFog,DeltaSeconds,.55f);
    if(FirstLight||Changed||FMath::Abs(Hour-SkyClock)>.014||!FMath::IsNearlyEqual(OldLight,WeatherLight,.001f)||!FMath::IsNearlyEqual(OldFog,FogDensity,.00015f)){
        const float Pitch=Solar>=0?float(-FMath::Max(2.,Solar*(Winter?31:54))):-float(7+FMath::Abs(Solar)*25.);
        const float Yaw=float(90.+(Hour-6.)*15.+(Solar<0?180.:0.));
        Owner->Sun->SetWorldRotation(FRotator(Pitch,Yaw,0.f));
        // Keep scene illumination on the same scale as the EV0 reference camera.
        // At 8am, 7.5 lux gives an 18%-grey level surface about .19 cd/m².
        const float DayLux=4.f+7.f*float(FMath::Max(0.,Solar));
        Owner->Sun->SetIntensity(FMath::Lerp(.48f,DayLux,float(Day))*WeatherLight);
        Owner->Grade->Settings.AutoExposureBias=FMath::Lerp(.75f,-.05f,float(Day))+.22f*(1.f-WeatherLight);
        const FLinearColor Dusk=Ink(0xFFD19E), Noon=Ink(Winter?0xEBF4FB:0xFFF2D4), Moon=Ink(0xA8C7F5);
        FLinearColor SunColor=FMath::Lerp(Moon,FMath::Lerp(Dusk,Noon,float(Ease(.08,.57,Solar))),float(Day));
        Owner->Sun->SetLightColor(SunColor,false);
        Owner->Sky->SetIntensity(FMath::Lerp(.76f,1.12f,float(Day)));
        Owner->Fog->SetFogDensity(FogDensity);
        const FLinearColor DayFog=FMath::Lerp(Ink(0xA0AAAB),Ink(0xB8C6C5),WeatherLight);
        Owner->Fog->SetFogInscatteringColor(FMath::Lerp(Ink(0x29354A),DayFog,float(Day)));
        if(Lamp)Lamp->SetIntensity(FMath::Lerp(30.f,1.f,float(Day)));
        SkyClock=Hour;
    }
    if(!Changed)return;
    for(int M=0;M<SurfaceCount;M++){
        auto& L=Palette[M];if(!L.M)continue;
        FLinearColor Shift=FLinearColor::White;
        if(M==Alder)Shift=SeasonNow==TEXT("autumn")?FLinearColor(1.47,.66,.28):SeasonNow==TEXT("summer")?FLinearColor(.71,1.,.72):FLinearColor(1.04,1.08,.88);
        if(M==Soil&&SeasonNow==TEXT("autumn"))Shift=FLinearColor(1.12,.85,.66);
        float Frost=Winter&&(M==Soil||M==Trail||M==Rock||M==Seam||M==Needles||M==Pine||M==Board||M==Concrete||M==Oxide||M==Zinc||M==Wood)?(M==Pine||M==Needles?.51f:.87f):0.f;
        if(L.Generated){L.M->SetVectorParameterValue(TEXT("Color"),Shift);L.M->SetScalarParameterValue(TEXT("Snow"),Frost);L.M->SetScalarParameterValue(TEXT("RoughScale"),Wet?.69f:1.f);}
        else{FLinearColor C=Base(M)*Shift;L.M->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(C,Ink(0xDCE4E7),Frost*.85f));}
    }
    if(Lake)Lake->SetHiddenInGame(Winter);
    if(IceCap)IceCap->SetHiddenInGame(!Winter);
    for(auto* Tree:BirchGroves)Tree->SetMeshSectionVisible(Alder,!Winter);
    Season=SeasonNow;Weather=Front;
}
void FAlderScenery::WeatherFX(const JPtr& State,float Dt){
    if(!Rain)return;WeatherTime+=Dt;const bool Snow=Weather==TEXT("snow");
    const bool Active=Snow||Weather==TEXT("rain");Rain->SetHiddenInGame(!Active);if(!Active)return;
    const JPtr Player=Obj(State,TEXT("player"));if(!Player)return;
    FVector Centre=Unreal(Foot(Num(Player,TEXT("x")),Num(Player,TEXT("z")),1.5))*100.;
    if(auto* PC=Owner->GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Centre=PC->PlayerCameraManager->GetCameraLocation();
    const int Count=Rain->GetInstanceCount();const double Spread=820.;
    for(int I=0;I<Count;I++){
        double W=double(I)*.61803398875,Phase=FMath::Frac(W)*13.+I*.37;
        double X=FMath::Fmod(I*73.9+WeatherTime*(Snow?12.:68.),Spread*2.)-Spread;
        double Y=FMath::Fmod(I*119.17+(Snow?9.:33.)*WeatherTime,Spread*2.)-Spread;
        if(Snow){X+=FMath::Sin(WeatherTime*1.7+Phase)*22.;Y+=FMath::Cos(WeatherTime*1.24+Phase)*13.;}
        double Z=540.-FMath::Fmod(Phase*61.+WeatherTime*(Snow?71.:980.),760.);
        FTransform T(Snow?FQuat::Identity:FRotator(-8.,0.,5.).Quaternion(),Centre+FVector(X,Y,Z),Snow?FVector(.019,.019,.019):FVector(.009,.009,.17));
        Rain->UpdateInstanceTransform(I,T,false,I==Count-1,true);
    }
}
void FAlderScenery::Update(const JPtr& State,float Dt){
    if(!State)return;
    Climate(Str(State,TEXT("season")),Str(State,TEXT("weather")),Num(State,TEXT("hour"),8.0),Dt);
    Wildlife(State,Dt);WeatherFX(State,Dt);
    UpdateVehicles(State,Dt);UpdateItems(State);
    if(Wheel&&Flag(Obj(State,TEXT("mill")),TEXT("fixed"))){WheelAngle=FMath::Fmod(WheelAngle+Dt*22,360.f);Wheel->SetRelativeRotation(FRotator(WheelAngle,0,0));}
    if(Gate){float Angle=Str(State,TEXT("gate"))==TEXT("open")?85.f:0.f;
        Gate->SetRelativeRotation(FMath::RInterpTo(Gate->GetRelativeRotation(),FRotator(0,Angle,0),Dt,3.f));}
    const auto HomeState=Obj(State,TEXT("home"));House(Str(HomeState,TEXT("siteId")),Flag(HomeState,TEXT("cellar")));
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const JPtr Car=V->AsObject();if(!Car)continue;USceneComponent** Mesh=Vehicles.Find(Str(Car,TEXT("id")));if(!Mesh||!*Mesh)continue;
        const double X=Num(Car,TEXT("x")),Y=Num(Car,TEXT("z")),Heading=Num(Car,TEXT("heading"));
        (*Mesh)->SetRelativeLocation(Unreal(Foot(X,Y))*100.);(*Mesh)->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(Heading),0));
        const float Health=FMath::Clamp(float(Num(Car,TEXT("health"),100.)/100.),0.f,1.f);(*Mesh)->SetRelativeScale3D(FVector(1,1,.92f+.08f*Health));
        if(auto** Steering=SteeringWheels.Find(Str(Car,TEXT("id")))){
            const double Angle=FMath::DegreesToRadians(-270.*FMath::Clamp(Num(Car,TEXT("steer")),-1.,1.));
            (*Steering)->SetRelativeRotation(FRotator(-20.10499,0,0).Quaternion()*FQuat(FVector::ForwardVector,Angle));
        }
    }
    if((Iter++%6)==0){
        TSet<int32> Taken;for(const auto& N:Array(State,TEXT("notes")))Taken.Add(int32(N->AsNumber()));
        for(const auto& It:Notes)It.Value->SetHiddenInGame(Taken.Contains(It.Key));
        const JPtr Spent=Obj(State,TEXT("depleted"));double Day=Num(State,TEXT("day"),1.);
        for(const auto& It:Resources){bool Empty=Num(Spent,*It.Key) > Day;
            if(It.Key==TEXT("secret"))Empty=Empty||!Flag(State,TEXT("secret"))||Flag(State,TEXT("secretTaken"));
            It.Value->SetHiddenInGame(Empty);}
    }
}
