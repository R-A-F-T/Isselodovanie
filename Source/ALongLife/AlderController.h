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
    FName Panel = TEXT("Title");
    int32 Revision = 0;
    TSharedPtr<FJsonObject> State, WorldData, Definitions, Objective, Nearest;
    TArray<TSharedPtr<FJsonValue>> Actions, Recipes;

    void StartLife(bool bContinue);
    void OpenPanel(FName NextPanel);
    void Back();
    void ToTitle();
    void ToggleSound();
    void SetWaypoint(FString Id);
    TSharedPtr<FJsonObject> Perform(FString Kind, FString Id);
    void SaveLife();
    void ItemAction(FString Command,FString Id=FString());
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
    FString StoredRun, LastEvent;
    FName GuideOrigin = TEXT("Title");
    int64 SaveSequence = 0;
    uint32 BuiltSeed = 0;
    int32 SaveIndex = 0;
    bool bPreviewPristine = false, bNeedsSave = false, bCrouched = false;
    bool bThirdPersonVehicle = false;
    FString CameraVehicleId;
    double VehicleLookYaw = 0.;
    int32 LastImpact=0;
    double Heading = 0.0, Pitch = 0.0, LastClock = 0.0, SaveTimer = 0.0, NoticeUntil = 0.0, ModelTime = 0.0;
    float EyeBob = 0.0f, JumpOffset = 0.0f, JumpVelocity = 0.0f;

    TSharedPtr<FJsonValue> Call(const FString& Name, const TArray<TSharedPtr<FJsonValue>>& Arguments = {});
    bool LoadLife(const FString& Serialized);
    bool Refresh();
    void ReadSlot();
    void SetFailure(const FString& Message);
    void Tell(const FString& Message, float Seconds = 4.5f);
    void ApplyInputMode();
    void PositionCamera(float DeltaSeconds);
    void MenuCamera();
    void OnApplicationActive(bool bActive);
    void InteractKey();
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
    void JournalKey();
    void SkillsKey();
    void TogglePanel(FName Target);
};
