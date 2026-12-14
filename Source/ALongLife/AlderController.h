#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "Dom/JsonObject.h"
#include "AlderController.generated.h"

class ACameraActor;
class USpotLightComponent;
class AAlderLandscape;
class UAlderSoundscape;
class FAlderSimulation;
struct FAlderCameraClip;
struct FAlderDashcam;

UCLASS()
class ALONGLIFE_API UAlderSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) FString Snapshot;
    UPROPERTY(SaveGame) int64 Sequence = 0;
};

UCLASS()
class ALONGLIFE_API AAlderController : public APlayerController
{
    GENERATED_BODY()
public:
    AAlderController();

    // Read-only view for Slate. All mutations go through the simulation bridge.
    bool bPlayingSession = false, bCanResume = false, bSoundOn = true, bRulesReady = false;
    FString ErrorText, Notice, WaypointId;
    FString InteractionHint, VehicleStatus;
    bool bHideHUD=false, bNearKnob=false;
    int32 Quality=1, PixelMode=2;
    bool bIndieLook=true;
    void ApplyLook(bool bEnabled,int32 Pixels);
    FVector2D KnobUV=FVector2D::ZeroVector;
    TSharedPtr<FJsonObject> FocusTarget;
    FString Lesson;
    void ContinueLesson();
    void ApplyPreset(int32 Choice);
    void WheelSelect(int32 Index);
    FString HandHint()const;
    void StartGroupPhoto();
    bool bRecorder=false,bFilm=true;
    int32 VignetteLevel=2;
    float EyeAdapt=0.f;
    bool bWasInside=false;
    void SnapPrint();
    void ApplyFilm();
    FName Panel = TEXT("Title");
    int32 Revision = 0;
    TSharedPtr<FJsonObject> State, WorldData, Definitions, Objective, Nearest;
    TArray<TSharedPtr<FJsonValue>> Actions;

    void StartLife(bool bContinue);
    void OpenPanel(FName NextPanel);
    void Back();
    void ToTitle();
    void ToggleSound();
    int32 StationLevel=100, MotorLevel=100, AmbienceLevel=100;
    int32 CabinFov=94, SeatOffset=0;
    bool bCabinHints=true;
    TArray<FVector2D> CabinMarks, GlassPoints;
    FVector2D DialPosition=FVector2D::ZeroVector;
    float DialReflection=0.f,DialSpeed=0.f,GlassGlare=0.f;
    void GlassLights(const TSharedPtr<FJsonObject>& Ride);
    void CyclePreference(FName Option);
    void CentreLook();
    void ClutchPressed();
    void ClutchReleased();
    void GearUp();
    void GearDown();
    void GearInput(const TCHAR* Command);
    bool bClutchHeld=false;
    void CycleStationLevel();
    void SetWaypoint(FString Id);
    TSharedPtr<FJsonObject> Perform(FString Kind, FString Id);
    void SaveLife();
    void ItemAction(FString Command,FString Id=FString());
    void HostGame();
    void JoinGame(FString Address);
    void LeaveGame();
    bool InRoom() const;
    bool IsGuest() const;
    void ImportMusic();
    void OpenMusicFolder();

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    // TSharedPtr accepts an incomplete type here; the VM is created and released on the game thread.
    TSharedPtr<FAlderSimulation> Model;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> ExpeditionCamera;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> HandLamp;
    UPROPERTY(Transient) TObjectPtr<AAlderLandscape> Landscape;
    UPROPERTY() TObjectPtr<UAlderSoundscape> Soundscape;
    FString StoredRun, LastEvent, LastLyric;
    FName GuideOrigin = TEXT("Title");
    int64 SaveSequence = 0;
    uint32 BuiltSeed = 0;
    int32 SaveIndex = 0;
    bool bPreviewPristine = false, bNeedsSave = false, bCrouched = false;
    bool bThirdPersonVehicle = false;
    FString CameraVehicleId;
    double VehicleLookYaw = 0.;
    float CabinLean = 0.f, SlipLook = 0.f, SeatRest = 0.f;
    int32 LastImpact=0;
    double Heading = 0.0, Pitch = 0.0, LastClock = 0.0, SaveTimer = 0.0, NoticeUntil = 0.0, ModelTime = 0.0;
    float EyeBob = 0.0f, JumpOffset = 0.0f, JumpVelocity = 0.0f;

