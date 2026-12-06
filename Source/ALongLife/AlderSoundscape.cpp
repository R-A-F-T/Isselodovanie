#include "AlderSoundscape.h"
#include "AlderRadioMac.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#endif

namespace AlderMix
{
    // One procedural mono stream. The short queue avoids lag between a surface change and the next step.
    constexpr int32 Rate = 24000;
    constexpr int32 Block = 768;
    constexpr double Tau = 6.283185307179586;
    enum EPlace { Wood, Shore, Mill, Town, Cover };
    constexpr int32 Motifs[][6] = {
        {0, 7, 3, 10, 7, 2},  {0, 5, 9, 7, 2, 5},  {0, 7, 14, 11, 7, 4},
        {0, 3, 7, 2, 10, 5},  {0, 7, 12, 3, 10, 5}
    };
}

void UAlderSoundscape::SetEnabled(bool bNewValue)
{
    bAudible = bNewValue;
    if (!Source && bAudible)
    {
        Wave = NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(AlderMix::Rate);
        Wave->NumChannels = 1;
        Wave->Duration = INDEFINITELY_LOOPING_DURATION;
        Wave->bLooping = false;
        Source = NewObject<UAudioComponent>(GetOwner());
        Source->bAutoActivate = false;
        Source->bAutoDestroy = false;
        Source->bIsUISound = true;
        Source->SetVolumeMultiplier(.68f);
        Source->SetSound(Wave);
        Source->RegisterComponent();
        MotorSound = LoadObject<USoundBase>(nullptr,TEXT("/Game/Alder/Audio/S_V8Engine.S_V8Engine"));
        TennisSound = LoadObject<USoundBase>(nullptr,TEXT("/Game/Alder/Audio/S_TennisHit.S_TennisHit"));
        if(MotorSound){MotorSource=NewObject<UAudioComponent>(GetOwner());MotorSource->bAutoActivate=false;MotorSource->bAutoDestroy=false;MotorSource->bIsUISound=false;MotorSource->SetSound(MotorSound);MotorSource->SetVolumeMultiplier(.116f);MotorSource->RegisterComponent();}
    }
    if (!Source) return;
    if (!bAudible)
    {
        Source->Stop();
        if(MotorSource)MotorSource->Stop();
        if(RadioPlayer)RadioPlayer->Pause();
#if PLATFORM_MAC
        AlderMacRadio::SetPlaying(MacRadio,false);
#endif
        Wave->ResetAudio();
    }
    else
    {
        Pump();
        Source->Play();
    }
}

void UAlderSoundscape::UpdateMix(const FString& Season,const FString& Weather,double Hour,double X,double Z,
    bool bDanger,bool bMoving,bool bSprinting,bool bMenu,bool bDriving,double VehicleSpeed,double Rpm)
{
    using namespace AlderMix;
    bNight = Hour < 6. || Hour >= 20.;
    Quarter = Season == TEXT("summer") ? 1 : Season == TEXT("autumn") ? 2 : Season == TEXT("winter") ? 3 : 0;
    bCold = Quarter == 3;
    bWalk = bMoving&&!bDriving; bRun = bSprinting; bThreat = bDanger;
    bEngine = bDriving; EngineHz = 43.f + FMath::Abs(float(VehicleSpeed))*4.2f;
    if(MotorSource){
        if(bDriving&&!MotorSource->IsPlaying())MotorSource->Play();else if(!bDriving&&MotorSource->IsPlaying())MotorSource->Stop();
        MotorSource->SetPitchMultiplier(FMath::Clamp(.65f+float(Rpm)/6500.f,.72f,1.5f));
        MotorSource->SetVolumeMultiplier(.2f*(.38f+FMath::Min(.34f,FMath::Abs(float(VehicleSpeed))*.018f)));
    }
    if(RadioPlayer){if(bDriving&&bRadioWanted&&bAudible){if(RadioPlayer->IsPaused())RadioPlayer->Play();}else if(RadioPlayer->IsPlaying())RadioPlayer->Pause();}
#if PLATFORM_MAC
    AlderMacRadio::SetPlaying(MacRadio,bDriving&&bRadioWanted&&bAudible);
#endif
    if (bMenu) Region = Cover;
    else if (X > 25. && Z < -24.) Region = Town;
    else if (X < -24. && Z < -7.) Region = Mill;
    else if (FMath::Square((X+48.)/47.) + FMath::Square((Z-14.)/36.) < 1.65) Region = Shore;
    else Region = Wood;

    RainTarget = Weather == TEXT("rain") ? 1.f : 0.f;
    WindTarget = Weather == TEXT("snow") ? .90f : Weather == TEXT("fog") ? .18f : .32f;
    if (bCold) WindTarget += .16f;
    Water = (!bCold && (Region == Shore || Region == Mill)) ? 1.f : 0.f;
}

