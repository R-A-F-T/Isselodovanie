// Shared by traffic and player rigs. Allocate debris only on the first
// nearby collision and reuse it across later impacts. Absolute world poses
// keep the fragments on the road after the vehicles separate.
struct FCrashView {
    UProceduralMeshComponent* Chips[6]={};
    UProceduralMeshComponent* Fold=nullptr;
    FVector Spot=FVector::ZeroVector;
    double Born=-100.,Angle=0.;
};
void ImpactView(FCrashView& View,USceneComponent* Parent,const JPtr& Car,double Time,
                double HalfLength,double HalfWidth,double Strength,bool Nearby)
{
    const double Born=Num(Car,TEXT("lastImpact"),-100.),Age=Time-Born;
    const double Speed=Num(Car,TEXT("impactSpeed"));
    const double End=Num(Car,TEXT("impactEnd")),Side=Num(Car,TEXT("impactSide"));
    const bool Hit=Nearby&&Speed>3.1&&Strength>.015&&(Side!=0.||End!=0.);
    const bool Thrown=Hit&&Age>=0.&&Age<2.8;
    if(!Hit){
        if(View.Fold)View.Fold->SetVisibility(false);
        for(auto* Chip:View.Chips)if(Chip)Chip->SetVisibility(false);
        return;
    }
    const double X=End*HalfLength,Y=Side*HalfWidth*(End?.61:1.);
    const double FaceYaw=End?End<0.?180.:0.:Side*90.;
    if(!View.Fold){
        // A pleat of folded metal with exposed edges and scuffed paint.
        FBatch Crease;
        for(int I=0;I<12;I++){
            auto Edge=[&](int N,double H){
                const double U=(N-6.)/6.,K=1.-U*U;
                return FVector(U*.385,-K*(.012+.019*FMath::Cos(1.77*N))+H*H*.038,
                    K*(.032*FMath::Sin(2.3*N)+H*.133));
            };
            for(int J=-2;J<2;++J){
                const double A=.5*J;
                Crease.Quad(Rust,Edge(I,A),Edge(I+1,A),Edge(I+1,A+.5),Edge(I,A+.5),
                            {0,-1,0},Ink((I+J)%2?0x3B4043:0x575955));
            }
            Crease.Rod(Zinc,Edge(I,0),Edge(I+1,0),.005,.002,4,Ink(0xB1B6BE));
        }
        View.Fold=Emit(Crease,Parent);View.Fold->SetCastShadow(false);View.Fold->SetCullDistance(4500.f);
    }
    View.Fold->SetVisibility(Strength>.075);
    View.Fold->SetRelativeLocationAndRotation({X,Y,End?51.:66.},FRotator(-Strength*8.,FaceYaw,Side*7.));
    View.Fold->SetRelativeScale3D({Strength,.48+.69*Strength,.29+Strength});
    if(!Thrown){
        for(auto* Chip:View.Chips)if(Chip)Chip->SetVisibility(false);
        return;
    }
    if(View.Born!=Born){
        View.Born=Born;
        const auto& Frame=Parent->GetComponentTransform();
        View.Spot=Frame.TransformPosition({X,Y,53.});
        View.Angle=Frame.Rotator().Yaw+FaceYaw;
    }
    const double Force=FMath::Clamp(Speed/14.,.28,1.);
    for(int I=0;I<6;I++){
        auto*& Chip=View.Chips[I];
        if(!Chip){
            FBatch Bits;
            for(int K=-1;K<=1;++K){
                const FVector BasePoint(K*.047,.018*K*K,.008*K);
                const FVector Q=BasePoint+FVector(.042,.025,.001),R=BasePoint+FVector(.012,.049,.008);
                for(double Sign:{-1.,1.})
                    Bits.Face(Glass,BasePoint,Q,R,{0,0,Sign},Ink(I%3==0?0x292B2D:I%3==1?0xCCC4AF:0x7B918E));
            }
            Chip=Emit(Bits,Parent);Chip->SetCastShadow(false);Chip->SetCullDistance(5500.f);
        }
        const double T=FMath::Min(Age,.84),Range=(64.+I*23.)*T*Force;
        const double Direction=FMath::DegreesToRadians(View.Angle+I*33.-82.);
        FVector Loc=View.Spot+FVector(FMath::Cos(Direction)*Range,FMath::Sin(Direction)*Range,0.);
        const double RoadZ=Owner->GroundAt(Loc.X,Loc.Y)+1.2;
        Loc.Z=FMath::Max(RoadZ,Loc.Z+T*((142.+I*21.)*Force-490.*T));
        const double Fade=Force*(1.-Ease(2.15,2.8,Age));
        Chip->SetVisibility(true);
        Chip->SetWorldTransform(FTransform(FRotator(Loc.Z>RoadZ?T*(382.+67.*I):0.,
            View.Angle+I*77.+T*159.,0.).Quaternion(),Loc,FVector(Fade)));
    }
}

