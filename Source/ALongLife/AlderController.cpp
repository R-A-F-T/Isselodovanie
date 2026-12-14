#include "AlderController.h"
#include "AlderFinderSmoke.h"
#include "AlderClip.h"
#include "AlderKeepsakes.h"
#include "AlderLandscape.h"
#include "AlderSimulation.h"
#include "AlderSoundscape.h"
#include "AlderTalk.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Scene.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Compression.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

namespace AlderControl
{
    using FObj = TSharedPtr<FJsonObject>;
    using FVal = TSharedPtr<FJsonValue>;
    FString Slot(int32 Index, bool bLegacy=false)
    {
#if WITH_DEV_AUTOMATION_TESTS
        // Packaged-player QA must never read or replace a player's real expedition.
        static const bool bSmoke = FParse::Param(FCommandLine::Get(), TEXT("AlderPackagedSmoke"))||FParse::Param(FCommandLine::Get(), TEXT("AlderVehicleReview"));
        if (bSmoke)
        {
            static const FString Prefix = TEXT("AlderSmoke_") + FGuid::NewGuid().ToString();
            return Prefix + (Index ? TEXT("_B") : TEXT("_A"));
        }
#endif
        if (bLegacy) return Index ? TEXT("AlderFallsNative_B") : TEXT("AlderFallsNative_A");
        return Index ? TEXT("UralFreePlay_B") : TEXT("UralFreePlay_A");
    }
    bool WriteSlot(UAlderSave* Data, int32 Index)
    {
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_MAC
        const FString& SmokeDir = AlderFinderSmoke::Directory();
        if (!SmokeDir.IsEmpty())
        {
            TArray<uint8> Bytes;
            const FString File = FPaths::Combine(SmokeDir, Index ? TEXT("profile-B.sav") : TEXT("profile-A.sav"));
            return UGameplayStatics::SaveGameToMemory(Data, Bytes) && FFileHelper::SaveArrayToFile(Bytes, *File);
        }
#endif
        return UGameplayStatics::SaveGameToSlot(Data, Slot(Index), 0);
    }
    FVal Str(const FString& Value) { return MakeShared<FJsonValueString>(Value); }
    FVal Num(double Value) { return MakeShared<FJsonValueNumber>(Value); }
    FVal Flag(bool Value) { return MakeShared<FJsonValueBoolean>(Value); }
    FVal Field(const FObj& Object, const TCHAR* Key) { return Object.IsValid() ? Object->TryGetField(Key) : nullptr; }
    FObj AsObject(const FVal& Value) { return Value.IsValid() && Value->Type == EJson::Object ? Value->AsObject() : nullptr; }
    FObj Child(const FObj& Object, const TCHAR* Key) { return AsObject(Field(Object, Key)); }
    TArray<FVal> Array(const FVal& Value) { return Value.IsValid() && Value->Type == EJson::Array ? Value->AsArray() : TArray<FVal>{}; }
    FString String(const FObj& Object, const TCHAR* Key) { FString Out; if (Object) Object->TryGetStringField(Key, Out); return Out; }
    double Number(const FObj& Object, const TCHAR* Key) { double Out = 0.; if (Object) Object->TryGetNumberField(Key, Out); return Out; }
    bool Bool(const FObj& Object, const TCHAR* Key) { bool Out = false; if (Object) Object->TryGetBoolField(Key, Out); return Out; }
    FString LatestEvent(const FObj& State)
    {
        const auto Messages = Array(Field(State, TEXT("events")));
        return Messages.IsEmpty() ? FString() : Messages.Last()->AsString();
    }
    // A corrupt or half-written slot must not hide an older intact save.
    bool IsRun(const FString& Raw)
    {
        FObj Object;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw), Object) || !Object) return false;
        const FString Status = String(Object, TEXT("status"));
        return (Number(Object,TEXT("version"))==1 || Number(Object,TEXT("version"))==2) && (Status == TEXT("playing") || Status == TEXT("lost"))
            && Child(Object, TEXT("player")).IsValid() && Child(Object, TEXT("stats")).IsValid();
    }
}
using namespace AlderControl;
#include "AlderRoom.inl"
#include "AlderVoice.inl"
#include "AlderClip.inl"

void AAlderController::ApplyFrameLimit(int32 Target)
{
    if(Target!=30)Target=60;
    if(FrameLimit!=Target&&GEngine&&GetWorld()&&GetWorld()->WorldType==EWorldType::Game)
    {
        GEngine->SetMaxFPS(float(Target));
        FrameLimit=Target;
    }
}
bool AAlderController::AtTable() const { return Bool(Child(State,TEXT("tennis")),TEXT("active")); }
bool AAlderController::Seated() const { return Bool(Child(State,TEXT("bath")),TEXT("seated")); }

TSharedPtr<FJsonObject> AAlderController::TargetUnderCursor(TArray<FVector>* Markers) const
{
    if(Bool(Child(State,TEXT("player")),TEXT("pit"))||!Landscape||!ExpeditionCamera||AtTable()||Seated()||InActivity()||bSelfie||bThirdPersonVehicle)return nullptr;
    return Landscape->UseTarget(ExpeditionCamera->GetActorLocation(),ExpeditionCamera->GetActorForwardVector(),State,Markers);
}


AAlderController::AAlderController()
{
    bAutoManageActiveCameraTarget = false;
    Soundscape = CreateDefaultSubobject<UAlderSoundscape>(TEXT("AlderSoundscape"));
}

TSharedPtr<FJsonValue> AAlderController::Call(const FString& Name, const TArray<TSharedPtr<FJsonValue>>& Arguments)
{
    if (!Model) return nullptr;
    auto Response = Model->Call(Name, Arguments);
    return Field(Response, TEXT("value"));
}

void AAlderController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_MAC
    AlderFinderSmoke::Start();
#endif
    if (GConfig) GConfig->GetBool(TEXT("AlderFalls.Audio"), TEXT("Enabled"), bSoundOn, GGameUserSettingsIni);
    if(GConfig){
        auto ReadOption=[](const TCHAR* Key,int32& Value,int32 Low,int32 High){
            GConfig->GetInt(TEXT("Ural.Driver"),Key,Value,GGameUserSettingsIni);
            Value=FMath::Clamp(Value,Low,High);
        };
        ReadOption(TEXT("Vignette"),VignetteLevel,0,4);
        GConfig->GetBool(TEXT("Ural.Driver"),TEXT("Film"),bFilm,GGameUserSettingsIni);
        GConfig->GetBool(TEXT("Ural.Driver"),TEXT("DVR"),bRecorder,GGameUserSettingsIni);
        ReadOption(TEXT("Motor"),MotorLevel,0,100);
        ReadOption(TEXT("Ambience"),AmbienceLevel,0,100);
        ReadOption(TEXT("Radio"),StationLevel,0,100);
        ReadOption(TEXT("Fov"),CabinFov,74,114);
        ReadOption(TEXT("Seat"),SeatOffset,-8,8);
        GConfig->GetBool(TEXT("Ural.Driver"),TEXT("Hints"),bCabinHints,GGameUserSettingsIni);
        GConfig->GetInt(TEXT("Ural.Video"),TEXT("Profile"),Quality,GGameUserSettingsIni);
        GConfig->GetBool(TEXT("Ural.Video"),TEXT("Indie"),bIndieLook,GGameUserSettingsIni);
        GConfig->GetInt(TEXT("Ural.Video"),TEXT("PixelModeV2"),PixelMode,GGameUserSettingsIni);
        PixelMode=FMath::Clamp(PixelMode,0,2);
    }
    ApplyPreset(Quality);
    Soundscape->SetEnabled(bSoundOn);
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &AAlderController::OnApplicationActive);
    ExpeditionCamera = GetWorld()->SpawnActor<ACameraActor>();
    if (ExpeditionCamera)
    {
        SetViewTarget(ExpeditionCamera);
        HandLamp = NewObject<USpotLightComponent>(ExpeditionCamera);
        HandLamp->SetupAttachment(ExpeditionCamera->GetCameraComponent());
        HandLamp->SetMobility(EComponentMobility::Movable);
        HandLamp->SetRelativeLocation(FVector(17.,15.,-20.));
        HandLamp->SetAttenuationRadius(2300.f);
        HandLamp->SetIntensityUnits(ELightUnits::Candelas);
        HandLamp->SetIntensity(45.f);
        HandLamp->SetLightColor(FLinearColor(1.f,.85f,.63f));
        HandLamp->SetInnerConeAngle(12.f);
        HandLamp->SetOuterConeAngle(29.f);
        HandLamp->SetCastShadows(false);
        HandLamp->SetVisibility(false);
        HandLamp->RegisterComponent();
    }
    ApplyInputMode();
    Model = MakeShared<FAlderSimulation>();
    FString Reason;
    if (!Model->Init(Reason)) { SetFailure(Reason); return; }
    Definitions = AsObject(Call(TEXT("lifeMeta")));
    if (!Definitions) { SetFailure(TEXT("Не удалось прочитать справочник предметов.")); return; }
    ApplyFrameLimit(60);
    if(IsGuest()){
        bRulesReady=true;
        Tell(TEXT("Подключаемся к хосту…"));
        ServerEnterRoom();
        return;
    }
    ReadSlot();
    // The title camera looks into a live, freshly generated valley, without advancing or writing a save.
    if (!LoadLife(FString())) return;
    bRulesReady = bPreviewPristine = true;
    MenuCamera();
    if(InRoom())StartLife(bCanResume);
    LastClock = FPlatformTime::Seconds();
    ++Revision;