void UAlderSoundscape::Interaction(const FString& Kind, const FString& Id)
{
    if (!bAudible) return;
    if ((Id == TEXT("pingpong")||Id==TEXT("impact")) && TennisSound) UGameplayStatics::PlaySound2D(this,TennisSound,Id==TEXT("impact")?.35f:.82f);
    if (Id == TEXT("horn")) { Horn = .72f; return; }
    // The impact body is constant; a different resonance suggests glass, wood or metal.
    if (Id == TEXT("fish") || Id == TEXT("water")) StrikeHz = 390.f;
    else if (Kind == TEXT("craft") || Id == TEXT("build") || Id == TEXT("cellar")) StrikeHz = 142.f;
    else if (Id == TEXT("read") || Kind == TEXT("learn")) StrikeHz = 838.f;
    else StrikeHz = 520.f;
    Strike = .22f;
    BellPhase = 0.;
}

void UAlderSoundscape::Pump()
{
    using namespace AlderMix;
#if PLATFORM_MAC
    if(bRadioWanted&&bEngine&&bAudible&&AlderMacRadio::Finished(MacRadio))RadioEnded();
#endif
    if (!bAudible || !Wave || !Source) return;
    constexpr int32 AheadBytes = Rate * int32(sizeof(int16)) / 6;
    // UE consumes on the mixer thread. Limit the work in this game-thread tick even after focus loss.
    for (int32 I=0; I<7 && Wave->GetAvailableAudioByteCount()<AheadBytes; ++I)
    {
        TArray<int16> Samples;
        Samples.SetNumUninitialized(Block);
        RenderBlock(Samples);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    }
}

