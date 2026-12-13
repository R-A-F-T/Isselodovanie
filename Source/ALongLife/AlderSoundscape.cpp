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

    // "Southbound", an original 96 BPM electric-key sketch. Bar-relative time
    // means listeners can join mid-song without sending samples over the network.
    static float StationSample(double Time)
    {
        constexpr double Eighth=.3125;
        constexpr double Chords[][4]={
            {73.416,174.614,220.000,261.626}, {58.270,146.832,174.614,220.000},
            {87.307,164.814,220.000,261.626}, {65.406,164.814,196.000,293.665},
            {97.999,174.614,233.082,293.665}, {55.000,164.814,196.000,261.626},
            {58.270,146.832,174.614,220.000}, {65.406,174.614,196.000,293.665}
        };
        // A rest leaves the bass and offbeat keys exposed.
        constexpr double Notes[][8]={
            {440,0,523.251,0,493.883,440,349.228,0},
            {0,293.665,0,349.228,440,0,0,329.628},
            {349.228,0,440,523.251,0,440,0,0},
            {391.995,0,0,329.628,0,293.665,0,0},
            {0,293.665,349.228,0,466.164,0,440,391.995},
            {329.628,0,0,391.995,440,0,0,523.251},
            {587.330,0,523.251,440,0,349.228,0,293.665},
            {391.995,0,349.228,0,0,329.628,0,0}
        };
        const double Loop=FMath::Fmod(Time,128.*Eighth);
        const int32 Index=int32(Loop/Eighth), Bar=(Index/8)%8, Cell=Index%8;
        const double* Chord=Chords[Bar];
        const double Age=Loop-Index*Eighth;
        const double Beat=Age+(Cell%2)*Eighth;
        // Every envelope starts and ends at zero, including across loop boundaries.
        auto Gate=[](double T,double Duration,double Attack,double Release){
            return FMath::Min(1.,T/Attack)*FMath::Min(1.,(Duration-T)/Release);
        };
        const double Bass=Tau*Chord[0]*Beat*(Cell>=6?1.5:1.);
        double Mix=.051*Gate(Beat,2.*Eighth,.012,.16)*(FMath::Sin(Bass)+.32*FMath::Sin(Bass*2.));
        const double KeyAge=Age+((Cell+1)%2)*Eighth;
        if(Cell>0&&Cell<7){
            const double Body=FMath::Sin(Tau*Chord[1]*KeyAge)+FMath::Sin(Tau*Chord[2]*KeyAge)+FMath::Sin(Tau*Chord[3]*KeyAge);
            Mix+=.013*Body*Gate(KeyAge,2.*Eighth,.024,.38);
        }
        const double Note=Notes[Bar][Cell];
        if(Note>0.&&!(Index>=64&&Bar<2)){
            const double Phase=Tau*Note*Age;
            const double Pluck=Gate(Age,Eighth,.010,.285);
            Mix+=.047*Pluck*Pluck*(FMath::Sin(Phase)+.19*FMath::Sin(Phase*2.006));
        }
        if(Cell%4==0&&Age<.21)
            Mix+=.06*Gate(Age,.21,.006,.19)*FMath::Sin(Tau*(91.-128.*Age)*Age);
        if(Age<.095){
            const double Brush=FMath::Sin(Tau*3391.*Age+5.*FMath::Sin(Tau*1274.*Age));
            const double Snap=Cell%4==2?.019:.005;
            Mix+=Snap*Gate(Age,.095,.003,.092)*Brush;
        }
        return float(Mix);
    }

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
        for(auto& Stream:Talkers)Stream=FTalker{};
        Source->Stop();
        if(MotorSource)MotorSource->Stop();
        if(RadioPlayer)RadioPlayer->Pause();
#if PLATFORM_MAC
        AlderMacRadio::SetPlaying(MacRadio,false);
#endif
        StationClock=-1.; StationLevel=StationTarget=0.f;
        Wave->ResetAudio();
    }
    else
    {
        Pump();
        Source->Play();
    }
}

