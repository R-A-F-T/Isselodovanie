// Reuse the road strip's exact sampling stations, camber and corner miters.
// Thin troughs of compacted snow catch a pale lip on the outer tyre wall.
// Wheel wells in RoadProfile use the same lateral position.
if(!Paved&&R.W>=3.2&&TruckApron(Mid.X,Mid.Y)<=0.){
    const double Track=FMath::Min(.88,R.W*.17);
    for(double Sign:{-1.,1.}){
        auto Wheel=[&](double Run,double Offset,double Rise){
            const double Wandering=.021*FMath::Sin(Run*.83+I+Sign);
            const auto Inner=Point(Run,(Track-.21)*Sign),Outer=Point(Run,(Track+.21)*Sign);
            return FMath::Lerp(Inner,Outer,(Offset+.21+Wandering)/.42)+Lift(Rise);
        };
        const float Tone=float(.88+.09*FMath::Sin(I*1.72+M*.79+Sign));
        const auto LowA=Wheel(A,.11,.012),LowB=Wheel(D,.11,.012);
        RoutedSnow.Quad(Canvas,Wheel(A,-.14,.011),LowA,LowB,Wheel(D,-.14,.011),
            FVector::UpVector,Ink(Village?0x827C79:0x8293A3)*Tone);
        RoutedSnow.Quad(Canvas,LowA,Wheel(A,.18,.036),Wheel(D,.18,.036),LowB,
            FVector::UpVector,Ink(0xE2E9F0)*Tone);
    }
}else if(R.Ring&&Paved){
    // Occasional slushy off-line tracks bend out onto the verge. Follow
    // extra lanes so a ridge never strays across a lane of moving traffic.
    for(double Sign:{-1.,1.}){
        const double Bend=FMath::Sin((Start+M)*.041+Sign*1.13);
        if(Bend<.47)continue;
        auto RimPoint=[&](double Run,double Offset){
            const double Drift=FMath::Sin((Start+Run)*.041+Sign*1.13);
            return Point(Run,Sign*(3.46+ExtraLane(I,Run,Length)+.84*Drift+Offset),.016);
        };
        const auto Packed=Ink(0x8B8C88)*float(.89+.11*Bend);
        RoutedSnow.Quad(Canvas,RimPoint(A,-.13),RimPoint(A,.13),RimPoint(D,.13),RimPoint(D,-.13),
            FVector::UpVector,Packed);
    }
}