struct FRecoveryCable {
    UProceduralMeshComponent* Section[8]={};
    UProceduralMeshComponent* Clasp[2]={};
};
void ShowCable(FRecoveryCable& Cable,USceneComponent* Parent,const FVector& A,const FVector& B,
               double Tension,bool Attached)
{
    if(!Attached){
        if(Cable.Section[0]){
            for(auto* Link:Cable.Section)Link->SetVisibility(false);
            for(auto* Clip:Cable.Clasp)Clip->SetVisibility(false);
        }
        return;
    }
    if(!Cable.Section[0]){
        FBatch Strap,Shackle;
        Strap.Rod(Canvas,{0,0,0},{0,-1.,0},.016,.016,7,Ink(0xE69628));
        Strap.Rod(Canvas,{0,-.076,0},{0,-.182,0},.017,.017,7,Ink(0x373D42));
        Shackle.Rod(Zinc,{0,0,.033},{0,0,-.033},.012,.012,8,Ink(0xB7ABA1));
        for(double K:{-1.,1.})
            Shackle.Rod(Oxide,{0,0,K*.026},{0,-.065,0},.012,.016,6,Ink(0xB25139));
        for(auto*& Link:Cable.Section){Link=Emit(Strap,Parent);Link->SetCastShadow(false);}
        for(auto*& Clip:Cable.Clasp){Clip=Emit(Shackle,Parent);Clip->SetCastShadow(false);}
    }
    // A slack strap can touch the road, but never tunnel beneath it.
    const double Sag=FMath::Min(51.,(B-A).Size()*.112)*(1.-Ease(0.,.26,Tension))+.55;
    FVector Prev=A;
    for(int I=0;I<8;I++){
        const double U=(I+1)*.125;
        FVector Next=FMath::Lerp(A,B,U)-Lift(4.*Sag*U*(1.-U));
        Next.Z=FMath::Max(Next.Z,double(Owner->GroundAt(Next.X,Next.Y))+1.9);
        const FVector Delta=Next-Prev;
        const FRotator Rot(FMath::RadiansToDegrees(FMath::Atan2(Delta.Z,Delta.Size2D())),
            FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X)),0.);
        Cable.Section[I]->SetVisibility(true);
        Cable.Section[I]->SetWorldTransform(FTransform(Rot.Quaternion(),Prev,{FMath::Max(.001,Delta.Size()*.01),1.,1.}));
        if(I==0||I==7){
            auto* End=Cable.Clasp[I==0?0:1];
            End->SetVisibility(true);
            End->SetWorldLocationAndRotation(I==0?Prev:Next,I==0?Rot.Quaternion():FRotator(-Rot.Pitch,Rot.Yaw+180.,0.).Quaternion());
        }
        Prev=Next;
    }
}

struct FTreadView {
    UProceduralMeshComponent* Wrap[6]={};
    UProceduralMeshComponent* Slush=nullptr;
    double Grains=0.;
    int Style=-1;
};