void UAlderSoundscape::RenderBlock(TArray<int16>& Out)
{
    using namespace AlderMix;
    const double Dt = 1./Rate;
    for (int16& Sample : Out)
    {
        Clock += Dt;
        NoiseState = 1664525u * NoiseState + 1013904223u;
        const float Noise = float(NoiseState >> 8u) / 8388608.f - 1.f;
        const float OldBed = Bed;
        Bed += .035f * (Noise-Bed);
        River += .14f * (Noise-River);
        Wind += .00018f * (WindTarget-Wind);
        Rain += .00035f * (RainTarget-Rain);

        const float Gust = .60f + .22f * FMath::Sin(Clock*.43) + .13f * FMath::Sin(Clock*1.19);
        float Signal = Wind * Gust * Bed * .48f;
        Signal += Water * (.07f*River+.012f*FMath::Sin(Clock*44.+2.*FMath::Sin(Clock*.24)));
        Signal += Rain * (.043f*Noise+.032f*River);
        Engine += .0007f*((bEngine?1.f:0.f)-Engine);
        if(Engine>.001f&&!MotorSound)Signal += .2f*Engine*(.050f*FMath::Sin(Clock*Tau*EngineHz)+.026f*FMath::Sin(Clock*Tau*EngineHz*2.03)+.018f*Noise);
        if(Horn>.0001f){Signal += Horn*(.12f*FMath::Sin(Clock*Tau*315.f)+.08f*FMath::Sin(Clock*Tau*392.f));Horn*=.99972f;}
        if (Region == Mill || Region == Cover)
            Signal += .009f * FMath::Sin(Clock * Tau * 48. + .8 * FMath::Sin(Clock *.26));
        if (Region == Wood && !bCold && !bNight)
        {
            // Paired calls separated by seconds instead of a continuously audible oscillator.
            const double Bird = FMath::Fmod(Clock,10.7);
            if ((Bird > 2. && Bird < 2.20) || (Bird > 2.32 && Bird < 2.48))
            {
                const double Start = Bird > 2.3 ? 2.32 : 2.;
                const double Age = Bird-Start;
                Signal += .018f * FMath::Sin(Clock*Tau*1540.+5.*FMath::Sin(Age*32.))
                    * FMath::Sin(FMath::Min(1.,Age/(Bird>2.3?.16:.20))*PI);
            }
        }

        if (Clock >= NextNote)
        {
            constexpr float Roots[] = {146.83f,164.81f,130.81f,110.f};
            const int32 Degree = Motifs[Region][NoteIndex % 6] + (Quarter==2 && (NoteIndex%3)==2 ? -2 : 0);
            const float Base = Roots[Quarter];
            PitchHz = Base * FMath::Pow(2.f, (Degree + (bNight ? -5 : 0)) / 12.f);
            MusicAmp = bThreat ? .112f : (Region == Cover ? .095f : .069f);
            ++NoteIndex;
            NextNote = Clock + (bThreat ? .82 : bNight ? 3.2 : 2.3) + ((NoteIndex%6)==0 ? 2.8 : 0.) + (bCold ? .65 : 0.);
        }
        VoicePhase += Dt * Tau * PitchHz;
        if (VoicePhase > Tau) VoicePhase -= Tau;
        OverPhase += Dt * Tau * PitchHz * (Region == Mill ? 2.007 : 1.499);
        if (OverPhase > Tau) OverPhase -= Tau;
        const float Tone = .68f*FMath::Sin(VoicePhase) + .28f*FMath::Sin(OverPhase)
            + .09f*FMath::Sin(2.*VoicePhase);
        Signal += Tone * MusicAmp*(bRadioWanted?.12f:1.f);
        MusicAmp *= bThreat ? .99991f : .99995f;

        if (bWalk && Clock >= NextStep)
        {
            Step = bRun ? .24f : .14f;
            NextStep = Clock + (bRun ? .36 : .52);
        }
        Signal += Step * ((bCold ? .65f : .90f)*Bed + (Region==Town || Region==Mill ? .20f*Noise : .10f*Noise));
        Step *= .9988f;
        if (Strike > .00005f)
        {
            BellPhase += Dt*Tau*StrikeHz;
            if (BellPhase > Tau) BellPhase -= Tau;
            Signal += Strike * (.78f*FMath::Sin(BellPhase) + .22f*FMath::Sin(BellPhase*2.7));
            Strike *= .99930f;
        }
        // A little high-passed noise leaves breathing space between the low wind layers.
        Signal += (Bed-OldBed)*Rain*.12f;
        Sample = static_cast<int16>(FMath::Clamp(Signal, -.94f, .94f)*32767.f);
    }
}

void UAlderSoundscape::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Source)
    {
        Source->Stop();
        Source->DestroyComponent();
        Source = nullptr;
    }
    if(MotorSource){MotorSource->Stop();MotorSource->DestroyComponent();MotorSource=nullptr;}
    if(RadioPlayer)RadioPlayer->Close();
#if PLATFORM_MAC
    AlderMacRadio::Destroy(MacRadio);
#endif
    if(RadioSource){RadioSource->Stop();RadioSource->DestroyComponent();}
    Super::EndPlay(Reason);
}

