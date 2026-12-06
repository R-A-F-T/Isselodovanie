#include "AlderController.h"
#include "AlderFinderSmoke.h"
#include "AlderLandscape.h"
#include "AlderSimulation.h"
#include "AlderSoundscape.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

namespace AlderControl
{
    using FObj = TSharedPtr<FJsonObject>;
    using FVal = TSharedPtr<FJsonValue>;
    FString Slot(int32 Index)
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
        return Index ? TEXT("AlderFallsNative_B") : TEXT("AlderFallsNative_A");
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
        return Number(Object, TEXT("version")) == 1 && (Status == TEXT("playing") || Status == TEXT("lost"))
            && Child(Object, TEXT("player")).IsValid() && Child(Object, TEXT("stats")).IsValid();
    }
}
using namespace AlderControl;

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
    if (!Definitions) { SetFailure(TEXT("Не удалось прочитать справочник долины.")); return; }
    ReadSlot();
    // The title camera looks into a live, freshly generated valley, without advancing or writing a save.
    if (!LoadLife(FString())) return;
    bRulesReady = bPreviewPristine = true;
    MenuCamera();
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
    for (int32 Index = 0; Index < 2; ++Index)
    {
        if (!UGameplayStatics::DoesSaveGameExist(Slot(Index), 0)) continue;
        const auto* Data = Cast<UAlderSave>(UGameplayStatics::LoadGameFromSlot(Slot(Index), 0));
        if (!Data || Data->Sequence < SaveSequence || !IsRun(Data->Snapshot)) continue;
        const auto CanResume = Call(TEXT("lifeCanContinue"), {Str(Data->Snapshot)});
        const bool bAlive = CanResume && CanResume->AsBool();
        // Keep a valid terminal record so an older alive slot cannot undo death.
        if (!bAlive)
        {
            FObj RawState;
            if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data->Snapshot), RawState)
                || String(RawState, TEXT("status")) != TEXT("lost")) continue;
        }
        SaveIndex = Index;
        SaveSequence = Data->Sequence;
        StoredRun = Data->Snapshot;
        bCanResume = bAlive;
    }
}

bool AAlderController::Refresh()
{
    const FObj Snapshot = AsObject(Call(TEXT("lifeSnapshot")));
    if (!Snapshot || !(State = Child(Snapshot, TEXT("state"))))
    {
        SetFailure(TEXT("Не удалось прочитать состояние экспедиции."));
        return false;
    }
    Objective = Child(Snapshot, TEXT("objective"));
    Nearest = Child(Snapshot, TEXT("near"));
    Actions = Array(Field(Snapshot, TEXT("actions")));
    return true;
}

bool AAlderController::LoadLife(const FString& Serialized)
{
    WorldData = AsObject(Call(TEXT("lifeStart"), {Str(Serialized)}));
    if (!WorldData) { SetFailure(TEXT("Долина не открылась.")); return false; }
    if (!Refresh()) return false;
    const uint32 NewSeed = static_cast<uint32>(Number(State, TEXT("seed")));
    if (!Landscape || BuiltSeed != NewSeed)
    {
        if (Landscape) Landscape->Destroy();
        Landscape = GetWorld()->SpawnActor<AAlderLandscape>();
        if (!Landscape) { SetFailure(TEXT("Не удалось создать ландшафт.")); return false; }
        BuiltSeed = NewSeed;
        Landscape->Build(WorldData, static_cast<int32>(BuiltSeed));
    }
    Landscape->Sync(State, 0.f);
    Call(TEXT("lifeSetSolids"),{MakeShared<FJsonValueArray>(Landscape->SolidObstacles())});
    return true;
}

void AAlderController::StartLife(bool bContinue)
{
    if (!bRulesReady || (bContinue && !bCanResume)) return;
    // The first new game can reuse the pristine title valley, including its mesh buffers.
    if ((bContinue || !bPreviewPristine) && !LoadLife(bContinue ? StoredRun : FString())) return;
    bPreviewPristine = false;
    bPlayingSession = true;
    bNeedsSave = true;
    ErrorText.Reset(); WaypointId.Reset();
    const auto Player = Child(State, TEXT("player"));
    Heading = Number(Player, TEXT("heading"));
    if (!bContinue)
    {
        const auto Target = Child(Objective, TEXT("target"));
        if (Target)
            Heading = FMath::Atan2(Number(Target, TEXT("x"))-Number(Player, TEXT("x")),
                Number(Player, TEXT("z"))-Number(Target, TEXT("z")));
    }
    Pitch = 0.; EyeBob = JumpOffset = JumpVelocity = 0.f; bCrouched = false; SaveTimer = 0.; ModelTime = 0.;
    CameraVehicleId.Reset(); VehicleLookYaw=0.; bThirdPersonVehicle=false;
    LastEvent = LatestEvent(State);
    PositionCamera(0.f);
    OpenPanel(TEXT("Play"));
    SaveLife();
    Tell(bContinue ? TEXT("Свободная игра продолжена.") : TEXT("ВАЗ рядом со стартом  •  E — сесть за руль  •  M — карта"), 6.f);
}

