// Close-range winter details allocate once, the first time a coating can be
// seen. The affected car keeps its components across subsequent snowfalls.
{
    const double Settled=Cold?Num(IceState,TEXT("parked")):0.;
    const double Loose=Cold?Num(IceState,TEXT("powder")):0.;
    const double Inside=Cold?Num(Car,TEXT("windowSnow")):0.;
    const double Breakage=Cold?Num(Car,TEXT("lakeStress")):0.;
    const double Slide=Cold?Num(IceState,TEXT("slide")):0.;
    const bool Closer=Cold&&DistSq<47.*47.;
    const auto& Arches=Array(IceState,TEXT("arches"));
    for(int K=0;K<4;++K){
        const double Level=Closer&&K<Arches.Num()?Arches[K]->AsNumber():0.;
        auto*& Slush=Layer.Arch[K];
        const double Side=K%2?1.:-1.;
        const bool Fore=K<2;
        const auto* Centre=Rig->Pivots.Find(K==0?TEXT("wheel_fl"):K==1?TEXT("wheel_fr"):
            K==2?TEXT("wheel_rl"):TEXT("wheel_rr"));
        if(!Centre)continue;
        if(!Slush&&Level>.047){
            FBatch Buildup;
            FRandomStream Dust(490+K);
            const double R=FMath::Clamp(Centre->Z*.01,.225,.61);
            // Dirty snow cakes along the trailing edge of the opening and
            // hangs in scallops behind the tyre. No geometry rotates with it.
            for(int J=0;J<11;++J){
                const double T=J*.144-.33;
                auto RimPoint=[&](double A,double Outside,double Radius){
                    return FVector(Side*Outside,Radius*FMath::Cos(A),Radius*FMath::Sin(A));
                };
                const auto GreyIce=Ink(J%3==0?0x8A8880:J%3==1?0x9E9B8B:0xB7BAB2);
                const double Lump=.021+Dust.FRandRange(.014f,.054f);
                const auto A=RimPoint(T,0.,R+.02),B=RimPoint(T+.145,0.,R+.02);
                const auto C=RimPoint(T+.145,Lump,R+.092),E=RimPoint(T,Lump,R+.092);
                Buildup.Quad(Canvas,A,B,C,E,FVector(Side,0,0),GreyIce);
                Buildup.Quad(Canvas,C,E,E-FVector(Side*.081,0,0),C-FVector(Side*.081,0,0),FVector(0,1,1),GreyIce*.84f);
                if(J<4){
                    const double Drop=Dust.FRandRange(.053f,.135f);
                    Buildup.Rod(Canvas,E,E-Lift(Drop),Lump*.43,.011,5,GreyIce*.78f);
                }
            }
            Slush=Emit(Buildup,Rig->Root);
            Slush->SetCastShadow(false);Slush->SetCullDistance(4800.f);
        }
        if(Slush){
            Slush->SetVisibility(Level>.047);
            if(Level>.047){
                Slush->SetRelativeLocation(FVector(Centre->X,Side*(D.HalfWidth-2.1+Level*2.7),Centre->Z));
                Slush->SetRelativeScale3D(FVector(1.,.47+.61*Level,.6+.41*Level));
            }
        }
        // Detached lumps fall once, at the wheel selected by the host.
        const double DropTime=Clock-Num(IceState,TEXT("kickTime"),-10.);
        if(Closer&&K==int(Num(IceState,TEXT("kick"),-1.))&&DropTime>=0.&&DropTime<.52){
            auto*& Pieces=Layer.Shed;
            if(!Pieces){
                FBatch Debris;
                for(int N=0;N<6;++N)Debris.Box(Canvas,{(N-2.5)*.045,.056*FMath::Cos(4.*N),.04*FMath::Sin(3.*N)},
                    {.035,.045,.057},Ink(N%2?0x98998D:0xC4C1BA),N*.63);
                Pieces=Emit(Debris,Rig->Root);Pieces->SetCastShadow(false);
            }
            Pieces->SetVisibility(true);
            Pieces->SetRelativeLocation(FVector(Centre->X-(Fore?25.:28.),Side*(D.HalfWidth+DropTime*72.),
                FMath::Max(3.,Centre->Z-490.*DropTime*DropTime)));
            Pieces->SetRelativeScale3D(FVector(1.,1.,1.-Ease(.32,.52,DropTime)));
        }
    }
    if(Layer.Shed&&(!Closer||Clock-Num(IceState,TEXT("kickTime"),-10.)>=.52))Layer.Shed->SetVisibility(false);
    if(Closer&&Inside>.035&&!Layer.SillSnow){
        FBatch Pile;
        for(double Side:{-1.,1.})for(int I=0;I<19;++I){
            const auto Birth=FVector(Side*(D.HalfWidth*.008+.035*FMath::Sin(I*3.1)),.039*I-.43,.009);
            const double H=.016+.016*FMath::Sin(4.7*I);
            Pile.Box(Canvas,Birth+Lift(H*.5),{.061,.069,.012+H},Ink(I%2?0xDBE3E9:0xBACADA),I*.3);
            if(I%3==0)Pile.Box(Canvas,Birth-FVector(Side*.086,.02,0.)-Lift(.014),{.043,.044,.023},Ink(0xDBE7ED));
        }
        Layer.SillSnow=Emit(Pile,Rig->Root);
        Layer.SillSnow->SetCastShadow(false);Layer.SillSnow->SetCullDistance(3700.f);
    }
    if(Layer.SillSnow){
        Layer.SillSnow->SetVisibility(Closer&&Inside>.035);
        if(Closer&&Inside>.035){
            Layer.SillSnow->SetRelativeLocation(FVector(D.Eye.X,0.,D.WindHeight-.6));
            Layer.SillSnow->SetRelativeScale3D(FVector(1.,1.,.22+Inside*1.52));
        }
    }
    if(Cold&&Settled>.13&&DistSq<71.*71.&&!Layer.Skirt){
        // Windward drift is highest near the wheels. Fade out at the centre
        // of a door so its sill remains visible to someone approaching.
        FBatch Windrows;
        FRandomStream Rime(139);
        for(double Side:{-1.,1.}){
            const double Half=D.HalfLength*.01;
            FVector Prior[3];
            for(int I=0;I<=24;++I){
                const double T=(I-12)/12.;
                const double H=(.52+.13*FMath::Cos(T*9.6)+Rime.FRandRange(-.08f,.055f))*(1.-T*T*T*T);
                const double W=D.HalfWidth*.01;
                const FVector V0(Side*(W-.19),T*Half,H*.91);
                const FVector V1(Side*(W+.09),T*Half,H);
                const FVector V2(Side*(W+.19+H*.86),T*Half,-.05);
                if(I){
                    const auto Tint=Ink(I%4?0xC6D3DC:0xD5DFE8);
                    Windrows.Quad(Canvas,Prior[0],V0,V1,Prior[1],FVector::UpVector,Tint);
                    Windrows.Quad(Canvas,Prior[1],V1,V2,Prior[2],FVector(Side,0.,1.),Tint*.83f);
                }
                Prior[0]=V0;Prior[1]=V1;Prior[2]=V2;
            }
        }
        Layer.Skirt=Emit(Windrows,Rig->Root);Layer.Skirt->SetCastShadow(false);Layer.Skirt->SetCullDistance(7300.f);
    }
    if(Layer.Skirt){
        Layer.Skirt->SetVisibility(Cold&&Settled>.13&&DistSq<71.*71.);
        if(Cold&&Settled>.13)Layer.Skirt->SetRelativeScale3D(FVector(1.,1.,Settled));
    }
    if(Closer&&Slide>.04&&!Layer.Avalanche){
        FBatch Lip;
        for(int I=-14;I<=14;++I){
            const double Q=I/14.;
            Lip.Box(Canvas,{Q*D.HalfWidth*.0071,.036*FMath::Sin(I*1.21),.012*(1.-Q*Q)},
                {D.HalfWidth*.00061,.124+.018*FMath::Cos(I*2.1),.048+.025*FMath::Sin(I*2.9)},
                Ink(I%3?0xDEEBF5:0xB9CCDB),.13*FMath::Cos(I*3.));
        }
        Layer.Avalanche=Emit(Lip,Rig->Root);Layer.Avalanche->SetCastShadow(false);
    }
    if(Layer.Avalanche){
        Layer.Avalanche->SetVisibility(Closer&&Slide>.04);
        if(Closer&&Slide>.04){
            const double Phase=Ease(0.,1.,Slide);
            Layer.Avalanche->SetRelativeLocation(FVector(D.WindBase-D.WindRake*Phase,0.,
                D.WindHeight+6.+(D.Roof-D.WindHeight)*Phase));
            Layer.Avalanche->SetRelativeScale3D(FVector(1.,1.,.12+Slide));
        }
    }
    if(Cold&&Breakage>.02&&!Layer.Fissures){
        FBatch Fracture;
        FRandomStream Noise(58193);
        for(int Arm=0;Arm<13;++Arm){
            const double A=.48332195*Arm;
            const FVector Along(FMath::Cos(A),FMath::Sin(A),0.),Cross(-Along.Y,Along.X,0.);
            FVector From=Along*.39;
            for(int J=0;J<6;++J){
                const double Thickness=.044-.0057*J;
                const auto To=From+Along*Noise.FRandRange(.40f,.87f)+Cross*Noise.FRandRange(-.32f,.32f);
                Fracture.Quad(Canvas,From-Cross*Thickness,From+Cross*Thickness,To+Cross*(Thickness*.6),
                    To-Cross*(Thickness*.6),FVector::UpVector,Ink(0x243E58));
                if(J%2==1)Fracture.Face(Canvas,From,From-Cross*.026,
                    To-Cross*Noise.FRandRange(.21f,.54f),FVector::UpVector,Ink(0x78949E));
                From=To;
            }
        }
        Layer.Fissures=Emit(Fracture);Layer.Fissures->SetCastShadow(false);
        FBatch Hole;
        for(int I=0;I<19;++I){
            const double T=.3306939635*I,Q=T+.3306939635;
            const FVector A(1.61*FMath::Sin(T),2.68*FMath::Cos(T),0.);
            const FVector B(1.61*FMath::Sin(Q),2.68*FMath::Cos(Q),0.);
            Hole.Face(Canvas,FVector::ZeroVector,A,B,FVector::UpVector,Ink(I%3?0x17394C:0x214158));
            const auto Outer=(A+B)*Noise.FRandRange(.52f,.61f)+Lift(Noise.FRandRange(.05f,.24f));
            Hole.Face(Canvas,A,B,Outer,FVector::UpVector,Ink(I%2?0xCDE5ED:0xB5C9DA));
            Hole.Face(Canvas,B*1.12,A*1.08,Outer,FVector::UpVector,Ink(0x728DA6));
        }
        Layer.Polynya=Emit(Hole);Layer.Polynya->SetCastShadow(false);
        Layer.Fissures->SetCullDistance(9900.f);Layer.Polynya->SetCullDistance(9900.f);
    }
    if(Layer.Fissures){
        Layer.Fissures->SetVisibility(Breakage>.02);
        Layer.Polynya->SetVisibility(Breakage>=1.);
        if(Breakage>.02){
            const auto Crust=Obj(Car,TEXT("fissure"));
            const double CX=Num(Crust,TEXT("x"),X),CZ=Num(Crust,TEXT("z"),Z);
            const double Angle=Crust?FMath::RadiansToDegrees(Num(Crust,TEXT("heading"))):Yaw;
            const FVector At(-100.*CZ,100.*CX,Owner->GroundAt(-100.*CZ,100.*CX)+4.8);
            const double Extent=.28+.94*Breakage;
            Layer.Fissures->SetWorldLocation(At);
            Layer.Fissures->SetRelativeScale3D(FVector(Extent,Extent,1.));
            if(Breakage>=1.)Layer.Polynya->SetWorldLocationAndRotation(At+Lift(.9),FRotator(0.,Angle,0.).Quaternion());
        }
    }
    if(Cold&&Loose>.01&&Layer.Roof)Layer.Roof->SetRelativeScale3D(FVector(1.,1.,.34+.85*Pack+2.17*Loose));
}
