#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AlderSoundscape.generated.h"

struct FAlderAcoustics;
class FJsonObject;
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
    void SetLevels(float MotorLevel,float AmbienceLevel,float RadioLevel,bool bTransmitting=false);
    float Listener(const TSharedPtr<FJsonObject>& State,double Heading,bool bPlaying,bool bThird,float Level);
    void UpdateMix(const FString& Season, const FString& Weather, double Hour, double X, double Z, bool bDanger, bool bMoving, bool bSprinting, bool bMenu, bool bDriving, double VehicleSpeed, double Rpm=850, bool bIgnition=true);
    void NatureCall(const FString& Kind,float Gain);
    void RoadAudio(double Time,double X,double Z,bool bStorm);
    void QueueVoice(const FString& Speaker,const TArray<uint8>& Packet,float Gain);
    void Interaction(const FString& Kind, const FString& Id);
    void LocalAcoustics(const FString& Model,const FString& Surface,bool bOpen,bool bInside,double Throttle);
    void SetStation(double Time,float Gain);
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
    TSharedPtr<FAlderAcoustics> Mix;
    TArray<FString> Tracks;
    TArray<int16> Samples;
    int32 TrackIndex=0;
    bool bRadioWanted=false;
    void* MacRadio=nullptr;
    void PlayRadioTrack();
    bool bAudible = false, bNight = false, bCold = false, bThreat = false, bWalk = false, bRun = false, bEngine = false;
    int32 Region = 0, Quarter = 0, NoteIndex = 0;
    float RainTarget = 0.0f, WindTarget = .3f, Rain = 0.f, Wind = 0.f, Bed = 0.f, River = 0.f;
    float Strike = 0.f, StrikeHz = 0.f, Step = 0.f, MusicAmp = 0.f, PitchHz = 164.f, Water = 0.f, Engine = 0.f, Horn = 0.f;
    double Clock = 0., NextNote = .45, NextStep = 0., VoicePhase = 0., BellPhase = 0., OverPhase = 0.;
    float Outside=1.f, Tyre=0.f, Load=0.f;
    float Crash=0.f, Mist=0.f, Splash=0.f, Click=0.f, Breath=0.f;
    float MotorTarget=1.f, AmbienceTarget=1.f, MusicTarget=1.f;
    double StationClock=-1., StationRate=1.;
    float StationLevel=0.f, StationTarget=0.f;
    struct FTalker {
        FString Name;
        double Last=-10.;
        TArray<float> Samples;
        int32 Cursor=0;
    };
    FTalker Talkers[3];
    int32 CallType=0;
    float CallAge=0.f,CallGain=0.f,Thunder=0.f,Rail=0.f;
    double LastThunder=-1.;
    uint32 NoiseState = 887219u;
    void RenderBlock(TArray<int16>& Out);
};