void AAlderController::SaveLife()
{
    if (!bPlayingSession || !bRulesReady || !bNeedsSave) return;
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
        Tell(TEXT("Не удалось записать журнал на диск."));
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
    if (NextPanel == TEXT("Title")) { ToTitle(); return; }
    if (!bPlayingSession && NextPanel != TEXT("Guide") && NextPanel != TEXT("Restart")) return;
    if (bPlayingSession && String(State,TEXT("status")) == TEXT("lost") &&
        NextPanel != TEXT("Lost") && NextPanel != TEXT("Restart")) return;
    if (NextPanel == TEXT("Guide")) GuideOrigin = Panel;
    if (NextPanel == TEXT("Bag")) Recipes = Array(Call(TEXT("lifeRecipes")));
    Panel = NextPanel;
    if (Panel != TEXT("Play")) SaveLife();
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
    SaveLife();
    bPlayingSession = false;
    Panel = TEXT("Title");
    Notice.Reset(); MenuCamera(); ApplyInputMode();
    ++Revision;
}

void AAlderController::Back()
{
    if (Panel == TEXT("Title") || Panel == TEXT("Lost")) return;
    if (Panel == TEXT("Guide"))
    {
        if (GuideOrigin == TEXT("Title")) ToTitle();
        else OpenPanel(GuideOrigin);
        return;
    }
    if (Panel == TEXT("Restart"))
    {
        if (!bPlayingSession) ToTitle();
        else OpenPanel(String(State, TEXT("status")) == TEXT("lost") ? FName(TEXT("Lost")) : FName(TEXT("Pause")));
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

TSharedPtr<FJsonObject> AAlderController::Perform(FString Kind, FString Id)
{
    if (!bPlayingSession || !bRulesReady || String(State,TEXT("status")) != TEXT("playing")) return nullptr;
    const FObj Answer = AsObject(Call(TEXT("lifeAction"), {Str(Kind), Str(Id)}));
    if (!Answer || !Refresh()) return nullptr;
    if (Bool(Answer, TEXT("ok")))
    {
        Soundscape->Interaction(Kind, Id);
        bNeedsSave = true;
    }
    LastEvent = LatestEvent(State);
    Tell(String(Answer, TEXT("message")));
    if (Panel == TEXT("Bag")) Recipes = Array(Call(TEXT("lifeRecipes")));
    if (Landscape) Landscape->Sync(State, 0.f);
    PositionCamera(0.f);
    if (String(State, TEXT("status")) == TEXT("lost")) OpenPanel(TEXT("Lost"));
    SaveLife();
    return Answer;
}

void AAlderController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent) return;
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AAlderController::Back);
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AAlderController::InteractKey);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &AAlderController::BagKey);
    InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AAlderController::MapKey);
    InputComponent->BindKey(EKeys::J, IE_Pressed, this, &AAlderController::JournalKey);
    InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AAlderController::SkillsKey);
    InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AAlderController::JumpKey);
    InputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &AAlderController::CrouchPressed);
    InputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &AAlderController::CrouchReleased);
    InputComponent->BindKey(EKeys::C, IE_Pressed, this, &AAlderController::CrouchPressed);
    InputComponent->BindKey(EKeys::C, IE_Released, this, &AAlderController::CrouchReleased);
    InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AAlderController::HornKey);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AAlderController::VehicleCameraKey);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AAlderController::RadioKey);
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &AAlderController::LightsKey);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AAlderController::WindowsKey);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AAlderController::UseHeldKey);
    InputComponent->BindKey(EKeys::G, IE_Pressed, this, &AAlderController::DropHeldKey);
    InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AAlderController::ActionsKey);
}

