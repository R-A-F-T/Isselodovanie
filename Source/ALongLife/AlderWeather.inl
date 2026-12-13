void FAlderScenery::Climate(const FString& SeasonNow,const FString& Front,double Hour,float DeltaSeconds){
    Winter=SeasonNow==TEXT("winter");bool Wet=Front==TEXT("storm")||Front==TEXT("rain")||Front==TEXT("snow"),Mist=Front==TEXT("fog");
    bool Changed=SeasonNow!=Season||Front!=Weather;
    // The summer preset is a long, warm Ural evening. At 18:45 the sun
    // should still be above the horizon. Keep nighttime blue and legible.
    const double HalfDay=Winter?4.7:8.;
    const double Solar=FMath::Cos(FMath::Clamp((Hour-12.)/HalfDay,-2.,2.)*PI*.5);
    const double Day=Ease(-.13,.14,Solar);
    const bool FirstLight=SkyClock<0.f;
    const float TargetLight=Front==TEXT("storm")?.37f:Wet?.55f:Mist?.70f:1.f;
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
        const FLinearColor Dusk=Ink(0xFFC288), Noon=Ink(Winter?0xEBF4FB:0xFFF2D4), Moon=Ink(0xA8C7F5);
        FLinearColor SunColor=FMath::Lerp(Moon,FMath::Lerp(Dusk,Noon,float(Ease(.16,.76,Solar))),float(Day));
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
        auto& L=Palette[M];if(!IsValid(L.M))continue;
        FLinearColor Shift=FLinearColor::White;
        if(M==Alder)Shift=SeasonNow==TEXT("autumn")?FLinearColor(1.47,.66,.28):SeasonNow==TEXT("summer")?FLinearColor(.71,1.,.72):FLinearColor(1.04,1.08,.88);
        if(M==Soil&&SeasonNow==TEXT("autumn"))Shift=FLinearColor(1.12,.85,.66);
        float Frost=Winter&&(M==Soil||M==Trail||M==Rock||M==Seam||M==Needles||M==Pine||M==Board||M==Concrete||M==Oxide||M==Zinc||M==Wood)?(M==Pine||M==Needles?.51f:.87f):0.f;
        if(L.Generated){L.M->SetVectorParameterValue(TEXT("Color"),Shift);L.M->SetScalarParameterValue(TEXT("Snow"),Frost);L.M->SetScalarParameterValue(TEXT("RoughScale"),Wet?(M==Trail||M==Concrete?.32f:.61f):1.f);}
        else{FLinearColor C=Base(M)*Shift;L.M->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(C,Ink(0xDCE4E7),Frost*.85f));}
    }
    if(Lake)Lake->SetHiddenInGame(Winter);
    if(IceCap)IceCap->SetHiddenInGame(!Winter);
    for(auto* Tree:BirchGroves)if(IsValid(Tree)&&Tree->GetNumSections()>Alder)Tree->SetMeshSectionVisible(Alder,!Winter);
    Season=SeasonNow;Weather=Front;
}
void FAlderScenery::WeatherFX(const JPtr& State,float Dt){
    if(!Owner||!Owner->GetWorld())return;
    const JPtr Person=Obj(State,TEXT("player"));if(!Person)return;
    const double X=Num(Person,TEXT("x")),Z=Num(Person,TEXT("z"));
    FVector Eye=Unreal(Foot(X,Z,1.5))*100.;
    if(auto* PC=Owner->GetWorld()->GetFirstPlayerController())
        if(const auto* View=PC->GetViewTarget())Eye=View->GetActorLocation();
    if(Eye.ContainsNaN())return;
    SkyMotion(State,Eye,Dt);
    const bool Snow=Weather==TEXT("snow");
    const bool Active=Snow||Weather==TEXT("rain")||Weather==TEXT("storm");
    const bool Roof=(X>99.9&&X<110.3&&Z> -101.1&&Z< -96.3)||(X>91.&&X<97.&&Z> -108.&&Z< -103.)
        ||(FMath::Abs(X-54.)<4.4&&FMath::Abs(Z+84.)<3.6)||(FMath::Abs(X-12.)<5.55&&FMath::Abs(Z-345.)<16.);
    const bool Cabin=!Str(Obj(State,TEXT("drive")),TEXT("id")).IsEmpty()&&!Flag(State,TEXT("thirdPerson"));
    for(int K=0;K<2;++K)for(int I=0;I<8;++I){
        auto* Mesh=Showers[K][I];if(!IsValid(Mesh))continue;
        const bool Show=Active&&K==int(Snow);
        if(Show!=Mesh->IsVisible())Mesh->SetVisibility(Show);
        if(!Show)continue;
        // Move each arc outside its shelter. Avoid dropping through roofs.
        const double A=I*PI*.25,R=Roof?830.:Cabin?205.:0.;
        const double H=320.-FMath::Fmod(SkyAge*(Snow?89.:1030.)+I*183.,640.);
        Mesh->SetWorldLocation(Eye+FVector(-R*FMath::Sin(A),R*FMath::Cos(A),H));
    }
}
void FAlderScenery::Update(const JPtr& State,float Dt){
    if(!State)return;
    Climate(Str(State,TEXT("season")),Str(State,TEXT("weather")),Num(State,TEXT("hour"),8.0),Dt);
    Wildlife(State,Dt);UpdateBoat(State,Dt);WeatherFX(State,Dt);
    UpdateVehicles(State,Dt);UpdateYard(State,Dt);UpdateItems(State);
    UpdateBody(State,Dt);UpdateFriends(State,Dt);UpdatePastimes(State,Dt);UpdateEstate(State,Dt);UpdateClub(State,Dt);UpdateTract(State);
    if(MillWheel){WheelAngle=FMath::Fmod(WheelAngle+Dt*22,360.f);MillWheel->SetRelativeRotation(FRotator(WheelAngle,0,0));}
}