// Road salt and churned powder pack below the doors. Keep a single strip per
// vehicle, attached to the unarticulated rocker rather than a swinging door.
void DirtySills(FTreadView& Treads,FVehicleRig& Rig,const JPtr& Car,double Dt,bool Nearby)
{
    if(Rig.Model==TEXT("izh"))return;
    const double Motion=FMath::Abs(Num(Car,TEXT("speed")))+FMath::Abs(Num(Car,TEXT("slip")));
    const double Loose=Num(Car,TEXT("snowDepth")),Bank=Num(Car,TEXT("snowBank"));
    if(!Winter||Num(Car,TEXT("washTime"))>0.)Treads.Grains=0.;
    else Treads.Grains=FMath::Clamp(Treads.Grains+Dt*(Motion*(Loose*.014+Bank*.052)-.002),0.,1.);
    if(!Nearby||Treads.Grains<.035){
        if(Treads.Slush)Treads.Slush->SetVisibility(false);
        return;
    }
    if(!Treads.Slush){
        const auto* Front=Rig.Pivots.Find(TEXT("wheel_fl"));
        const auto* Rear=Rig.Pivots.Find(TEXT("wheel_rl"));
        if(!Front||!Rear)return;
        // Centreline clearance and width from the lower body cross sections.
        struct FSill { const TCHAR* Model;double HalfSpan,Height; };
        static constexpr FSill Sills[]={
            {TEXT("uaz"),.907,.49},{TEXT("niva"),.705,.341},{TEXT("bmw"),.852,.241},
            {TEXT("priora"),.719,.249},{TEXT("skyline"),.877,.254},{TEXT("mark2"),.845,.265},
            {TEXT("vaz2109"),.77,.249},{TEXT("vaz2114"),.838,.249},{TEXT("lada"),.772,.249},
            {TEXT("vaz2106"),.797,.266},{TEXT("vaz2105"),.802,.266},{TEXT("oka"),.702,.266},
            {TEXT("niva21213"),.833,.347},{TEXT("uaz469"),.892,.526},{TEXT("gaz24"),.889,.266},
            {TEXT("e39"),.894,.252},{TEXT("chaser"),.869,.252},{TEXT("w140"),.939,.252},
            {TEXT("impreza"),.864,.252},{TEXT("audi100"),.884,.252},{TEXT("paz"),1.223,.558},
            {TEXT("gazelle"),.939,.806},{TEXT("zil130"),1.186,1.138},{TEXT("kamaz"),1.186,1.322}};
        double Width=.821,Height=.243;
        for(const auto& Sill:Sills)if(Rig.Model==Sill.Model){
            Width=Sill.HalfSpan;Height=Sill.Height;break;
        }
        const auto* Tandem=Rig.Pivots.Find(TEXT("wheel_ml"));
        const double A=((Tandem?Tandem->X:Rear->X)+Rear->Z+11.)*.01,B=(Front->X-Front->Z-11.)*.01;
        if(B<=A)return;
        FBatch Salt;
        for(double Side:{-1.,1.}){
            // The front tyre throws the thickest wedge. Irregular lower
            // edges taper into the drier mid-section between the two arches.
            auto Edge=[&](int K,int Band){
                const double U=K/32.,T=Side*2.7+K;
                const double Depth=.39+.66*Ease(.64,1.,U)+.28*Ease(.31,0.,U);
                const double Grain=.77+.18*FMath::Sin(2.26*T)+.14*FMath::Cos(4.72*T);
                const double Rise=Band==0?.113:Band==1?.024:Band==2?-.11:-.019;
                const double Out=Band==0?-.029:Band==1?.049:Band==2?.025:-.092;
                return FVector(Side*(Width+Out*Grain),-(A+(B-A)*U),Rise*Depth*Grain);
            };
            for(int K=0;K<32;K++)for(int Band=0;Band<3;Band++){
                const auto Tint=Ink(Band==0?0xB5B8B8:Band==1?0x898A87:0x57595C);
                const FVector Normal(Side,0.,Band==0?.53:Band==1?-.22:-1.);
                Salt.Quad(Canvas,Edge(K,Band),Edge(K+1,Band),Edge(K+1,Band+1),Edge(K,Band+1),
                          Normal,Tint*float(.88+.12*FMath::Cos(7.78*K+Side)));
            }
        }
        Treads.Slush=Emit(Salt,Rig.Root);
        Treads.Slush->SetRelativeLocation({0.,0.,Height*100.});
        Treads.Slush->SetCastShadow(false);Treads.Slush->SetCullDistance(2750.f);
    }
    Treads.Slush->SetVisibility(true);
    Treads.Slush->SetRelativeScale3D({1.,.988+.016*Treads.Grains,.16+.84*Treads.Grains});
}