#if WITH_DEV_AUTOMATION_TESTS
    if(FParse::Param(FCommandLine::Get(),TEXT("AlderVehicleReview"))){StartLife(false);bVehicleReview=true;ReviewClock=FPlatformTime::Seconds()+6;ReviewVehicle(TEXT("car-lada"));}
#endif
}

void AAlderController::ReadSlot()
{
    StoredRun.Reset();
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_MAC
    // Finder checks always start with a fresh, isolated expedition.
    if (!AlderFinderSmoke::Directory().IsEmpty()) return;
#endif
    // Keep the old campaign slots read-only, even after several autosaves.
    bCanResume = false;
    SaveSequence = 0;
    for (int32 SourceIndex = 0; SourceIndex < 2 && !bCanResume; ++SourceIndex)
    {
        for (int32 Index = 0; Index < 2; ++Index)
        {
            const FString SlotName = Slot(Index, SourceIndex != 0);
            if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0)) continue;
            const auto* Data = Cast<UAlderSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
            if (!Data || Data->Sequence < SaveSequence || !IsRun(Data->Snapshot)) continue;
            const auto CanResume = Call(TEXT("lifeCanContinue"), {Str(Data->Snapshot)});
            if (!CanResume || !CanResume->AsBool()) continue;
            SaveIndex = Index;
            SaveSequence = Data->Sequence;
            StoredRun = Data->Snapshot;
            bCanResume = true;
        }
    }
}

bool AAlderController::Refresh()
{
    if(IsGuest())return State.IsValid();
    return AcceptSnapshot(AsObject(Call(TEXT("lifeSnapshot"))));
}
bool AAlderController::AcceptSnapshot(const FObj& Snapshot)
{
    if (!Snapshot || !(State = Child(Snapshot, TEXT("state"))))
    {
        SetFailure(TEXT("Не удалось прочитать состояние игры."));
        return false;
    }
    const auto Options=Child(State,TEXT("settings"));
    if(IsGuest()&&Options)Options->SetNumberField(TEXT("fps"),GuestFrameLimit);
    ApplyFrameLimit(int32(Number(Options,TEXT("fps"))));
    Objective = Child(Snapshot, TEXT("objective"));
    Nearest = Child(Snapshot, TEXT("near"));
    Actions = Array(Field(Snapshot, TEXT("actions")));
    return true;
}

bool AAlderController::LoadLife(const FString& Serialized)
{
    WorldData = AsObject(Call(TEXT("lifeStart"), {Str(Serialized)}));
    if (!WorldData) { SetFailure(TEXT("Не удалось загрузить мир.")); return false; }
    if (!Refresh()) return false;
    const uint32 NewSeed = static_cast<uint32>(Number(State, TEXT("seed")));
    if (!Landscape || BuiltSeed != NewSeed)
    {
        if (Landscape) Landscape->Destroy();
        Landscape = GetWorld()->SpawnActor<AAlderLandscape>();
        if (!Landscape) { SetFailure(TEXT("Не удалось создать ландшафт.")); return false; }
        BuiltSeed = NewSeed;
        Landscape->SetIndieLook(bIndieLook);
        Landscape->Build(WorldData, static_cast<int32>(BuiltSeed));
    }
    Call(TEXT("lifeSetSolids"),{MakeShared<FJsonValueArray>(Landscape->SolidObstacles())});
    if(!Refresh())return false;
    State->SetBoolField(TEXT("preview"),!bPlayingSession);
    Landscape->Sync(State, 0.f);
    return true;
}

void AAlderController::StartLife(bool bContinue)
{
    if (IsGuest() || !bRulesReady || (bContinue && !bCanResume)) return;
    // The first new game can reuse the pristine title valley, including its mesh buffers.
    if ((bContinue || !bPreviewPristine) && !LoadLife(bContinue ? StoredRun : FString())) return;
    bPreviewPristine = false;
    bPlayingSession = true;
    Dashcam.Reset();PrintAt=-1.;GroupAt=-1.;bHideHUD=false;bSelfie=bOptic=bFishing=false;LastNature=LastDouse=-1.;
    bNeedsSave = true;
    ErrorText.Reset(); WaypointId.Reset();
    const auto AvatarState = Child(State, TEXT("player"));
    Heading = Number(AvatarState, TEXT("heading"));
    Pitch = bContinue ? 0. : -13.; EyeBob = JumpOffset = JumpVelocity = 0.f; bCrouched = false; SaveTimer = 0.; ModelTime = 0.;
    CameraVehicleId.Reset(); VehicleLookYaw=0.; bThirdPersonVehicle=false;
    LastHit=LastBounce=0; LastSteam=LastWet=0.; LastHorn=LastGesture=-1.;
    LastEvent = LatestEvent(State);
    PositionCamera(0.f);
    OpenPanel(TEXT("Play"));
    SaveLife();
    Tell(bContinue ? TEXT("Свободная игра продолжена.") : TEXT("ВАЗ рядом  ·  E на двери — открыть, ещё раз — сесть  ·  M — карта"), 6.f);
}

void AAlderController::SaveLife()
{
    if (IsGuest() || !bPlayingSession || !bRulesReady || !bNeedsSave) return;
    const FVal Saved = Call(TEXT("lifeSave"));
    FString Raw;
    if (!Saved || !Saved->TryGetString(Raw) || Raw.IsEmpty()) { Tell(TEXT("Не удалось подготовить сохранение.")); return; }
    auto* Data = Cast<UAlderSave>(UGameplayStatics::CreateSaveGameObject(UAlderSave::StaticClass()));
    if (!Data) return;
    Data->Snapshot = MoveTemp(Raw);
    Data->Sequence = SaveSequence + 1;
    const int32 NextIndex = 1 - SaveIndex;
    if (!WriteSlot(Data, NextIndex))
    {
        Tell(TEXT("Не удалось сохранить игру на диск."));
        return;
    }
    SaveSequence = Data->Sequence; SaveIndex = NextIndex;
    StoredRun = Data->Snapshot; bNeedsSave = false;
    bCanResume = String(State, TEXT("status")) == TEXT("playing");
}

void AAlderController::SetFailure(const FString& Message)
{
    bRulesReady = bPlayingSession = false;
    ErrorText = Message;
    Panel = TEXT("Title");
    ApplyInputMode();
    ++Revision;
    UE_LOG(LogTemp, Error, TEXT("A Long Life: %s"), *Message);
}