void AAlderController::InteractKey()
{
    if (Panel != TEXT("Play") || !Refresh()) return;
    const auto Target=Landscape->UseTarget(ExpeditionCamera->GetActorLocation(),ExpeditionCamera->GetActorForwardVector(),State);
    if(Target){const FString Action=String(Target,TEXT("action")),Id=String(Target,TEXT("id"));
        if(Action==TEXT("pickup"))ItemAction(TEXT("pickup"),Id);else DirectVehicle(Id,Action);return;}
    if (Actions.IsEmpty()) Tell(TEXT("Наведитесь на предмет или подойдите ближе."));
    else Perform(TEXT("interact"),FString());
}

void AAlderController::ActionsKey(){if(Panel==TEXT("Play")&&Refresh()&&!Actions.IsEmpty())OpenPanel(TEXT("Actions"));}
void AAlderController::DirectVehicle(FString Id,FString Part)
{
    if(Panel!=TEXT("Play"))return;
    const FObj Answer=AsObject(Call(TEXT("lifeVehicleAction"),{Str(Id),Str(Part)}));
    if(!Answer||!Refresh())return;Tell(String(Answer,TEXT("message")));
    if(Bool(Answer,TEXT("ok"))){bNeedsSave=true;Landscape->Sync(State,.016f);PositionCamera(0);SaveLife();}
}
void AAlderController::ItemAction(FString Command,FString Id)
{
    if(!bPlayingSession)return;
    const FObj Answer=AsObject(Call(TEXT("lifeItemAction"),{Str(Command),Str(Id)}));
    if(!Answer||!Refresh())return;Tell(String(Answer,TEXT("message")));
    if(Bool(Answer,TEXT("ok"))){bNeedsSave=true;Landscape->Sync(State,.016f);Soundscape->Interaction(Command,Id);SaveLife();}++Revision;
}
void AAlderController::UseHeldKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("use"));}
void AAlderController::DropHeldKey(){if(Panel==TEXT("Play"))ItemAction(TEXT("drop"));}
void AAlderController::RadioKey(){if(Panel==TEXT("Play"))Tell(Soundscape->ToggleRadio(!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()));}
void AAlderController::LightsKey(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("lights"));}
void AAlderController::WindowsKey(){DirectVehicle(String(Child(State,TEXT("drive")),TEXT("id")),TEXT("windows"));}
void AAlderController::ImportMusic(){Tell(Soundscape->ImportRadio(),8.f);LastClock=FPlatformTime::Seconds();}
void AAlderController::OpenMusicFolder(){Soundscape->OpenMusicFolder();}

void AAlderController::JumpKey()
{
    if (Panel != TEXT("Play") || JumpOffset > .01f || FMath::Abs(JumpVelocity) > .01f || !String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty()) return;
    JumpVelocity = 390.f;
}
void AAlderController::CrouchPressed() { if (Panel == TEXT("Play")) bCrouched = true; }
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
    if (!bPlayingSession || Panel == TEXT("Lost") || Panel == TEXT("Restart") || Panel == TEXT("Settled")) return;
    OpenPanel(Panel == Target ? FName(TEXT("Play")) : Target);
}
void AAlderController::BagKey() { TogglePanel(TEXT("Bag")); }
void AAlderController::MapKey() { TogglePanel(TEXT("Map")); }
void AAlderController::JournalKey() { TogglePanel(TEXT("Journal")); }
void AAlderController::SkillsKey() { TogglePanel(TEXT("Skills")); }

