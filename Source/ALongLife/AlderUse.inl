// Short press uses an item or nearby prop, long press always exposes the list.
void AAlderController::BeginUse(){
    if(Panel!=TEXT("Play"))return;
    PressedAt=FPlatformTime::Seconds();
}
void AAlderController::EndUse(){
    if(Panel!=TEXT("Play")||PressedAt<0.)return;
    const bool Long=FPlatformTime::Seconds()-PressedAt>.34;
    PressedAt=-1.;
    if(Long)ActionsKey();else InteractKey();
}
bool AAlderController::InActivity()const{
    const auto P=Child(State,TEXT("player"));
    return Child(P,TEXT("party")).IsValid()||!String(P,TEXT("tube")).IsEmpty()||!String(P,TEXT("flat")).IsEmpty()||Number(P,TEXT("bus"))>0.||Bool(P,TEXT("onLake"))||!String(P,TEXT("leisure")).IsEmpty()||!String(P,TEXT("perch")).IsEmpty()||Bool(P,TEXT("riding"))||!String(P,TEXT("boat")).IsEmpty()||Bool(P,TEXT("upstairs"))||Bool(P,TEXT("swimming"))||Child(P,TEXT("transit")).IsValid()
        ||!String(P,TEXT("relax")).IsEmpty()||Bool(Child(State,TEXT("fishing")),TEXT("active"));
}
bool AAlderController::IsOptical()const{
    const FString Id=String(State,TEXT("held"));
    return Id==TEXT("camera")||Id==TEXT("field_bow")||Id==TEXT("field_tool")||Id==TEXT("field_zoom");
}
FString AAlderController::HandHint()const{
    const auto Activity=String(Nearest,TEXT("id"));
    if(!String(Child(State,TEXT("player")),TEXT("leisure")).IsEmpty()||Activity==TEXT("le-dribble")
        ||Activity==TEXT("night-playing")||Activity==TEXT("winter-rink")||Activity==TEXT("winter-tube")||Activity==TEXT("le-foot")||Activity==TEXT("le-race")||Activity==TEXT("le-basket")||Activity==TEXT("perch"))return {};
    if(!State||AtTable()||Bool(Child(State,TEXT("club")),TEXT("active"))
        ||Bool(Child(State,TEXT("fishing")),TEXT("active")))return {};
    const FString Id=String(State,TEXT("held"));
    const auto Smoke=Child(State,TEXT("smoke")),Hand=Child(State,TEXT("hand"));
    if(Id.IsEmpty()&&Bool(Smoke,TEXT("lit")))return TEXT("Затянуться");
    if(Id.IsEmpty()||IsOptical())return {};
    const auto Info=Child(Child(Definitions,TEXT("items")),*Id);
    if(Id==TEXT("cigarette")||Id==TEXT("cigarettes")||Id==TEXT("lighter"))
        return Bool(Smoke,TEXT("lit"))?TEXT("Затянуться"):TEXT("Закурить");
    if(Id==TEXT("beer_crate"))return Number(Hand,TEXT("left"))>0?TEXT("Достать бутылку"):FString();
    if((Number(Info,TEXT("alcohol"))>0||Id==TEXT("tarkhun"))&&Number(Hand,TEXT("left"))>0)
        return Bool(Hand,TEXT("open"))?TEXT("Отпить"):TEXT("Открыть бутылку");
    if(Id==TEXT("tarkhun"))return {};
    if(Id==TEXT("lamp"))return TEXT("Переключить фонарь");
    if(Id==TEXT("water"))return TEXT("Выпить воду");
    return String(Info,TEXT("verb"));
}
void AAlderController::InspectKey(){
    if(Panel==TEXT("Inspect")){Back();return;}
    if(Panel!=TEXT("Play")||AtTable()||InActivity())return;
    if(IsOptical()){bOptic=true;++Revision;return;}
    if(!String(State,TEXT("held")).IsEmpty())OpenPanel(TEXT("Inspect"));
    else Tell(TEXT("Возьмите вещь в руку для осмотра."),1.6f);
}
void AAlderController::StopInspect(){if(bOptic){bOptic=false;++Revision;}}
void AAlderController::PhoneKey(){TogglePanel(TEXT("Phone"));}
void AAlderController::SlotFive(){UseSlot(TEXT("5"));}
void AAlderController::CentreLook()
{
    if(Panel!=TEXT("Play")||String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty())return;
    VehicleLookYaw=0.;SlipLook=0.f;Pitch=bThirdPersonVehicle?-12.:-8.;
}
void AAlderController::ApplyFilm()
{
    if(!ExpeditionCamera)return;
    auto& Post=ExpeditionCamera->GetCameraComponent()->PostProcessSettings;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=.095f*VignetteLevel;
    Post.bOverride_FilmGrainIntensity=true;
    Post.FilmGrainIntensity=bFilm&&bIndieLook?.102f:0.f;
}
void AAlderController::CycleStationLevel(){CyclePreference(TEXT("Radio"));}
void AAlderController::CyclePreference(FName Option)
{
    auto Step=[](int32 Level){return Level>=25?Level-25:100;};
    if(Option==TEXT("Vignette"))VignetteLevel=(VignetteLevel+1)%5;
    else if(Option==TEXT("Film"))bFilm=!bFilm;
    else if(Option==TEXT("DVR")){bRecorder=!bRecorder;Dashcam.Reset();}
    else if(Option==TEXT("Motor"))MotorLevel=Step(MotorLevel);
    else if(Option==TEXT("Ambience"))AmbienceLevel=Step(AmbienceLevel);
    else if(Option==TEXT("Radio"))StationLevel=Step(StationLevel);
    else if(Option==TEXT("Seat"))SeatOffset=SeatOffset>=8?-8:SeatOffset+4;
    else if(Option==TEXT("Hints"))bCabinHints=!bCabinHints;
    else if(Option==TEXT("Fov"))CabinFov=CabinFov>=114?74:CabinFov+5;
    if(GConfig){
        const TCHAR* Section=TEXT("Ural.Driver");
        GConfig->SetBool(Section,TEXT("DVR"),bRecorder,GGameUserSettingsIni);
        GConfig->SetBool(Section,TEXT("Film"),bFilm,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Vignette"),VignetteLevel,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Motor"),MotorLevel,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Ambience"),AmbienceLevel,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Radio"),StationLevel,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Fov"),CabinFov,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Seat"),SeatOffset,GGameUserSettingsIni);
        GConfig->SetBool(Section,TEXT("Hints"),bCabinHints,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    ApplyFilm();++Revision;
}
void AAlderController::PhotoKey(){
    if(Panel!=TEXT("Play")||!bPlayingSession||FScreenshotRequest::IsScreenshotRequested())return;
    const double Now=FPlatformTime::Seconds();
    if(Now<NextPhoto)return;
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("Photos");
    if(!IFileManager::Get().MakeDirectory(*Dir,true)){Tell(TEXT("Не удалось создать альбом."));return;}
    const FString Name=FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H-%M-%S"))+
        TEXT("_")+FGuid::NewGuid().ToString().Left(5)+FString::Printf(TEXT("_x%d_z%d.png"),int32(FMath::RoundToInt(Number(Child(State,TEXT("player")),TEXT("x")))),int32(FMath::RoundToInt(Number(Child(State,TEXT("player")),TEXT("z")))));
    FScreenshotRequest::RequestScreenshot(Dir/Name,Bool(State,TEXT("vhs")),false,false);
    Tell(TEXT("Фото · Saved/Photos/")+Name,3.f);NextPhoto=Now+.5;
}
void AAlderController::SelfieKey(){
    if(Panel!=TEXT("Play")||AtTable()||InActivity()||!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty())return;
    bSelfie=!bSelfie;
    if(bSelfie)Tell(TEXT("N или ЛКМ — сделать фото  ·  Y — выйти из селфи"),3.f);
}

void AAlderController::StartGroupPhoto(){
    if(InActivity()||AtTable()||!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()){
        Tell(TEXT("Для общего фото встаньте на землю."));return;
    }
    OpenPanel(TEXT("Play"));bSelfie=true;LastCount=0;GroupAt=FPlatformTime::Seconds()+5.;
    if(InRoom())Perform(TEXT("phone"),TEXT("photo"));
}
