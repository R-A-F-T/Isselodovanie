#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AlderSoundscape.generated.h"

class USoundWaveProcedural;
class UAudioComponent;
class USoundBase;
class UMediaPlayer;
class UMediaSoundComponent;

UCLASS()
class ALONGLIFE_API UAlderSoundscape : public UActorComponent
{
    GENERATED_BODY()
public:
    void SetEnabled(bool bNewValue);
    void UpdateMix(const FString& Season, const FString& Weather, double Hour, double X, double Z, bool bDanger, bool bMoving, bool bSprinting, bool bMenu, bool bDriving, double VehicleSpeed, double Rpm=850);
    void Interaction(const FString& Kind, const FString& Id);
    void Pump();
    FString ToggleRadio(bool bDriving);
    FString ImportRadio();
    void OpenMusicFolder();
    static FString MusicDirectory();
    FString RadioTrack;
    UFUNCTION() void RadioEnded();
    UFUNCTION() void RadioFailed(FString Url);
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Wave;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Source;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> MotorSource;
    UPROPERTY(Transient) TObjectPtr<USoundBase> MotorSound;
    UPROPERTY(Transient) TObjectPtr<USoundBase> TennisSound;
    UPROPERTY(Transient) TObjectPtr<UMediaPlayer> RadioPlayer;
    UPROPERTY(Transient) TObjectPtr<UMediaSoundComponent> RadioSource;
    TArray<FString> Tracks;
    int32 TrackIndex=0;
    bool bRadioWanted=false;
    void* MacRadio=nullptr;
    void PlayRadioTrack();
    bool bAudible = false, bNight = false, bCold = false, bThreat = false, bWalk = false, bRun = false, bEngine = false;
    int32 Region = 0, Quarter = 0, NoteIndex = 0;
    float RainTarget = 0.0f, WindTarget = .3f, Rain = 0.f, Wind = 0.f, Bed = 0.f, River = 0.f;
    float Strike = 0.f, StrikeHz = 0.f, Step = 0.f, MusicAmp = 0.f, PitchHz = 164.f, Water = 0.f, Engine = 0.f, EngineHz = 45.f, Horn = 0.f;
    double Clock = 0., NextNote = .45, NextStep = 0., VoicePhase = 0., BellPhase = 0., OverPhase = 0.;
    uint32 NoiseState = 887219u;
    void RenderBlock(TArray<int16>& Out);
};
