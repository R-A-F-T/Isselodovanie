#pragma once

// The simulation supplies SI speed, engine RPM, wheel spin and selected gear.
// Only this mixer owns the time between two snapshots. No wall-clock reads,
// allocations or file access in the 24 kHz voice.
#include <cmath>

namespace AlderDriveSound
{
    constexpr int Rate=24000;
    constexpr double Tau=6.283185307179586;
    inline float Unit(float X){return X<0.f?0.f:X>1.f?1.f:X;}
    inline float Smooth(float X){const float T=Unit(X);return T*T*(3.f-2.f*T);}
    inline float BoundedRate(float X){return X<.49f?.49f:X>1.92f?1.92f:X;}

    struct FVoice {
        // Recorded pitches at nominal load. The pulse train underneath uses the
        // actual firing order frequency, independent of sample playback rate.
        float MidRPM=2460.f, HighRPM=4350.f, Firings=2.f;
        bool bOldBox=false,bNiva=false,bTurbo=false,bSmall=false;
    };
    struct FTelemetry {
        float RPM=850.f, Gas=0.f, Speed=0.f, Spin=0.f;
        int Gear=0;
        bool bRunning=false;
    };
    struct FEvents {
        bool bShift=false,bRasp=false,bLift=false;
    };

    struct FEngine {
        FTelemetry Target;
        float Rev=850.f, Gas=0.f, Spin=0.f, Speed=0.f, LowGear=0.f, Boost=0.f;
        float Filter=0.f, Inertia=0.f;
        double IdleHead=0., MidHead=0., HighHead=0., CoastHead=0.;
        double Cycle=0., GearPhase=0., Whistle=0., Tooth=0.;
        int Change=0, Lock=0, Crunch=0, BlowLock=0, Starter=0;
        bool bUp=false;
        static constexpr int ShiftTime=Rate*23/100;
        static constexpr int RaspTime=Rate*9/100;

        FEvents Track(const FTelemetry& Input,const FVoice& Tone,bool bChanged,bool bCold){
            FEvents E;
            const auto Old=Target;
            if(bChanged){
                *this=FEngine{};
                Rev=Input.RPM;
                Gas=Input.Gas;
                Speed=Input.Speed;
            }
            Target=Input;
            if(!Input.bRunning){
                Change=Lock=Crunch=BlowLock=Starter=0;
                Boost=0.f;
                return E;
            }
            if(bChanged)return E;
            if(!Old.bRunning){
                Starter=bCold&&!Tone.bSmall?Rate:Rate/4;
                return E;
            }
            // Neutral is automatically selected when stopped. Crossing that
            // threshold while rocking a stuck car must not spam the lever.
            if(!Lock&&!Tone.bSmall&&Input.Gear>0&&Old.Gear>0&&Input.Gear!=Old.Gear&&Input.Speed>1.f){
                E.bShift=true;
                bUp=Input.Gear>Old.Gear;
                E.bRasp=Tone.bOldBox&&bUp&&Old.Gas>.57f&&Old.RPM>3550.f&&
                    (Old.Gear==1||(Old.Gear==3&&Old.RPM>5000.f));
                Crunch=E.bRasp?RaspTime:0;
                Change=ShiftTime;
                Lock=Rate*34/100;
            }
            if(Tone.bTurbo&&!BlowLock&&Boost>.32f&&
               ((Old.Gas>.38f&&Input.Gas<.32f)||(E.bShift&&bUp))){
                E.bLift=true;
                Boost*=.25f;
                BlowLock=Rate*53/100;
            }
            return E;
        }