void AAlderController::Tell(const FString& Message, float Seconds)
{
    Notice = Message;
    NoticeUntil = FPlatformTime::Seconds() + Seconds;
    ++Revision;
}

void AAlderController::OpenPanel(FName NextPanel)
{
    if(NextPanel!=TEXT("Play")){ClutchReleased();StopClip();}
    if (NextPanel == TEXT("Title")) { ToTitle(); return; }
    if (!bPlayingSession && NextPanel != TEXT("Guide") && NextPanel != TEXT("Restart")) return;
    if (NextPanel == TEXT("Guide")) GuideOrigin = Panel;
    Panel = NextPanel;
    if (Panel != TEXT("Play")){TalkStop();bOptic=bCrouched=false;PressedAt=-1.;SaveLife();}
    ApplyInputMode();
    ++Revision;
}

void AAlderController::ApplyInputMode()
{
    const bool bInterface = Panel != TEXT("Play");
    bShowMouseCursor = bInterface;
    if (bInterface)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(Mode);
        if(Panel==TEXT("Wheel")){int32 W=0,H=0;GetViewportSize(W,H);if(W>0&&H>0)SetMouseLocation(W/2,H/2);}
    }
    else
    {
        FInputModeGameOnly Mode;
        Mode.SetConsumeCaptureMouseDown(false);
        SetInputMode(Mode);
    }
    LastClock = FPlatformTime::Seconds();
}

void AAlderController::ToTitle()
{
    Dashcam.Reset();PrintAt=-1.;StopClip(false);
    SaveLife();
    bPlayingSession = false;
    Panel = TEXT("Title");
    Notice.Reset(); MenuCamera(); ApplyInputMode();
    if(State&&Landscape){
        State->SetBoolField(TEXT("preview"),true);
        Landscape->Sync(State,0.f);
    }
    ++Revision;
}

void AAlderController::Back()
{
    if (Panel == TEXT("Title")) return;
    if(Panel==TEXT("Messages")||Panel==TEXT("Snake")||Panel==TEXT("Prints")){OpenPanel(TEXT("Phone"));return;}
    if(Panel==TEXT("Lesson")){LessonKind.Reset();OpenPanel(TEXT("Play"));return;}
    if (Panel == TEXT("Guide"))
    {
        if (GuideOrigin == TEXT("Title")) ToTitle();
        else OpenPanel(GuideOrigin);
        return;
    }
    if (Panel == TEXT("Restart"))
    {
        if (!bPlayingSession) ToTitle();
        else OpenPanel(TEXT("Pause"));
        return;
    }
    OpenPanel(Panel == TEXT("Play") ? FName(TEXT("Pause")) : FName(TEXT("Play")));
}

void AAlderController::ToggleSound()
{
    bSoundOn = !bSoundOn;
    Soundscape->SetEnabled(bSoundOn);
    if (GConfig)
    {
        GConfig->SetBool(TEXT("AlderFalls.Audio"),TEXT("Enabled"),bSoundOn,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    ++Revision;
}

void AAlderController::SetWaypoint(FString Id)
{
    WaypointId = MoveTemp(Id);
    ++Revision;
}

#include "AlderPrompts.inl"

TSharedPtr<FJsonObject> AAlderController::Perform(FString Kind, FString Id)
{
    if (!bPlayingSession || !bRulesReady || String(State,TEXT("status")) != TEXT("playing")) return nullptr;
    if(Kind==TEXT("interact")){
        if(Id.IsEmpty()&&!Actions.IsEmpty())Id=String(AsObject(Actions[0]),TEXT("id"));
        if(!AtTable()&&!Bool(Child(State,TEXT("club")),TEXT("active"))&&!Bool(Child(State,TEXT("fishing")),TEXT("active"))
           &&Id!=TEXT("enter-car")&&Id!=TEXT("passenger")&&OfferLesson(LessonFor(Id),Kind,Id,FString()))return nullptr;
    }
    if(Kind==TEXT("phone")&&Id==TEXT("vhs")&&!Bool(State,TEXT("vhs"))&&OfferLesson(TEXT("minidv"),Kind,Id,FString()))return nullptr;
    if(Kind==TEXT("phone")&&Id==TEXT("camp")&&OfferLesson(TEXT("outdoor"),Kind,Id,FString()))return nullptr;
    if(IsGuest()){
        if(Kind==TEXT("setting")){
            if(Id==TEXT("fps30")||Id==TEXT("fps60")){
                GuestFrameLimit=Id==TEXT("fps30")?30:60;
                ApplyFrameLimit(GuestFrameLimit);
                if(auto Options=Child(State,TEXT("settings")))Options->SetNumberField(TEXT("fps"),GuestFrameLimit);
                ++Revision;
            }
        }else ServerRequestAction(TEXT("action"),Kind,Id);
        return nullptr;
    }
    const FObj Answer = AsObject(Call(TEXT("lifeAction"), {Str(Kind), Str(Id)}));
    if (!Answer || !Refresh()) return nullptr;
    ++Revision; // Card and domino moves can change all rows without a toast.
    if (Bool(Answer, TEXT("ok")))
    {
        if(Kind==TEXT("interact")&&!AtTable()&&Id!=TEXT("horn"))Soundscape->Interaction(Kind,Id);
        bNeedsSave = true;
    }
    LastEvent = LatestEvent(State);
    if(!String(Answer,TEXT("message")).IsEmpty())Tell(String(Answer,TEXT("message")),2.4f);
    if (Landscape) Landscape->Sync(State, 0.f);
    PositionCamera(0.f);
    if(!AtTable())SaveLife();
    return Answer;
}

void AAlderController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent) return;
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AAlderController::Back);
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AAlderController::BeginUse);
    InputComponent->BindKey(EKeys::E, IE_Released, this, &AAlderController::EndUse);
    InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AAlderController::BagKey);
    InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &AAlderController::SlotFive);
    InputComponent->BindKey(EKeys::U, IE_Pressed, this, &AAlderController::TalkStart);
    InputComponent->BindKey(EKeys::U, IE_Released, this, &AAlderController::TalkStop);
    InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AAlderController::PhoneKey);
    InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &AAlderController::RecordKey);
    InputComponent->BindKey(EKeys::N, IE_Pressed, this, &AAlderController::PhotoKey);
    InputComponent->BindKey(EKeys::Y, IE_Pressed, this, &AAlderController::SelfieKey);
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AAlderController::InspectKey);
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AAlderController::StopInspect);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &AAlderController::BagKey);
    InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AAlderController::MapKey);
    InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AAlderController::SlotOne);
    InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AAlderController::SlotTwo);
    InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AAlderController::SlotThree);
    InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &AAlderController::SlotFour);
    InputComponent->BindKey(EKeys::X, IE_Pressed, this, &AAlderController::StubKey);
    InputComponent->BindKey(EKeys::Z, IE_Pressed, this, &AAlderController::AshKey);
    InputComponent->BindKey(EKeys::T, IE_Pressed, this, &AAlderController::PlaceKey);
    InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AAlderController::RecoverKey);
    InputComponent->BindKey(EKeys::B, IE_Pressed, this, &AAlderController::GiveKey);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AAlderController::TennisKey);
    InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AAlderController::JumpKey);
    InputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &AAlderController::CrouchPressed);
    InputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &AAlderController::CrouchReleased);
    InputComponent->BindKey(EKeys::C, IE_Pressed, this, &AAlderController::CrouchPressed);
    InputComponent->BindKey(EKeys::C, IE_Released, this, &AAlderController::CrouchReleased);
    InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AAlderController::HornKey);
    InputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &AAlderController::CentreLook);
    InputComponent->BindKey(EKeys::LeftShift,IE_Pressed,this,&AAlderController::ClutchPressed);
    InputComponent->BindKey(EKeys::LeftShift,IE_Released,this,&AAlderController::ClutchReleased);
    InputComponent->BindKey(EKeys::Comma,IE_Pressed,this,&AAlderController::GearDown);
    InputComponent->BindKey(EKeys::Period,IE_Pressed,this,&AAlderController::GearUp);
    InputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &AAlderController::CentreLook);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AAlderController::VehicleCameraKey);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AAlderController::RadioKey);
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &AAlderController::LightsKey);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AAlderController::WindowsKey);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AAlderController::UseHeldKey);
    InputComponent->BindKey(EKeys::G, IE_Pressed, this, &AAlderController::DropHeldKey);
    InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AAlderController::PrevSlot);
    InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AAlderController::NextSlot);
    InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &AAlderController::HelpKey);
    InputComponent->BindKey(EKeys::BackSpace, IE_Pressed, this, &AAlderController::ToggleHUD);
    InputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &AAlderController::LeftSignal);
    InputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &AAlderController::RightSignal);
}

