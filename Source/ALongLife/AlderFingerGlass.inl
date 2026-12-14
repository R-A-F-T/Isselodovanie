// Both riders can write on the inside of a stopped car. The LAN already
// delivers gaze, seat and button state. Keep the fine vertex mask local.
const bool CanWrite=DistSq<55.*55.&&!Flag(Car,TEXT("flipped"))&&(Fog>.01||Frost.Ice>.016)&&
    FMath::Abs(Num(Car,TEXT("speed")))<.5&&FMath::Abs(Num(Car,TEXT("slip")))<.5;
bool Drawing[2]={};
if(CanWrite){
    const auto Draw=[&](const JPtr& Person,bool Local){
        const auto Rider=Obj(Person,TEXT("player"));
        if(!Flag(Rider,TEXT("drawGlass")))return;
        if(!Local&&Str(Rider,TEXT("id"))==TEXT("local"))return;
        const auto SeatState=Obj(Person,TEXT("drive"));
        if(Str(SeatState,TEXT("id"))!=VehicleId||Str(SeatState,TEXT("seat"))==TEXT("boot"))return;
        const int SeatSlot=Str(SeatState,TEXT("seat"))==TEXT("passenger")?1:0;
        FVector Lens=D.Eye;
        if(SeatSlot)Lens.Y=-Lens.Y;
        const auto Aim=FRotator(FMath::RadiansToDegrees(Num(Rider,TEXT("lookPitch"))),
            FMath::RadiansToDegrees(Num(Rider,TEXT("lookYaw"))),0.);
        FVector Ray=Aim.Vector();
        // The local view may have a custom seat offset, lean or roll.
        if(Local&&CabinView&&Owner->GetWorld())
            if(auto* Controller=Owner->GetWorld()->GetFirstPlayerController())
                if(auto* Camera=Controller->GetViewTarget()){
                    const auto& Pose=Rig->Root->GetComponentTransform();
                    const auto Origin=Camera->GetActorLocation();
                    Lens=Pose.InverseTransformPosition(Origin);
                    Ray=Pose.InverseTransformPosition(Origin+Camera->GetActorRotation().Vector())-Lens;
                }
        AlderWiper::Point3D Tip{};
        const double Top=Layer.Pane.P[(Layer.Field.Num()-1)*2].Z;
        if(!AlderWiper::ProjectFinger({Lens.X,Lens.Y,Lens.Z},{Ray.X,Ray.Y,Ray.Z},
            D.WindBase-2.,D.WindHeight+1.,D.Roof-D.WindHeight,D.WindRake,Top,D.HalfWidth,Tip))return;
        const FVector NewTip(Tip.X,Tip.Y,Tip.Z),Last=Layer.Finger[SeatSlot];
        const double Since=Clock-Layer.LastSample[SeatSlot],DistanceSq=(NewTip-Last).SizeSquared();
        const bool Joined=Layer.Pressing[SeatSlot]&&Since>=0.&&Since<.38&&DistanceSq<FMath::Square(32.);
        Drawing[SeatSlot]=true;
        // A stationary finger keeps the glass warm without repainting all
        // 5,082 vertices for every input sample. Each seat has its own clock.
        if(Joined&&Since<.24&&DistanceSq<FMath::Square(.28))return;
        const auto From=Joined?AlderWiper::Point3D{Last.X,Last.Y,Last.Z}:Tip;
        Layer.Finger[SeatSlot]=NewTip;
        Layer.LastSample[SeatSlot]=Clock;
        for(int32 Node=0;Node<Layer.Stroke.Num();++Node){
            const auto& P=Layer.Pane.P[Node*2];
            const double Weight=AlderWiper::FingerWeight({P.X,P.Y,P.Z},From,Tip);
            if(Weight<=0.)continue;
            auto& Mark=Layer.Stroke[Node];
            const double Remains=Mark.Y*AlderWiper::FingerFade(Clock-Mark.X);
            if(Weight>=Remains)Mark=FVector2D(Clock,Weight);
        }
        Layer.TraceDirty=true;
        if(Layer.LastStroke<0.)Layer.NextFade=Clock+7.;
        Layer.LastStroke=Clock;
    };
    if(CabinView)Draw(State,true);
    for(const auto& Friend:Array(State,TEXT("friends")))Draw(Friend->AsObject(),false);
}
for(int SeatSlot=0;SeatSlot<2;SeatSlot++)Layer.Pressing[SeatSlot]=Drawing[SeatSlot];
if(Layer.LastStroke>=0.&&(!Visible||Clock<Layer.LastStroke||Clock-Layer.LastStroke>20.||
    Num(Car,TEXT("washTime"))>0.||(Frost.Ice<=.016&&Fog<=.01))){
    for(auto& Mark:Layer.Stroke)Mark=FVector2D(-100.,0.);
    Layer.TraceDirty=true;
    Layer.LastStroke=-100.;
}