FString UAlderSoundscape::MusicDirectory(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Music"));}
void UAlderSoundscape::OpenMusicFolder(){IFileManager::Get().MakeDirectory(*MusicDirectory(),true);FPlatformProcess::ExploreFolder(*MusicDirectory());}
FString UAlderSoundscape::ImportRadio()
{
    IFileManager::Get().MakeDirectory(*MusicDirectory(),true);
#if WITH_EDITOR
    TArray<FString> Files;
    if(auto* Desktop=FDesktopPlatformModule::Get())if(Desktop->OpenFileDialog(nullptr,TEXT("Добавить музыку в автомобиль"),MusicDirectory(),TEXT(""),TEXT("MP3 (*.mp3)|*.mp3"),EFileDialogFlags::Multiple,Files)){
        int32 Count=0;
        for(const FString& File:Files){if(!FPaths::GetExtension(File).Equals(TEXT("mp3"),ESearchCase::IgnoreCase))continue;
            FString Dest=MusicDirectory()/FPaths::GetCleanFilename(File);
            if(FPaths::IsSamePath(File,Dest)){Count++;continue;}
            const FString Base=FPaths::GetBaseFilename(File);
            for(int32 I=2;IFileManager::Get().FileExists(*Dest);I++)Dest=MusicDirectory()/FString::Printf(TEXT("%s_%d.mp3"),*Base,I);
            if(IFileManager::Get().Copy(*Dest,*File,false)==COPY_OK)Count++;
        }
        return FString::Printf(TEXT("Добавлено MP3: %d. В машине нажмите R."),Count);
    }
    return TEXT("Загрузка отменена.");
#else
    OpenMusicFolder();return TEXT("Положите MP3 в открытую папку Music. В машине нажмите R.");
#endif
}
FString UAlderSoundscape::ToggleRadio(bool bDriving)
{
    if(!bDriving)return TEXT("Радио работает только в машине.");
    if(bRadioWanted){bRadioWanted=false;if(RadioPlayer)RadioPlayer->Pause();
#if PLATFORM_MAC
        AlderMacRadio::SetPlaying(MacRadio,false);
#endif
        return TEXT("Радио выключено.");}
    IFileManager::Get().MakeDirectory(*MusicDirectory(),true);
    Tracks.Reset();IFileManager::Get().FindFiles(Tracks,*(MusicDirectory()/TEXT("*")),true,false);
    Tracks.RemoveAll([](const FString& File){return !FPaths::GetExtension(File).Equals(TEXT("mp3"),ESearchCase::IgnoreCase);});Tracks.Sort();
    if(Tracks.IsEmpty())return TEXT("Нет музыки. Esc → Добавить MP3. Папка: Music рядом с проектом.");
#if PLATFORM_MAC
    if(!MacRadio)MacRadio=AlderMacRadio::Create();
#else
    if(!RadioPlayer){RadioPlayer=NewObject<UMediaPlayer>(this);RadioPlayer->PlayOnOpen=true;
        RadioPlayer->OnEndReached.AddDynamic(this,&UAlderSoundscape::RadioEnded);RadioPlayer->OnMediaOpenFailed.AddDynamic(this,&UAlderSoundscape::RadioFailed);
        RadioSource=NewObject<UMediaSoundComponent>(GetOwner());RadioSource->SetMediaPlayer(RadioPlayer);RadioSource->SetVolumeMultiplier(.14f);RadioSource->RegisterComponent();RadioSource->Start();}
#endif
    bRadioWanted=true;TrackIndex=TrackIndex%Tracks.Num();PlayRadioTrack();return bRadioWanted?TEXT("Радио: ")+RadioTrack:RadioTrack;
}
void UAlderSoundscape::PlayRadioTrack(){
    if(Tracks.IsEmpty())return;RadioTrack=Tracks[TrackIndex];
#if PLATFORM_MAC
    if(!AlderMacRadio::Open(MacRadio,MusicDirectory()/RadioTrack,.14f)){bRadioWanted=false;RadioTrack=TEXT("Не удалось воспроизвести MP3");}
    else if(!bAudible)AlderMacRadio::SetPlaying(MacRadio,false);
#else
    if(RadioPlayer)RadioPlayer->OpenFile(MusicDirectory()/RadioTrack);
#endif
}
void UAlderSoundscape::RadioEnded(){if(bRadioWanted&&!Tracks.IsEmpty()){TrackIndex=(TrackIndex+1)%Tracks.Num();PlayRadioTrack();}}
void UAlderSoundscape::RadioFailed(FString Url){bRadioWanted=false;RadioTrack=TEXT("Не удалось воспроизвести MP3");UE_LOG(LogTemp,Warning,TEXT("Car radio could not decode selected MP3"));}
