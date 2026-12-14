void FAlderScenery::Climate(const FString& SeasonNow,const FString& Front,double Hour,float DeltaSeconds){
    Winter=SeasonNow==TEXT("winter");
    const bool Blizzard=Front==TEXT("blizzard"),Overcast=Front==TEXT("overcast");
    const bool Wet=Blizzard||Front==TEXT("storm")||Front==TEXT("rain")||Front==TEXT("snow"),Mist=Front==TEXT("fog");
    bool Changed=SeasonNow!=Season||Front!=Weather;
    // The summer preset is a long, warm Ural evening. At 18:45 the sun
    // should still be above the horizon. Keep nighttime blue and legible.
    const double HalfDay=Winter?5.85:8.;
    const double Solar=FMath::Cos(FMath::Clamp((Hour-12.)/HalfDay,-2.,2.)*PI*.5);
    const double Day=Ease(-.13,.14,Solar);
    const bool FirstLight=SkyClock<0.f;
    const float TargetLight=Blizzard?.41f:Overcast?.67f:Front==TEXT("storm")?.37f:Wet?.55f:Mist?.70f:1.f;
    const float Dawn=float(1.-Ease(.3,1.9,FMath::Abs(Hour-(Winter?6.15:4.))));
    const float SquallFog=float((.074+.042*(.5+.5*FMath::Sin(SkyAge*.47)))*(.74+.26*ExposureToWind));
    const float TargetFog=(Blizzard?SquallFog:Overcast?.03f:Mist?.075f:Wet?.040f:.014f+.024f*Dawn)*(Winter?1.12f:1.f);
    // Ground cover follows traction immediately, then settles over several seconds.
    FrostDepth=Winter?FMath::Clamp(FrostDepth+DeltaSeconds*.18,.86,1.):0.;
    const float OldLight=WeatherLight,OldFog=FogDensity;
    WeatherLight=FirstLight?TargetLight:FMath::FInterpTo(WeatherLight,TargetLight,DeltaSeconds,.65f);
    FogDensity=FirstLight?TargetFog:FMath::FInterpTo(FogDensity,TargetFog,DeltaSeconds,.55f);
    if(FirstLight||Changed||FMath::Abs(Hour-SkyClock)>.014||!FMath::IsNearlyEqual(OldLight,WeatherLight,.001f)||!FMath::IsNearlyEqual(OldFog,FogDensity,.00015f)){
        const float Pitch=Solar>=0?float(-FMath::Max(2.,Solar*(Winter?31:54))):-float(7+FMath::Abs(Solar)*25.);
        const float Yaw=float(90.+(Hour-6.)*15.+(Solar<0?180.:0.));
        Owner->Sun->SetWorldRotation(FRotator(Pitch,Yaw,0.f));
        const bool Indie=Owner->bIndieLook;
        const auto Light=AlderLook::Compute(Indie,Owner->bSkyProbe,float(Solar),float(Day),WeatherLight);
        Owner->Sun->SetIntensity(Light.Lux);
        Owner->Sun->SetDiffuseScale(Light.Diffuse);
        Owner->Sun->SetSpecularScale(Light.Specular);
        Owner->Grade->Settings.AutoExposureBias=Light.Bias;
        const FLinearColor Dusk=Ink(Indie?0xFFAB78:0xFFC288), Noon=Ink(Winter?0xEBF4FB:0xFFF2D4), Moon=Ink(0xA8C7F5);
        const float High=float(Ease(.16,.76,Solar));
        const FLinearColor SunColor=FMath::Lerp(Moon,FMath::Lerp(Dusk,Noon,High),float(Day));
        Owner->Sun->SetLightColor(SunColor,false);
        const FLinearColor SkyTint=FMath::Lerp(Ink(0x86A5D5),FMath::Lerp(Ink(Winter?0xB0C7ED:0xE0E2FA),Ink(0xF9FBFF),High),float(Day));
        Owner->Sky->SetLightColor(Indie?SkyTint:FLinearColor::White);
        Owner->Sky->SetIntensity(Light.Fill);
        Owner->Fog->SetFogDensity(FogDensity);
        const FLinearColor DayFog=FMath::Lerp(Ink(0xA0AAAB),Ink(Indie?0xB1C2CE:0xB8C6C5),WeatherLight);
        Owner->Fog->SetFogInscatteringColor(FMath::Lerp(Ink(0x29354A),DayFog,float(Day)));
        if(Lamp)Lamp->SetIntensity(FMath::Lerp(30.f,1.f,float(Day)));
        SkyClock=Hour;
    }
    if(!Changed&&FMath::Abs(FrostDepth-DrawnDepth)<.025&&
        ((FrostDepth>0.&&FrostDepth<1.)||FrostDepth==DrawnDepth))return;
    DrawnDepth=FrostDepth;
    for(int M=0;M<SurfaceCount;M++){
        auto& L=Palette[M];if(!IsValid(L.M))continue;
        FLinearColor Shift=FLinearColor::White;
        if(M==Alder)Shift=SeasonNow==TEXT("autumn")?FLinearColor(1.47,.66,.28):SeasonNow==TEXT("summer")?FLinearColor(.71,1.,.72):FLinearColor(1.04,1.08,.88);
        if(M==Soil&&SeasonNow==TEXT("autumn"))Shift=FLinearColor(1.12,.85,.66);
        const float Cover=M==Asphalt?.66f:M==Trail?.84f:M==Soil?1.f:
            M==Pine||M==Needles?.94f:M==Reeds?.86f:M==Birch||M==Bark?.82f:
            M==Rock||M==Seam||M==Board||M==Concrete||M==Oxide||M==Zinc||M==Wood?.99f:0.f;
        const float Frost=float(FrostDepth)*Cover;
        if(L.Generated&&(M==Alder||M==Needles)){
            L.M->SetScalarParameterValue(TEXT("Wind"),Blizzard?5.2f:Front==TEXT("storm")?4.7f:Wet?2.15f:1.04f);
            L.M->SetScalarParameterValue(TEXT("WindSpeed"),Blizzard?.64f:Front==TEXT("storm")?.51f:.23f);
        }
        if(L.Generated){L.M->SetVectorParameterValue(TEXT("Color"),Shift);L.M->SetScalarParameterValue(TEXT("Snow"),Frost);L.M->SetScalarParameterValue(TEXT("RoughScale"),Wet&&!Winter?(M==Asphalt||M==Trail||M==Concrete?.32f:.61f):1.f);}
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
    const bool Whiteout=Weather==TEXT("blizzard");
    const bool Snow=Whiteout||Weather==TEXT("snow");
    const bool Active=Snow||Weather==TEXT("rain")||Weather==TEXT("storm");
    const bool Roof=UnderRoof(Person,X,Z);
    const bool Cabin=!Str(Obj(State,TEXT("drive")),TEXT("id")).IsEmpty()&&!Flag(State,TEXT("thirdPerson"));
    SnowDepthFX(State,Eye,Dt,Roof,Cabin);
    UpdateWeatherMarks(State,Dt,Eye,Roof||Cabin);
    ColdAir(State,Eye,Roof||Cabin);
    for(int K=0;K<3;++K)for(int I=0;I<8;++I){
        auto* Mesh=Showers[K][I];if(!IsValid(Mesh))continue;
        const bool Show=Active&&(K==int(Snow)||(Whiteout&&K==2));
        if(Show!=Mesh->IsVisible())Mesh->SetVisibility(Show);
        if(!Show)continue;
        // Move each arc outside its shelter. Avoid dropping through roofs.
        const double A=I*PI*.25,R=Roof?830.:Cabin?221.:0.;
        const double Fall=K==2?134.+(I%3)*24.:Snow?56.+(I%5)*17.:1030.;
        const double H=320.-FMath::Fmod(SkyAge*Fall+I*183.+K*87.,640.);
        const double Wind=Snow?ExposureToWind:1.;
        const double Gust=FMath::Sin((Snow?.72+I*.074:.92)*SkyAge+I*.44)*(Whiteout?116.:Snow?63.:23.)*Wind;
        const double Sweep=-H*(Whiteout?1.21:Weather==TEXT("storm")?.28:Snow?.18:.11)*Wind;
        // Hide the jump when a whole sector wraps back above the eye.
        if(Snow&&IsValid(ShowerTints[K][I])){
            const double Alpha=1.-Ease(246.,320.,FMath::Abs(H));
            ShowerTints[K][I]->SetScalarParameterValue(TEXT("Opacity"),float(Alpha*(.52+.37*Wind)));
        }
        // Keep the precipitation outside the cabin even at peak crosswind.
        const double Shield=Cabin||Roof?R+FMath::Abs(Gust+Sweep)+.4*FMath::Abs(Gust):R;
        Mesh->SetWorldLocation(Eye+FVector(-Shield*FMath::Sin(A)+Gust*.38,Shield*FMath::Cos(A)+Gust+Sweep,H));
    }
}
void FAlderScenery::Update(const JPtr& State,float Dt){
    if(!State)return;
    Climate(Str(State,TEXT("season")),Str(State,TEXT("weather")),Num(State,TEXT("hour"),8.0),Dt);
    Wildlife(State,Dt);UpdateBoat(State,Dt);WeatherFX(State,Dt);
    UpdateVehicles(State,Dt);UpdateYard(State,Dt);UpdateItems(State);
    UpdateBody(State,Dt);UpdateFriends(State,Dt);UpdatePastimes(State,Dt);UpdateEstate(State,Dt);UpdateClub(State,Dt);UpdateTract(State);UpdateTown(State);UpdateLeisure(State,Dt);
    UpdateSnowGames(State);UpdateSculptures(State);
    if(MillWheel){WheelAngle=FMath::Fmod(WheelAngle+Dt*22,360.f);MillWheel->SetRelativeRotation(FRotator(WheelAngle,0,0));}
}