#include "AlderUse.inl"

// The prompt and the key release share this priority, including when a
// passenger changes seat or a door finishes opening between two frames.
AAlderController::ETap AAlderController::ResolveTap(const FObj& Target,FString& Label) const
{
    if(Bool(Child(State,TEXT("player")),TEXT("pit"))&&!Actions.IsEmpty()&&Bool(AsObject(Actions[0]),TEXT("enabled"))){
        Label=String(AsObject(Actions[0]),TEXT("label"));return ETap::Nearby;
    }
    const auto Club=Child(State,TEXT("club"));
    if(Bool(Club,TEXT("active"))&&String(Club,TEXT("kind"))!=TEXT("pool")){
        Label=TEXT("Действия за столом");return ETap::List;
    }
    if(String(State,TEXT("held"))==TEXT("snowball")&&!HandHint().IsEmpty()&&String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()){
        Label=HandHint();return ETap::Hand;
    }
    if(Target&&String(Target,TEXT("action"))!=TEXT("pickup")){
        Label=String(Target,TEXT("label"));return ETap::Aim;
    }
    if(!Target&&!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()&&!HandHint().IsEmpty()){
        Label=HandHint();return ETap::Hand;
    }
    if(!Target&&!Actions.IsEmpty()){
        const auto First=AsObject(Actions[0]);
        if(Bool(First,TEXT("priority"))&&Bool(First,TEXT("enabled"))){
            Label=String(First,TEXT("label"));return ETap::Nearby;
        }
    }
    Label=HandHint();
    if(!Label.IsEmpty())return ETap::Hand;
    if(Target){Label=String(Target,TEXT("label"));return ETap::Aim;}
    const FString Kind=String(Nearest,TEXT("kind"));
    if(Kind==TEXT("camp")||Kind==TEXT("store")||Kind==TEXT("outfit")||Kind==TEXT("dealer")){
        Label=TEXT("Посмотреть ассортимент");return ETap::List;
    }
    if(Actions.IsEmpty())return ETap::None;
    const auto Row=AsObject(Actions[0]);
    if(!Bool(Row,TEXT("enabled"))){
        Label=String(Row,TEXT("reason"));
        if(Label.IsEmpty())Label=TEXT("Действие недоступно");
        return ETap::Blocked;
    }
    Label=String(Row,TEXT("label"));return ETap::Nearby;
}

void AAlderController::GearInput(const TCHAR* Command)
{
    if(Panel!=TEXT("Play")||!State)return;
    const auto CurrentDrive=Child(State,TEXT("drive"));
    const FString Id=String(CurrentDrive,TEXT("id"));
    if(Id.IsEmpty()||String(CurrentDrive,TEXT("seat"))!=TEXT("driver"))return;
    if(IsGuest()){ServerRequestAction(TEXT("vehicle"),Id,Command);return;}
    const FObj Response=AsObject(Call(TEXT("lifeVehicleAction"),{Str(Id),Str(Command)}));
    if(Response&&!String(Response,TEXT("message")).IsEmpty())Tell(String(Response,TEXT("message")),1.f);
}
void AAlderController::ClutchPressed(){
    if(Panel==TEXT("Play")&&!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()){
        bClutchHeld=true;GearInput(TEXT("rescue-clutch"));
    }
}
void AAlderController::ClutchReleased(){
    if(bClutchHeld){bClutchHeld=false;GearInput(TEXT("rescue-unclutch"));}
}
void AAlderController::GearDown(){GearInput(TEXT("rescue-down"));}
void AAlderController::GearUp(){GearInput(TEXT("rescue-up"));}

void AAlderController::InteractKey()
{
    if(Panel!=TEXT("Play")||!Refresh())return;
    const auto Target=TargetUnderCursor();
    FString Label;
    switch(ResolveTap(Target,Label)){
        case ETap::Aim:UseWorldTarget(Target);break;
        case ETap::Hand:UseHeldKey();break;
        case ETap::List:OpenPanel(TEXT("Actions"));break;
        case ETap::Nearby:Perform(TEXT("interact"),String(AsObject(Actions[0]),TEXT("id")));break;
        case ETap::Blocked:Tell(Label);break;
        case ETap::None:Tell(TEXT("Наведитесь на предмет или подойдите ближе."));break;
    }
}

void AAlderController::ActionsKey(){
    if(Panel!=TEXT("Play")||!Refresh())return;
    FocusTarget=TargetUnderCursor();
    OpenPanel(Bool(Child(State,TEXT("club")),TEXT("active"))?TEXT("Actions"):TEXT("Wheel"));
}
void AAlderController::DirectVehicle(FString Id,FString Part)
{
    if(Panel!=TEXT("Play"))return;
    if(Part==TEXT("winter-blade")&&OfferLesson(TEXT("snowplough"),TEXT("vehicle"),Id,Part))return;
    if(IsGuest()){ServerRequestAction(TEXT("vehicle"),Id,Part);return;}
    const FObj Answer=AsObject(Call(TEXT("lifeVehicleAction"),{Str(Id),Str(Part)}));
    if(!Answer||!Refresh())return;
    Tell(String(Answer,TEXT("message")),2.f);
    if(Bool(Answer,TEXT("ok"))){bNeedsSave=true;Landscape->Sync(State,.016f);PositionCamera(0);SaveLife();}
}
void AAlderController::ItemAction(FString Command,FString Id)
{
    if(!bPlayingSession)return;
    if(IsGuest()){ServerRequestAction(TEXT("item"),Command,Id);return;}
    const FObj Answer=AsObject(Call(TEXT("lifeItemAction"),{Str(Command),Str(Id)}));
    if(!Answer||!Refresh())return;
    Tell(String(Answer,TEXT("message")),2.f);
    if(Bool(Answer,TEXT("ok"))){bNeedsSave=true;Landscape->Sync(State,.016f);Soundscape->Interaction(Command,Id);SaveLife();}++Revision;
}
void AAlderController::UseHeldKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("use"));}
void AAlderController::DropHeldKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("drop"));}
void AAlderController::TennisKey(){
    if(Panel!=TEXT("Play"))return;
    if(AtTable()||Bool(Child(State,TEXT("club")),TEXT("active"))){InteractKey();return;}
    if(Bool(Child(State,TEXT("fishing")),TEXT("active")))return;
    if(const auto Target=TargetUnderCursor();Target&&Bool(Target,TEXT("control"))){UseWorldTarget(Target);return;}
    if(!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty())return;
    if(bSelfie||String(State,TEXT("held"))==TEXT("camera")){PhotoKey();return;}
    if(IsOptical()){Perform(TEXT("field"),FString::SanitizeFloat(Pitch));return;}
    if(!HandHint().IsEmpty())UseHeldKey();
}
void AAlderController::PlaceKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("place"));}
void AAlderController::StubKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("stub"));}
void AAlderController::AshKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("ash"));}
void AAlderController::GiveKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("give"));}
void AAlderController::UseSlot(const TCHAR* Id){if(Panel==TEXT("Play"))ItemAction(TEXT("slot"),Id);}
void AAlderController::SlotOne(){UseSlot(TEXT("1"));}
void AAlderController::SlotTwo(){UseSlot(TEXT("2"));}
void AAlderController::SlotThree(){UseSlot(TEXT("3"));}
void AAlderController::SlotFour(){UseSlot(TEXT("4"));}
void AAlderController::RecoverKey(){
    if(Panel!=TEXT("Play"))return;
    if(String(Nearest,TEXT("kind"))==TEXT("vehicle"))DirectVehicle(String(Nearest,TEXT("id")),TEXT("recover"));
    else Tell(TEXT("Подойдите к машине или сядьте в неё."));
}
void AAlderController::RadioKey(){if(Panel==TEXT("Play"))Tell(Soundscape->ToggleRadio(!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()));}
void AAlderController::LightsKey(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("lights"));}
void AAlderController::WindowsKey(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("windows"));}
void AAlderController::ImportMusic(){Tell(Soundscape->ImportRadio(),8.f);LastClock=FPlatformTime::Seconds();}
void AAlderController::OpenMusicFolder(){Soundscape->OpenMusicFolder();}

