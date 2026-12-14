// Look through the player's windscreen. Only the closest set of opposing
// lamps is projected. Nothing is allocated per vehicle in the renderer.
void AAlderController::GlassLights(const TSharedPtr<FJsonObject>& Ride)
{
    GlassPoints.Reset();GlassGlare=DialReflection=0.f;
    if(!Ride||bThirdPersonVehicle||!Landscape||FMath::Abs(VehicleLookYaw)>.98||FMath::Abs(Pitch)>42.||
       !Bool(Child(State,TEXT("settings")),TEXT("effects")))return;
    const auto SeatId=String(Child(State,TEXT("drive")),TEXT("seat"));
    if(SeatId==TEXT("boot")||SeatId==TEXT("bed"))return;
    const auto BodyId=String(Ride,TEXT("model"));
    if(BodyId==TEXT("bike")||BodyId==TEXT("quad")||BodyId==TEXT("izh")||BodyId==TEXT("moped")||
       BodyId==TEXT("camper")||BodyId==TEXT("sled")||BodyId==TEXT("tractor"))return;
    const auto SkyNow=String(State,TEXT("weather"));
    const bool WetRoad=SkyNow==TEXT("storm")||SkyNow==TEXT("rain");
    const double LocalHour=Number(State,TEXT("hour"));
    const bool ColdMonth=String(State,TEXT("season"))==TEXT("winter");
    const bool NightNow=LocalHour<(ColdMonth?7.8:6.)||LocalHour>(ColdMonth?16.5:18.);
    const bool Headlamps=NightNow||WetRoad||SkyNow==TEXT("snow")||SkyNow==TEXT("blizzard")||SkyNow==TEXT("fog");
    const auto Window=Child(Ride,TEXT("glass"));
    const float ForwardFade=FMath::Clamp(1.f-float(FMath::Abs(VehicleLookYaw)),0.f,1.f);
    const float Film=float(FMath::Clamp(.72*Number(Ride,TEXT("mud"))+.61*Number(Ride,TEXT("fog"))+
        .43*Number(Window,TEXT("ice"))+(WetRoad?.34:0.),0.,1.));
    const float Through=ForwardFade*float(1.-FMath::Clamp(Number(Window,TEXT("screen"))*.94,0.,.94));
    if(NightNow&&Bool(Ride,TEXT("ignition"))&&Through>.04f){
        DialReflection=Through*(.62f+.38f*Film);
        DialPosition=FVector2D(.5-VehicleLookYaw*.57,.735+(Pitch+10.)*.011);
        DialSpeed=float(FMath::Clamp(FMath::Abs(Number(Ride,TEXT("speed")))*.018,0.,1.));
    }
    if(Through<.04f)return;
    const double Face=Number(Ride,TEXT("heading")),East=Number(Ride,TEXT("x")),South=Number(Ride,TEXT("z"));
    const double AxisX=FMath::Sin(Face),AxisZ=-FMath::Cos(Face);
    double BestRange=58.*58.;
    FObj NearestLamp;
    for(const auto& V:Array(Field(State,TEXT("traffic")))){
        const auto Other=AsObject(V);
        if(!Headlamps&&Number(Other,TEXT("flash"))<=ModelTime)continue;
        const double DX=Number(Other,TEXT("x"))-East,DZ=Number(Other,TEXT("z"))-South;
        const double Range=DX*DX+DZ*DZ;
        if(Range>=BestRange||DX*AxisX+DZ*AxisZ<3.2||FMath::Abs(DX*AxisZ-DZ*AxisX)>8.)continue;
        if(Number(Other,TEXT("impactEnd"))>0.&&Number(Other,TEXT("dent"))>.31)continue;
        if(FMath::Cos(Number(Other,TEXT("heading"))-Face)>-.65)continue;
        NearestLamp=Other;BestRange=Range;
    }
    if(!NearestLamp)return;
    int32 W=0,H=0;GetViewportSize(W,H);if(W<1||H<1)return;
    const double Bearing=Number(NearestLamp,TEXT("heading"));
    const double ForwardEdge=Number(NearestLamp,TEXT("d"))*.49,SideEdge=Number(NearestLamp,TEXT("w"))*.35;
    for(int SideSign:{-1,1}){
        const double WX=Number(NearestLamp,TEXT("x"))+ForwardEdge*FMath::Sin(Bearing)+SideSign*SideEdge*FMath::Cos(Bearing);
        const double WZ=Number(NearestLamp,TEXT("z"))-ForwardEdge*FMath::Cos(Bearing)+SideSign*SideEdge*FMath::Sin(Bearing);
        const FVector Bulb(-WZ*100.,WX*100.,Landscape->GroundAt(-WZ*100.,WX*100.)+64.);
        FVector2D At;
        if(ProjectWorldLocationToScreen(Bulb,At,true)&&At.X>0.&&At.X<W&&At.Y>.18*H&&At.Y<.79*H)
            GlassPoints.Add(FVector2D(At.X/W,At.Y/H));
    }
    GlassGlare=Through*(.23f+.77f*Film)*float(1.-BestRange/(58.*58.))*
        (Number(NearestLamp,TEXT("flash"))>ModelTime?1.32f:1.f);
}