void AAlderController::PositionCamera(float DeltaSeconds)
{
    if (!ExpeditionCamera || !Landscape) return;
    const FObj Player = Child(State, TEXT("player"));
    if (!Player) return;
    // North is Unreal +X and east is +Y. Simulation z increases to the south.
    const double X = -100. * Number(Player, TEXT("z"));
    const double Y =  100. * Number(Player, TEXT("x"));
    const float TargetBob = Bool(Player, TEXT("moving")) ? 1.f : 0.f;
    EyeBob = DeltaSeconds > 0.f ? FMath::FInterpTo(EyeBob,TargetBob,DeltaSeconds,7.f) : 0.f;
    const FString DriveId=String(Child(State,TEXT("drive")),TEXT("id"));
    FObj Car;
    for(const auto& V:Array(Field(State,TEXT("vehicles")))){const FObj Candidate=AsObject(V);if(String(Candidate,TEXT("id"))==DriveId){Car=Candidate;break;}}
    const bool bDriving=Car.IsValid();
    if(CameraVehicleId!=DriveId){
        if(bDriving){VehicleLookYaw=0.;Pitch=-10.;bThirdPersonVehicle=false;JumpOffset=JumpVelocity=0.f;}
        CameraVehicleId=DriveId;
    }
    const float Stance = bCrouched ? 104.f : 167.f;
    const float Drunk = FMath::Clamp(float(Number(Child(State,TEXT("stats")),TEXT("intoxication")) / 100.),0.f,1.f);
    const float Height = Landscape->GroundAt(X,Y) + Stance + JumpOffset + 1.7f * EyeBob * FMath::Sin(ModelTime * 10.4);
    const float Sway = Drunk * FMath::Sin(ModelTime*2.15f) * 4.5f;
    FVector Eye(X,Y,Height);
    if(bDriving){
        const double CarHeading=Number(Car,TEXT("heading"));
        Heading=FMath::UnwindRadians(CarHeading+VehicleLookYaw);
        const FVector Origin(-100.*Number(Car,TEXT("z")),100.*Number(Car,TEXT("x")),Landscape->GroundAt(X,Y));
        if(bThirdPersonVehicle){
            Eye=Origin-FRotator(Pitch,FMath::RadiansToDegrees(Heading),0).Vector()*550.+FVector(0,0,100.);
            Eye.Z=FMath::Max(Eye.Z,double(Landscape->GroundAt(Eye.X,Eye.Y)+55.));
        }else{
            const bool bLada=String(Car,TEXT("model"))==TEXT("lada");
            FVector Seat=bLada?FVector(17.,-32.5,116.):String(Car,TEXT("model"))==TEXT("skyline")?FVector(5.,35.,118.):FVector(18.,-40.,String(Car,TEXT("model"))==TEXT("uaz")?166.:134.);
            Seat.Z*=.92+.08*FMath::Clamp(Number(Car,TEXT("health"))/100.,0.,1.);
            Eye=Origin+FRotator(0,FMath::RadiansToDegrees(CarHeading),0).RotateVector(Seat);
        }
    }
    const FRotator Rotation(Pitch + Drunk*FMath::Sin(ModelTime*1.41f)*2.2f, FMath::RadiansToDegrees(Heading)+Sway, Drunk*FMath::Sin(ModelTime*1.87f)*3.2f);
    ExpeditionCamera->SetActorLocationAndRotation(Eye,Rotation);
    SetControlRotation(Rotation);
    ExpeditionCamera->GetCameraComponent()->SetFieldOfView(bDriving?(bThirdPersonVehicle?85.f:94.f):83.f);
    if (HandLamp)
    {
        const bool bLamp = Bool(Child(State,TEXT("effects")),TEXT("lamp"));
        if (HandLamp->IsVisible() != bLamp) HandLamp->SetVisibility(bLamp);
    }
}