void UAlderSoundscape::SetStation(double Time,float Gain)
{
    using namespace AlderMix;
    StationTarget=FMath::Clamp(Gain,0.f,1.f);
    // Align the newly generated block to its playback time, including audio
    // already queued. Smooth small network jitter instead of jumping phase.
    const double Queued=Wave?double(Wave->GetAvailableAudioByteCount())/(Rate*sizeof(int16)):0.;
    const double Desired=FMath::Max(Time,0.)+Queued;
    const double Error=Desired-StationClock;
    if(StationClock<0. || StationLevel<.0001f){
        StationClock=Desired;
        StationRate=1.;
    }else if(FMath::Abs(Error)>.6){
        // A load, pause or large timeline change. Fade out before re-locking.
        StationTarget=0.f;
    }else{
        StationRate=1.+FMath::Clamp(Error*.025,-.002,.002);
    }
}

void UAlderSoundscape::LocalAcoustics(const FString& Model,const FString& Surface,bool bOpen,bool bInside,double Throttle)
{
    Outside=bInside?.21f:(!Model.IsEmpty()&&!bOpen)?.30f:1.f;
    Loose=Surface==TEXT("dirt")?1.f:Surface==TEXT("grass")?.60f:0.f;
    Timbre=Model==TEXT("skyline")?1.38f:Model==TEXT("uaz")?.70f:Model==TEXT("niva")?.92f:1.f;
    Load=FMath::Clamp(float(FMath::Abs(Throttle)),0.f,1.f);
}