        // Separate read heads are required when one recording supplies two
        // ranges (for instance on the small two-stroke).
        template<class TClip>
        float Render(const FVoice& Tone,const TClip& Idle,const TClip& Mid,const TClip& High,
                     const TClip& Coast,float Cabin,float Noise,float Air,bool bFallback){
            if(Lock>0)--Lock;
            if(BlowLock>0)--BlowLock;
            float Clutch=0.f;
            if(Change>0){
                const float T=1.f-float(Change--)/ShiftTime;
                Clutch=Smooth(T*7.f)*Smooth((1.f-T)*1.8f);
            }
            if(Starter>0)--Starter;
            const float Start=Unit(Starter/float(Rate));
            const float Desired=Target.RPM*(1.f+(bUp?-.10f:.085f)*Clutch)+340.f*Start;
            Rev+=(Desired-Rev)*(Change>0?.0012f:.00070f);
            Gas+=(Target.Gas-Gas)*.0011f;
            Spin+=(Target.Spin-Spin)*.0018f;
            Speed+=(Target.Speed-Speed)*.00072f;
            const float Effort=Gas*(1.f-.93f*Clutch);
            const float Low=Target.Gear<1?1.f:Unit((5.f-Target.Gear)*.25f);
            LowGear+=(Low-LowGear)*.00082f;

            // Idle at a standstill, then intake and exhaust under load. On
            // lift-off progressively substitute the engine braking recording.
            const float Work=Smooth((Rev-990.f)/1090.f);
            const float Top=Smooth((Rev-2530.f)/1550.f);
            const float Driven=Work*(.64f+.36f*Effort);
            const float Back=Tone.bSmall?0.f:(1.f-Effort)*Work*Smooth((Rev-1340.f)/1420.f);
            const float A=Idle.Read(IdleHead,BoundedRate(.74f+Rev*.00030f));
            const float B=Mid.Read(MidHead,BoundedRate(Rev/Tone.MidRPM));
            const float C=High.Read(HighHead,BoundedRate(Rev/Tone.HighRPM));
            const float D=Back>.001f?Coast.Read(CoastHead,BoundedRate(Rev/3820.f)):0.f;
            const float Roar=B*(1.f-Top)+C*Top;
            const float Intake=A*(1.f-Work)+Driven*Roar;
            const float Loop=Intake*(1.f-.68f*Back)+.57f*Back*D;
            // Keep the first two ratios present at take-off. A high-gear
            // cruise exposes the road bed without detuning a matching RPM.
            const float Presence=.68f+.32f*LowGear;
            const float Volume=(.120f+.061f*Effort+.026f*Top)*Presence*(1.f-.60f*Clutch);
            float Motor=Loop*Volume;
            Cycle+=Tau*Rev*Tone.Firings/(60.*Rate);
            if(Cycle>Tau)Cycle-=Tau;
            const float Fundamental=float(std::sin(Cycle));
            const float Harmonic=float(std::sin(2.*Cycle));
            const float Body=.83f*Fundamental+(.13f+.27f*Effort)*Harmonic;
            Motor+=Body*(bFallback?.035f:.012f)*(.52f+.48f*Effort)*Presence;
            if(Tone.bNiva||Target.Gear<0){
                // Transfer case whine follows shaft speed, even on overrun.
                const float Wheels=Speed+Spin*7.f;
                GearPhase+=Tau*(94.+Wheels*17.4)/Rate;
                if(GearPhase>Tau)GearPhase-=Tau;
                Motor+=float(std::sin(GearPhase))*.0072f*Unit(Wheels*.14f)*(.62f+.38f*Effort);
            }
            if(Tone.bTurbo){
                Boost+=(Effort*Smooth((Rev-1740.f)/2050.f)-Boost)*.00031f;
                Whistle+=Tau*(650.+1460.*Boost)/Rate;
                if(Whistle>Tau)Whistle-=Tau;
                Motor+=Boost*(.0036f*float(std::sin(Whistle))+.012f*(Noise-Air));
            }
            if(Crunch>0){
                // Short tooth chatter behind the recorded selector knock.
                const float T=1.f-float(Crunch--)/RaspTime;
                Tooth+=(162.-90.*T)/Rate;
                if(Tooth>=1.)Tooth-=1.;
                const float Tap=Unit(1.f-4.f*float(Tooth));
                Motor+=Smooth(T*12.f)*(1.f-T)*Tap*(.21f*(Noise-Air)+.055f*Harmonic);
            }
            Filter+=(.90f-.63f*Cabin)*(Motor-Filter);
            Inertia+=(.82f-.54f*Cabin)*(Filter-Inertia);
            return Inertia*(1.f-.12f*Cabin)*(1.f-.95f*Smooth((Start-.14f)*2.1f));
        }
    };
}
