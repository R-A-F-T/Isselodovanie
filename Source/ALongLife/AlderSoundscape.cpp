#include "AlderSoundscape.h"
#include "AlderRadioMac.h"
#include "AlderIma.h"
#include "AlderDriveSound.h"
#include "AlderWinterFM.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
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
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#if WITH_EDITOR
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#endif

namespace AlderMix
{
    // One interleaved stereo stream. The short queue avoids lag between a surface change and the next step.
    constexpr int32 Rate = AlderDriveSound::Rate;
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


// All cursors live on the game thread. UE receives a single interleaved stereo
// stream. The decoder only runs when sound is first enabled, never in Pump().
namespace AlderMix
{
    enum ERecording : int32 {
        Classic, Rev, Diesel, Touring, Sport, Compact, Sedan, Moped, Hatch, Start,
        Stop, Door, Beep, Asphalt, Gravel, Tyres, Traffic, Train, Dog, Rainfall,
        Roof, Birds, Crickets, Zhiguli, Carb, Overrun, Bavaria, SixIdle, SixPull,
        ColdStart, Gearbox, Selector, BlowOff, SnowRoad, CollisionFX,
        RbIdle, RbMid, RbPull, Jz, SledIdle, SledRun,
        TruckerA, TruckerB, TruckerC, TruckerD, FirstVoice, RecordingCount=FirstVoice+16
    };
    constexpr const TCHAR* Names[]={
        TEXT("classic"),TEXT("rev"),TEXT("diesel"),TEXT("touring"),TEXT("sport"),
        TEXT("compact"),TEXT("sedan"),TEXT("moped"),TEXT("hatch"),TEXT("start"),
        TEXT("stop"),TEXT("door"),TEXT("horn"),TEXT("asphalt"),TEXT("gravel"),
        TEXT("tyres"),TEXT("traffic"),TEXT("train"),TEXT("dog"),TEXT("rain"),
        TEXT("roof"),TEXT("birds"),TEXT("crickets"),TEXT("zhiguli"),TEXT("carb"),
        TEXT("overrun"),TEXT("bavaria"),TEXT("sixidle"),TEXT("sixpull"),
        TEXT("coldstart"),TEXT("gearbox"),TEXT("selector"),TEXT("blowoff"),
        TEXT("snowroad"),TEXT("collision"),TEXT("rb_idle"),TEXT("rb_mid"),
        TEXT("rb_pull"),TEXT("jz"),TEXT("sled_idle"),TEXT("sled_run"),
        TEXT("truck0"),TEXT("truck1"),
        TEXT("truck2"),TEXT("truck3")
    };
    static_assert(UE_ARRAY_COUNT(Names)==FirstVoice);