void AAlderController::JumpKey()
{
    if(AtTable()){TennisKey();return;}
    if (InActivity() || Seated() || Panel != TEXT("Play") || JumpOffset > .01f || FMath::Abs(JumpVelocity) > .01f || !String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()) return;
    JumpVelocity = 390.f;
}
void AAlderController::CrouchPressed() { if (Panel == TEXT("Play")&&!InActivity()) bCrouched = true; }
void AAlderController::CrouchReleased() { bCrouched = false; }
void AAlderController::HornKey()
{
    if (Panel != TEXT("Play") || String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()) return;
    Perform(TEXT("interact"), TEXT("horn"));
}
void AAlderController::VehicleCameraKey()
{
    if(Panel!=TEXT("Play")||String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty())return;
    bThirdPersonVehicle=!bThirdPersonVehicle;
    VehicleLookYaw=0.;Pitch=bThirdPersonVehicle?-12.:-10.;
    PositionCamera(0.f);
    Tell(bThirdPersonVehicle?TEXT("Вид сзади  •  Q — салон"):TEXT("Вид из салона  •  Q — вид сзади"),2.f);
}

void AAlderController::TogglePanel(FName Target)
{
    if (!bPlayingSession || Panel == TEXT("Restart")) return;
    OpenPanel(Panel == Target ? FName(TEXT("Play")) : Target);
}
void AAlderController::BagKey() { TogglePanel(TEXT("Bag")); }
void AAlderController::MapKey() { TogglePanel(TEXT("Map")); }
#include "AlderGlints.inl"

