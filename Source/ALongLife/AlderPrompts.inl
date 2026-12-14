// Activity cards are local preferences. A request resumes against live server
// state only after the player accepts the card. Esc cancels the queued action.
static FString LessonFor(const FString& Key){
    if(Key==TEXT("winter-shoot")||Key==TEXT("winter-pass")||Key==TEXT("winter-reset"))return TEXT("hockey");
    if(Key==TEXT("winter-tie")||Key==TEXT("winter-ride")||Key==TEXT("winter-off"))return TEXT("tube");
    if(Key==TEXT("winter-lap"))return TEXT("drift");
    if(Key==TEXT("winter-blade"))return TEXT("snowplough");
    if(Key==TEXT("pingpong")||Key.StartsWith(TEXT("tennis-")))return TEXT("tennis");
    if(Key.StartsWith(TEXT("cast-")))return TEXT("fish");
    if(Key.StartsWith(TEXT("boat-")))return TEXT("boat");
    if(Key==TEXT("club-pool")||Key==TEXT("pool"))return TEXT("pool");
    if(Key.StartsWith(TEXT("club-"))||Key==TEXT("cards")||Key==TEXT("domino"))return TEXT("club");
    if(Key==TEXT("estate-grill")||Key==TEXT("estate-fish"))return TEXT("grill");
    if(Key==TEXT("estate-enter")||Key==TEXT("estate-dive"))return TEXT("water");
    if(Key==TEXT("steam")||Key==TEXT("bath-sit")||Key==TEXT("douse"))return TEXT("steam");
    if(Key==TEXT("enter-car")||Key==TEXT("seat")||Key==TEXT("passenger"))return TEXT("car");
    if(Key==TEXT("camp"))return TEXT("outdoor");
    if(Key==TEXT("le-kick")||Key==TEXT("le-pass")||Key==TEXT("le-chip"))return TEXT("soccer");
    if(Key==TEXT("le-grab")||Key==TEXT("le-throw")||Key==TEXT("le-drop"))return TEXT("basket");
    if(Key==TEXT("le-bowl")||Key==TEXT("le-roll")||Key==TEXT("le-again"))return TEXT("alley");
    if(Key==TEXT("le-arc")||Key==TEXT("le-rhythm")||Key==TEXT("le-tap"))return TEXT("arcade");
    if(Key==TEXT("le-jet")||Key==TEXT("le-raft")||Key==TEXT("le-climb")||Key==TEXT("le-jump"))return TEXT("beach");
    if(Key==TEXT("le-run")||Key==TEXT("le-cancel"))return TEXT("race");
    if(Key==TEXT("le-meat")||Key==TEXT("le-fish"))return TEXT("grill");
    if(Key==TEXT("le-pit")||Key==TEXT("le-dance"))return TEXT("playground");
    return {};
}
bool AAlderController::OfferLesson(const FString& Topic,const FString& Kind,const FString& A,const FString& B)
{
    if(Topic.IsEmpty()||!bPlayingSession)return false;
#if WITH_DEV_AUTOMATION_TESTS
    if(bVehicleReview||FParse::Param(FCommandLine::Get(),TEXT("AlderPackagedSmoke")))return false;
#endif
    bool Seen=SeenLessons.Contains(Topic);
    if(!Seen&&GConfig)GConfig->GetBool(TEXT("Ural.Lessons1"),*Topic,Seen,GGameUserSettingsIni);
    if(Seen)return false;
    Lesson=Topic;LessonKind=Kind;LessonA=A;LessonB=B;
    OpenPanel(TEXT("Lesson"));return true;
}
void AAlderController::ContinueLesson(){
    if(Panel!=TEXT("Lesson"))return;
    if(GConfig){
        GConfig->SetBool(TEXT("Ural.Lessons1"),*Lesson,true,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    SeenLessons.Add(Lesson);
    const FString Kind=LessonKind,A=LessonA,B=LessonB;
    LessonKind.Reset();OpenPanel(TEXT("Play"));
    if(Kind==TEXT("vehicle"))DirectVehicle(A,B);
    else if(!Kind.IsEmpty()){
        Perform(Kind,A);
        if(Kind==TEXT("interact")&&(A==TEXT("club-domino")||A==TEXT("club-cards")))OpenPanel(TEXT("Actions"));
    }
}
void AAlderController::HelpKey(){
    if(Panel==TEXT("Lesson")){ContinueLesson();return;}
    if(Panel!=TEXT("Play"))return;
    const auto Club=Child(State,TEXT("club"));
    const auto P=Child(State,TEXT("player"));
    LessonKind.Reset();
    const auto Act=String(P,TEXT("leisure"));
    if(!String(P,TEXT("tube")).IsEmpty())Lesson=TEXT("tube");
    else if(Bool(State,TEXT("vhs")))Lesson=TEXT("minidv");
    else if(Act==TEXT("aim"))Lesson=TEXT("alley");
    else if(Act==TEXT("play"))Lesson=TEXT("arcade");
    else if(Bool(P,TEXT("onLake")))Lesson=TEXT("beach");
    else if(String(Nearest,TEXT("id"))==TEXT("le-race"))Lesson=TEXT("race");
    else if(AtTable())Lesson=TEXT("tennis");
    else if(Bool(Child(State,TEXT("fishing")),TEXT("active")))Lesson=TEXT("fish");
    else if(Bool(Club,TEXT("active")))Lesson=LessonFor(String(Club,TEXT("kind")));
    else if(!String(P,TEXT("boat")).IsEmpty())Lesson=TEXT("boat");
    else if(Bool(P,TEXT("swimming")))Lesson=TEXT("water");
    else if(!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()){
        Lesson=TEXT("car");
        for(const auto& Choice:Actions){
            const auto Id=String(AsObject(Choice),TEXT("id"));
            if(Id==TEXT("winter-lap")||Id==TEXT("winter-blade")){Lesson=LessonFor(Id);break;}
        }
    }
    else Lesson=Actions.IsEmpty()?FString():LessonFor(String(AsObject(Actions[0]),TEXT("id")));
    if(Lesson.IsEmpty())OpenPanel(TEXT("Guide"));else OpenPanel(TEXT("Lesson"));
}
void AAlderController::CycleSlot(int32 Direction){
    if(Panel!=TEXT("Play")||AtTable()||bOptic)return;
    const auto Quick=Array(Field(State,TEXT("quick")));
    const FString Held=String(State,TEXT("held"));
    if(Quick.IsEmpty())return;
    int32 Current=Direction>0?-1:0;
    for(int32 I=0;I<Quick.Num();++I)if(!Held.IsEmpty()&&Quick[I]->AsString()==Held)Current=I;
    for(int32 Step=1;Step<=Quick.Num();++Step){
        const int32 Index=(Current+Step*Direction+Quick.Num())%Quick.Num();
        const FString Id=Quick[Index]->AsString();
        if(Id.IsEmpty()||Number(Child(State,TEXT("inventory")),*Id)<1)continue;
        ItemAction(TEXT("slot"),FString::FromInt(Index+1));return;
    }
    Tell(TEXT("Нет вещей в быстрых слотах · Tab — выбрать"),1.5f);
}
void AAlderController::PrevSlot(){CycleSlot(-1);}
void AAlderController::NextSlot(){CycleSlot(1);}
void AAlderController::ToggleHUD(){if(Panel==TEXT("Play"))bHideHUD=!bHideHUD;}
void AAlderController::LeftSignal(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("left-signal"));}
void AAlderController::RightSignal(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("right-signal"));}
void AAlderController::ApplyPreset(int32 Choice){
    Quality=FMath::Clamp(Choice,0,2);
    // Only change the active game. Never modify an editor viewport's scalability.
    if(!GetWorld()||GetWorld()->WorldType!=EWorldType::Game)return;
    auto Set=[](const TCHAR* Name,int32 Value){
        if(auto* CVar=IConsoleManager::Get().FindConsoleVariable(Name))
            CVar->Set(Value,ECVF_SetByCode);
    };
    const int32 Smooth=Quality==0?70:Quality==1?86:100;
    const int32 Fine=Quality==0?60:Quality==1?80:100;
    Set(TEXT("r.ScreenPercentage"),PixelMode==0?Smooth:PixelMode==1?Fine:50);
    Set(TEXT("r.AntiAliasingMethod"),PixelMode==0?4:0);
    Set(TEXT("r.Upscale.Quality"),PixelMode==0?3:0);
    Set(TEXT("r.ShadowQuality"),Quality==0?0:Quality==1?2:3);
    Set(TEXT("r.Shadow.MaxResolution"),Quality==0?512:Quality==1?1024:1536);
    Set(TEXT("r.SSR.Quality"),Quality==0?0:Quality==1?2:3);
    Set(TEXT("r.BloomQuality"),Quality==0?2:4);
    Set(TEXT("r.LensFlareQuality"),(bIndieLook||Quality==0)?0:1);
    if(auto* Distance=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ViewDistanceScale")))
        Distance->Set(Quality==0?.72f:Quality==1?1.f:1.24f,ECVF_SetByCode);
    if(GConfig){
        GConfig->SetInt(TEXT("Ural.Video"),TEXT("Profile"),Quality,GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Ural.Video"),TEXT("PixelModeV2"),PixelMode,GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Ural.Video"),TEXT("Indie"),bIndieLook,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    ++Revision;
}
void AAlderController::ApplyLook(bool bEnabled,int32 Pixels){
    bIndieLook=bEnabled;
    PixelMode=FMath::Clamp(Pixels,0,2);
    ApplyPreset(Quality);
    if(Landscape)Landscape->SetIndieLook(bIndieLook);
}
void AAlderController::UseWorldTarget(const FObj& Target){
    if(!Target)return;
    const FString Action=String(Target,TEXT("action")),Id=String(Target,TEXT("id"));
    if(Action==TEXT("pickup"))ItemAction(TEXT("pickup"),Id);
    else if(Action==TEXT("cargo")||Action==TEXT("glovebox"))OpenPanel(TEXT("Bag"));
    else DirectVehicle(Id,Action);
}
void AAlderController::WheelSelect(int32 Index){
    if(Panel!=TEXT("Wheel"))return;
    if(Index==-1){OpenPanel(TEXT("Bag"));return;}
    if(Index==-2){OpenPanel(TEXT("Actions"));return;}
    if(Index==-3){OpenPanel(TEXT("Play"));UseWorldTarget(FocusTarget);return;}
    if(Index==-4){OpenPanel(TEXT("Play"));ItemAction(TEXT("stash"));return;}
    if(Index==-5){OpenPanel(TEXT("Phone"));return;}
    if(Index==-6){OpenPanel(TEXT("Map"));return;}
    if(Index==-7){OpenPanel(TEXT("Play"));UseHeldKey();return;}
    if(Index==-8){
        const FString Id=String(FocusTarget,TEXT("id")),Door=String(FocusTarget,TEXT("closeAction"));
        OpenPanel(TEXT("Play"));
        if(!Door.IsEmpty())DirectVehicle(Id,TEXT("close-")+Door);
        return;
    }
    if(!Actions.IsValidIndex(Index))return;
    const auto Row=AsObject(Actions[Index]);
    if(!Bool(Row,TEXT("enabled")))return;
    const auto Id=String(Row,TEXT("id"));
    OpenPanel(TEXT("Play"));Perform(TEXT("interact"),Id);
    if(Panel==TEXT("Play")&&(Id==TEXT("club-domino")||Id==TEXT("club-cards")))OpenPanel(TEXT("Actions"));
}