    struct FClip {
        TArray<int16> PCM;
        double Cursor=0.;
        int32 OneShot=-1;
        float Gain=0.f;
        void Load(const FString& Name){
            TArray<uint8> Encoded;
            const FString Path=FPaths::ProjectContentDir()/TEXT("Audio")/(Name+TEXT(".wav"));
            if(FFileHelper::LoadFileToArray(Encoded,*Path)){
                PCM.SetNumUninitialized(AlderIma::SampleCount(Encoded.GetData(),Encoded.Num()));
                if(AlderIma::Decode(Encoded.GetData(),Encoded.Num(),PCM.GetData(),PCM.Num()))return;
            }
            PCM.Reset();
            UE_LOG(LogTemp,Warning,TEXT("Missing or invalid field recording: %s"),*Name);
        }
        float Loop(double Speed=1.){return Read(Cursor,Speed);}
        float Read(double& Position,double Speed) const {
            if(PCM.IsEmpty())return 0.f;
            if(Position>=PCM.Num())Position=0.;
            const int32 At=int32(Position),Next=(At+1<PCM.Num())?At+1:0;
            const float X=FMath::Lerp(float(PCM[At]),float(PCM[Next]),float(Position-At));
            Position+=Speed;
            if(Position>=PCM.Num())Position-=PCM.Num();
            return X/32768.f;
        }
        void Fire(float Volume){OneShot=0;Gain=Volume;}
        float Pop(){
            if(!PCM.IsValidIndex(OneShot))return 0.f;
            return PCM[OneShot++]*Gain/32768.f;
        }
    };
    struct FBalance {
        float Gain=0.f, Pan=0.f;
        void Add(float Volume,float Side){
            // All radios share one timeline. Localize the dominant receiver
            // without multiplying loudness for each car parked alongside it.
            if(Volume>Gain){Gain=Volume;Pan=Side;}
        }
        void Blend(const FBalance& Target){
            Gain+=.0014f*(Target.Gain-Gain);
            Pan+=.0014f*(Target.Pan-Pan);
        }
    };
    static float DistanceGain(double DX,double DZ,double Radius){
        return FMath::Max(0.f,1.f-float(FMath::Sqrt(DX*DX+DZ*DZ)/Radius));
    }
    struct FCarVoice {
        int32 Idle=Classic, Mid=Carb, High=Rev;
        AlderDriveSound::FVoice Tone;
    };
    static FCarVoice CarVoice(const FString& Model){
        // The middle and top anchors refer to the measured pitch of the
        // edited loops, not the car's gearbox ratios. See Audio/CREDITS.md.
        FCarVoice V;
        if(Model==TEXT("oka"))V={Hatch,Carb,Zhiguli,{2830.f,4220.f,1.f,true}};
        else if(Model==TEXT("vaz2105")||Model==TEXT("vaz2106"))V={Classic,Zhiguli,Rev,{3190.f,4320.f,2.f,true}};
        else if(Model==TEXT("niva21213"))V={Classic,Carb,Zhiguli,{2590.f,3780.f,2.f,true,true}};
        else if(Model==TEXT("uaz469")||Model==TEXT("gaz24"))V={Touring,Carb,Rev,{2540.f,4250.f,2.f,true}};
        else if(Model==TEXT("gazelle"))V={Classic,Compact,Rev,{2630.f,4080.f,2.f,true}};
        else if(Model==TEXT("paz")||Model==TEXT("zil130"))V={Diesel,Carb,Diesel,{2490.f,4580.f,4.f,true}};
        else if(Model==TEXT("kamaz"))V={Diesel,Compact,Diesel,{2340.f,4450.f,4.f,true,false,true}};
        else if(Model==TEXT("chaser"))V={Touring,Jz,SixPull,{2100.f,3640.f,3.f,false,false,true}};
        else if(Model==TEXT("e39"))V={SixIdle,Bavaria,SixPull,{2120.f,3580.f,4.f}};
        else if(Model==TEXT("w140"))V={Touring,Bavaria,SixPull,{1910.f,3210.f,6.f}};
        else if(Model==TEXT("impreza"))V={Hatch,Sport,RbPull,{2580.f,3930.f,2.f,false,false,true}};
        else if(Model==TEXT("audi100"))V={Touring,Compact,Sport,{2250.f,3630.f,2.5f}};
        else if(Model==TEXT("izh"))V={Moped,Moped,SledRun,{2620.f,3890.f,1.f,true,false,false,true}};
        else if(Model==TEXT("skyline"))V={RbIdle,RbMid,RbPull,{2480.f,3520.f,3.f,false,false,true}};
        else if(Model==TEXT("bmw"))V={SixIdle,Bavaria,SixPull,{2000.f,3430.f,3.f}};
        else if(Model==TEXT("mark2"))V={Touring,Jz,SixPull,{2160.f,3650.f,3.f}};
        else if(Model==TEXT("sled"))V={SledIdle,SledIdle,SledRun,{2460.f,3860.f,2.f,false,false,false,true}};
        else if(Model==TEXT("moped")||Model==TEXT("quad"))V={Moped,Moped,Moped,{2400.f,3750.f,1.f,false,false,false,true}};
        else if(Model==TEXT("tractor")||Model==TEXT("uaz")||Model==TEXT("minibus")||Model==TEXT("bus"))
            V={Diesel,Compact,Diesel,{2720.f,5100.f,2.f,true}};
        else if(Model==TEXT("niva"))V={Classic,Carb,Zhiguli,{2470.f,3650.f,2.f,true,true}};
        else if(Model==TEXT("lada"))V={Classic,Zhiguli,Rev,{3370.f,4350.f,2.f,true}};
        else if(Model==TEXT("volga"))V={Touring,Carb,Rev,{2680.f,4640.f,2.f,true}};
        else if(Model==TEXT("vaz2109"))V={Hatch,Carb,Rev,{2460.f,4380.f,2.f,true}};
        else if(Model==TEXT("priora")||Model==TEXT("vaz2114"))V={Sedan,Carb,Sport,{2450.f,4160.f,2.f,true}};
        return V;
    }
    static float DanceSample(double Time){
        // Half-second kick and side-chained off-beat bass at 120 BPM.
        const double Beat=FMath::Fmod(Time,.5),Hat=FMath::Fmod(Time,.25);
        constexpr double BassHz[]={55.,65.406,49.,43.654};
        const double Hz=BassHz[int32(Time*.5)%4];
        const double Bass=Tau*Hz*Beat;
        const double Kick=Tau*(50.*Beat+2.8*(1.-FMath::Exp(-38.*Beat)));
        const double Brush=FMath::Sin(Tau*Hat*4230.+3.*FMath::Sin(Tau*Hat*1950.));
        double V=.16*FMath::Exp(-15.*Beat)*FMath::Sin(Kick);
        V+=.023*Brush*FMath::Exp(-60.*Hat);
        V+=.084*FMath::Square(FMath::Sin(PI*Beat*2.))*(FMath::Sin(Bass)+.3*FMath::Sin(3.*Bass));
        if(Beat>.25)V+=.032*FMath::Sin(PI*(Beat-.25)*4.)*(FMath::Sin(Bass*4.)+FMath::Sin(Bass*6.));
        return float(V);
    }
}

struct FAlderAcoustics {
    AlderMix::FClip Clip[AlderMix::RecordingCount];
    AlderMix::FBalance Receiver,Radio,Disco,Dance,Playlist,Traffic,Away,Motor;
    AlderMix::FBalance Power,Transformer,Hinge,Creak,Windows,Courtyard,Screen,TV;
    int32 TruckLine=AlderMix::TruckerA, TruckSlot=-1, Forecast=3;
    float Sub=0.f, Bass=0.f, SubTarget=0.f, WindowFilter=0.f, TVFilter=0.f;
    double TalkUntil=-2., SceneTime=0.;
    bool bTestPattern=false;
    // Keep a distant yard dog separate from the nearby pet's one-shot.
    // The mono recording is shared. Only its playback head is independent.
    float YardDogFilter=0.f;
    double YardDogX=0., YardDogZ=0.;
    int32 YardDogAt=-1;
    AlderMix::FBalance Fence,YardDog;
    double HingePhase=0.;
    AlderWinterFM::FReceiver Handset[3];
    FString CarId,HandUid,MusicCar,MusicUid;
    bool bAtTape=false,bDeckSource=false;
    bool bCabin=false,bRoom=false,bOpen=false,bThird=false,bJet=false,bPlaying=false;
    bool bDoor=false,bBlink=false,bMuffled=false,bRoof=false;
    bool bChanged=false,bStuds=false,bChains=false;
    int32 Gear=0;
    float MotorVolume=1.f, Ambience=1.f, Spin=0.f, WindSpeed=0.f, Rattle=0.f;
    float SpinMix=0.f, Rush=0.f, SnowPulse=0.f, WinterMuffle=0.f, RemoteRPM=0.f;
    double TyrePhase=0., NextRattle=0.;
    AlderDriveSound::FEngine EngineVoice;
    AlderMix::FCarVoice Car;
    float Cabin=0.f, Shelter=0.f, OutsideFilter=0.f, OpenAir=1.f, RadioFilter=0.f;
    float JetSpeed=0.f, Slip=0.f, Road=0.f, Grass=0.f, Dirt=0.f;
    float IceTarget=0.f, DepthTarget=0.f, PloughTarget=0.f;
    float IceBlend=0.f, DepthBlend=0.f, PloughBlend=0.f;
    float Highway=0.f, OtherSpeed=1.f;
    float Lamp=0.f, Fridge=0.f, Relay=0.f, Duck=0.f;
    float CargoRustle=0.f, CargoSide=0.f, Blizzard=0.f, Squall=0.f, IcySteps=0.f,Crystal=0.f;
    float Blade=0.f, Wipe=0.f, LastArm=0.f, Sleet=0.f;
    double CargoX=0., CargoY=0., NextBump=0., BootAge=1., GustPhase=0.;
    float RemoteRate=1.f, RailPan=0.f, DogPan=0.f;
    double SideX=1.,SideZ=0.,NextDog=6.,RemoteCursor=0.,TrafficCursor=0.;
    int32 Other=AlderMix::Compact,Voice=0;
    int32 WaveIndex=0,LastRing=0,Melody=0,EchoIndex=0;
    float BlockNoise=0.f,OutsideMusic=0.f,MuffledBass=0.f,EchoAmount=0.f,EchoTarget=0.f;
    float Echo[2304]={};
    float Crunch=0.f,ActiveFlakes=0.f,Cranking=0.f,Popping=0.f,Hiss=0.f;
    double DialAge=2.,AlertAt=-30.,LastPop=0.;
    FAlderAcoustics(){
        for(int32 I=0;I<AlderMix::FirstVoice;++I)Clip[I].Load(AlderMix::Names[I]);
        for(int32 I=0;I<16;++I)Clip[AlderMix::FirstVoice+I].Load(FString::Printf(TEXT("voice%d"),I));
    }
    float Side(double DX,double DZ)const{
        return float(.83*(DX*SideX+DZ*SideZ)/FMath::Max(1.,FMath::Sqrt(DX*DX+DZ*DZ)));
    }
};

float UAlderSoundscape::Listener(const TSharedPtr<FJsonObject>& State,double Heading,bool bPlaying,bool bThird,float Level)
{
    using namespace AlderMix;
    using FObj=TSharedPtr<FJsonObject>;
    if(!bAudible||!Mix)return 0.f;
    FAlderAcoustics& A=*Mix;
    auto Child=[](const FObj& O,const TCHAR* Key)->FObj{
        const auto V=O?O->TryGetField(Key):nullptr;
        return V&&V->Type==EJson::Object?V->AsObject():nullptr;
    };
    auto Flag=[](const FObj& O,const TCHAR* Key){bool V=false;if(O)O->TryGetBoolField(Key,V);return V;};
    auto Num=[](const FObj& O,const TCHAR* Key){double V=0.;if(O)O->TryGetNumberField(Key,V);return V;};
    auto Str=[](const FObj& O,const TCHAR* Key){FString V;if(O)O->TryGetStringField(Key,V);return V;};
    auto Each=[](const FObj& O,const TCHAR* Key,auto Visit){
        const TArray<TSharedPtr<FJsonValue>>* Objects=nullptr;
        if(O&&O->TryGetArrayField(Key,Objects)&&Objects)
            for(const auto& V:*Objects)if(V&&V->Type==EJson::Object)Visit(V->AsObject());
    };
    const auto P=Child(State,TEXT("player")),Hand=Child(State,TEXT("hand"));
    const auto Town=Child(State,TEXT("town")),Shared=Child(Child(State,TEXT("leisure")),TEXT("shared"));
    const FString Flat=Str(P,TEXT("flat"));
    const double X=Num(P,TEXT("x")),Z=Num(P,TEXT("z"));
    const FString Drive=bPlaying?Str(Child(State,TEXT("drive")),TEXT("id")):FString();
    const bool bChanged=Drive!=A.CarId;
    A.CarId=Drive;
    A.HandUid=Str(Hand,TEXT("item"))==TEXT("speaker")?Str(Hand,TEXT("uid")):FString();
    A.bPlaying=bPlaying;
    A.bThird=bThird;
    auto InBuilding=[&](double PX,double PZ,double W,double D){
        return FMath::Abs(PX-X)<W*.5&&FMath::Abs(PZ-Z)<D*.5;
    };
    A.bRoom=(!Flat.IsEmpty()&&Z<58.45)||(Flag(P,TEXT("upstairs"))&&Z>-100.74)||
        Num(P,TEXT("bus"))>0.||Flag(Child(State,TEXT("bath")),TEXT("inside"))||
        InBuilding(156.,-77.,12.,10.)||InBuilding(24.,-121.5,24.,13.)||
        InBuilding(14.5,85.5,9.,9.)||InBuilding(0.,-91.,10.,8.);
    A.bRoof=A.bRoom||InBuilding(54.,-84.,8.,7.);
    const bool bNextJet=bPlaying&&Str(P,TEXT("leisure"))==TEXT("jet");
    A.bChanged=bChanged||A.bJet!=bNextJet;
    A.bJet=bNextJet;
    A.Gear=0;A.Spin=0.f;A.bChains=A.bStuds=false;
    if(A.bChanged){
        // No shift, starter, crash or pressure dump from the previous seat.
        for(int32 I:{int32(Start),int32(Stop),int32(ColdStart),int32(Gearbox),int32(Selector),int32(BlowOff),int32(CollisionFX)})
            A.Clip[I].OneShot=-1;
        A.Rattle=Crash=0.f;
    }
    A.JetSpeed=FMath::Clamp(float(FMath::Abs(Num(P,TEXT("jetSpeed")))/18.),0.f,1.f);
    A.SideX=FMath::Cos(Heading); A.SideZ=FMath::Sin(Heading);
    A.Voice=FMath::Clamp(int32(Num(State,TEXT("radioCue"))),0,12);
    A.AlertAt=Num(State,TEXT("alertAt"));
    const auto Device=Child(State,TEXT("pager"));
    A.Melody=int32(Num(Device,TEXT("tone")));
    const int32 RingId=int32(Num(Device,TEXT("ring")));
    if(RingId>A.LastRing&&bPlaying)A.DialAge=0.;
    A.LastRing=RingId;
    A.WaveIndex=0;A.OutsideMusic=0.f;A.Cranking=0.f;
    A.Receiver={}; A.Disco={}; A.Playlist={}; A.Away={}; A.Traffic={};
    A.Windows={}; A.Screen={}; A.Fence={}; A.SubTarget=0.f;
    const double Seconds=FMath::Max(0.,Num(State,TEXT("elapsed")));
    if(FMath::Abs(A.SceneTime-Seconds)>.3)A.SceneTime=Seconds;
    // The host clock supplies everyone with the same occasional exchange.
    // Once real speech begins, drop the entire clip instead of talking over it.
    const int32 Slot=int32(Seconds/93.);
    const uint32 Seed=uint32(Num(State,TEXT("seed")))+uint32(Slot)*7919u;
    const double Since=FMath::Fmod(Seconds,93.)-double(11u+Seed%35u);
    const bool bWalkie=Num(Device,TEXT("band"))==0.&&bPlaying&&!Drive.IsEmpty()&&Flag(State,TEXT("walkie"))&&
        Str(Child(State,TEXT("social")),TEXT("call")).IsEmpty();
    if(!bWalkie||Clock<A.TalkUntil||Level<=.001f){
        A.Clip[A.TruckLine].OneShot=-1;
    }else if(A.TruckSlot!=Slot&&Since>=0.&&Since<.5){
        A.TruckSlot=Slot;
        A.TruckLine=TruckerA+int32(Seed%4u);
        A.Clip[A.TruckLine].Fire(.21f);
    }
    A.bMuffled=false;A.bOpen=false;A.Slip=0.f;
    A.Power={};A.Hinge={};A.Blade=0.f;
    A.IceTarget=A.DepthTarget=A.PloughTarget=0.f;
    bool bCabRadio=false,bClosedCar=false;
    if(!bPlaying){
        bRadioWanted=false;
        A.bBlink=A.bDoor=false;
        A.YardDogAt=-1;
        A.Fridge=A.Lamp=0.f;
        return 0.f;
    }
    auto Near=[&](double PX,double PZ,double R){return DistanceGain(PX-X,PZ-Z,R);};
    auto Pan=[&](double PX,double PZ){return A.Side(PX-X,PZ-Z);};
    const auto At=Child(State,TEXT("speakerAt"));
    A.Receiver.Add(float(Num(State,TEXT("speakerGain"))),At?Pan(Num(At,TEXT("x")),Num(At,TEXT("z"))):0.f);
    const FString Weather=Str(State,TEXT("weather"));
    A.Crystal=FMath::Clamp(float((-Num(State,TEXT("temperature"))-1.)/18.),0.f,1.f);
    const double Cycle=FMath::Fmod(Seconds+11.,78.);
    const bool bOutage=(Weather==TEXT("storm")||Weather==TEXT("blizzard"))&&Cycle>.31&&Cycle<4.2;
    const bool InStair=Flat==TEXT("hall")||Flat==TEXT("tower");
    const bool InTunnel=Flat==TEXT("passage");
    const bool InBay=X> -112.&&X< -103.&&Z>59.&&Z<68.;
    A.EchoTarget=InStair?.26f:InTunnel?.35f:InBay?.17f:0.f;
    A.BlockNoise=bOutage||!bPlaying?0.f:InStair?.97f:Flat==TEXT("room")?.60f:
        .29f*FMath::Max(Near(24.,56.,10.),FMath::Max(Near(333.,-113.,10.),Near(391.,-113.,10.)));
    A.Hiss=Near(-379.,-164.,283.)*.028f+Near(-594.,-319.,180.)*.016f;
    A.ActiveFlakes=Weather==TEXT("blizzard")?1.f:Weather==TEXT("snow")?.46f:0.f;
    if(!bOutage){
        if(Flat==TEXT("room")&&Flag(Town,TEXT("radio")))A.Receiver.Add(.85f,Pan(25.22,50.));
        if(Flat==TEXT("room")&&Flag(Town,TEXT("tv"))){
            A.Screen.Add(Near(28.1,55.4,8.),Pan(28.1,55.4));
            A.bTestPattern=Num(Town,TEXT("channel"))==1.;
            A.Forecast=Weather==TEXT("storm")?5:Weather==TEXT("rain")?4:
                Weather==TEXT("fog")||Weather==TEXT("overcast")?6:
                Weather==TEXT("snow")||Weather==TEXT("blizzard")?7:3;
        }
        const double Hour=Num(State,TEXT("hour"));
        if(Hour>=17.||Hour<1.){
            A.Windows.Add(Near(327.36,-113.14,16.),Pan(327.36,-113.14));
            A.Windows.Add(Near(385.36,-113.14,16.),Pan(385.36,-113.14));
        }
    }
    const auto Box17=Child(Town,TEXT("shop"));
    const int Tape=int(Num(Box17,TEXT("cassette")));
    const bool InWorkshop=X> -112.&&X< -103.&&Z>59.&&Z<68.;
    const float DeckGain=Near(-104.,61.,17.)*(InWorkshop||Flag(Town,TEXT("garageOpen"))?1.f:.22f);
    A.bAtTape=InWorkshop&&Tape==2&&Flag(Town,TEXT("garageRadio"));
    if(Flag(Town,TEXT("garageRadio"))){
        if(Tape==0)A.Receiver.Add(DeckGain,Pan(-104.,61.));
        if(Tape==1)A.Disco.Add(DeckGain,Pan(-104.,61.));
        if(Tape==2&&bRadioWanted&&A.bDeckSource)A.Playlist.Add(DeckGain,Pan(-104.,61.));
    }
    const int TapeVideo=int(Num(Box17,TEXT("channel")));
    if(!bOutage&&TapeVideo&&Near(-104.66,67.39,10.)>.01f){
        A.Screen.Add(Near(-104.66,67.39,10.),Pan(-104.66,67.39));
        A.bTestPattern=TapeVideo==3;
        A.Forecast=TapeVideo==1?3:6;
    }
    A.Receiver.Add(.40f*Near(28.,341.,9.),Pan(28.,341.));
    if(Num(Shared,TEXT("radio"))==1.)A.Receiver.Add(Near(11.92,89.41,18.),Pan(11.92,89.41));
    if(Num(Shared,TEXT("radio"))==2.)A.Disco.Add(Near(11.92,89.41,17.),Pan(11.92,89.41));
    if(Flag(Shared,TEXT("disco")))A.Disco.Add(Near(29.,-122.,22.),Pan(29.,-122.));
    A.Disco.Gain*=Level;
    if(bRadioWanted&&!A.MusicUid.IsEmpty()){
        if(A.HandUid==A.MusicUid)A.Playlist.Add(1.f,0.f);
        else Each(State,TEXT("drops"),[&](const FObj& Drop){
            if(Str(Drop,TEXT("uid"))==A.MusicUid){
                const double PX=Num(Drop,TEXT("x")),PZ=Num(Drop,TEXT("z"));
                A.Playlist.Add(Near(PX,PZ,22.),Pan(PX,PZ));
            }
        });
    }
    Each(State,TEXT("vehicles"),[&](const FObj& Car){
        const FString Id=Str(Car,TEXT("id"));
        const bool bLocal=Id==Drive&&!Drive.IsEmpty();
        const bool bDoor=Flag(Car,TEXT("door_fl"))||Flag(Car,TEXT("door_fr"))||
            Flag(Car,TEXT("door_rl"))||Flag(Car,TEXT("door_rr"))||Flag(Car,TEXT("trunk"));
        const bool bOpen=bDoor||Flag(Car,TEXT("windows"))||Flag(Car,TEXT("sunroof"));
        const bool bSub=Flag(Car,TEXT("subwoofer"));
        const double PX=Num(Car,TEXT("x")),PZ=Num(Car,TEXT("z"));
        const float Side=bLocal?0.f:Pan(PX,PZ);
        const float Gain=bLocal?1.f:(bOpen?.82f:bSub?.43f:.32f)*Near(PX,PZ,bOpen?23.:bSub?19.:10.);
        if(Flag(Car,TEXT("station"))&&(Gain>A.Receiver.Gain||bLocal)){
            A.Receiver.Add(Gain,Side);
            A.bMuffled=!bLocal&&!bOpen;
            A.WaveIndex=FMath::Clamp(int32(Num(Car,TEXT("wave"))),0,2);
            A.SubTarget=bSub?(bLocal?.73f:1.04f):0.f;
            bCabRadio=bLocal;
        }
        if(bRadioWanted&&!A.MusicCar.IsEmpty()&&Id==A.MusicCar)A.Playlist.Add(Gain,Side);
        if(bLocal){
            A.bOpen=bOpen;
            A.Cranking=Num(Car,TEXT("starter"))>0.?1.f:0.f;
            // Listen to the host's actual cargo movement. A parked or empty
            // trunk is silent. The sound follows side-to-side load transfer.
            const double CX=Num(Car,TEXT("cargoX")),CY=Num(Car,TEXT("cargoY"));
            const TArray<TSharedPtr<FJsonValue>>* Cargo=nullptr;
            if(!bChanged&&Car->TryGetArrayField(TEXT("cargo"),Cargo)&&Cargo&&!Cargo->IsEmpty()&&
               Clock>=A.NextBump&&FMath::Abs(Num(Car,TEXT("speed")))>1.){
                const double Delta=FMath::Abs(CX-A.CargoX)+FMath::Abs(CY-A.CargoY);
                const double Shock=FMath::Abs(Num(Car,TEXT("bounceRate")));
                const double Swing=FMath::Max(0.,Delta-.01)*16.+FMath::Max(0.,Shock-.05)*3.;
                if(Swing>.11){
                    A.CargoRustle=float(FMath::Min(1.,Swing))*(bThird?.33f:.78f);
                    A.CargoSide=FMath::Clamp(float(CY*7.),-.51f,.51f);
                    A.NextBump=Clock+.14+.001*(NoiseState%70);
                }
            }
            A.CargoX=CX;A.CargoY=CY;
            const auto Glass=Child(Car,TEXT("glass"));
            const float Arm=float(Num(Glass,TEXT("arm")));
            if(Glass&&!bChanged&&!bThird){
                A.Blade=FMath::Min(1.f,FMath::Abs(Arm-A.LastArm)*15.f);
                A.Sleet=float(Num(Glass,TEXT("screen")));
            }
            A.LastArm=Arm;
            const FString Model=Str(Car,TEXT("model"));
            bClosedCar=!bOpen&&!bThird&&Model!=TEXT("bike")&&Model!=TEXT("moped")&&Model!=TEXT("quad")&&Model!=TEXT("sled");
            if(!bChanged&&A.bDoor&&!bDoor)A.Clip[Door].Fire(.37f);
            A.bDoor=bDoor;
            const bool bFlash=Flag(Car,TEXT("blink"));
            if((Num(Car,TEXT("signal"))!=0.||Flag(Car,TEXT("hazards")))&&bFlash!=A.bBlink)A.Relay=1.f;
            A.bBlink=bFlash;
            A.Gear=FMath::Clamp(int32(Num(Car,TEXT("gear"))),-1,5);
            A.Spin=FMath::Clamp(float(Num(Car,TEXT("spin"))),0.f,1.f);
            A.bChains=Flag(Car,TEXT("chains"));
            A.bStuds=Str(Car,TEXT("tyres"))==TEXT("studded");
            const double Bump=FMath::Abs(Num(Car,TEXT("bounceRate")));
            if(!bThird&&!bChanged&&Clock>A.NextRattle&&Bump>.075&&FMath::Abs(Num(Car,TEXT("speed")))>1.8){
                A.Rattle=FMath::Min(1.f,float(Bump)*2.7f);
                A.NextRattle=Clock+.18;
                if(bCold&&Num(Car,TEXT("snowDepth"))>.04)A.Crunch=.19f;
            }
            if(!bChanged&&Crash>.6f){
                const float Severity=FMath::Clamp(float(Num(Car,TEXT("impactSpeed")))/13.f,0.f,1.f);
                Crash=.12f+.30f*Severity;
                if(Severity>.24f)A.Clip[CollisionFX].Fire(.15f+.31f*Severity);
            }
            A.IceTarget=FMath::Clamp(float(Num(Car,TEXT("iceFactor"))),0.f,1.f);
            A.DepthTarget=FMath::Clamp(float(Num(Car,TEXT("snowDepth"))),0.f,1.f);
            A.PloughTarget=FMath::Clamp(float(Num(Car,TEXT("snowBank"))),0.f,1.f);
            A.Slip=FMath::Clamp(float(FMath::Abs(Num(Car,TEXT("slip")))/6.),0.f,1.f);
        }else if(Near(PX,PZ,34.)>0.f&&Flag(Car,TEXT("ignition"))&&Str(Car,TEXT("model"))!=TEXT("bike")){
            const float Moving=FMath::Min(1.f,float(FMath::Abs(Num(Car,TEXT("speed"))))*.10f);
            // Parked vehicles in the save default to ignition=true. Only
            // include vehicles currently moving or occupied by another driver.
            if(Moving<.01f){
                bool bOccupied=false;
                Each(State,TEXT("friends"),[&](const FObj& Friend){
                    if(Str(Child(Friend,TEXT("drive")),TEXT("id"))==Id)bOccupied=true;
                });
                if(!bOccupied)return;
            }
            const float Volume=Near(PX,PZ,34.)*(.25f+Moving*.75f);
            if(Volume>A.Away.Gain){
                A.Away.Add(Volume,Side);
                const auto OtherCar=CarVoice(Str(Car,TEXT("model")));
                const float Revs=float(Num(Car,TEXT("rpm")));
                const int32 Recording=Revs<1540.f?OtherCar.Idle:Revs<3390.f?OtherCar.Mid:OtherCar.High;
                if(Recording!=A.Other)A.RemoteCursor=0.;
                A.Other=Recording;
                A.RemoteRPM=AlderDriveSound::BoundedRate(Revs/(Revs<1540.f?900.f:Revs<3390.f?OtherCar.Tone.MidRPM:OtherCar.Tone.HighRPM));
            }
        }
    });
    if(Drive.IsEmpty())A.bBlink=A.bDoor=false;
    else if(bClosedCar){
        if(!bCabRadio){
            A.Receiver.Gain*=.38f;
            A.bMuffled=true;
        }
        if(A.MusicCar!=Drive&&(A.MusicUid.IsEmpty()||A.HandUid!=A.MusicUid))A.Playlist.Gain*=.38f;
        A.Disco.Gain*=.38f;
    }
    auto TrafficAt=[&](const FObj& Car){
        const double PX=Num(Car,TEXT("x")),PZ=Num(Car,TEXT("z"));
        const float Speed=FMath::Min(1.f,float(FMath::Abs(Num(Car,TEXT("speed"))))*.055f);
        const float Gain=Near(PX,PZ,180.)*Speed;
        A.Traffic.Add(Gain,Pan(PX,PZ));
        if(Gain>.2f&&Num(Car,TEXT("speed"))>2.&&Num(Car,TEXT("speed"))<22.)
            A.OutsideMusic=FMath::Max(A.OutsideMusic,Near(PX,PZ,13.)*Level);
        if(Gain>=A.Traffic.Gain)A.OtherSpeed=.72f+.61f*Speed;
    };
    Each(State,TEXT("traffic"),TrafficAt);
    Each(Town,TEXT("traffic"),TrafficAt);
    A.Fridge=FMath::Max(Near(100.92,-97.42,5.)*(Flag(Child(State,TEXT("estate")),TEXT("fridge"))?1.f:.55f),
        Near(10.63,82.04,5.)*(Flag(Shared,TEXT("fridge"))?1.f:.55f));
    if(Flat==TEXT("room"))A.Fridge=FMath::Max(A.Fridge,Near(19.5,54.2,5.)*(Flag(Town,TEXT("fridge"))?1.f:.55f));
    // The TP-24 louvres face the footpath at +2.24 m. The quiet low
    // fundamental carries around the wall, the vent buzz is strongest in front.
    constexpr double Utilities[][3]={{-405.,1005.,19.},{-544.,-420.,12.},{319.,-90.,16.},{377.,-90.,16.}};
    for(const auto& Box:Utilities){
        const float Core=Near(Box[0],Box[1],Box[2]);
        const float Vent=Near(Box[0],Box[1]+2.24,8.);
        A.Power.Add(.72f*Core+.28f*Vent,Pan(Box[0],Box[1]+1.));
    }
    // Hinges hang 2.8 m to the left of the playset's centre. Each yard
    // has a different rest phase. No hinge simulation runs outside earshot.
    constexpr double Swings[][2]={{48.2,56.},{215.2,-23.},{330.2,-94.},{388.2,-94.}};
    for(const auto& Set:Swings){
        const float Proximity=Near(Set[0],Set[1],15.);
        if(Proximity>A.Hinge.Gain){
            A.Hinge.Add(Proximity,Pan(Set[0],Set[1]));
            A.HingePhase=.031*Set[0];
        }
    }
    constexpr double Lights[][2]={{-544,-420},{1638,857},{132,-561},{-9,56},{9.5,83},{46,97},{118,22},
        {118,-55},{99,-72},{64,-75},{86,-100},{107,-87},{20,364},{-1581,238},{-460,-1039}};
    A.Lamp=0.f;
    for(const auto& L:Lights)A.Lamp=FMath::Max(A.Lamp,Near(L[0],L[1],7.));
    if(bOutage){A.Fridge=A.Lamp=0.f;A.Power={};}
    const double LocalHour=Num(State,TEXT("hour"));
    const bool bLate=LocalHour>=20.||LocalHour<6.;
    if(Clock>=A.NextDog&&bLate&&Clock>=A.TalkUntil){
        // Bark from behind the fences, beyond the nearby animals' 44 m range.
        constexpr double Yards[][2]={{-142.,16.},{-119.,90.},{144.,-17.},{464.,-11.},{-1585.,271.}};
        float Loudest=0.f;
        for(const auto& Yard:Yards){
            const float Audible=Near(Yard[0],Yard[1],235.);
            if(Audible>.035f&&Audible<.81f&&Audible>Loudest){
                A.YardDogX=Yard[0];A.YardDogZ=Yard[1];Loudest=Audible;
            }
        }
        if(Loudest>0.f){
            A.YardDogAt=0;A.YardDogFilter=0.f;
            A.NextDog=Clock+32.+double(NoiseState%26);
        }else A.NextDog=Clock+4.;
    }
    if(A.YardDogAt>=0&&bLate&&Clock>=A.TalkUntil){
        const float Distance=Near(A.YardDogX,A.YardDogZ,235.);
        A.Fence.Add(Distance,Pan(A.YardDogX,A.YardDogZ));
    }
    return bRadioWanted&&A.Playlist.Gain>.01f?0.f:A.Receiver.Gain;
}

void UAlderSoundscape::SetLevels(float MotorLevel,float AmbienceLevel,float RadioLevel,bool bTransmitting)
{
    if(bTransmitting&&Mix)Mix->TalkUntil=Clock+1.4;
    MotorTarget=FMath::Clamp(MotorLevel,0.f,1.f);
    AmbienceTarget=FMath::Clamp(AmbienceLevel,0.f,1.f);
    MusicTarget=FMath::Clamp(RadioLevel,0.f,1.f);
}

void UAlderSoundscape::SetEnabled(bool bNewValue)
{
    bAudible = bNewValue;
    if (!Source && bAudible)
    {
        Wave = NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(AlderMix::Rate);
        Wave->NumChannels = 2;
        Mix=MakeShared<FAlderAcoustics>();
        Samples.SetNumUninitialized(2*AlderMix::Block);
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
    const double Queued=Wave?double(Wave->GetAvailableAudioByteCount())/(2*Rate*sizeof(int16)):0.;
    const double Desired=FMath::Max(Time,0.)+Queued;
    const double Error=Desired-StationClock;
    if(StationClock<0. || (StationLevel<.0001f&&(!Mix||Mix->Dance.Gain<.0001f))){
        StationClock=Desired;
        StationRate=1.;
    }else if(FMath::Abs(Error)>.6){
        // A load, pause or large timeline change. Fade out before re-locking.
        StationTarget=0.f;
        if(Mix)Mix->Disco.Gain=0.f;
    }else{
        StationRate=1.+FMath::Clamp(Error*.025,-.002,.002);
    }
}

void UAlderSoundscape::LocalAcoustics(const FString& Model,const FString& Surface,bool bOpen,bool bInside,double Throttle)
{
    using namespace AlderMix;
    if(!Mix)return;
    auto& A=*Mix;
    const bool bSmall=Model==TEXT("bike")||Model==TEXT("moped")||Model==TEXT("quad")||Model==TEXT("sled")||Model==TEXT("izh")||A.bJet;
    A.bCabin=!Model.IsEmpty()&&!bSmall&&!A.bThird;
    Outside=(bInside||A.bRoom)?.25f:A.bCabin?((bOpen||A.bOpen)?.80f:.30f):1.f;
    A.Dirt=Surface==TEXT("dirt")?1.f:0.f;
    A.Grass=Surface==TEXT("grass")?1.f:0.f;
    A.Car=A.bJet?CarVoice(TEXT("moped")):CarVoice(Model);
    Load=A.bJet?A.JetSpeed:FMath::Clamp(float(FMath::Abs(Throttle)),0.f,1.f);
}

void UAlderSoundscape::UpdateMix(const FString& Season,const FString& Weather,double Hour,double X,double Z,
    bool bDanger,bool bMoving,bool bSprinting,bool bMenu,bool bDriving,double VehicleSpeed,double Rpm,bool bIgnition)
{
    using namespace AlderMix;
    if(!Mix)return;
    auto& A=*Mix;
    bNight = Hour < 6. || Hour >= 20.;
    Quarter = Season == TEXT("summer") ? 1 : Season == TEXT("autumn") ? 2 : Season == TEXT("winter") ? 3 : 0;
    bCold = Quarter == 3;
    bWalk = bMoving&&!bDriving&&!A.bJet; bRun = bSprinting; bThreat = bDanger;
    bEngine=(bDriving&&bIgnition)||A.bJet;
    const float SpeedRpm=A.bJet?1050.f+A.JetSpeed*5300.f:float(Rpm);
    A.WindSpeed=bDriving?FMath::Min(1.f,FMath::Abs(float(VehicleSpeed))/39.f):0.f;
    const bool bWasRunning=A.EngineVoice.Target.bRunning;
    const auto& Tone=A.Car.Tone;
    const AlderDriveSound::FTelemetry Now={FMath::Clamp(SpeedRpm,0.f,7600.f),Load,
        FMath::Abs(float(VehicleSpeed)),A.Spin,A.Gear,bEngine};
    const auto Events=A.EngineVoice.Track(Now,Tone,A.bChanged,bCold);
    if(!A.bChanged&&bWasRunning!=bEngine){
        A.Clip[Start].OneShot=A.Clip[Stop].OneShot=A.Clip[ColdStart].OneShot=-1;
        A.Clip[bEngine?(bCold&&!Tone.bSmall?ColdStart:Start):Stop].Fire(.19f);
    }
    A.bChanged=false;
    if(Events.bShift)A.Clip[Tone.bOldBox?Gearbox:Selector].Fire((Events.bRasp?.19f:.132f)*(A.bThird?.56f:1.f));
    if(Events.bLift&&Clock>A.LastPop+1.6){
        A.Popping=Tone.bTurbo?.113f:.042f;A.LastPop=Clock;
    }
    if(Events.bLift)A.Clip[BlowOff].Fire(A.bThird?.145f:.080f);
    Tyre=bDriving?FMath::Min(1.f,FMath::Abs(float(VehicleSpeed))*.055f):0.f;
    if(bDriving&&bCold)Tyre=FMath::Min(1.f,FMath::Sqrt(Tyre*Tyre+.109f*A.Slip*A.Slip));
    // Keep the original UE sound as a fallback for builds without a field bank.
    if(MotorSource){
        const bool bUseOriginal=bEngine&&A.Clip[A.Car.Idle].PCM.IsEmpty();
        if(bUseOriginal&&!MotorSource->IsPlaying())MotorSource->Play();
        else if(!bUseOriginal&&MotorSource->IsPlaying())MotorSource->Stop();
        if(bUseOriginal){
            MotorSource->SetPitchMultiplier(FMath::Clamp(.62f+SpeedRpm/4400.f,.50f,1.8f));
            MotorSource->SetVolumeMultiplier(.07f*MotorTarget*(.33f+.45f*Load+Tyre*.15f));
        }
    }
    const bool bMP3=bRadioWanted&&bAudible&&A.bPlaying&&A.Playlist.Gain>.001f;
    const float MusicVolume=.16f*A.Playlist.Gain*MusicTarget;
#if PLATFORM_MAC
    AlderMacRadio::SetMix(MacRadio,MusicVolume,A.Playlist.Pan);
    AlderMacRadio::SetPlaying(MacRadio,bMP3);
#else
    if(RadioSource)RadioSource->SetVolumeMultiplier(MusicVolume);
    if(RadioPlayer){
        if(bMP3&&RadioPlayer->IsPaused())RadioPlayer->Play();
        else if(!bMP3&&RadioPlayer->IsPlaying())RadioPlayer->Pause();
    }
#endif
    if (bMenu) Region = Cover;
    else if (X > 25. && Z < -24.) Region = Town;
    else if (X < -24. && Z < -7.) Region = Mill;
    else if (FMath::Square((X+48.)/47.) + FMath::Square((Z-14.)/36.) < 1.65) Region = Shore;
    else Region = Wood;

    RainTarget = Weather == TEXT("storm")?1.5f:Weather==TEXT("rain")?1.f:0.f;
    A.Blizzard=Weather==TEXT("blizzard")?1.f:0.f;
    WindTarget = Weather==TEXT("blizzard")?1.13f:Weather == TEXT("snow") ? .90f : Weather == TEXT("fog") ? .18f : .32f;
    if (bCold) WindTarget += .16f;
    Water = (!bCold && (Region == Shore || Region == Mill || A.bJet)) ? 1.f : 0.f;
}

void UAlderSoundscape::Interaction(const FString& Kind, const FString& Id)
{
    if (!bAudible) return;
    if(Id==TEXT("impact")){Crash=.65f;return;}
    if(Id==TEXT("horn")){
        if(Mix&&!Mix->Clip[AlderMix::Beep].PCM.IsEmpty())Mix->Clip[AlderMix::Beep].Fire(.51f);
        else Horn=.72f;
        return;
    }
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
    if(bRadioWanted&&bAudible&&AlderMacRadio::Finished(MacRadio))RadioEnded();
#endif
    if (!bAudible || !Wave || !Source) return;
    constexpr int32 AheadBytes = 2 * Rate * int32(sizeof(int16)) / 10;
    // UE consumes on the mixer thread. Limit the work in this game-thread tick even after focus loss.
    for (int32 I=0; I<4 && Wave->GetAvailableAudioByteCount()<AheadBytes; ++I)
    {
        RenderBlock(Samples);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    }
}

void UAlderSoundscape::RenderBlock(TArray<int16>& Out)
{
    using namespace AlderMix;
    auto& A=*Mix;
    auto* Bank=A.Clip;
    const double Dt=1./Rate;
    const bool bBirds=!bNight&&!bCold&&Region!=Cover;
    const bool bCrickets=bNight&&!bCold&&Region!=Cover;
    const bool bFieldRain=!Bank[Rainfall].PCM.IsEmpty();
    const float Closed=A.bMuffled?.12f:1.f;
    const float CabinTarget=A.bCabin?(A.bOpen?.42f:1.f):A.bRoom?.68f:0.f;
    const float ShelterTarget=A.bRoof?1.f:0.f;
    const bool bNoIdle=Bank[A.Car.Idle].PCM.IsEmpty();
    for(int32 Frame=0;Frame<Out.Num();Frame+=2){
        Clock+=Dt;
        NoiseState=1664525u*NoiseState+1013904223u;
        const float Noise=float(NoiseState>>8u)/8388608.f-1.f;
        Bed+=.035f*(Noise-Bed);
        River+=.14f*(Noise-River);
        Wind+=.00018f*(WindTarget-Wind);
        A.Squall+=.00009f*(A.Blizzard-A.Squall);
        Rain+=.00035f*(RainTarget-Rain);
        A.OpenAir+=.00055f*(Outside-A.OpenAir);
        A.Cabin+=.00055f*(CabinTarget-A.Cabin);
        A.Shelter+=.00048f*(ShelterTarget-A.Shelter);
        A.Highway+=.00032f*(A.Traffic.Gain-A.Highway);
        A.Motor.Blend(A.Away);
        A.MotorVolume+=.0012f*(MotorTarget-A.MotorVolume);
        A.Ambience+=.0012f*(AmbienceTarget-A.Ambience);
        float Side=0.f;
        const float Gust=.60f+.22f*FMath::Sin(Clock*.43)+.13f*FMath::Sin(Clock*1.19);
        float Signal=Wind*Gust*Bed*.38f;
        Signal+=Water*(.07f*River+.012f*FMath::Sin(Clock*44.+2.*FMath::Sin(Clock*.24)));
        if(Rain>.0005f&&A.Shelter<.999f){
            Signal+=Rain*(1.f-A.Shelter)*(bFieldRain?.137f*Bank[Rainfall].Loop():.034f*Noise+.045f*River);
        }
        if(A.Highway>.001f){
            const float Roll=Bank[Tyres].Read(A.TrafficCursor,A.OtherSpeed);
            const float Pass=A.Highway*(.09f*Bank[Traffic].Loop()+A.Highway*(.064f*Bed+.074f*Roll));
            Signal+=Pass;
            Side+=Pass*A.Traffic.Pan;
        }
        if(Rail>.001f){
            const double T=FMath::Fmod(Clock,.42);
            const float Rolling=Rail*(.29f*Bank[Train].Loop()+.063f*River+.014f*FMath::Sin(Clock*Tau*71.));
            Signal+=Rolling;
            Side+=Rolling*A.RailPan;
            if(T<.04||(T>.11&&T<.14))Signal+=Rail*(.13f*Bed+.026f*Noise);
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
        const float Bark=Bank[Dog].Pop();
        Signal+=Bark;
        Side+=Bark*A.DogPan;
        if(A.YardDogAt>=0){
            A.YardDog.Blend(A.Fence);
            const auto& DogSamples=Bank[Dog].PCM;
            if(DogSamples.IsValidIndex(A.YardDogAt)){
                const float Recorded=DogSamples[A.YardDogAt++]/32768.f;
                A.YardDogFilter+=(.13f+.21f*A.YardDog.Gain)*(Recorded-A.YardDogFilter);
                const float FarBark=A.YardDogFilter*.092f*A.YardDog.Gain;
                Signal+=FarBark;Side+=FarBark*A.YardDog.Pan;
            }else{
                A.YardDogAt=-1;A.YardDog={};
            }
        }
        const float Calm=FMath::Max(.16f,1.f-Rain*.52f);
        if(bBirds)Signal+=Bank[Birds].Loop()*Calm*(Region==Wood?.079f:.043f);
        if(bCrickets)Signal+=Bank[Crickets].Loop()*Calm*.05f;
        if(A.Squall>.002f){
            // A slowly drifting narrow whistle over the existing wind bed.
            A.GustPhase+=Tau*Dt*(342.+Gust*174.+22.*FMath::Sin(Clock*.69));
            if(A.GustPhase>Tau)A.GustPhase-=Tau;
            const float Whiteout=A.Squall*Gust*Gust*(.086f*River+.014f*Noise+.012f*FMath::Sin(A.GustPhase));
            Signal+=Whiteout;
            Side+=Whiteout*.43f*FMath::Sin(Clock*.67);
        }
        A.SceneTime+=Dt;
        A.Courtyard.Blend(A.Windows);
        A.TV.Blend(A.Screen);
        if(A.Courtyard.Gain>.001f){
            const float Wall=.074f+.17f*A.Courtyard.Gain;
            A.WindowFilter+=Wall*(StationSample(A.SceneTime+12.)-A.WindowFilter);
            const float Tune=A.Courtyard.Gain*MusicTarget*.35f*A.WindowFilter;
            Signal+=Tune;Side+=Tune*A.Courtyard.Pan;
        }
        if(A.TV.Gain>.001f){
            const auto& Presenter=Bank[FirstVoice+A.Forecast].PCM;
            const int32 At=int32(FMath::Fmod(A.SceneTime,26.)*Rate);
            const float Programme=A.bTestPattern?.009f*Noise+.004f*FMath::Sin(Tau*777.*Clock):
                Presenter.IsValidIndex(At)?float(Presenter[At])*(.22f/32768.f):.28f*StationSample(A.SceneTime);
            A.TVFilter+=.44f*(Programme-A.TVFilter);
            const float Set=A.TV.Gain*MusicTarget*A.TVFilter;
            Signal+=Set;Side+=Set*A.TV.Pan;
        }
        A.Transformer.Blend(A.Power);
        if(A.Transformer.Gain>.001f){
            const double Mains=Clock*Tau*50.;
            const double Coil=.0108*FMath::Sin(2.*Mains)+.0023*FMath::Sin(Mains);
            const double Grille=.0036*FMath::Sin(4.*Mains)+.0018*FMath::Sin(6.*Mains)+.011*Bed;
            const float Hum=float((Coil+A.Transformer.Gain*Grille)*(.93+.07*FMath::Sin(Clock*.88)))*A.Transformer.Gain;
            Signal+=Hum; Side+=Hum*A.Transformer.Pan;
        }
        A.Creak.Blend(A.Hinge);
        if(A.Creak.Gain>.001f&&Gust*Wind>.19f){
            const double At=FMath::Fmod(Clock+A.HingePhase+.084*FMath::Sin(Clock*.67),2.63);
            const bool Back=At>1.31;
            const double T=Back?At-1.31:At;
            if(T<.36){
                const double Phase=Tau*T*((Back?630.:754.)-(Back?210.:252.)*T);
                const double Whine=FMath::Sin(Phase+.59*FMath::Sin(T*81.))+.23*FMath::Sin(1.997*Phase);
                const double Squeak=Whine*AlderWinterFM::Gate(T,.31,.033,.247);
                const double Knock=(River+.31*FMath::Sin(T*Tau*186.))*AlderWinterFM::Gate(T-.26,.10,.009,.091);
                const float Pull=FMath::Min(.8f,Gust*Wind-.19f);
                const float Sound=float(Squeak+.61*Knock)*Pull*A.Creak.Gain*(Back?.024f:.033f);
                Signal+=Sound; Side+=Sound*A.Creak.Pan;
            }
        }
        if(A.OutsideMusic>.002f){
            A.MuffledBass+=.048f*(DanceSample(A.SceneTime*.975)-A.MuffledBass);
            const float Stereo=A.MuffledBass*A.OutsideMusic*.17f;
            Signal+=Stereo;Side+=Stereo*A.Traffic.Pan;
        }
        if(A.BlockNoise>.002f){
            const double T=FMath::Fmod(A.SceneTime,49.);
            const float Drum=.005f*FMath::Sin(Tau*64.*Clock+1.7*FMath::Sin(Clock*5.))+.019f*Bed;
            const auto& Hall=Bank[FirstVoice+15].PCM;
            const int32 Word=int32((T-19.8)*Rate);
            const float Chat=Hall.IsValidIndex(Word)?float(Hall[Word])*(.125f/32768.f):0.f;
            const float Drill=!bNight&&T>7.&&T<10.&&FMath::Fmod(T,.68)<.45?
                float(.016*FMath::Sin(Clock*Tau*124.+River*2.7)+.031*River):0.f;
            Signal+=A.BlockNoise*(Drum+Chat+Drill);Side-=A.BlockNoise*.24f*(Chat+Drill);
        }
        if(A.Lamp>.01f&&bNight)Signal+=A.Lamp*(.004f*FMath::Sin(Clock*Tau*300.)+.007f*River);
        // A closed cabin attenuates and filters exterior sound, but the
        // close-miked patter on the glass and dashboard remain audible.
        // Deep snow softens high frequencies before they reach the cabin.
        A.WinterMuffle+=.00029f*((bCold?.16f+.33f*A.Squall:0.f)-A.WinterMuffle);
        A.OutsideFilter+=(.12f+.85f*A.OpenAir*A.OpenAir)*(1.f-A.WinterMuffle)*(Signal-A.OutsideFilter);
        Signal=A.OutsideFilter*A.OpenAir;
        Side*=A.OpenAir*A.OpenAir;
        if(Rain>.0005f&&(A.Cabin>.0005f||A.Shelter>.0005f)){
            const float Drip=FMath::Lerp(A.Cabin*.142f,.065f,A.Shelter);
            Signal+=Rain*Drip*Bank[Roof].Loop();
        }
        if(A.Fridge>.001f)Signal+=A.Fridge*(.014f*FMath::Sin(Clock*Tau*49.7+Bed)+.006f*FMath::Sin(Clock*Tau*99.4)+.034f*Bed);
        Signal*=A.Ambience;
        Side*=A.Ambience;
        if(A.Motor.Gain>.001f){
            A.RemoteRate+=.0009f*(A.RemoteRPM-A.RemoteRate);
            const float Pass=A.Motor.Gain*A.MotorVolume*A.OpenAir*.15f*Bank[A.Other].Read(A.RemoteCursor,A.RemoteRate);
            Signal+=Pass;
            Side+=Pass*A.Motor.Pan;
        }
        Signal+=MusicTarget*Bank[A.TruckLine].Pop();
        for(auto& Stream:Talkers)if(Stream.Cursor<Stream.Samples.Num())Signal+=Stream.Samples[Stream.Cursor++];
        if(A.CargoRustle>.001f){
            const float Rustle=A.CargoRustle*(.073f*River+.035f*Noise+.033f*FMath::Sin(Clock*Tau*132.));
            Signal+=Rustle; Side+=Rustle*A.CargoSide;
            A.CargoRustle*=.99923f;
        }
        A.Wipe+=.0013f*(A.Blade-A.Wipe);
        if(A.Wipe>.003f)Signal+=A.Wipe*(.09f*Bed+.045f*River)*(.25f+.75f*A.Sleet);
        if(A.Rattle>.001f){
            const float Buzz=A.Rattle*(A.Car.Tone.bOldBox?.047f:.015f);
            Signal+=Buzz*(.66f*(Noise-River)+.34f*FMath::Sin(Clock*Tau*416.));
            A.Rattle*=.9987f;
        }
        if(A.ActiveFlakes>.001f&&A.Cabin>.04f&&Noise>.988f)
            Signal+=A.ActiveFlakes*A.Cabin*.012f*(Noise-River);
        if(A.Crunch>.0001f){Signal+=A.MotorVolume*A.Crunch*(.41f*River+.18f*Noise);A.Crunch*=.9991f;}
        if(A.Cranking>.01f)Signal+=A.MotorVolume*.032f*(.65f+.35f*FMath::Sin(33.*Clock))*FMath::Sin(Clock*Tau*176.+Bed);
        if(A.Popping>.0001f){Signal+=A.MotorVolume*A.Popping*(.73f*River+.42f*Bed);A.Popping*=.99725f;}
        Signal+=Bank[CollisionFX].Pop();
        if(Crash>.0001f){
            Signal+=Crash*(.44f*River+.16f*Noise+.26f*FMath::Sin(Clock*Tau*77.));
            Crash*=.99952f;
        }
        if(Mist>.0001f){Signal+=Mist*(Noise-River);Mist*=.99986f;}
        if(Splash>.0001f){Signal+=Splash*(River+.52f*Bed);Splash*=.99978f;}
        if(Click>.0001f){Signal+=Click*(.6f*Noise+.4f*FMath::Sin(Clock*Tau*2350.));Click*=.992f;}
        if(A.Relay>.0001f){
            const float ClickTone=FMath::Sin(Clock*Tau*(A.bBlink?1330.:890.));
            Signal+=A.Relay*(.083f*ClickTone+.12f*Noise);
            A.Relay*=.9938f;
        }
        if(Breath>.0001f){Signal+=Breath*River;Breath*=.99989f;}
        Signal+=Bank[Door].Pop()+Bank[Beep].Pop();
        Signal+=A.MotorVolume*(Bank[Start].Pop()+Bank[Stop].Pop()+Bank[ColdStart].Pop()
                              +Bank[Gearbox].Pop()+Bank[Selector].Pop()+Bank[BlowOff].Pop());
        Engine+=.0007f*((bEngine?1.f:0.f)-Engine);
        if(Engine>.001f){
            const auto& Voice=A.Car;
            const float Motor=A.EngineVoice.Render(Voice.Tone,Bank[Voice.Idle],Bank[Voice.Mid],
                Bank[Voice.High],Bank[Overrun],A.Cabin,Noise,River,bNoIdle);
            Signal+=Engine*A.MotorVolume*Motor;
            if(A.bJet)Signal+=A.Ambience*A.JetSpeed*(.14f*River+.032f*Noise);
        }
        // Wind follows ground speed. A spinning tyre can be loud while the
        // car is motionless, but must never trigger highway wind on its own.
        A.Rush+=.0007f*(A.WindSpeed-A.Rush);
        if(A.Rush>.01f){
            const float Stream=A.Rush*A.Rush*(.32f+.68f*A.OpenAir)*A.Ambience;
            Signal+=Stream*(.11f*Bed+.060f*River+.021f*(Noise-River));
            Side+=Stream*.028f*(River-Bed)*FMath::Sin(Clock*3.1);
        }
        // Rolling noise persists when coasting with the engine switched off.
        A.Road+=.00065f*(Tyre-A.Road);
        A.SpinMix+=.0011f*(A.Spin-A.SpinMix);
        if(A.Road>.001f||A.SpinMix>.001f){
            const float Rotation=FMath::Min(1.f,A.Road+.84f*A.SpinMix);
            const double RateWheel=.61+.73*Rotation;
            // The wheels crossing one edge of an ice patch should not click.
            A.IceBlend+=.0012f*(A.IceTarget-A.IceBlend);
            A.DepthBlend+=.0012f*(A.DepthTarget-A.DepthBlend);
            A.PloughBlend+=.0025f*(A.PloughTarget-A.PloughBlend);
            const float Soft=1.f-A.Grass-A.Dirt;
            const float DirtGain=A.Dirt+.26f*A.Grass+(bCold?.25f:0.f);
            const float Rubber=Bank[Tyres].Loop(RateWheel);
            float Wheel=Soft*.12f*Bank[Asphalt].Loop(RateWheel);
            Wheel+=DirtGain*.17f*Bank[Gravel].Loop(RateWheel);
            Wheel+=A.Grass*(.11f*Rubber+.048f*River)+(.025f+.022f*Rain)*Noise;
            Wheel+=A.Slip*(.16f*Rubber+.055f*Noise);
            if(DirtGain>0.f&&Noise>.994f)Wheel+=DirtGain*.085f;
            if(bCold){
                const float Snow=Bank[SnowRoad].Loop(RateWheel);
                const float Powder=(.056f+.089f*A.DepthBlend)*River+.024f*Rubber+.118f*Snow;
                A.TyrePhase+=Dt*(8.+91.*Rotation);
                if(A.TyrePhase>=1.){
                    A.TyrePhase-=1.;
                    A.SnowPulse=A.bChains?.21f:A.bStuds?.094f:.038f+A.DepthBlend*.043f;
                }
                A.SnowPulse*=.974f;
                Wheel=A.SnowPulse*(Noise-River);
                const float Glaze=.035f*Rubber+.008f*Noise+A.Slip*(.06f*(Noise-River)+.16f*Rubber);
                const float Plough=A.PloughBlend*(.48f*Bed+.21f*River);
                Wheel+=FMath::Lerp(Powder,Glaze,A.IceBlend)+Plough;
                Wheel+=A.SpinMix*(.21f*Snow+.134f*(River-Bed)+.056f*(Noise-River));
            }else Wheel+=A.SpinMix*(.22f*Rubber+.085f*(Noise-River));
            Signal+=A.Ambience*Rotation*(.62f+.38f*A.OpenAir)*Wheel;
        }
        if(Horn>.0001f){Signal+=Horn*(.12f*FMath::Sin(Clock*Tau*315.f)+.08f*FMath::Sin(Clock*Tau*392.f));Horn*=.99972f;}
        if(Region==Cover&&Clock>=NextNote){
            constexpr float Roots[]={146.83f,164.81f,130.81f,110.f};
            const int32 Degree=Motifs[Cover][NoteIndex%6]+(Quarter==2&&(NoteIndex%3)==2?-2:0);
            PitchHz=Roots[Quarter]*FMath::Pow(2.f,(Degree+(bNight?-5:0))/12.f);
            MusicAmp=.055f;
            ++NoteIndex;
            NextNote=Clock+(bThreat?.82:bNight?3.2:2.3)+((NoteIndex%6)==0?2.8:0.)+(bCold?.65:0.);
        }
        if(MusicAmp>.00001f){
            VoicePhase+=Dt*Tau*PitchHz;
            if(VoicePhase>Tau)VoicePhase-=Tau;
            OverPhase+=Dt*Tau*PitchHz*1.499;
            if(OverPhase>Tau)OverPhase-=Tau;
            Signal+=MusicAmp*(.68f*FMath::Sin(VoicePhase)+.28f*FMath::Sin(OverPhase)+.09f*FMath::Sin(2.*VoicePhase));
            MusicAmp*=bThreat?.99991f:.99995f;
        }
        A.Sub+=.00067f*(A.SubTarget-A.Sub);
        A.Radio.Blend(A.Receiver);
        A.Dance.Blend(A.Disco);
        StationLevel+=.0012f*(StationTarget-StationLevel);
        if((StationLevel>.00001f||A.Dance.Gain>.00001f)&&StationClock>=0.){
            if(StationLevel>.00001f){
                // Read the announcer at the host's position, so joining late
                // doesn't restart an advert. Duck just this station's music.
                const bool Alert=A.Voice==12;
                const int32 ProgrammeVoice=Alert?12:A.WaveIndex?12+A.WaveIndex:A.Voice;
                const auto& Announcer=Bank[FirstVoice+ProgrammeVoice].PCM;
                // The stream runs up to 132 ms ahead. Leave a short lead-in
                // for the next host snapshot before opening the speech fader.
                const int32 At=int32(((Alert?StationClock-A.AlertAt:FMath::Fmod(StationClock,A.WaveIndex?85.:35.))-.24)*Rate);
                const bool bLine=Announcer.IsValidIndex(At);
                A.Duck+=.0009f*((bLine?1.f:0.f)-A.Duck);
                const float Speech=bLine?Announcer[At]*(.55f/32768.f):0.f;
                const float Music=A.WaveIndex==1?DanceSample(StationClock):A.WaveIndex==2?
                    .76f*StationSample(StationClock*.84+16.):bCold?AlderWinterFM::Sample(StationClock):StationSample(StationClock);
                const float Programme=Speech+(1.f-.78f*A.Duck)*Music+A.Hiss*(Noise-River);
                A.RadioFilter+=Closed*(Programme-A.RadioFilter);
                // About 100 Hz at 24 kHz. Only the shared station is PCM
                // here. Local MP3s are streamed by the platform player.
                A.Bass+=.026f*(A.RadioFilter-A.Bass);
                const float FM=StationLevel*(A.RadioFilter+A.Sub*A.Bass);
                Signal+=FM;
                Side+=FM*A.Radio.Pan;
            }
            if(A.Dance.Gain>.00001f){
                const float Disco=DanceSample(StationClock)*A.Dance.Gain;
                Signal+=Disco;
                Side+=Disco*A.Dance.Pan;
            }
            StationClock+=Dt*StationRate;
        }
        if(bWalk&&Clock>=NextStep){
            Step=bRun?.24f:.14f;
            if(bCold&&!A.bRoom&&!A.bCabin){
                A.BootAge=0.;A.IcySteps=bRun?.19f:.14f;
            }
            NextStep=Clock+(bRun?.36:.52);
        }
        Signal+=Step*((bCold?.65f:.90f)*Bed+(Region==Town||Region==Mill?.20f*Noise:.10f*Noise));
        Step*=.9988f;
        if(A.BootAge<.21){
            // Snow compresses under the heel and crunches again at toe-off.
            const double Heel=AlderWinterFM::Gate(A.BootAge,.102,.008,.088);
            const double Toe=AlderWinterFM::Gate(A.BootAge-.084,.126,.024,.096);
            const float Chips=(Noise>.92f||Noise<-.92f)?.36f:.083f;
            Signal+=float(Heel+.74*Toe)*A.IcySteps*((.77f-.22f*A.Crystal)*River+(.37f+1.12f*A.Crystal)*Chips*(Noise-River));
            A.BootAge+=Dt;
        }
        if(Strike>.00005f){
            BellPhase+=Dt*Tau*StrikeHz;
            if(BellPhase>Tau)BellPhase-=Tau;
            Signal+=Strike*(.78f*FMath::Sin(BellPhase)+.22f*FMath::Sin(BellPhase*2.7));
            Strike*=.99930f;
        }
        if(A.DialAge<1.6){
            if(A.Melody>=0&&A.Melody<3){
                constexpr int32 Notes[3][8]={{7,5,-2,0,5,3,-4,-2},{12,19,12,7,0,7,0,7},{0,-5,2,7,3,7,3,-5}};
                const double T=FMath::Fmod(A.DialAge,.20);
                const int32 N=FMath::Min(7,int32(A.DialAge*5.));
                const double ToneHz=440.*FMath::Pow(2.f,Notes[A.Melody][N]/12.f);
                Signal+=float(.055*A.Ambience*FMath::Sin(Tau*T*ToneHz)*AlderWinterFM::Gate(T,.18,.01,.09));
            }
            A.DialAge+=Dt;
        }
        A.EchoAmount+=.00036f*(A.EchoTarget-A.EchoAmount);
        const float Delayed=A.Echo[A.EchoIndex];
        A.Echo[A.EchoIndex]=Signal+Delayed*A.EchoAmount;
        A.EchoIndex=(A.EchoIndex+1)%2304;
        Signal+=Delayed*A.EchoAmount;
        Out[Frame]=int16(FMath::Clamp(Signal-Side,-.94f,.94f)*32767.f);
        Out[Frame+1]=int16(FMath::Clamp(Signal+Side,-.94f,.94f)*32767.f);
    }
}

void UAlderSoundscape::EndPlay(const EEndPlayReason::Type Reason)
{
    bRadioWanted=false;
    Mix.Reset();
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

FString UAlderSoundscape::MusicDirectory(){
#if PLATFORM_MAC && !WITH_EDITOR
    // Do not write into a signed .app bundle.
    return FPaths::ConvertRelativePathToFull(FString(FPlatformProcess::UserDir())/TEXT("ALongLife/Music"));
#else
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Music"));
#endif
}
void UAlderSoundscape::OpenMusicFolder(){IFileManager::Get().MakeDirectory(*MusicDirectory(),true);FPlatformProcess::ExploreFolder(*MusicDirectory());}
FString UAlderSoundscape::ImportRadio()
{
    IFileManager::Get().MakeDirectory(*MusicDirectory(),true);
#if WITH_EDITOR
    TArray<FString> Files;
    if(auto* Desktop=FDesktopPlatformModule::Get())if(Desktop->OpenFileDialog(nullptr,TEXT("Добавить музыку в автомобиль или колонку"),MusicDirectory(),TEXT(""),TEXT("MP3 (*.mp3)|*.mp3"),EFileDialogFlags::Multiple,Files)){
        int32 Count=0;
        for(const FString& File:Files){if(!FPaths::GetExtension(File).Equals(TEXT("mp3"),ESearchCase::IgnoreCase))continue;
            FString Dest=MusicDirectory()/FPaths::GetCleanFilename(File);
            if(FPaths::IsSamePath(File,Dest)){Count++;continue;}
            const FString Base=FPaths::GetBaseFilename(File);
            for(int32 I=2;IFileManager::Get().FileExists(*Dest);I++)Dest=MusicDirectory()/FString::Printf(TEXT("%s_%d.mp3"),*Base,I);
            if(IFileManager::Get().Copy(*Dest,*File,false)==COPY_OK)Count++;
        }
        return FString::Printf(TEXT("Добавлено MP3: %d. R в машине, с колонкой или у кассеты «Своя запись»."),Count);
    }
    return TEXT("Загрузка отменена.");
#else
    OpenMusicFolder();return TEXT("Положите MP3 в открытую папку Music. R в машине, с колонкой или у кассеты «Своя запись».");
#endif
}
FString UAlderSoundscape::ToggleRadio(bool bDriving)
{
    if(!bAudible||!Mix)return TEXT("Сначала включите звук в настройках.");
    if(bRadioWanted){bRadioWanted=false;if(RadioPlayer)RadioPlayer->Pause();
#if PLATFORM_MAC
        AlderMacRadio::SetPlaying(MacRadio,false);
#endif
        return TEXT("Личные MP3 выключены.");}
    Mix->bDeckSource=!bDriving&&Mix->bAtTape;
    if(!bDriving&&!Mix->bDeckSource&&Mix->HandUid.IsEmpty())return TEXT("Сядьте в машину, возьмите колонку или вставьте кассету в гараже.");
    Mix->MusicCar=bDriving?Mix->CarId:FString();
    Mix->MusicUid=bDriving||Mix->bDeckSource?FString():Mix->HandUid;
    IFileManager::Get().MakeDirectory(*MusicDirectory(),true);
    Tracks.Reset();IFileManager::Get().FindFiles(Tracks,*(MusicDirectory()/TEXT("*")),true,false);
    Tracks.RemoveAll([](const FString& File){return !FPaths::GetExtension(File).Equals(TEXT("mp3"),ESearchCase::IgnoreCase);});Tracks.Sort();
    if(Tracks.IsEmpty())return TEXT("Личные MP3 — Esc → Добавить MP3. Включение — R.");
#if PLATFORM_MAC
    if(!MacRadio)MacRadio=AlderMacRadio::Create();
#else
    if(!RadioPlayer){RadioPlayer=NewObject<UMediaPlayer>(this);RadioPlayer->PlayOnOpen=true;
        RadioPlayer->OnEndReached.AddDynamic(this,&UAlderSoundscape::RadioEnded);RadioPlayer->OnMediaOpenFailed.AddDynamic(this,&UAlderSoundscape::RadioFailed);
        RadioSource=NewObject<UMediaSoundComponent>(GetOwner());RadioSource->SetMediaPlayer(RadioPlayer);RadioSource->SetVolumeMultiplier(.14f);RadioSource->RegisterComponent();RadioSource->Start();}
#endif
    bRadioWanted=true;
    TrackIndex=TrackIndex%Tracks.Num();
    PlayRadioTrack();
    if(!bRadioWanted)return RadioTrack;
    return FString(bDriving?TEXT("Машина · "):Mix->bDeckSource?TEXT("Кассета · "):TEXT("Колонка · "))+RadioTrack;
}
void UAlderSoundscape::PlayRadioTrack(){
    if(Tracks.IsEmpty())return;
    RadioTrack=Tracks[TrackIndex];
#if PLATFORM_MAC
    if(!AlderMacRadio::Open(MacRadio,MusicDirectory()/RadioTrack,0.f)){bRadioWanted=false;RadioTrack=TEXT("Не удалось воспроизвести MP3");}
    else if(!bAudible)AlderMacRadio::SetPlaying(MacRadio,false);
#else
    if(RadioPlayer&&!RadioPlayer->OpenFile(MusicDirectory()/RadioTrack))RadioFailed(RadioTrack);
#endif
}
void UAlderSoundscape::RadioEnded(){if(bRadioWanted&&!Tracks.IsEmpty()){TrackIndex=(TrackIndex+1)%Tracks.Num();PlayRadioTrack();}}
void UAlderSoundscape::RadioFailed(FString Url){bRadioWanted=false;RadioTrack=TEXT("Не удалось воспроизвести MP3");UE_LOG(LogTemp,Warning,TEXT("Car radio could not decode selected MP3"));}

void UAlderSoundscape::QueueVoice(const FString& Speaker,const TArray<uint8>& Packet,float Gain)
{
    if(!bAudible||!Mix||Speaker.IsEmpty()||!FMath::IsFinite(Gain))return;
    Mix->TalkUntil=Clock+1.4;
    Mix->Clip[Mix->TruckLine].OneShot=-1;
    FTalker* Out=nullptr;
    for(auto& Voice:Talkers)if(Voice.Name==Speaker){Out=&Voice;break;}
    if(!Out)for(auto& Voice:Talkers)if(Clock-Voice.Last>1.){Out=&Voice;break;}
    if(!Out)return;
    if(Out->Cursor>0){Out->Samples.RemoveAt(0,Out->Cursor,EAllowShrinking::No);Out->Cursor=0;}
    const bool bFM=Speaker.StartsWith(TEXT("FM-"));
    auto& Receiver=Mix->Handset[Out-Talkers];
    if(Out->Name!=Speaker||Out->Samples.Num()>4800||Clock-Out->Last>.25){
        Out->Samples.Reset();
        Receiver=AlderWinterFM::FReceiver{};
    }
    Out->Last=Clock;Out->Name=Speaker;
    const float Scale=.76f*FMath::Clamp(Gain,0.f,1.f)/128.f;
    for(const uint8 Byte:Packet){
        const float Raw=float(int32(Byte)-128);
        const float V=bFM?Receiver.Voice(Raw/128.f)*(Scale*128.f):Raw*Scale;
        const float Prev=Out->Samples.IsEmpty()?V:Out->Samples.Last();
        Out->Samples.Add((Prev+V)*.5f);Out->Samples.Add(V);
    }
}
void UAlderSoundscape::NatureCall(const FString& Kind,float Gain){
    if(!bAudible)return;
    if(Kind==TEXT("splash")){Splash=.33f;return;}
    if(Kind==TEXT("reel")){Click=.15f;return;}
    if(Kind==TEXT("bark")&&Mix&&!Mix->Clip[AlderMix::Dog].PCM.IsEmpty()){
        Mix->DogPan=0.f;
        Mix->NextDog=Clock+19.;
        Mix->YardDogAt=-1;Mix->YardDog={};
        Mix->Clip[AlderMix::Dog].Fire(.32f*FMath::Clamp(Gain,0.f,1.f));
        return;
    }
    CallType=Kind==TEXT("bark")?1:Kind==TEXT("howl")?2:3;
    CallAge=0.f;CallGain=FMath::Clamp(Gain,0.f,1.f);
}
void UAlderSoundscape::RoadAudio(double Time,double X,double Z,bool bStorm){
    const double Front=-1150.+FMath::Fmod(Time,85.)*22.;
    const double DX=X-FMath::Clamp(X,Front-140.,Front);
    const double Range=FMath::Sqrt(DX*DX+FMath::Square(Z+455.));
    // A wheel-on-rail rumble remains just audible beyond the crossing.
    const float FarTrain=FMath::Clamp(1.f-float(Range)/2200.f,0.f,1.f);
    Rail=.94f*FMath::Clamp(1.f-float(Range)/125.f,0.f,1.f)+.06f*FarTrain;
    if(Mix)Mix->RailPan=Mix->Side(Front-70.-X,-455.-Z);
    if(Front-140.>434.)Rail=0.f;
    const double Pulse=FMath::Fmod(Time+11.,26.);
    if(bStorm&&Pulse>1.38&&Pulse<1.78&&(Time-LastThunder>2.||Time<LastThunder)){
        LastThunder=Time;Thunder=.97f;
    }
}


#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlderAcousticsTest,"ALongLife.Native.Acoustics",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAlderAcousticsTest::RunTest(const FString& Parameters)
{
    using namespace AlderMix;
    FAlderAcoustics Scene;
    for(int32 I=0;I<RecordingCount;++I){
        const auto& Clip=Scene.Clip[I];
        TestTrue(FString::Printf(TEXT("ADPCM clip %d available"),I),Clip.PCM.Num()>Rate/4);
        double Head=Clip.PCM.Num()-.5;
        if(!Clip.PCM.IsEmpty()){
            const float Wrapped=Clip.Read(Head,1.5);
            TestTrue(TEXT("Interpolated loop remains in range"),Head==1.&&FMath::Abs(Wrapped)<=1.f);
        }
    }
    TestTrue(TEXT("Vehicle position selects the correct channel"),Scene.Side(-4.,0.)<-.7f&&Scene.Side(4.,0.)>.7f);
    TestTrue(TEXT("A distant radio fades out"),DistanceGain(25.,0.,23.)==0.f);
    TestTrue(TEXT("Different engine recordings selected"),CarVoice(TEXT("uaz")).Idle!=CarVoice(TEXT("lada")).Idle);
    return true;
}
#endif