void AAlderController::PositionCamera(float DeltaSeconds)
{
    if (!ExpeditionCamera || !Landscape) return;
    const FObj AvatarState = Child(State, TEXT("player"));
    if (!AvatarState) return;
    // North is Unreal +X and east is +Y. Simulation z increases to the south.
    const double X = -100. * Number(AvatarState, TEXT("z"));
    const double Y =  100. * Number(AvatarState, TEXT("x"));
    const auto Options=Child(State,TEXT("settings"));
    const bool bTable=AtTable(),bSit=Seated()||!String(AvatarState,TEXT("relax")).IsEmpty()||!String(AvatarState,TEXT("leisureSeat")).IsEmpty()||!String(AvatarState,TEXT("perch")).IsEmpty()||Number(AvatarState,TEXT("bus"))>0.;
    const auto Club=Child(State,TEXT("club"));
    const bool bPool=Bool(Club,TEXT("active"))&&String(Club,TEXT("kind"))==TEXT("pool");
    const auto Fishing=Child(State,TEXT("fishing"));
    if(!bFishing&&Bool(Fishing,TEXT("active"))){Heading=Number(Fishing,TEXT("yaw"));Pitch=-17.;}
    bFishing=Bool(Fishing,TEXT("active"));
    if(bTable||InActivity())bSelfie=false;
    if(!IsOptical()||InActivity()||bTable||bSelfie)bOptic=false;
    if(bOptic!=Bool(State,TEXT("optic")))State->SetBoolField(TEXT("optic"),bOptic);
    if(bTable){
        Heading=Bool(Child(State,TEXT("tennis")),TEXT("reverse"))?-PI/2.:PI/2.;
        Pitch=-20.;
    }else if(bSit&&!bOnBench){Heading=Number(AvatarState,TEXT("heading"));Pitch=-10.;}
    else if(!bTable&&bAtTable)Pitch=-6.;
    const bool bInRoomNow=String(AvatarState,TEXT("flat"))==TEXT("room");
    if(bInRoomNow&&!bInFlatRoom){Heading=PI;Pitch=-8.;}
    bInFlatRoom=bInRoomNow;
    bOnBench=bSit;bAtTable=bTable;
    if(bSit||bTable||InActivity()){JumpOffset=JumpVelocity=0.f;bCrouched=false;}
    const float TargetBob = Bool(Options,TEXT("bob"))&&Bool(AvatarState,TEXT("moving")) ? 1.f : 0.f;
    EyeBob = DeltaSeconds > 0.f ? FMath::FInterpTo(EyeBob,TargetBob,DeltaSeconds,7.f) : 0.f;
    const FString DriveId=String(Child(State,TEXT("drive")),TEXT("id"));
    FObj Car;
    for(const auto& V:Array(Field(State,TEXT("vehicles")))){const FObj Candidate=AsObject(V);if(String(Candidate,TEXT("id"))==DriveId){Car=Candidate;break;}}
    const bool bDriving=Car.IsValid();
    const bool bOverturned=bDriving&&Bool(Car,TEXT("flipped"));
    if(bDriving)bSelfie=bOptic=false;
    if(CameraVehicleId!=DriveId){
        if(bDriving){VehicleLookYaw=0.;Pitch=-10.;bThirdPersonVehicle=false;JumpOffset=JumpVelocity=0.f;}
        if(!bDriving)bThirdPersonVehicle=false;
        CabinLean=SlipLook=SeatRest=0.f;
        CameraVehicleId=DriveId;LastImpact=int32(Number(Car,TEXT("impact")));
    }
    const bool bFall=!bDriving&&!InActivity()&&String(AvatarState,TEXT("emote"))==TEXT("slip");
    const bool bPortrait=bSelfie||bFall;
    // Leave the selected view intact during an emergency roll.
    const bool bChase=bThirdPersonVehicle||bOverturned;
    State->SetNumberField(TEXT("quality"),Quality);
    State->SetBoolField(TEXT("soundOn"),bSoundOn);
    const bool bTelevision=Bool(AvatarState,TEXT("tvZoom"));
    if(bTelevision){Heading=PI/2.;Pitch=3.;}
    State->SetBoolField(TEXT("preview"),false);
    State->SetBoolField(TEXT("thirdPerson"),bChase||bPortrait);
    State->SetBoolField(TEXT("preview"),bPool||bOptic);
    State->SetBoolField(TEXT("crouched"),bCrouched&&!bDriving);
    if(bChase||bPortrait||IsGuest()){
        auto Friends=Array(Field(State,TEXT("friends")));
        if(!Friends.IsEmpty()&&String(Child(AsObject(Friends.Last()),TEXT("player")),TEXT("id"))==TEXT("local"))Friends.Pop();
        if(bChase||bPortrait){
        auto Local=MakeShared<FJsonObject>();
        auto LocalPlayer=MakeShared<FJsonObject>();
        LocalPlayer->Values=AvatarState->Values;
        LocalPlayer->SetStringField(TEXT("id"),TEXT("local"));
        Local->SetObjectField(TEXT("player"),LocalPlayer);
        for(const TCHAR* K:{TEXT("drive"),TEXT("held"),TEXT("hand"),TEXT("bath"),TEXT("tennis"),TEXT("smoke"),TEXT("gesture")})
            Local->SetField(K,Field(State,K));
        Friends.Add(MakeShared<FJsonValueObject>(Local));
        }
        State->SetArrayField(TEXT("friends"),Friends);
    }
    const bool bBoat=!String(AvatarState,TEXT("boat")).IsEmpty()||Bool(AvatarState,TEXT("onLake"));
    const FString Activity=String(AvatarState,TEXT("leisure"));
    const bool bTower=Activity==TEXT("climb")||Activity==TEXT("top")||Activity==TEXT("jump")||Activity==TEXT("dip");
    if(Bool(AvatarState,TEXT("onLake")))Heading=Number(AvatarState,TEXT("heading"));
    if(Activity==TEXT("aim")||Activity==TEXT("play")){
        Heading=Number(AvatarState,TEXT("heading"));
        Pitch=Activity==TEXT("aim")?-19.:-11.;
    }
    const float Stance = !String(AvatarState,TEXT("tube")).IsEmpty()?118.f:bTower?167.f:bBoat?123.f:bTable?153.f:!String(AvatarState,TEXT("relax")).IsEmpty()?118.f:bSit?123.f:bCrouched?104.f:167.f;
    const float Drunk = bTable||!Bool(Options,TEXT("effects"))?0.f:FMath::Clamp(float(Number(Child(State,TEXT("stats")),TEXT("intoxication")) / 100.),0.f,1.f);
    const float Height = (bBoat?-60.f:Landscape->GroundAt(X,Y)) + float(100.*(Number(AvatarState,TEXT("lift"))-Number(AvatarState,TEXT("snowSink")))) + Stance + JumpOffset + 1.7f * EyeBob * FMath::Sin(ModelTime * 10.4);
    const float Sway = Drunk * FMath::Sin(ModelTime*2.15f) * 4.5f;
    FVector Eye(X,Y,Height);
    if(bDriving){
        const double CarHeading=Number(Car,TEXT("heading"));
        const bool bInBoot=String(Child(State,TEXT("drive")),TEXT("seat"))==TEXT("boot");
        // Ease the chase view towards the actual path. In the cabin keep
        // close to the nose and yield to manual look at the side windows.
        const bool bMotion=Bool(Options,TEXT("bob"))&&!bOverturned;
        const float Across=float(Number(Car,TEXT("slip")));
        const float Along=float(Number(Car,TEXT("speed")));
        const float PathAngle=FMath::Atan2(Across,FMath::Max(4.f,FMath::Abs(Along)));
        const float Follow=bChase?.46f:.072f;
        const float LookWeight=FMath::Clamp(1.f-float(FMath::Abs(VehicleLookYaw)),0.f,1.f);
        SlipLook=FMath::FInterpTo(SlipLook,bMotion&&!bInBoot?FMath::Clamp(PathAngle,-1.f,1.f)*Follow*LookWeight:0.f,DeltaSeconds,5.f);
        const float LeanTarget=.54f*float(Number(Car,TEXT("roll")))+.13f*Across;
        CabinLean=FMath::FInterpTo(CabinLean,bMotion?FMath::Clamp(LeanTarget,-4.f,4.f):0.f,DeltaSeconds,7.f);
        SeatRest=FMath::FInterpTo(SeatRest,Bool(Child(State,TEXT("drive")),TEXT("rest"))?1.f:0.f,DeltaSeconds,5.f);
        Heading=FMath::UnwindRadians(CarHeading+VehicleLookYaw+SlipLook+(bInBoot?PI:0.));
        const FVector Origin(-100.*Number(Car,TEXT("z")),100.*Number(Car,TEXT("x")),Landscape->GroundAt(X,Y)+100.*(Number(Car,TEXT("bounce"))+Number(Car,TEXT("partyLift"))+Number(Car,TEXT("shopLift")))+(String(Car,TEXT("bedRide")).IsEmpty()?0.:94.));
        if(bChase){
            Eye=Origin-FRotator(bOverturned?-19.:Pitch,FMath::RadiansToDegrees(Heading),0).Vector()*550.+FVector(0,0,100.);
            Eye.Z=FMath::Max(Eye.Z,double(Landscape->GroundAt(Eye.X,Eye.Y)+55.));
        }else{
            FVector Seat=Landscape->SeatPosition(String(Car,TEXT("model")),bInBoot,String(Child(State,TEXT("drive")),TEXT("seat"))==TEXT("passenger"));
            Seat+=FVector(-12.*SeatRest,.75*CabinLean,-3.*SeatRest);
            if(!bInBoot&&FMath::Abs(Seat.Y)>10.){
                const double Side=Seat.Y>0.?1.:-1.;
                const double Back=FMath::Clamp((-FMath::Cos(VehicleLookYaw)+.08)*1.14,0.,1.);
                const double Open=FMath::Clamp(Number(Car,TEXT("windowOpen")),0.,1.);
                const double Lean=FMath::Clamp((Side*FMath::Sin(VehicleLookYaw)-.59)*2.65,0.,1.)*Open;
                // Pass the headrest on the inside. Lean out only through an open window.
                Seat+=FVector(SeatOffset+Back*6.,Side*(Lean*57.-Back*27.),Back*2.-Lean*2.);
            }
            Eye=Origin+FRotator(Number(Car,TEXT("pitch")),FMath::RadiansToDegrees(CarHeading),Number(Car,TEXT("roll"))).RotateVector(Seat);
        }
    }
    FRotator Rotation(Pitch + Drunk*FMath::Sin(ModelTime*1.41f)*2.2f, FMath::RadiansToDegrees(Heading)+Sway, Drunk*FMath::Sin(ModelTime*1.87f)*3.2f);
    if(bOverturned)Rotation.Pitch=-19.;
    else if(bDriving&&!bChase){
        Rotation.Roll+=CabinLean;
        Rotation.Pitch+=6.*SeatRest;
        if(Bool(Options,TEXT("bob")))Rotation.Pitch+=.64*Number(Car,TEXT("pitch"));
    }
    if(bPool){
        const int32 RoomIndex=int32(Number(Club,TEXT("parlor")));
        if(RoomIndex==1||RoomIndex==2){
            const double SilhouetteX=RoomIndex==1?10400.:9800.;
            Eye=FVector(SilhouetteX,46300.,Landscape->GroundAt(SilhouetteX,46300.)+255.);
        }else Eye=FVector(9872.,10500.,Landscape->GroundAt(9900.,10300.)+524.);
        Rotation=FRotator(-89.5,0.,0.);
    }else if(bFall){
        Eye+=FRotator(0.,FMath::RadiansToDegrees(Heading)+35.,0.).Vector()*275.;
        Rotation=(FVector(X,Y,Height-112.)-Eye).Rotation();
    }else if(bSelfie){
        Eye+=FRotator(0.,FMath::RadiansToDegrees(Heading),0.).Vector()*(GroupAt>0.?315.:135.)+FVector(0,0,GroupAt>0.?47.:24.);
        Rotation=(FVector(X,Y,Height-20.)-Eye).Rotation();
    }
    // Exposure changes affect the lens only, never the UI or the lights of other players.
    const auto FlatRoom=String(AvatarState,TEXT("flat"));
    const bool InsideNow=(!FlatRoom.IsEmpty()&&FlatRoom!=TEXT("hill"))||
        (X>9300.&&X<10700.&&Y>43600.&&Y<47000.)||(X>9600.&&X<10400.&&Y>48000.&&Y<49000.)||Bool(Child(State,TEXT("bath")),TEXT("inside"))||
        Bool(AvatarState,TEXT("pit"))||(Number(AvatarState,TEXT("x"))> -112.&&Number(AvatarState,TEXT("x"))< -103.&&
        Number(AvatarState,TEXT("z"))>59.&&Number(AvatarState,TEXT("z"))<68.);
    if(InsideNow!=bWasInside){EyeAdapt=InsideNow?-.52f:.22f;bWasInside=InsideNow;}
    EyeAdapt=FMath::FInterpTo(EyeAdapt,0.f,DeltaSeconds,2.4f);
    ApplyFilm();
    auto& Lens=ExpeditionCamera->GetCameraComponent()->PostProcessSettings;
    const float SnowHit=float(Number(AvatarState,TEXT("splashedSnow")));
    Lens.bOverride_ColorGain=true;
    const float Gain=1.f+EyeAdapt+.09f*SnowHit;
    Lens.ColorGain=FVector4(Gain,Gain,Gain+SnowHit*.05f,1.);
    Lens.bOverride_ColorOffset=true;Lens.ColorOffset=FVector4(.12*SnowHit,.15*SnowHit,.18*SnowHit,0.);
    if(bDriving&&!bChase&&Bool(Options,TEXT("bob"))){
        const double Tremble=Number(Car,TEXT("winterShake"));
        Eye.Z+=.69*Tremble*FMath::Sin(67.*ModelTime);
        Rotation.Roll+=.12*Tremble*FMath::Sin(53.*ModelTime);
    }
    ExpeditionCamera->SetActorLocationAndRotation(Eye,Rotation);
    SetControlRotation(Rotation);
    ExpeditionCamera->GetCameraComponent()->SetFieldOfView(bTelevision?15.f:bPool?90.f:bSelfie?72.f:bOptic?(String(State,TEXT("held"))==TEXT("field_zoom")?24.f:39.f):bDriving?(bChase?85.f:float(CabinFov)):bTable?90.f:83.f);
    if (HandLamp)
    {
        const bool bLamp = Bool(Child(State,TEXT("effects")),TEXT("lamp"));
        if (HandLamp->IsVisible() != bLamp) HandLamp->SetVisibility(bLamp);
    }
}