void AAlderController::MenuCamera()
{
    if (!ExpeditionCamera || !Landscape) return;
    // Northeast view: the lake, rust-red trestle and mill fall on three depth planes.
    FVector Eye(-6000.,-6700.,0.), Look(3200.,1800.,0.);
    Eye.Z = Landscape->GroundAt(Eye.X,Eye.Y) + 2800.;
    Look.Z = Landscape->GroundAt(Look.X,Look.Y) + 530.;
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
    if (Panel == TEXT("Play") && Elapsed > 30.) OpenPanel(TEXT("Pause"));
    if (!Notice.IsEmpty() && Now > NoticeUntil) { Notice.Reset(); ++Revision; }
    if (Panel == TEXT("Play") && bPlayingSession && bRulesReady)
    {
        float MouseX = 0.f, MouseY = 0.f; GetInputMouseDelta(MouseX,MouseY);
        const auto Down = [this](const FKey& Key) { return IsInputKeyDown(Key) ? 1 : 0; };
        const double Look=MouseX*.0024+(Down(EKeys::Right)-Down(EKeys::Left))*1.7*Elapsed;
        const bool bDriving=!String(Child(State,TEXT("drive")),TEXT("id")).IsEmpty();
        if(bDriving)VehicleLookYaw=FMath::Clamp(VehicleLookYaw+Look,-1.92,1.92);
        else Heading+=Look;
        Heading = FMath::UnwindRadians(Heading);
        Pitch = FMath::Clamp(Pitch + MouseY * .13 + (Down(EKeys::PageUp)-Down(EKeys::PageDown))*60.*Elapsed,-75.,78.);
        const auto Forward = Num((Down(EKeys::W) || Down(EKeys::Up)) - (Down(EKeys::S) || Down(EKeys::Down)));
        const auto Strafe = Num(Down(EKeys::D) - Down(EKeys::A));
        const auto Sprint = Flag(Down(EKeys::LeftShift) || Down(EKeys::RightShift));
        const auto Crouch = Flag(bCrouched);
        if (JumpOffset > 0.f || JumpVelocity > 0.f) { JumpVelocity -= 980.f*DeltaSeconds; JumpOffset = FMath::Max(0.f,JumpOffset+JumpVelocity*DeltaSeconds); if(JumpOffset<=0.f)JumpVelocity=0.f; }
        // lifeTick caps one step at 0.5s. Retain all active wall time even on a slow frame.
        for (double Left = Elapsed; Left > 0.; Left -= .5)
            Call(TEXT("lifeTick"),{Forward,Strafe,Num(Heading),Sprint,Crouch,Num(FMath::Min(.5,Left)),Flag(Down(EKeys::SpaceBar))});
        bNeedsSave = true;
        if (!Refresh()) return;
        ModelTime = Number(State,TEXT("elapsed"));
        PositionCamera(DeltaSeconds);
        Landscape->Sync(State,DeltaSeconds);
        const auto Target=Landscape->UseTarget(ExpeditionCamera->GetActorLocation(),ExpeditionCamera->GetActorForwardVector(),State);
        InteractionHint=Target?String(Target,TEXT("label")):String(Nearest,TEXT("name"));
        const FString Event = LatestEvent(State);
        if (!Event.IsEmpty() && Event != LastEvent) { LastEvent = Event; Tell(Event); }
        SaveTimer += Elapsed;
        if (String(State,TEXT("status")) == TEXT("lost")) OpenPanel(TEXT("Lost"));
        else if (SaveTimer >= 5.) { SaveTimer = 0.; SaveLife(); }
    }

    if (Soundscape && State)
    {
        const FObj Player = Child(State,TEXT("player"));
        const bool bField = Panel == TEXT("Play");
        bool bThreat = false;
        for (const auto& Value : Array(Field(State,TEXT("animals"))))
        {
            const FString Behavior = String(AsObject(Value),TEXT("mode"));
            if (Behavior == TEXT("chase") || Behavior == TEXT("charge")) { bThreat = true; break; }
        }
        const FString DriveId=String(Child(State,TEXT("drive")),TEXT("id"));double VehicleSpeed=0.,Rpm=850.;VehicleStatus.Reset();
        for(const auto& V:Array(Field(State,TEXT("vehicles")))){const FObj Car=AsObject(V);if(String(Car,TEXT("id"))==DriveId){VehicleSpeed=Number(Car,TEXT("speed"));Rpm=Number(Car,TEXT("rpm"));
            const int Gear=int(Number(Car,TEXT("gear"))),Impact=int(Number(Car,TEXT("impact")));
            VehicleStatus=FString::Printf(TEXT("%d км/ч   %s   %d об/мин   Авто %d%%"),FMath::RoundToInt(FMath::Abs(VehicleSpeed)*3.6),*(Gear<0?FString(TEXT("R")):Gear==0?FString(TEXT("N")):TEXT("D")+FString::FromInt(Gear)),FMath::RoundToInt(Rpm),int(Number(Car,TEXT("health"))));
            if(Impact>LastImpact)Soundscape->Interaction(TEXT("vehicle"),TEXT("impact"));LastImpact=Impact;break;}}
        if(bSoundOn)Soundscape->UpdateMix(String(State,TEXT("season")),String(State,TEXT("weather")),Number(State,TEXT("hour")),
            Number(Player,TEXT("x")),Number(Player,TEXT("z")),bThreat && bField,bField && Bool(Player,TEXT("moving")),
            bField && Bool(Player,TEXT("sprinting")),!bPlayingSession,!DriveId.IsEmpty(),VehicleSpeed,Rpm);
        Soundscape->Pump();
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
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().RemoveAll(this);
    SaveLife();
    Model.Reset();
    Super::EndPlay(EndPlayReason);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "AlderVehicleReview.inl"
#endif
