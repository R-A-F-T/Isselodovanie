// Build a bought accessory once, only when this car first comes into range.
// The foreshortened windshield strip follows the two edges of the glass.
void SyncTuning(FCoachExtras& Extra,FVehicleRig& Rig,const JPtr& Car,double DistSq)
{
    const auto D=CabinLayout(Rig.Model);
    const double L=.01*D.HalfLength,W=.01*D.HalfWidth,H=.01*D.Roof;
    const bool RackOn=Flag(Car,TEXT("shopRack")),StripOn=Flag(Car,TEXT("shopBand"));
    const bool AddLights=Flag(Car,TEXT("shopSpots")),Beams=AddLights&&Flag(Car,TEXT("lights"));
    const auto Tyre=Ink(0x22272B),Trim=Ink(0x393F44),Metal=Ink(0xA6ACAF);
    if(RackOn&&!Extra.Rack){
        FBatch Grid,Straps;
        const double Width=W*.694,Depth=D.Van?.88:.687;
        const double Shift=D.Van?.18:D.Niva?.56:Rig.Model==TEXT("skyline")?.05:.15;
        for(double K:{-1.,1.}){
            const auto Bracket=FVector(K*Width,Shift,H);
            for(double Side:{-1.,1.}){
                const auto Footing=Bracket+FVector(0,Depth*Side,0);
                Grid.Box(Rust,Footing+FVector(0,0,.038),{.082,.137,.159},Tyre);
                Grid.Box(Zinc,Footing+FVector(0,0,.091),{.094,.151,.047},Metal);
                Grid.Rod(Zinc,Footing+Lift(.06),Footing+Lift(.22),.017,.017,7,Trim);
            }
            Grid.Box(Rust,Bracket+Lift(.211),{.032,2.*Depth+.017,.036},Trim);
            Grid.Box(Rust,{0.,Shift+Depth*K,H+.208},{2.*Width,.037,.036},Trim);
            Grid.Box(Zinc,{0.,Shift+Depth*.68*K,H+.089},{2.*Width,.059,.054},Metal);
            Grid.Box(Rust,{0.,Shift+Depth*.68*K,H+.112},{2.*Width,.068,.017},Tyre);
            const auto Pin=FVector(K*Width,Shift+Depth*.74*K,H+.139);
            const auto Tip=FVector(K*.225,Shift+Depth*.39*K,H+.484);
            for(double S:{-1.,1.}){
                const auto Buckle=FVector(Pin.X-S*.009,S*Pin.Y+Shift*(1.-S),Pin.Z);
                const auto StrapEnd=FVector(Tip.X,S*Tip.Y+Shift*(1.-S),Tip.Z);
                Straps.Rod(Canvas,Buckle,StrapEnd,.017,.017,4,Ink(0xC08240));
                Straps.Box(Zinc,FMath::Lerp(Buckle,StrapEnd,.16),{.048,.051,.041},Metal);
                Straps.Rod(Canvas,StrapEnd,{0.,Shift,H+.489},.017,.017,4,Ink(0xDD9446));
            }
        }
        for(int I=-4;I<=4;++I)
            Grid.Box(Oxide,{I*Width*.232,Shift,H+.132},{.046,Depth*2.,.029},Trim);
        Extra.Rack=Emit(Grid,Rig.Root);Extra.Rack->SetCullDistance(6700.f);
        Extra.Bands=Emit(Straps,Rig.Root);Extra.Bands->SetCullDistance(4400.f);
    }
    if(Extra.Rack){
        Extra.Rack->SetVisibility(RackOn);
        Extra.Bands->SetVisibility(RackOn&&Flag(Car,TEXT("shopStraps"))&&Flag(Car,TEXT("roofLoaded")));
    }
    if(StripOn&&!Extra.WindscreenStrip){
        FBatch Shade;
        auto Rim=[&](double K,double T){
            return FVector(K*W*(.768+.056*T),-.01*(D.WindBase-D.WindRake*(1.-T))+.018,H-.01*(D.Roof-D.WindHeight)*T);
        };
        Shade.Quad(Canvas,Rim(-1.,.04),Rim(1.,.04),Rim(1.,.265),Rim(-1.,.265),{0,-1.,.5},Ink(0x193141));
        Shade.Quad(Canvas,Rim(-1.,.265),Rim(1.,.265),Rim(1.,.29),Rim(-1.,.29),{0,-1.,.5},Ink(0x38596B));
        Extra.WindscreenStrip=Emit(Shade,Rig.Root);Extra.WindscreenStrip->SetCastShadow(false);
        Extra.WindscreenStrip->SetCullDistance(4400.f);
    }
    if(Extra.WindscreenStrip)Extra.WindscreenStrip->SetVisibility(StripOn);
    if(AddLights&&!Extra.DrivingLamps){
        FBatch Housings,Faces;
        for(int I=0;I<2;++I){
            const double K=I?1.:-1.;
            const FVector Lens(K*W*.542,-L-.081,D.Van||D.Niva?.617:.395);
            Housings.Box(Zinc,Lens+FVector(0,.068,-.043),{.046,.164,.078},Trim);
            Housings.Rod(Rust,Lens+FVector(0,.083,0.),Lens,.069,.089,12,Tyre);
            Housings.Rod(Zinc,Lens,Lens-FVector(0,.012,0.),.091,.084,12,Metal);
            Housings.Rod(Glass,Lens-FVector(0,.012,0.),Lens-FVector(0,.019,0.),.075,.074,12,Ink(0xAD7C3A));
            Faces.Rod(Glass,Lens-FVector(0,.019,0.),Lens-FVector(0,.022,0.),.075,.071,12,Ink(0xFFD072));
            for(int J=-2;J<=2;++J){
                const FVector Rib=Lens+FVector(.024*J,-.027,0.);
                Housings.Rod(Zinc,Rib-Lift(.056),Rib+Lift(.056),.002,.002,4,Trim);
            }
            auto* Light=Make<USpotLightComponent>(Rig.Root);
            Light->SetRelativeLocation(Unreal(Lens-FVector(0,.035,0))*100.);
            Light->SetRelativeRotation(FRotator(-6.3,14.*K,0.));
            Light->SetAttenuationRadius(2230.f);Light->SetCastShadows(false);
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetIntensity(1500.f);Light->SetInnerConeAngle(14.f);Light->SetOuterConeAngle(39.f);
            Light->SetLightColor(FLinearColor(1.f,.67f,.23f));Extra.FogBeams[I]=Light;
        }
        Extra.DrivingLamps=Emit(Housings,Rig.Root);Extra.DrivingLamps->SetCullDistance(4800.f);
        Extra.LampFaces=Emit(Faces,Rig.Root);Extra.LampFaces->SetCullDistance(9500.f);
        if(auto* Amber=LampGlass(AmberGlow,FLinearColor(5.2f,2.1f,.31f)))
            Extra.LampFaces->SetMaterial(Glass,Amber);
    }
    if(Extra.DrivingLamps){
        Extra.DrivingLamps->SetVisibility(AddLights);Extra.LampFaces->SetVisibility(Beams);
        for(int I=0;I<2;++I)Extra.FogBeams[I]->SetVisibility(Beams&&DistSq<32.*32.&&!Flag(Car,I?TEXT("brokenR"):TEXT("brokenL")));
    }
}