void AAlderController::MenuCamera()
{
    if (!ExpeditionCamera || !Landscape) return;
    FVector Eye(-6370.,-280.,0.), Look(-6980.,140.,0.);
    Eye.Z = Landscape->GroundAt(Eye.X,Eye.Y) + 165.;
    Look.Z = Landscape->GroundAt(Look.X,Look.Y) + 88.;
    ApplyFilm();
    ExpeditionCamera->GetCameraComponent()->PostProcessSettings.bOverride_ColorGain=false;
    ExpeditionCamera->GetCameraComponent()->PostProcessSettings.bOverride_ColorOffset=false;
    ExpeditionCamera->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
    ExpeditionCamera->GetCameraComponent()->SetFieldOfView(61.f);
    if (HandLamp) HandLamp->SetVisibility(false);
}

void AAlderController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsLocalController()) return;
#if WITH_DEV_AUTOMATION_TESTS
    if(bVehicleReview){ReviewTick(DeltaSeconds);return;}
#endif

    const double Now = FPlatformTime::Seconds();
    const double Elapsed = LastClock > 0. ? FMath::Max(0.,Now-LastClock) : 0.;
    LastClock = Now;
    // A sleeping laptop can wake without an application focus notification.
    // Back off across that suspension instead of simulating hours without input.
    TalkTick();
    if(GroupAt>0.){
        const int32 Left=FMath::CeilToInt(GroupAt-Now);
        if(!bPlayingSession||Panel!=TEXT("Play")){GroupAt=-1.;bSelfie=false;}
        else if(Left<=0){PhotoKey();GroupAt=-1.;}
        else if(Left!=LastCount){LastCount=Left;Tell(FString::Printf(TEXT("Снимок через %d"),Left),.96f);}
    }
    if (Panel == TEXT("Play") && Elapsed > 30.) OpenPanel(TEXT("Pause"));
    if (!Notice.IsEmpty() && Now > NoticeUntil) { Notice.Reset(); ++Revision; }
    if ((Panel == TEXT("Play")||InRoom()) && bPlayingSession && bRulesReady)
    {
        if(PressedAt>=0.&&Now-PressedAt>.34){PressedAt=-1.;ActionsKey();}
        const bool bInput=Panel==TEXT("Play");
        float MouseX = 0.f, MouseY = 0.f; if(bInput)GetInputMouseDelta(MouseX,MouseY);
        const auto Down = [this](const FKey& Key) { return Panel==TEXT("Play")&&IsInputKeyDown(Key) ? 1 : 0; };
        const double Look=MouseX*(bOptic?.00085:.0024)+(Down(EKeys::Right)-Down(EKeys::Left))*1.7*Elapsed;
        const bool bDriving=!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty();
        if(bDriving)VehicleLookYaw=FMath::UnwindRadians(VehicleLookYaw+Look);
        else Heading+=Look;
        Heading = FMath::UnwindRadians(Heading);
        Pitch = FMath::Clamp(Pitch + MouseY * (bOptic?.045:.13) + (Down(EKeys::PageUp)-Down(EKeys::PageDown))*60.*Elapsed,-75.,78.);
        const auto Forward = Num((Down(EKeys::W) || Down(EKeys::Up)) - (Down(EKeys::S) || Down(EKeys::Down)));
        const auto Strafe = Num(Down(EKeys::D) - Down(EKeys::A));
        const auto Sprint = Flag(Down(EKeys::LeftShift) || Down(EKeys::RightShift));
        const auto Crouch = Flag(bCrouched);
        if (JumpOffset > 0.f || JumpVelocity > 0.f) { JumpVelocity -= 980.f*DeltaSeconds; JumpOffset = FMath::Max(0.f,JumpOffset+JumpVelocity*DeltaSeconds); if(JumpOffset<=0.f)JumpVelocity=0.f; }
        if(IsGuest()){
            InterpolateRoom(Now);
            PendingMouseX=FMath::Clamp(PendingMouseX+MouseX,-450.f,450.f);
            PendingMouseY=FMath::Clamp(PendingMouseY+MouseY,-450.f,450.f);
            if(Now>=NextInput){
                NextInput=Now+1./30.;
                const int32 Bits=(Forward->AsNumber()>0?1:Forward->AsNumber()<0?2:0)
                    |(Strafe->AsNumber()>0?4:Strafe->AsNumber()<0?8:0)
                    |(Sprint->AsBool()?16:0)|(bInput&&bCrouched?32:0)|(Down(EKeys::SpaceBar)?64:0)|(Down(EKeys::LeftMouseButton)?128:0);
                ServerSendControls(++GuestInputSequence,Bits,float(Heading),PendingMouseX,PendingMouseY,float(Pitch));
                PendingMouseX=PendingMouseY=0.f;
            }
        }else{
            // A sleeping laptop must not replay minutes of stale steering.
            Call(TEXT("lifeTick"),{Forward,Strafe,Num(Heading),Sprint,Crouch,Num(FMath::Min(.25,Elapsed)),Flag(Down(EKeys::SpaceBar)),Num(MouseX),Num(MouseY),Flag(Down(EKeys::LeftMouseButton)),Num(Pitch)});
            bNeedsSave=true;
            if(!Refresh())return;
            if(InRoom())PublishRoom(Now);
        }
        if(InRoom()&&!bInput&&Now>=NextRoomUI){
            // Preserve drag operations, scrolling and text focus on static sheets.
            if(Panel==TEXT("Actions")||Panel==TEXT("Wheel")||Panel==TEXT("Phone")||Panel==TEXT("Map")||Panel==TEXT("Pause"))++Revision;
            NextRoomUI=Now+.5;
        }
        ModelTime = Number(State,TEXT("elapsed"));
        PositionCamera(DeltaSeconds);
        Landscape->Sync(State,DeltaSeconds);
        CabinMarks.Reset();
        TArray<FVector> Markers;
        const bool ShowControls=bDriving&&bCabinHints&&bInput&&
            (Pitch < -13.||Pitch>12.||FMath::Abs(VehicleLookYaw)>.29);
        const auto Target=TargetUnderCursor(ShowControls?&Markers:nullptr);
        if(!Markers.IsEmpty()){
            int32 W=0,H=0;GetViewportSize(W,H);
            for(const auto& P:Markers){
                FVector2D At;
                if(W>0&&H>0&&ProjectWorldLocationToScreen(P,At,true)&&At.X>12.&&At.Y>12.&&At.X<W-12.&&At.Y<H-12.)
                    CabinMarks.Add(FVector2D(At.X/W,At.Y/H));
            }
        }
        bNearKnob=false;
        if(bCabinHints&&Target&&Bool(Target,TEXT("control"))&&Field(Target,TEXT("wx"))){
            int32 W=0,H=0;GetViewportSize(W,H);
            FVector2D Point;
            if(W>0&&H>0&&ProjectWorldLocationToScreen(FVector(Number(Target,TEXT("wx")),Number(Target,TEXT("wy")),Number(Target,TEXT("wz"))),Point,true)){
                KnobUV=FVector2D(Point.X/W,Point.Y/H);
                bNearKnob=(KnobUV-FVector2D(.5,.5)).SizeSquared()<.016;
            }
        }
        ResolveTap(Target,InteractionHint);
        const FString Event = LatestEvent(State);
        if (!Event.IsEmpty() && Event != LastEvent) { LastEvent = Event; Tell(Event); }
        SaveTimer += Elapsed;
        if (SaveTimer >= 5.) { SaveTimer = 0.; SaveLife(); }
    }

    if (Soundscape && State)
    {
        SoundEvents();
        const FObj AvatarState = Child(State,TEXT("player"));
        const bool bField = Panel == TEXT("Play");
        const FString DriveId=String(Child(State,TEXT("drive")),TEXT("id"));
        FObj CurrentCar;
        const double X=Number(AvatarState,TEXT("x")),Z=Number(AvatarState,TEXT("z"));
        for(const auto& V:Array(Field(State,TEXT("vehicles")))){
            const auto Car=AsObject(V);
            if(String(Car,TEXT("id"))==DriveId){
                CurrentCar=Car;
                const int32 Impact=int32(Number(Car,TEXT("impact")));
                if(Impact>LastImpact)Soundscape->Interaction(TEXT("vehicle"),TEXT("impact"));
                LastImpact=Impact;
            }
            const double Horn=Number(Car,TEXT("hornAt"));
            if(Field(Car,TEXT("hornAt"))&&Horn>LastHorn&&FMath::Square(X-Number(Car,TEXT("x")))+FMath::Square(Z-Number(Car,TEXT("z")))<1600.){
                if(ModelTime-Horn<.4)Soundscape->Interaction(TEXT("vehicle"),TEXT("horn"));
                LastHorn=Horn;
            }
        }
        GlassLights(CurrentCar);
        RecorderTick(Now,CurrentCar);
        Soundscape->SetLevels(float(MotorLevel)*.01f,float(AmbienceLevel)*.01f,float(StationLevel)*.01f,IsInputKeyDown(EKeys::U));
        const float StationGain=Soundscape->Listener(State,Heading,bPlayingSession,bThirdPersonVehicle,(bField||InRoom())?float(StationLevel)*.01f:0.f);
        if(bField && bPlayingSession){
            FString Lyric=String(State,TEXT("chorus"));
            if(Lyric.IsEmpty() && StationGain>.16f && StationLevel>0 && bSoundOn)
                Lyric=String(State,TEXT("bulletin"));
            if(Lyric!=LastLyric){
                LastLyric=Lyric;
                if(!Lyric.IsEmpty() && NoticeUntil<=FPlatformTime::Seconds())Tell(Lyric,2.25f);
            }
        }
        if(bSoundOn){
            Soundscape->SetStation(ModelTime,(bField||InRoom())?StationGain*float(StationLevel)*.01f:0.f);
            Soundscape->LocalAcoustics(String(CurrentCar,TEXT("model")),String(CurrentCar,TEXT("surface")),
                Bool(CurrentCar,TEXT("windows"))||Bool(CurrentCar,TEXT("door_fl"))||Bool(CurrentCar,TEXT("door_fr")),
                Bool(Child(State,TEXT("bath")),TEXT("inside")),Number(CurrentCar,TEXT("throttle")));
            Soundscape->UpdateMix(String(State,TEXT("season")),String(State,TEXT("weather")),Number(State,TEXT("hour")),
                X,Z,false,bField&&Bool(AvatarState,TEXT("moving")),bField&&Bool(AvatarState,TEXT("sprinting")),!bPlayingSession,
                bPlayingSession&&CurrentCar.IsValid(),Number(CurrentCar,TEXT("speed")),Number(CurrentCar,TEXT("rpm")),
                Bool(CurrentCar,TEXT("ignition"))&&String(CurrentCar,TEXT("model"))!=TEXT("bike"));
        }
        Soundscape->Pump();
    }
    if(PrintAt>=0.&&Now>=PrintAt){PrintAt=-1.;CapturePrint();}
    ClipTick(Now);
}

