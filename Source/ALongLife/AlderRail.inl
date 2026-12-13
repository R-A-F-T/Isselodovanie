// Mill branch. Authoring-space X is east, along the track, Y = -455.
// The side road crosses at grade. A concrete viaduct takes trains over
// the main route to avoid stopping traffic on the ring.
TArray<UProceduralMeshComponent*> RailCars;
UProceduralMeshComponent* CrossingArms[2]={};
UProceduralMeshComponent* CrossingRed[2]={};
void ResetRail(){
    RailCars.Reset();
    for(auto& Arm:CrossingArms)Arm=nullptr;
    for(auto& Red:CrossingRed)Red=nullptr;
}
static double TrackHeight(double X){
    return 6.728+7.86*Ease(-270.,86.,X);
}
void RailCar(int Index){
    FBatch B;
    const bool Engine=Index==0,Passenger=Index%4==1;
    auto Block=[&](int Material,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        B.Box(Material,FVector(X,Y,Z),FVector(W,D,H),Ink(RGB));
    };
    constexpr uint32 Paint[]={0x7A3627,0x597459,0x814C46,0x4D7976,0xB87540};
    Block(Zinc,0,0,.98,13.4,2.73,.42,0x363733);
    Block(Zinc,0,0,.67,14.,.26,.24,0x433D39);
    for(double X:{-4.68,4.68}){
        Block(Rust,X,0,.61,3.8,2.54,.34,0x373432);
        for(double Side:{-1.,1.})for(double Axle:{-1.,1.}){
            const auto P=FVector(X+Axle,Side*.78,.445);
            B.Rod(Zinc,P-FVector(0,.098,0),P+FVector(0,.098,0),.445,.445,10,Ink(0x282C31));
            Block(Zinc,X+Axle,Side*1.17,.54,.42,.23,.38,0x595346);
        }
    }
    if(Engine){
        Block(Oxide,0,0,2.16,13.22,2.97,2.09,0x276453);
        Block(Oxide,5.02,0,3.36,3.25,2.76,1.88,0x4C8D6C);
        Block(Glass,6.664,0,3.54,.084,2.45,.84,0x476071);
        Block(Concrete,6.724,0,3.54,.064,.11,.86,0xD6DDCE);
        Block(Zinc,5.02,0,4.31,3.67,3.11,.22,0x537878);
        Block(Zinc,-1.62,0,3.52,10.03,2.69,.75,0x486658);
        Block(Rust,-2.83,0,4.11,1.21,.66,.42,0x2F3931);
        for(double S:{-1.,1.}){
            Block(Glass,5.13,1.39*S,3.54,2.52,.066,.83,0x445861);
            Block(Zinc,5.42,1.44*S,3.54,.082,.07,.87,0x4C8D6C);
            Block(Paper,0,1.51*S,2.45,13.23,.081,.35,0xF5D99A);
            Block(Rust,0,1.51*S,1.42,13.23,.081,.18,0x9E452C);
            Block(Glass,6.668,.91*S,1.80,.102,.41,.26,0xF6DBB4);
            for(int I=0;I<19;I++)Block(Zinc,-5.7+I*.44,1.5*S,2.89,.19,.09,.38,0x132F2D);
        }
    }else if(Passenger){
        Block(Oxide,0,0,2.52,13.24,2.98,2.71,0x5C736E);
        Block(Zinc,0,0,3.95,13.33,2.91,.26,0xAAA9A8);
        for(double S:{-1.,1.}){
            Block(Paper,0,1.499*S,2.183,13.26,.04,.32,0xCEBA91);
            for(double X:{5.88,-5.88})Block(Oxide,X,1.49*S,2.39,1.06,.08,2.36,0xB9AA88);
            for(int I=0;I<9;I++){
                Block(Glass,-4.78+1.195*I,1.505*S,2.97,.91,.08,.86,I%3?0x3D535D:0xA29B7C);
                Block(Zinc,-4.78+1.195*I,1.56*S,3.122,.92,.032,.066,0xB0B5AF);
            }
        }
    }else if(Index%3==0){
        const auto PaintTint=Ink(Index==6?0x937557:0xBAACA1);
        B.Rod(Zinc,FVector(-6.34,0,2.61),FVector(6.34,0,2.61),1.37,1.37,14,PaintTint);
        for(double X:{-6.22,6.22})B.Blob(Zinc,FVector(X,0,2.61),FVector(.52,1.34,1.34),PaintTint,10,4,.02);
        for(double X:{-4.21,-.37,3.92})B.Rod(Rust,FVector(X,0,2.61),FVector(X+.12,0,2.61),1.403,1.403,14,Ink(0x746352));
        Block(Zinc,0,0,4.01,.92,.76,.35,0x604E46);
    }else{
        const uint32 C=Paint[Index%5];
        Block(Oxide,0,0,2.36,13.02,2.96,2.52,C);
        Block(Rock,0,0,3.59,12.85,2.77,.16,0x414341);
        for(double S:{-1.,1.}){
            for(int I=0;I<13;I++)Block(Rust,-6.42+I*1.07,S*1.49,2.36,.127,.092,2.58,0x593D32);
            Block(Zinc,0,1.49*S,3.61,13.15,.16,.11,0x56493E);
            Block(Canvas,-3.78,1.55*S,2.26,.77,.03,.43,0xC2B49C);
        }
    }
    auto* Car=Emit(B);
    Car->SetCastShadow(false);Car->SetCullDistance(72000.f);Car->SetVisibility(false);
    RailCars.Add(Car);
}
void BuildRail(){
    for(int Segment=0;Segment<11;Segment++){
        FBatch Track;
        const double Start=-1150.+Segment*144.;
        for(int I=0;I<36;I++){
            const double X=Start+4.*I,Height=TrackHeight(X+2);
            auto P=[](double U,double V,double H){return FVector(U,-455.+V,TrackHeight(U)+H);};
            for(double Side:{-1.,1.}){
                const double Mid=Side*.76;
                Track.Quad(Zinc,P(X,Mid-.066,0),P(X+4,Mid-.066,0),P(X+4,Mid+.066,0),P(X,Mid+.066,0),FVector::UpVector,Ink(0xA5917E));
                Track.Quad(Rust,P(X,Mid,.0),P(X+4,Mid,.0),P(X+4,Mid,-.095),P(X,Mid,-.095),FVector(0,Side,0),Ink(0x765040));
            }
            if(FMath::Abs(X+522.)<6.)continue;
            Track.Quad(Rock,P(X,-1.78,-.108),P(X,1.78,-.108),P(X+4,1.78,-.108),P(X+4,-1.78,-.108),FVector::UpVector,Ink(0x685F54));
            for(int K=0;K<5;K++){
                const double U=X+.8*K;
                Track.Quad(Wood,P(U,-1.23,-.063),P(U,1.23,-.063),P(U+.22,1.23,-.063),P(U+.22,-1.23,-.063),FVector::UpVector,Ink(0x594634));
            }
            if(Height>6.85){
                Track.Box(Concrete,P(X+2,0,-.52),FVector(4.09,4.,.80),Ink(0xACA397));
                if(I%4==2&&FMath::Abs(X+2.-124.)>7.){
                    const FVector Q=P(X+2,0,-.56);
                    const double BaseZ=SurfaceHeight(Q.X,Q.Y);
                    if(Q.Z>BaseZ+.1){
                        Track.Box(Concrete,FVector(Q.X,Q.Y,(BaseZ+Q.Z)*.5),FVector(1.37,2.69,Q.Z-BaseZ+.12),Ink(0x948E85));
                        for(double D:{-.87,.87})SolidTrees.Add(FVector(Q.X,Q.Y+D,.78));
                    }
                }
            }
        }
        auto* Strip=Emit(Track);Strip->SetCastShadow(false);Strip->SetCullDistance(83000.f);
    }
    FBatch Signal;
    for(int Index=0;Index<2;Index++){
        const double S=Index?1.:-1.;
        const FVector Hinge(-520.+S*4.4,-455.+S*6.,7.82);
        Signal.Box(Zinc,Hinge-Lift(.54),FVector(.38,.38,1.55),Ink(0xD2CAB4));
        Signal.Box(Zinc,Hinge+Lift(.86),FVector(.085,.085,1.95),Ink(0x464644));
        Signal.Box(Rust,Hinge+Lift(1.54),FVector(.92,.17,.48),Ink(0x383836));
        FBatch Arm,Red;
        for(int K=0;K<16;K++)Arm.Box(K%2?Paper:Oxide,FVector(-S*(K+.5)*.51,0,0),
            FVector(.512,.11,.19),Ink(K%2?0xECE2CE:0xBC4D3D));
        for(double D:{-.227,.227}){
            const auto Dot=Hinge+FVector(D,.09*S,1.54);
            Red.Rod(Glass,Dot,Dot+FVector(0,.09*S,0),.162,.162,10,Ink(0xF0492C));
        }
        CrossingArms[Index]=Emit(Arm);
        CrossingArms[Index]->SetRelativeLocation(Unreal(Hinge)*100.);
        CrossingRed[Index]=Emit(Red);
        CrossingRed[Index]->SetCastShadow(false);
    }
    Emit(Signal)->SetCullDistance(32000.f);
    for(int I=0;I<10;I++)RailCar(I);
}
void UpdateRail(double Elapsed,const FVector& Position){
    // Identical movement on all clients. No replicated bones or free-running
    // animation clock. Every trigger also has a deterministic JS counterpart.
    const double Cab=-1150.+FMath::Fmod(Elapsed,85.)*22.;
    const double Distance=Cab+520.;
    const double Closed=Ease(-132.,-80.,Distance)*(1.-Ease(146.,192.,Distance));
    for(int Index=0;Index<2;Index++){
        if(auto* Arm=CrossingArms[Index])Arm->SetRelativeRotation(FRotator(0,0,(Index?1.:-1.)*(1.-Closed)*81.));
        if(auto* Red=CrossingRed[Index]){
            const bool Flash=Distance> -132.&&Distance<192.&&FMath::Fmod(Elapsed,1.)<.56;
            if(Red->IsVisible()!=Flash)Red->SetVisibility(Flash);
        }
    }
    for(int I=0;I<RailCars.Num();I++){
        auto* Coach=RailCars[I];
        const double X=Cab-7.-I*14.;
        const bool Show=X>=-1150.&&X<=434.&&FMath::Square(X-Position.X)+FMath::Square(Position.Y+455.)<FMath::Square(700.);
        if(Show!=Coach->IsVisible())Coach->SetVisibility(Show);
        if(!Show)continue;
        const double Rise=(TrackHeight(X+7.)-TrackHeight(X-7.))/14.;
        Coach->SetRelativeLocationAndRotation(Unreal(FVector(X,-455.,TrackHeight(X)))*100.,
            FRotator(0,0,-FMath::RadiansToDegrees(FMath::Atan(Rise))));
    }
}