void FitTreads(FTreadView& Treads,FVehicleRig& Rig,const JPtr& Car,bool Nearby)
{
    if(!Nearby)return;
    const FString Compound=Str(Car,TEXT("tyres"));
    const bool Chain=Flag(Car,TEXT("chains")),Mud=Compound==TEXT("offroad"),Stud=Compound==TEXT("studded");
    const int Style=(Mud?3:Stud?2:Compound==TEXT("winter")?1:0)+(Chain?4:0);
    if(Style==Treads.Style)return;
    Treads.Style=Style;
    const bool Tandem=Rig.Model==TEXT("kamaz");
    const double Width=Tandem?.172:Rig.Model==TEXT("zil130")?.124:Rig.Model==TEXT("gazelle")?.099:
        Rig.Model==TEXT("paz")?.118:Rig.Model==TEXT("izh")?.051:
        Rig.Model==TEXT("skyline")?.132:Rig.Model==TEXT("bmw")?.123:
        Rig.Model==TEXT("lada")?.078:Rig.Model==TEXT("niva")?.108:Rig.Model==TEXT("uaz")?.11:
        Rig.Model==TEXT("vaz2109")||Rig.Model==TEXT("vaz2114")?.117:.094;
    const TCHAR* WheelNames[]={TEXT("wheel_fl"),TEXT("wheel_fr"),TEXT("wheel_rl"),TEXT("wheel_rr"),
        TEXT("wheel_ml"),TEXT("wheel_mr")};
    for(int WheelIndex=0;WheelIndex<(Tandem?6:4);WheelIndex++){
        auto* Wheel=Rig.Parts.FindRef(WheelNames[WheelIndex]);
        if(!Wheel)continue;
        const double Radius=Rig.Pivots.FindChecked(WheelNames[WheelIndex]).Z*.01;
        if(Radius<.18||Radius>(Tandem?.62:.52))continue;
        const int Count=Mud?23:Style%4==0?31:38;
        const double Step=2.*PI/Count,Depth=(Mud?.012:.005)+(Tandem?.019:0.);
        const FLinearColor Tread=Ink(Mud?0x29292A:0x26272B),Edge=Ink(0x16181B),Metal=Ink(0xADAFAA);
        FBatch Rubber;
        for(int J=0;J<Count;J++){
            const double Phi=J*Step;
            auto Point=[&](double Across,double Angle,double LiftM){
                return FVector(Across*Width,(Radius+LiftM)*FMath::Sin(Phi+Angle),(Radius+LiftM)*FMath::Cos(Phi+Angle));
            };
            for(double Side:{-1.,1.}){
                const double Skew=Style%4==0?.09:Mud?.37:.64;
                const double Wide=Mud?.57:.81;
                const FVector P=Point(.032*Side,0.,Depth),Q=Point(.992*Side,Skew*Step,Depth);
                const FVector R=Point(.992*Side,(Skew+Wide)*Step,Depth),S=Point(.032*Side,Wide*Step,Depth);
                Rubber.Quad(Canvas,P,Q,R,S,P,Tread);
                Rubber.Quad(Canvas,Q,R,Point(.992*Side,(Skew+Wide)*Step,-.009),Point(.992*Side,Skew*Step,-.009),{Side,0,0},Edge);
                if(Mud)Rubber.Quad(Canvas,P,Q,Point(.992*Side,Skew*Step,-.003),Point(.032*Side,0.,-.003),{0,-P.Z,P.Y},Edge);
                if(Stud&&J%2==0){
                    const double Turn=(Skew*.77+Wide*.5)*Step;
                    Rubber.Rod(Canvas,Point(.77*Side,Turn,Depth),Point(.77*Side,Turn,Depth+.004),.006,.004,5,Metal);
                }
            }
        }
        if(Chain)for(int J=0;J<16;J++){
            auto Link=[&](double Side,double K,double R){
                const double Phi=K*PI/8.;
                return FVector(Side*(Width+.016),R*FMath::Sin(Phi),R*FMath::Cos(Phi));
            };
            for(double Side:{-1.,1.}){
                const double Outer=Radius+Depth+.009;
                const auto Anchor=Link(Side,J,Radius*.80);
                Rubber.Rod(Canvas,Anchor,Link(Side,J+1,Radius*.80),.006,.006,4,Metal);
                Rubber.Rod(Canvas,Anchor,Link(Side,J,Outer),.006,.006,4,Metal);
                Rubber.Rod(Canvas,Link(Side,J,Outer),Link(0,J+.5,Outer),.007,.007,4,Metal);
            }
        }
        // One mesh section per tyre, rebuilt only when a fitting changes.
        auto*& Wrap=Treads.Wrap[WheelIndex];
        if(!Wrap){
            Wrap=Emit(Rubber,Wheel);Wrap->SetCastShadow(false);Wrap->SetCullDistance(2250.f);
            // E34 pivots are inboard of the rubber centre, at the hub.
            if(Rig.Model==TEXT("bmw"))
                Wrap->SetRelativeLocation({0.,WheelIndex%2==0?-6.1:6.1,0.});
        }else Rubber.Install(Wrap,[this](int Index)->UMaterialInterface*{return Palette[Index].M;});
    }
}