void UAlderSoundscape::UpdateMix(const FString& Season,const FString& Weather,double Hour,double X,double Z,
    bool bDanger,bool bMoving,bool bSprinting,bool bMenu,bool bDriving,double VehicleSpeed,double Rpm,bool bIgnition)
{
    using namespace AlderMix;
    bNight = Hour < 6. || Hour >= 20.;
    Quarter = Season == TEXT("summer") ? 1 : Season == TEXT("autumn") ? 2 : Season == TEXT("winter") ? 3 : 0;
    bCold = Quarter == 3;
    bWalk = bMoving&&!bDriving; bRun = bSprinting; bThreat = bDanger;
    bEngine=bDriving&&bIgnition;
    EngineHz=Timbre*FMath::Clamp(float(Rpm)/30.f,28.f,220.f);
    Tyre=bDriving?FMath::Min(1.f,FMath::Abs(float(VehicleSpeed))*.04f):0.f;
    if(MotorSource){
        if(bEngine&&!MotorSource->IsPlaying())MotorSource->Play();else if(!bEngine&&MotorSource->IsPlaying())MotorSource->Stop();
        MotorSource->SetPitchMultiplier(FMath::Clamp((.65f+float(Rpm)/6500.f)*Timbre,.50f,1.8f));
        MotorSource->SetVolumeMultiplier(.14f*(.33f+.45f*Load+Tyre*.15f));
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

    RainTarget = Weather == TEXT("storm")?1.7f:Weather==TEXT("rain")?1.f:0.f;
    WindTarget = Weather == TEXT("snow") ? .90f : Weather == TEXT("fog") ? .18f : .32f;
    if (bCold) WindTarget += .16f;
    Water = (!bCold && (Region == Shore || Region == Mill)) ? 1.f : 0.f;
}

void UAlderSoundscape::Interaction(const FString& Kind, const FString& Id)
{
    if (!bAudible) return;
    if(Id==TEXT("impact")){Crash=.65f;return;}
    if(Id==TEXT("horn")){Horn=.72f;return;}
    if(Kind==TEXT("table")&&Id==TEXT("pingpong")&&TennisSound){
        UGameplayStatics::PlaySound2D(this,TennisSound,.65f);return;
    }
    if(Kind==TEXT("bath")){
        if(Id==TEXT("steam"))Mist=.26f;
        else Splash=.45f;
        return;
    }
    if(Kind==TEXT("gesture")){
        if(Id==TEXT("light")){Click=.53f;Breath=.07f;return;}
        if(Id==TEXT("puff")){Breath=.05f;return;}
        if(Id==TEXT("open")){Click=.24f;Mist=.075f;return;}
        if(Id==TEXT("drink")){StrikeHz=182.f;Strike=.06f;return;}
        if(Id==TEXT("unpack")){Click=.15f;return;}
        return;
    }
    if(Kind==TEXT("table")){StrikeHz=Id==TEXT("bounce")?840.f:505.f;Strike=.18f;}
    else if(Kind==TEXT("pickup")||Id==TEXT("fish")){StrikeHz=370.f;Strike=.08f;}
    else return;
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
        if(Rail>.001f){
            const double T=FMath::Fmod(Clock,.42);
            Signal+=Rail*(.15f*River+.035f*FMath::Sin(Clock*Tau*71.));
            if(T<.04||(T>.11&&T<.14))Signal+=Rail*(.24f*Bed+.06f*Noise);
        }
        if(Thunder>.001f){
            Signal+=Thunder*(.8f*Bed+.045f*FMath::Sin(Tau*42.*Clock+Bed));
            Thunder*=.999941f;
        }
        if(CallType){
            CallAge+=float(Dt);
            const double T=CallAge;
            const double Length=CallType==1?.25:CallType==2?2.45:.73;
            const double Env=FMath::Sin(PI*FMath::Min(1.,T/Length));
            const double Pitch=CallType==1?198.:CallType==2?327.:619.;
            const double Phase=Tau*(Pitch*T+FMath::Sin(PI*T/Length)*Pitch*.048)+.55*FMath::Sin(T*25.);
            Signal+=CallGain*Env*(.137*FMath::Sin(Phase)+.053*FMath::Sin(2.*Phase)+(CallType==1?.43:.07)*River);
            if(T>=Length)CallType=0;
        }
        Signal*=Outside;
        for(auto& Stream:Talkers)if(Stream.Cursor<Stream.Samples.Num())Signal+=Stream.Samples[Stream.Cursor++];
        if(Crash>.0001f){
            Signal+=Crash*(.44f*River+.16f*Noise+.26f*FMath::Sin(Clock*Tau*77.));
            Crash*=.99952f;
        }
        if(Mist>.0001f){Signal+=Mist*(Noise-River);Mist*=.99986f;}
        if(Splash>.0001f){Signal+=Splash*(River+.52f*Bed);Splash*=.99978f;}
        if(Click>.0001f){Signal+=Click*(.6f*Noise+.4f*FMath::Sin(Clock*Tau*2350.));Click*=.992f;}
        if(Breath>.0001f){Signal+=Breath*River;Breath*=.99989f;}
        Engine += .0007f*((bEngine?1.f:0.f)-Engine);
        if(Engine>.001f){
            MotorPhase+=Tau*Dt*EngineHz;
            if(MotorPhase>Tau)MotorPhase-=Tau;
            const float Body=.62f*FMath::Sin(MotorPhase)+.30f*FMath::Sin(2.*MotorPhase)+.08f*FMath::Sin(5.*MotorPhase);
            Signal+=Engine*(MotorSound?.025f:.060f)*(.52f+.48f*Load)*Body;
            Signal+=Tyre*(.09f*Bed+.015f*Noise+Loose*.08f*River+Outside*.045f*Bed);
            if(Loose>0.f && Noise>.991f)Signal+=Tyre*Loose*.09f;
        }
        if(Horn>.0001f){Signal += Horn*(.12f*FMath::Sin(Clock*Tau*315.f)+.08f*FMath::Sin(Clock*Tau*392.f));Horn*=.99972f;}
        if (Region == Mill || Region == Cover)
            Signal += .009f * FMath::Sin(Clock * Tau * 48. + .8 * FMath::Sin(Clock *.26));
        if(bNight&&!bCold&&FMath::Fmod(Clock,3.8)<.95&&FMath::Fmod(Clock,.16)<.085)
            Signal+=Outside*.009f*FMath::Sin(Clock*Tau*3580.)*(.6f+.4f*FMath::Sin(Clock*Tau*43.));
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
            MusicAmp = Region==Cover?.055f:0.f;
            ++NoteIndex;
            NextNote = Clock + (bThreat ? .82 : bNight ? 3.2 : 2.3) + ((NoteIndex%6)==0 ? 2.8 : 0.) + (bCold ? .65 : 0.);
        }
        VoicePhase += Dt * Tau * PitchHz;
        if (VoicePhase > Tau) VoicePhase -= Tau;
        OverPhase += Dt * Tau * PitchHz * (Region == Mill ? 2.007 : 1.499);
        if (OverPhase > Tau) OverPhase -= Tau;
        const float Tone = .68f*FMath::Sin(VoicePhase) + .28f*FMath::Sin(OverPhase)
            + .09f*FMath::Sin(2.*VoicePhase);
        const bool bPersonalMusic=bRadioWanted&&bEngine;
        const float Goal=bPersonalMusic?0.f:StationTarget;
        StationLevel+=.0012f*(Goal-StationLevel);
        if(StationLevel>.00001f && StationClock>=0.){
            Signal+=StationLevel*StationSample(StationClock);
            StationClock+=Dt*StationRate;
        }
        Signal += Tone*MusicAmp*(bPersonalMusic?.12f:1.f-.88f*StationLevel);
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
        return TEXT("Личные MP3 выключены.");}
    IFileManager::Get().MakeDirectory(*MusicDirectory(),true);
    Tracks.Reset();IFileManager::Get().FindFiles(Tracks,*(MusicDirectory()/TEXT("*")),true,false);
    Tracks.RemoveAll([](const FString& File){return !FPaths::GetExtension(File).Equals(TEXT("mp3"),ESearchCase::IgnoreCase);});Tracks.Sort();
    if(Tracks.IsEmpty())return TEXT("Общее радио — J. Личные MP3 — Esc → Добавить MP3.");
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