void AAlderController::SoundEvents()
{
    if(!bPlayingSession)return;
    const auto Person=Child(State,TEXT("player"));
    const auto Bath=Child(State,TEXT("bath"));
    const auto Match=Child(State,AtTable()?TEXT("tennis"):TEXT("spectate"));
    const int32 Hits=int32(Number(Match,TEXT("hits"))), Bounces=int32(Number(Match,TEXT("bounces")));
    const double Steam=Number(Bath,TEXT("steam")), Wet=Number(Bath,TEXT("wet"));
    const double X=Number(Person,TEXT("x")),Z=Number(Person,TEXT("z"));
    if(FMath::Square(X-78.)+FMath::Square(Z+96.)<144.){
        if(Hits>LastHit)Soundscape->Interaction(TEXT("table"),TEXT("pingpong"));
        if(Bounces>LastBounce)Soundscape->Interaction(TEXT("table"),TEXT("bounce"));
    }
    if(FMath::Square(X-103.)+FMath::Square(Z+99.)<64.){
        if(Steam>LastSteam+.35)Soundscape->Interaction(TEXT("bath"),TEXT("steam"));
        if(Wet>LastWet+.3)Soundscape->Interaction(TEXT("bath"),TEXT("douse"));
    }
    LastHit=Hits;LastBounce=Bounces;LastSteam=Steam;LastWet=Wet;
    const auto Sound=Child(State,TEXT("natureSound"));
    if(Sound&&Number(Sound,TEXT("at"))>LastNature){
        LastNature=Number(Sound,TEXT("at"));
        Soundscape->NatureCall(String(Sound,TEXT("kind")),float(Number(Sound,TEXT("gain"))));
    }
    const auto EstateData=Child(State,TEXT("estate"));
    const double SplashAt=FMath::Max(Number(EstateData,TEXT("splash")),Number(EstateData,TEXT("shower")));
    if(SplashAt>=0&&SplashAt>LastDouse&&FMath::Square(X-103.)+FMath::Square(Z+99.)<324.){
        LastDouse=SplashAt;
        if(ModelTime-SplashAt<1.)Soundscape->Interaction(TEXT("bath"),TEXT("douse"));
    }
    Soundscape->RoadAudio(ModelTime,X,Z,String(State,TEXT("weather"))==TEXT("storm"));
    const auto Gesture=Child(State,TEXT("gesture"));
    const auto Kind=String(Gesture,TEXT("kind"));
    const double Start=Number(Gesture,TEXT("start"));
    if(!Kind.IsEmpty()&&Start!=LastGesture){
        Soundscape->Interaction(TEXT("gesture"),Kind);
        LastGesture=Start;
    }
}

void AAlderController::OnApplicationActive(bool bActive)
{
#if WITH_DEV_AUTOMATION_TESTS
    if(bVehicleReview)return;
#endif
    // Saving and opening the pause sheet stops elapsed wall time while the app is in the background.
    if (!bActive && Panel == TEXT("Play")) OpenPanel(TEXT("Pause"));
    LastClock = FPlatformTime::Seconds();
}

void AAlderController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopClip(false);
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().RemoveAll(this);
    TalkStop();
    DetachGuest();
    SaveLife();
    Model.Reset();
    Super::EndPlay(EndPlayReason);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "AlderVehicleReview.inl"
#endif