    TSharedPtr<FJsonValue> Call(const FString& Name, const TArray<TSharedPtr<FJsonValue>>& Arguments = {});
    bool LoadLife(const FString& Serialized);
    bool Refresh();
    bool AcceptSnapshot(const TSharedPtr<FJsonObject>& Snapshot);
    bool AtTable() const;
    bool Seated() const;
    TSharedPtr<FJsonObject> TargetUnderCursor(TArray<FVector>* Markers=nullptr) const;
    void ApplyFrameLimit(int32 Target);
    int32 FrameLimit=0, GuestFrameLimit=60;
    bool bAtTable=false, bInFlatRoom=false, bOnBench=false;
    int32 LastHit=0, LastBounce=0;
    double LastSteam=0., LastWet=0., LastGesture=-1., LastHorn=-1.;
    void SoundEvents();
    // LAN rooms run one simulation on the listen host. Only the owning
    // connection can submit input for this controller.
    AAlderController* ListenHost() const;
    FString PeerId;
    bool bWaitingForAck=false, bGuestDirty=false;
    double NextSnapshot=0., NextInput=0., NextRoomUI=0., NextCommand=0.;
    int32 GuestInputSequence=0, ReceivedSequence=-1;
    void PublishRoom(double Now);
    // Remote poses interpolate between acknowledgements while local mouse look stays immediate.
    struct FRoomPose
    {
        TSharedPtr<FJsonObject> Object;
        FVector From,To;
    };
    TArray<FRoomPose> RoomPoses;
    TArray<uint8> RoomBytes;
    double PoseStart=0.,PoseDuration=.05;
    void InterpolateRoom(double Now);
    void DetachGuest();
    UFUNCTION(Server,Reliable) void ServerEnterRoom();
    UFUNCTION(Server,Unreliable) void ServerSendControls(int32 Sequence, int32 Bits, float Yaw, float DX, float DY, float Elevation);
    UFUNCTION(Server,Reliable) void ServerRequestAction(const FString& Kind, const FString& A, const FString& B);
    UFUNCTION(Client,Reliable) void ClientRoomSnapshot(const TArray<uint8>& Part, int32 RawSize, bool bFirstChunk, bool bFinalChunk);
    UFUNCTION(Client,Reliable) void ClientActionResult(bool bOk,const FString& Message);
    UFUNCTION(Server,Reliable) void ServerRoomAck();
    void ReadSlot();
    void SetFailure(const FString& Message);
    void Tell(const FString& Message, float Seconds = 4.5f);
    void ApplyInputMode();
    void PositionCamera(float DeltaSeconds);
    void MenuCamera();
    void OnApplicationActive(bool bActive);
    enum class ETap { None, Aim, Hand, List, Nearby, Blocked };
    ETap ResolveTap(const TSharedPtr<FJsonObject>& Target,FString& Label) const;
    void InteractKey();
    void BeginUse();
    void EndUse();
    void InspectKey();
    void StopInspect();
    void PhoneKey();
    void PhotoKey();
    TSharedPtr<FAlderCameraClip> CameraClip;
    TSharedPtr<FAlderDashcam> Dashcam;
    double PrintAt=-1.;
    void RecorderTick(double Now,const TSharedPtr<FJsonObject>& Car);
    void CapturePrint();
    void RecordKey();
    void ClipTick(double Now);
    void StopClip(bool bNotify=true,bool bInterrupted=false);
    void SelfieKey();
    void SlotFive();
    bool InActivity() const;
    bool IsOptical() const;
    void UseWorldTarget(const TSharedPtr<FJsonObject>& Target);
    TSet<FString> SeenLessons;
    FString LessonKind, LessonA, LessonB;
    bool OfferLesson(const FString& Topic,const FString& Kind,const FString& A,const FString& B);
    void NextSlot(); void PrevSlot(); void CycleSlot(int32 Direction);
    void LeftSignal(); void RightSignal(); void HelpKey(); void ToggleHUD();
    double GroupAt=-1.;
    int32 LastCount=0;
    bool bOptic=false, bSelfie=false, bFishing=false;
    double PressedAt=-1.,NextPhoto=0.,LastNature=-1.,LastDouse=-1.;
    float PendingMouseX=0.f,PendingMouseY=0.f;
    void JumpKey();
    void CrouchPressed();
    void CrouchReleased();
    void HornKey();
    void VehicleCameraKey();
    void RadioKey();
    void LightsKey();
    void WindowsKey();
    void UseHeldKey();
    void DropHeldKey();
    void ActionsKey();
    void DirectVehicle(FString Id,FString Part);
#if WITH_DEV_AUTOMATION_TESTS
    bool bVehicleReview=false;
    int32 ReviewStage=0;
    double ReviewClock=0;
    void ReviewVehicle(const FString& Id);
    void ReviewTick(float Dt);
#endif
    void BagKey();
    void MapKey();
    void TennisKey();
    void PlaceKey();
    void AshKey();
    void StubKey();
    void GiveKey();
    void TalkStart();
    void TalkStop();
    void TalkTick();
    void* MicSession=nullptr;
    double VoiceWindow=0.;
    int32 VoiceFrames=0;
    UFUNCTION(Server,Unreliable) void ServerVoice(const TArray<uint8>& Packet);
    UFUNCTION(Client,Unreliable) void ClientVoice(const FString& Speaker,const TArray<uint8>& Packet,float Gain);
    void RecoverKey();
    void SlotOne(); void SlotTwo(); void SlotThree(); void SlotFour();
    void UseSlot(const TCHAR* Id);
    void TogglePanel(FName Target);
};