void UAlderSoundscape::QueueVoice(const FString& Speaker,const TArray<uint8>& Packet,float Gain)
{
    if(!bAudible||Speaker.IsEmpty()||!FMath::IsFinite(Gain))return;
    FTalker* Out=nullptr;
    for(auto& Voice:Talkers)if(Voice.Name==Speaker){Out=&Voice;break;}
    if(!Out)for(auto& Voice:Talkers)if(Clock-Voice.Last>1.){Out=&Voice;break;}
    if(!Out)return;
    if(Out->Cursor>0){Out->Samples.RemoveAt(0,Out->Cursor,EAllowShrinking::No);Out->Cursor=0;}
    if(Out->Name!=Speaker||Out->Samples.Num()>4800||Clock-Out->Last>.25)Out->Samples.Reset();
    Out->Last=Clock;Out->Name=Speaker;
    const float Scale=.76f*FMath::Clamp(Gain,0.f,1.f)/128.f;
    for(const uint8 Byte:Packet){
        const float V=(int32(Byte)-128)*Scale;
        const float Prev=Out->Samples.IsEmpty()?V:Out->Samples.Last();
        Out->Samples.Add((Prev+V)*.5f);Out->Samples.Add(V);
    }
}
void UAlderSoundscape::NatureCall(const FString& Kind,float Gain){
    if(!bAudible)return;
    if(Kind==TEXT("splash")){Splash=.33f;return;}
    if(Kind==TEXT("reel")){Click=.15f;return;}
    CallType=Kind==TEXT("bark")?1:Kind==TEXT("howl")?2:3;
    CallAge=0.f;CallGain=FMath::Clamp(Gain,0.f,1.f);
}
void UAlderSoundscape::RoadAudio(double Time,double X,double Z,bool bStorm){
    const double Front=-1150.+FMath::Fmod(Time,85.)*22.;
    const double DX=X-FMath::Clamp(X,Front-140.,Front);
    const double Range=FMath::Sqrt(DX*DX+FMath::Square(Z+455.));
    Rail=FMath::Clamp(1.f-float(Range)/125.f,0.f,1.f);
    const double Pulse=FMath::Fmod(Time+11.,26.);
    if(bStorm&&Pulse>1.38&&Pulse<1.78&&(Time-LastThunder>2.||Time<LastThunder)){
        LastThunder=Time;Thunder=.97f;
    }
}
