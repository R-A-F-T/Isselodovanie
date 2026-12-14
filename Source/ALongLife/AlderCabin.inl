// Inside ImportVehicle. Control centres below agree with UseTarget. All
// physical switches face the seats, including on the right-hand-drive car.
{
    const FVector Stack(D.Hub.X+9.,0.,D.Hub.Z);
    const auto Ivory=Ink(0xEFE6CC),Red=Ink(0xCA351E),Back=Ink(0x171C1F),Amber=Ink(0xFFAB49);
    FBatch Console,Radio,Warning,Cooling,LampPanel,Switch,Hooks;
    Console.Box(Rust,{0,-.021,-.021},{.29,.047,.254},Trim);
    Console.Box(Rust,{0,.006,.014},{.263,.014,.078},Back);
    Console.Box(Rust,{0,.007,-.087},{.266,.016,.083},Back);
    Console.Box(Glass,{0,.014,.014},{.134,.009,.041},Ink(0x2C4539));
    for(double Side:{-1.,1.}){
        Console.Rod(Zinc,{Side*.099,.009,.013},{Side*.099,.031,.013},.025,.025,12,Steel);
        Console.Rod(Rust,{Side*.099,.031,.013},{Side*.099,.039,.013},.022,.022,12,Trim);
        Console.Box(Paper,{Side*.099,.04,.027},{.005,.004,.014},Ivory);
        for(int I=0;I<5;I++)
            Console.Box(Rust,{Side*.091,.004,.076+.008*I},{.078,.016,.004},Back);
    }
    // Red triangular hazard switch, fan dial, blue/red temperature arc.
    Console.Box(Rust,{0,.011,.09},{.065,.024,.044},Trim);
    for(double Side:{-1.,1.})
        Console.Rod(Oxide,{Side*.018,.027,.077},{0,.027,.107},.003,.003,5,Red);
    Console.Rod(Oxide,{-.018,.027,.077},{.018,.027,.077},.003,.003,5,Red);
    Warning.Face(Glass,{-.013,.03,.08},{.013,.03,.08},{0,.03,.102},{0,1,0},Ink(0xFF5029));
    Console.Rod(Rust,{0,.012,-.083},{0,.034,-.083},.03,.03,15,Steel);
    for(int I=0;I<11;I++){
        const double T=-1.52+.305*I;
        Console.Box(Canvas,{.036*FMath::Sin(T),.033,-.083+.036*FMath::Cos(T)},{.006,.005,.006},I<6?Ink(0x457FB8):Red);
        if(I%2==0){
            Console.Box(Zinc,{(I-5)*.021,.021,-.024},{.029,.015,.009},Trim);
            Radio.Box(Glass,{(I-5)*.01,.021,.012},{.011,.005,.008+.005*(I%4)},Amber);
        }
    }
    Cooling.Box(Paper,{0,.036,.014},{.005,.005,.021},Ivory);
    PartAt(TEXT("console"),Console,Stack);
    PartAt(TEXT("dial_light"),Radio,Stack);
    PartAt(TEXT("warning"),Warning,Stack);
    PartAt(TEXT("fan"),Cooling,Stack+FVector(0,0,-8.3));
    // Switch stalks sit either side of the wheel, clear of the grip arc.
    const double Inward=D.Hub.Y>0.?-1.:1.;
    for(double Side:{-1.,1.}){
        const TCHAR* ControlId=Side==Inward?TEXT("blade_stalk"):TEXT("lamp_stalk");
        if(Rig.Parts.Contains(ControlId))continue;
        FBatch Stalk;
        Stalk.Rod(Rust,{0,0,0},{Side*.205,.017,.024},.011,.014,7,Trim);
        Stalk.Rod(Rust,{Side*.183,.017,.024},{Side*.239,.021,.031},.021,.021,8,Tyre);
        for(int J=0;J<3;J++)Stalk.Rod(Paper,{Side*(.202+.008*J),.017,.026},{Side*(.204+.008*J),.017,.026},.022,.022,8,Ivory);
        PartAt(ControlId,Stalk,D.Hub+FVector(3,0,1));
    }
    FBatch Barrel;
    Barrel.Rod(Zinc,{0,-.02,0},{0,.009,0},.025,.025,11,Steel);
    Barrel.Rod(Rust,{0,.009,0},{0,.011,0},.017,.017,10,Back);
    Switch.Box(Zinc,{0,.021,0},{.013,.027,.005},Steel);
    Switch.Box(Rust,{0,.043,0},{.034,.028,.011},Trim);
    Switch.Rod(Zinc,{0,.057,0},{0,.056,-.037},.003,.003,6,Steel);
    Switch.Box(Canvas,{0,.055,-.045},{.016,.005,.031},Ink(0xA64A27));
    const FVector Ignition=D.Hub+FVector(5.,Inward*14.,-13.);
    PartAt(TEXT("barrel"),Barrel,Ignition);
    PartAt(TEXT("key"),Switch,Ignition);
    // Air freshener and a roof-mounted light. Use a short warm light range
    // because this world does not pay for per-interior shadow maps.
    const FVector Ceiling(D.Eye.X+29.,0.,D.Roof-6.);
    LampPanel.Box(Rust,{0,0,0},{.21,.097,.022},Trim);
    LampPanel.Box(Glass,{0,0,-.013},{.175,.081,.013},Ivory);
    PartAt(TEXT("dome"),LampPanel,Ceiling);
    auto* Bulb=Make<UPointLightComponent>(Rig.Root);
    Bulb->SetRelativeLocation(Ceiling-Lift(5.));Bulb->SetLightColor(Ink(0xFFCB85));
    Bulb->SetAttenuationRadius(154.f);Bulb->SetIntensityUnits(ELightUnits::Candelas);
    Bulb->SetIntensity(3.5f);Bulb->SetCastShadows(false);Bulb->SetVisibility(false);
    Rig.Parts.Add(TEXT("bulb"),Bulb);Rig.Pivots.Add(TEXT("bulb"),Ceiling-Lift(5.));
    const FVector Mount(D.WindBase-D.WindRake-8.,0.,D.Roof-12.);
    // Three mirror faces share a capture pool for the occupied vehicle.
    // Reverse the projected U coordinate, leaving the mount and casing fixed.
    auto FaceMirror=[&](int Index,USceneComponent* Parent,FVector Pivot,double HalfW,double HalfH,double Angle){
        FBatch Face;
        Face.Quad(Glass,{-HalfW,0,-HalfH},{HalfW,0,-HalfH},{HalfW,0,HalfH},{-HalfW,0,HalfH},{0,1,0},Ink(0x779194));
        auto& Sheet=Face.Sections[Glass];
        for(int I=0;I<Sheet.P.Num();I++)
            Sheet.UV[I]=FVector2D(.5-Sheet.P[I].Y/(200.*HalfW),.5-Sheet.P[I].Z/(200.*HalfH));
        auto* PanelMesh=Emit(Face,Parent);
        PanelMesh->SetRelativeLocationAndRotation(Pivot,FRotator(0.,Angle,0.));
        PanelMesh->SetCastShadow(false);PanelMesh->SetCullDistance(2200.f);
        Extra.Mirrors[Index]=PanelMesh;
        if(Index){
            // Jagged frost grows upwards from the lower gasket. Scaling the
            // strip leaves the UVs and the live image on the glass unchanged.
            FBatch Rime;
            for(int I=0;I<19;++I){
                auto Point=[&](int J,bool Top){
                    const double U=J/19.;
                    const double Cap=1.48+.38*FMath::Square(2.*U-1.)+.11*FMath::Cos(3.43*J);
                    return FVector((2.*U-1.)*HalfW,.0012,Top?Cap*HalfH:0.);
                };
                Rime.Quad(Canvas,Point(I,false),Point(I+1,false),Point(I+1,true),Point(I,true),{0,1,0},
                    Ink(I%3?0xB8CCD7:0xDAE2E5));
            }
            auto* FrostPanel=Emit(Rime,PanelMesh);
            FrostPanel->SetRelativeLocation({0.,0.,-HalfH*100.});
            FrostPanel->SetCastShadow(false);FrostPanel->SetCullDistance(2200.f);
            FrostPanel->SetVisibility(false);Extra.FrozenMirror[Index-1]=FrostPanel;
        }
    };
    FaceMirror(0,Rig.Root,Mount+FVector(-2.01,0,0),.1055,.0275,0.);
    // Fit a live face directly to the imported mirror rather than adding
    // another housing. All except the E34 are part of the opening front doors.
    struct FMirrorFit { const TCHAR* Model;double Forward,Side,Up,HalfW,HalfH,Angle; };
    static constexpr FMirrorFit Profiles[]={
        {TEXT("skyline"),35.9,92.1,104.4,.048,.045,37.},
        {TEXT("bmw"),72.0,100.8,89.1,.071,.042,8.4},
        {TEXT("mark2"),64.1,91.6,101.2,.063,.036,17.},
        {TEXT("niva"),73.4,87.6,117.1,.054,.038,0.},
        {TEXT("uaz"),154.1,104.0,148.5,.057,.091,20.},
        {TEXT("priora"),48.6,86.6,98.5,.056,.042,13.},
        {TEXT("vaz2109"),57.9,89.3,101.9,.066,.042,0.},
        {TEXT("vaz2114"),57.9,89.3,101.9,.066,.042,0.}};
    const FMirrorFit* Fit=nullptr;
    if(bImported)for(const auto& Profile:Profiles)if(Site.Sub==Profile.Model){Fit=&Profile;break;}
    for(double Side:{-1.,1.}){
        if(Fit){
            auto* Parent=Rig.Root;
            FVector Centre(Fit->Forward,Fit->Side*Side,Fit->Up);
            if(Site.Sub!=TEXT("bmw")){
                if(auto* Door=Rig.Parts.FindRef(Side<0.?TEXT("door_fl"):TEXT("door_fr"))){
                    Centre-=Door->GetRelativeLocation();
                    Parent=Door;
                }
            }
            FaceMirror(Side<0.?1:2,Parent,Centre,Fit->HalfW,Fit->HalfH,Side*Fit->Angle);
            continue;
        }
        FBatch Casing;
        const double Width=D.Van?.11:.099,Height=D.Van?.117:.064;
        FVector Centre(D.WindBase-19.,Side*(D.HalfWidth+13.),D.WindHeight+10.);
        auto* MountParent=Rig.Root;
        if(auto* FrontDoor=Rig.Parts.FindRef(Side<0.?TEXT("door_fl"):TEXT("door_fr"))){
            Centre-=FrontDoor->GetRelativeLocation();
            MountParent=FrontDoor;
        }
        Casing.Rod(Rust,{(D.Van?-.29:-.21)*Side,0,-.129},{0,0,-.036},.024,.018,6,Trim);
        if(D.Van){
            Casing.Rod(Zinc,{-.29*Side,-.012,.269},{0,0,.19},.012,.012,6,Steel);
            Casing.Rod(Rust,{0,0,.19},{0,0,.063},.015,.015,6,Trim);
        }
        Casing.Blob(Rust,{0,-.023,0},{Width+.016,.052,Height+.012},Tyre,12,7,.009);
        Casing.Box(Rust,{0,.015,0},{Width*2+.018,.025,Height*2+.013},Trim);
        auto* Cover=Emit(Casing,MountParent);
        Cover->SetRelativeLocationAndRotation(Centre,FRotator(0.,Side*18.,0.));Cover->SetCastShadow(false);
        FaceMirror(Side<0.?1:2,MountParent,Centre+FRotator(0.,Side*18.,0.).Quaternion().RotateVector({-3.1,0,0}),Width,Height,Side*18.);
    }
    const double SeatLevel=bSky?.53:D.Cushion()*.01;
    const double PadLift=D.Van||D.Niva||bSky?.407:.37;
    const FVector Cup(0.,-DX-.037,SeatLevel-.03),Pad(-DY,-DX-.62,SeatLevel+PadLift);
    FBatch Storage;
    Storage.Rod(Rust,Cup-Lift(.036),Cup,.066,.059,22,Trim);
    Storage.Rod(Rust,Cup,Cup+Lift(.001),.049,.049,22,Tyre);
    for(int I=0;I<20;I++){
        auto Rim=[&](double K){return Cup+FVector(.048*FMath::Cos(PI*K*.1),.048*FMath::Sin(PI*K*.1),.035);};
        Storage.Rod(Rust,Rim(I),Rim(I+1),.006,.006,5,Steel);
        Storage.Quad(Rust,Rim(I),Rim(I+1),Rim(I+1)-Lift(.036),Rim(I)-Lift(.036),Rim(I)-Cup,Trim);
    }
    Storage.Box(Rust,Pad-Lift(.012),{.286,.162,.024},Tyre);
    for(double Side:{-1.,1.}){
        Storage.Box(Rust,Pad+FVector(Side*.146,0,.003),{.006,.164,.009},Trim);
        Storage.Box(Rust,Pad+FVector(0,Side*.081,.003),{.293,.006,.009},Trim);
    }
    Emit(Storage,Rig.Root)->SetCastShadow(false);
    FBatch Mirror;
    Mirror.Box(Rust,{0,0,0},{.225,.032,.069},Tyre);

    Mirror.Rod(Rust,{0,0,0},{0,-.075,.076},.014,.016,7,Trim);
    PartAt(TEXT("mirror"),Mirror,Mount);
    Hooks.Rod(Paper,{0,0,0},{0,0,-.069},.0015,.0015,4,Ivory);
    Hooks.Box(Board,{0,0,-.153},{.014,.007,.047},Ink(0x997055));
    for(int J=0;J<3;J++){
        const double Tier=-.108-.025*J,Wing=.027+.01*J;
        Hooks.Face(Canvas,{-Wing,.006,Tier},{Wing,.006,Tier},{0,.006,Tier+.049},{0,1,0},Ink(0x367052));
        Hooks.Face(Canvas,{-Wing,.006,Tier},{Wing,.006,Tier},{0,.006,Tier+.049},{0,-1,0},Ink(0x367052));
    }
    Hooks.Box(Paper,{0,.008,-.132},{.053,.004,.012},Ivory);
    PartAt(TEXT("fir"),Hooks,Mount);
    FBatch Fracture;
    if(!bImported&&!D.Van){
        FBatch Accent;
        for(double Side:{-1.,1.})
            Accent.Box(Rust,{Side*(W+.008),.04,.297},{.021,L*.72,.033},Trim);
        PartAt(TEXT("sills"),Accent,FVector::ZeroVector);
    }
    // Crack branches run from a single impact on the passenger side.
    for(int Branch=0;Branch<5;Branch++){
        FVector A(.17*Inward,.018,.104);
        const double Direction=PI*(Branch*.34-.14);
        for(int J=1;J<=4;J++){
            const double Up=FMath::Max(.013,.104+.039*J*FMath::Sin(Direction));
            const FVector C(.17*Inward+.051*J*FMath::Cos(Direction)+.009*FMath::Sin(J*1.83),.016+Up*D.WindRake/(D.Roof-D.WindHeight),Up);
            Fracture.Rod(Glass,A,C,.0013,.0009,4,Ink(0xC6D9DF));
            A=C;
        }
    }
    PartAt(TEXT("cracks"),Fracture,{D.WindBase-4,0,D.WindHeight});
    for(int J=1;J<=3;J++){
        FBatch Colour;
        const auto Tone=Ink(J==1?0xF5EFE1:J==2?0xBA321D:0x171C21);
        const double Start=-Front+D.WindRake*.01+.095,End=D.CabRear>0.?-.01*D.CabRear-.06:bSky?.795:bVan?L-.24:1.;
        if(auto* Lid=Rig.Parts.FindRef(TEXT("sunroof"))){
            // Stripes on the E34 move with the lid and never cross the hole.
            FBatch LidColour;
            for(double Side:{-1.,1.}){
                auto Band=[&](FBatch& Batch,double A,double B,double ZA,double ZB){
                    const double X=Side*.099;
                    Batch.Quad(Zinc,{X-.076,A,ZA},{X+.076,A,ZA},{X+.076,B,ZB},{X-.076,B,ZB},
                               FVector::UpVector,Tone);
                };
                Band(LidColour,.021,.235,.001,.008);
                Band(LidColour,.235,.57,.008,.011);
                Band(Colour,.418,.85,H+.003,H-.016);
            }
            auto* Ribbon=Emit(LidColour,Lid);Ribbon->SetCastShadow(false);
            const FString Id=FString::Printf(TEXT("stripe_%d_lid"),J);
            Rig.Parts.Add(Id,Ribbon);Rig.Pivots.Add(Id,FVector::ZeroVector);
        }else for(double Side:{-1.,1.})
            Colour.Box(Zinc,{Side*.099,(Start+End)*.5,H+.009},{.152,End-Start,.011},Tone);
        PartAt(FString::Printf(TEXT("stripe_%d"),J),Colour,FVector::ZeroVector);
    }
    if(auto* Mist=VapourMaterial()){
        FBatch DarkGlass;
        for(double Side:{-1.,1.})DarkGlass.Box(Glass,{Side*(W-.077),D.Van?-DX:-.05,(Belt+H)*.5},{.004,1.42,H-Belt-.117},Ink(0x09161E));
        PartAt(TEXT("tint"),DarkGlass,FVector::ZeroVector)->SetMaterial(Glass,Mist);
        Extra.Dew=VehicleMaterial(TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour"));
        if(Extra.Dew){
            // Vertex opacity rises along the edge seals. Let the heater clear
            // continuously, rather than toggling horizontal sheets of glass.
            FBatch Dew;
            auto Pane=[&](double X,double K){
                return FVector(X*W*(.87-.09*K),.048+K*D.WindRake*.01,K*(H-Belt));
            };
            for(int I=0;I<16;I++)for(int J=0;J<10;J++){
                const double U=I*.125-1.,V=J*.094;
                Dew.Quad(Glass,Pane(U,V),Pane(U+.125,V),Pane(U+.125,V+.094),Pane(U,V+.094),{0,1,0},Ink(0xC2D3DA));
            }
            auto& MistSheet=Dew.Sections[Glass];
            for(int I=0;I<MistSheet.P.Num();I++){
                const auto& MistPoint=MistSheet.P[I];
                const double Edge=FMath::Max(FMath::Abs(MistPoint.Y)/(W*84.),FMath::Abs(MistPoint.Z/(H-Belt)*.02-1.));
                MistSheet.C[I].A=uint8(52.+202.*Ease(.35,.99,Edge));
            }
            PartAt(TEXT("mist"),Dew,{D.WindBase,0,D.WindHeight})->SetMaterial(Glass,Extra.Dew);
        }
    }
    FBatch Spray;
    for(int I=0;I<36;I++){
        const double Side=I%2?1.:-1.,Y=L*(FMath::Frac(I*.618)-.5)*1.8;
        const FVector Jet(Side*(W+.75),Y,2.24);
        Spray.Rod(Glass,Jet,{Side*(W+.012),Y+.21*FMath::Sin(I*1.7),.50+.32*FMath::Sin(I*4.)},.004,.039,4,Ink(0xC9E1E9));
    }
    if(auto* Mist=VapourMaterial())PartAt(TEXT("wash_spray"),Spray,FVector::ZeroVector)->SetMaterial(Glass,Mist);
    for(const TCHAR* Axle:{TEXT("fl"),TEXT("fr"),TEXT("rl"),TEXT("rr")}){
        const FString Key=FString(TEXT("wheel_"))+Axle;
        if(!Rig.Pivots.Contains(Key))continue;
        const FVector Centre=Rig.Pivots.FindChecked(Key);
        const double Side=Centre.Y<0.?-1.:1.;
        FBatch Alloy;
        const double Outer=(W-FMath::Abs(Centre.Y)*.01+.063)*Side;
        for(int I=0;I<6;I++){
            const double T=PI*I/3.;
            Alloy.Rod(Zinc,{Outer,0,0},{Outer,.148*FMath::Sin(T),.148*FMath::Cos(T)},.032,.021,6,Steel);
        }
        Alloy.Rod(Zinc,{Outer,0,0},{Outer+Side*.019,0,0},.057,.059,10,Trim);
        PartAt(FString(TEXT("alloy_"))+Axle,Alloy,Centre);
    }
}
