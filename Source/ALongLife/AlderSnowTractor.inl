// Inside ImportVehicle. A short-wheelbase municipal tractor with an open
// cab, separate driven axles and a hinged, ribbed mouldboard. Geometry is
// in metres (right, back, up), actor pivots in UE centimetres.
if(Site.Sub==TEXT("tractor")){
    const auto BlueEnamel=Ink(0x35687D),CabBlue=Ink(0x578397),Ivory=Ink(0xD1CCAE);
    const auto PloughOrange=Ink(0xC25922),WorkRed=Ink(0xAA3524),Grease=Ink(0x353330);
    FBatch Chassis,Plough,Beacon,BrakeLights;
    Chassis.Box(Rust,{0,.17,.57},{.58,3.54,.32},Grease);
    Chassis.Box(Zinc,{0,.49,.93},{1.31,1.53,.1},BlueEnamel);
    Chassis.Box(Zinc,{0,.91,1.17},{1.29,.49,.41},BlueEnamel);
    Chassis.Box(Rust,{0,1.53,.68},{.72,.63,.36},Trim);
    Chassis.Rod(Rust,{0,1.66,.61},{0,2.1,.42},.09,.043,8,Grease);
    Chassis.Box(Zinc,{0,2.1,.43},{.34,.22,.07},Trim);
    Chassis.Rod(Zinc,{0,2.1,.39},{0,2.1,.56},.026,.028,8,Steel);
    // Stamped bonnet with a folded shoulder, recessed radiator and fins.
    Chassis.Box(Zinc,{0,-.96,1.01},{.84,1.57,.54},BlueEnamel);
    Chassis.Box(Zinc,{0,-.96,1.296},{.72,1.61,.045},CabBlue);
    Chassis.Box(Rust,{0,-1.757,1.01},{.751,.026,.434},Tyre);
    for(int Fin=-5;Fin<=5;Fin++)
        Chassis.Box(Zinc,{0,-1.776,1.01+.037*Fin},{.717,.02,.012},Fin%2?Trim:Steel);
    Chassis.Box(Zinc,{0,-1.798,1.01},{.19,.027,.063},Ivory);
    Chassis.Box(Zinc,{0,-1.814,1.01},{.151,.011,.029},BlueEnamel);
    for(int Fin=0;Fin<3;Fin++)Chassis.Box(Rust,{0,-1.78,.52+.07*Fin},{1.03,.22,.058},Grease);
    // Exhaust stack with a sleeve and turned outlet, and a mushroom intake.
    Chassis.Rod(Rust,{-.31,-.50,1.31},{-.31,-.50,2.41},.04,.04,10,Trim);
    Chassis.Rod(Rust,{-.31,-.50,1.45},{-.31,-.50,2.13},.069,.069,12,Grease);
    Chassis.Rod(Rust,{-.31,-.50,2.4},{-.31,-.423,2.49},.041,.039,10,Tyre);
    for(double ZT:{1.49,2.09})Chassis.Rod(Zinc,{-.31,-.50,ZT},{-.31,-.50,ZT+.024},.071,.071,12,Steel);
    Chassis.Rod(Zinc,{.29,-1.21,1.3},{.29,-1.21,1.57},.043,.044,9,Trim);
    Chassis.Rod(Zinc,{.29,-1.21,1.55},{.29,-1.21,1.62},.092,.065,12,BlueEnamel);
    Chassis.Rod(Zinc,{0,-.35,1.31},{0,-.35,1.34},.07,.064,10,Grease);
    // Roof overhang, exposed frame, cross-braces, bench, spring pedestal.
    Chassis.Box(Zinc,{0,.535,2.463},{1.5,1.58,.104},Ivory);
    for(int Rib=-3;Rib<=3;Rib++)Chassis.Box(Zinc,{Rib*.185,.54,2.518},{.026,1.35,.012},Ivory*.88f);
    Chassis.Box(Rust,{0,.546,2.417},{1.416,1.43,.04},Trim);
    Chassis.Box(Zinc,{0,-.19,1.205},{1.30,.117,.477},BlueEnamel);
    Chassis.Box(Zinc,{0,1.185,1.4},{1.296,.076,.26},CabBlue);
    // Retroreflective slow-vehicle triangle, mounted on the rear crossbar.
    Chassis.Face(Glass,{-.205,1.233,1.301},{.205,1.233,1.301},{0,1.233,1.642},{0,1,0},WorkRed);
    Chassis.Face(Glass,{-.134,1.237,1.335},{.134,1.237,1.335},{0,1.237,1.563},{0,1,0},PloughOrange);
    Chassis.Box(Zinc,{0,1.225,1.436},{.028,.011,.336},Grease);
    Chassis.Rod(Zinc,{0,.63,.98},{0,.63,1.38},.114,.088,8,Grease);
    Chassis.Box(Canvas,{0,.62,1.411},{.518,.467,.116},Tyre);
    Chassis.Box(Canvas,{0,.866,1.668},{.526,.101,.529},Trim);
    Chassis.Box(Canvas,{0,.85,1.953},{.35,.122,.11},Tyre);
    for(int Stitch=-2;Stitch<=2;Stitch++)Chassis.Box(Canvas,{Stitch*.094,.812,1.674},{.009,.008,.42},Grease);
    for(double Side:{-1.,1.}){
        Chassis.Quad(Zinc,{Side*.36,-1.752,1.315},{Side*.36,-.188,1.315},{Side*.43,-.188,1.261},
            {Side*.43,-1.752,1.261},{Side,0,1},CabBlue);
        Chassis.Box(Zinc,{Side*.425,-.97,1.18},{.014,1.45,.056},Ivory);
        for(int Slot=0;Slot<11;Slot++)
            Chassis.Box(Rust,{Side*.426,-1.61+Slot*.056,1.017},{.018,.025,.173},Trim);
        Chassis.Rod(Zinc,{Side*.292,-1.625,.572},{Side*.292,.94,.572},.081,.081,8,Trim);
        Chassis.Rod(Zinc,{Side*.635,-.19,1.4},{Side*.618,-.09,2.426},.041,.041,6,Trim);
        Chassis.Rod(Zinc,{Side*.635,1.18,1.31},{Side*.635,1.18,2.44},.04,.04,6,Trim);
        Chassis.Rod(Zinc,{Side*.617,1.18,1.52},{Side*.617,1.18,2.4},.018,.019,6,Steel);
        Chassis.Rod(Zinc,{Side*.637,-.157,1.84},{Side*.637,-.25,1.84},.021,.021,7,Steel);
        Chassis.Rod(Zinc,{Side*.637,-.25,1.84},{Side*.637,-.25,1.2},.019,.019,7,Steel);
        Chassis.Rod(Rust,{Side*.63,-.12,2.24},{Side*.91,-.25,2.16},.017,.017,7,Trim);
        Chassis.Box(Rust,{Side*.904,-.25,2.097},{.147,.058,.239},Trim);
        Chassis.Box(Glass,{Side*.904,-.217,2.097},{.125,.012,.214},Ink(0x879DA1));
        Chassis.Box(Zinc,{Side*.617,.873,1.241},{.063,.825,.52},BlueEnamel);
        Chassis.Box(Zinc,{Side*.65,.05,.728},{.04,.37,.474},Trim);
        for(int StepIndex=0;StepIndex<2;StepIndex++){
            const double HeightStep=.472+.236*StepIndex;
            Chassis.Box(Zinc,{Side*.733,.069,HeightStep},{.27,.461,.045},Trim);
            for(int Groove=-2;Groove<=2;Groove++)
                Chassis.Box(Zinc,{Side*.738,.07+Groove*.083,HeightStep+.026},{.247,.018,.012},Steel);
        }
        // Pressed rear mudguard, dark rubber flap and tail lamps.
        for(int Arc=0;Arc<10;Arc++){
            auto Arch=[&](int Index,double XArc){
                const double Phi=.28+Index*.259;
                return FVector(Side*XArc,1.215+.809*FMath::Cos(Phi),.72+.809*FMath::Sin(Phi));
            };
            const auto Outside=Arch(Arc,0.)-FVector(0,1.215,.72);
            Chassis.Quad(Zinc,Arch(Arc,.603),Arch(Arc,1.072),Arch(Arc+1,1.072),Arch(Arc+1,.603),Outside,BlueEnamel);
            Chassis.Rod(Zinc,Arch(Arc,1.072),Arch(Arc+1,1.072),.024,.024,5,CabBlue);
        }
        Chassis.Box(Rust,{Side*.849,1.998,.708},{.43,.034,.535},Tyre);
        Chassis.Box(Rust,{Side*.852,1.884,1.193},{.312,.113,.154},Trim);
        Chassis.Box(Glass,{Side*.852,1.947,1.19},{.276,.03,.118},WorkRed);
        BrakeLights.Box(Glass,{Side*.852,1.965,1.19},{.252,.012,.094},Ink(0xF44821));
        // Recessed round headlamps, with separate animated lenses and actual light origins.
        Chassis.Rod(Zinc,{Side*.378,-1.601,1.14},{Side*.557,-1.601,1.14},.038,.038,7,Trim);
        Chassis.Rod(Zinc,{Side*.557,-1.562,1.14},{Side*.557,-1.718,1.14},.097,.12,12,Trim);
        Chassis.Rod(Zinc,{Side*.557,-1.718,1.14},{Side*.557,-1.735,1.14},.121,.122,12,Steel);
        Chassis.Rod(Glass,{Side*.557,-1.737,1.14},{Side*.557,-1.757,1.14},.104,.097,12,Ivory);
        FBatch TractorLens;
        TractorLens.Rod(Glass,{0,0,0},{0,-.012,0},.102,.088,12,Ink(0xFFF2CF));
        auto* WorkLamp=PartAt(Side<0.?TEXT("beam_l"):TEXT("beam_r"),TractorLens,{176.,Side*55.7,114.});
        if(auto* Tint=LampGlass(HeadGlow,FLinearColor(10.f,8.5f,6.45f,1.f)))WorkLamp->SetMaterial(Glass,Tint);
        auto* WorkBeam=Make<USpotLightComponent>(Rig.Root);
        WorkBeam->SetRelativeLocation({178.,Side*55.7,114.});
        WorkBeam->SetRelativeRotation(FRotator(-4.,Side*4.,0.));
        WorkBeam->SetIntensityUnits(ELightUnits::Candelas);WorkBeam->SetIntensity(6300.f);
        WorkBeam->SetInnerConeAngle(11);WorkBeam->SetOuterConeAngle(27);WorkBeam->SetAttenuationRadius(5900.f);
        WorkBeam->SetCastShadows(false);WorkBeam->SetVisibility(false);Rig.Lamps.Add(WorkBeam);
    }
    auto* StopGlow=PartAt(TEXT("brake_lamps"),BrakeLights,FVector::ZeroVector);
    if(auto* Tint=LampGlass(TailGlow,FLinearColor(4.5f,1.8f,1.2f,1.f)))StopGlow->SetMaterial(Glass,Tint);
    Chassis.Rod(Rust,{.441,.976,2.511},{.441,.976,2.588},.105,.096,10,Trim);
    Chassis.Rod(Glass,{.441,.976,2.585},{.441,.976,2.717},.091,.072,12,PloughOrange);
    Beacon.Rod(Glass,{0,-.085,-.04},{0,-.084,.055},.035,.035,9,Ink(0xFFAB16));
    auto* Strobe=PartAt(TEXT("plough_beacon"),Beacon,{-97.6,44.1,265.});
    if(auto* Tint=LampGlass(AmberGlow,FLinearColor(5.f,3.2f,1.3f,1.f)))Strobe->SetMaterial(Glass,Tint);
    // Shoulder taper, recessed painted steel hubs, independent hubs and
    // chevron tread blocks rather than painted rings on a flat disc.
    for(bool SmallAxle:{true,false}){
        const double Radius=SmallAxle?.47:.72,Track=SmallAxle?.768:.849;
        const double Half=SmallAxle?.134:.196,YWheel=SmallAxle?-1.215:1.215;
        Chassis.Rod(Rust,{-.829,YWheel,Radius},{.829,YWheel,Radius},.083,.084,9,Trim);
        for(double Side:{-1.,1.}){
            FBatch TractorWheel;
            const double Shoulder=Radius-.042,RimRadius=Radius*.536;
            TractorWheel.Rod(Rust,{-Half*.73,0,0},{Half*.73,0,0},Shoulder,Shoulder,24,Tyre);
            for(double Edge:{-1.,1.}){
                TractorWheel.Rod(Rust,{Edge*Half*.72,0,0},{Edge*Half,0,0},Shoulder,Shoulder*.878,24,Tyre);
                TractorWheel.Rod(Zinc,{Edge*Half,0,0},{Edge*(Half+.015),0,0},RimRadius,RimRadius*.96,20,Ivory);
                TractorWheel.Rod(Rust,{Edge*(Half+.016),0,0},{Edge*(Half+.022),0,0},RimRadius*.82,RimRadius*.75,20,Steel);
                TractorWheel.Rod(Zinc,{Edge*(Half+.023),0,0},{Edge*(Half+.052),0,0},RimRadius*.531,RimRadius*.44,16,Ivory);
            }
            TractorWheel.Rod(Rust,{Side*(Half+.053),0,0},{Side*(Half+.081),0,0},.081,.065,9,Grease);
            for(int Bolt=0;Bolt<8;Bolt++){
                const double Phi=PI*Bolt*.25;
                const FVector Head(Side*(Half+.052),RimRadius*.367*FMath::Cos(Phi),RimRadius*.367*FMath::Sin(Phi));
                TractorWheel.Rod(Rust,Head,Head+FVector(Side*.017,0,0),.014,.012,6,Trim);
            }
            const int Blocks=SmallAxle?14:18;
            for(int Block=0;Block<Blocks;Block++)for(double Edge:{-1.,1.}){
                const double Phi=2.*PI*Block/Blocks+(Edge>0.?.025:0.);
                const FVector Outward(0,FMath::Cos(Phi),FMath::Sin(Phi));
                const FVector Along(0,-FMath::Sin(Phi),FMath::Cos(Phi));
                auto Lug=[&](double XW,double YW,double Depth){
                    return Outward*(Shoulder+Depth)+Along*(YW-.78*XW)+FVector(XW*Edge,0,0);
                };
                const auto A1=Lug(.005,-.037,.041),B1=Lug(Half,-.037,.036);
                const auto C1=Lug(Half,.037,.036),D1=Lug(.005,.037,.041);
                const auto A2=Lug(.005,-.037,-.016),B2=Lug(Half,-.037,-.081);
                const auto C2=Lug(Half,.037,-.081),D2=Lug(.005,.037,-.016);
                TractorWheel.Quad(Rust,A1,B1,C1,D1,Outward,Trim);
                TractorWheel.Quad(Rust,A1,B1,B2,A2,-Along,Tyre);
                TractorWheel.Quad(Rust,B1,C1,C2,B2,{Edge,0,0},Tyre);
                TractorWheel.Quad(Rust,C1,D1,D2,C2,Along,Tyre);
                TractorWheel.Quad(Rust,D1,A1,A2,D2,{-Edge,0,0},Tyre);
            }
            const FString TireId=SmallAxle?(Side<0.?TEXT("wheel_fl"):TEXT("wheel_fr")):(Side<0.?TEXT("wheel_rl"):TEXT("wheel_rr"));
            PartAt(TireId,TractorWheel,{-100.*YWheel,100.*Side*Track,100.*Radius});
        }
    }
    // A concave steel scoop. All the reinforcements, cutting edge,
    // guides and lift arms rotate with it around the front crossmember.
    auto Scoop=[](double Width,double T){
        return FVector(Width,-1.30+.54*T*(1.-T),-.473+.782*T);
    };
    for(int Band=0;Band<9;Band++){
        const double A=Band/9.,B=(Band+1)/9.;
        const FVector Behind(0,.026,0);
        const auto NW=Scoop(-1.11,A),NE=Scoop(1.11,A),SW=Scoop(-1.11,B),SE=Scoop(1.11,B);
        Plough.Quad(Zinc,NW,NE,SE,SW,{0,-1,0},Band==0?Steel:PloughOrange);
        Plough.Quad(Zinc,NW+Behind,NE+Behind,SE+Behind,SW+Behind,{0,1,0},PloughOrange*.82f);
        for(double Side:{-1.,1.}){
            Plough.Quad(Rust,Scoop(Side*1.11,A),Scoop(Side*1.11,B),{Side*1.11,-.975,-.214+.324*B},
                {Side*1.11,-.975,-.214+.324*A},{Side,0,0},PloughOrange);
            for(double Brace:{.39,.99}){
                const double XSlot=Side*Brace;
                Plough.Rod(Zinc,Scoop(XSlot,A)+Behind,Scoop(XSlot,B)+Behind,.039,.037,5,WorkRed);
            }
        }
    }
    Plough.Box(Rust,{0,-1.30,-.444},{2.26,.056,.091},Grease);
    Plough.Box(Zinc,{0,-1.298,.313},{2.25,.085,.068},PloughOrange);
    for(int Rivet=-6;Rivet<=6;Rivet++){
        const double Offset=Rivet*.17;
        Plough.Rod(Zinc,{Offset,-1.326,-.442},{Offset,-1.341,-.442},.014,.014,6,Steel);
        if(Rivet%2)Plough.Box(Paper,{Offset,-1.344,.313},{.147,.006,.052},Ivory);
    }
    for(double Side:{-1.,1.}){
        Plough.Rod(Zinc,{Side*.31,0,0},{Side*.42,-1.17,-.23},.064,.065,7,Trim);
        Plough.Rod(Rust,{Side*.31,0,0},{Side*.85,-1.13,-.11},.045,.042,6,Grease);
        Plough.Rod(Zinc,{Side*1.064,-1.28,.327},{Side*1.064,-1.28,.759},.017,.017,7,WorkRed);
        Plough.Rod(Zinc,{Side*1.064,-1.28,.679},{Side*1.064,-1.28,.752},.019,.019,7,Ivory);
        Plough.Rod(Zinc,{Side*.41,-1.151,-.204},{Side*.41,-1.21,.253},.034,.036,7,PloughOrange);
    }
    PartAt(TEXT("snow_blade"),Plough,{110.,0.,49.});

    // Mechanical dashboard. The needle pivots, lever, wheel and pedals
    // use the same driving inputs as the hands, footwear and powertrain.
    Chassis.Box(Rust,{0,-.013,1.678},{.48,.187,.369},Trim);
    Chassis.Box(Glass,{-.19,.088,1.706},{.053,.017,.024},Ivory);
    Chassis.Rod(Zinc,{-.19,.09,1.674},{-.19,.114,1.674},.019,.02,8,Steel);
    Chassis.Rod(Rust,{-.19,.109,1.674},{-.19,.152,1.674},.012,.013,8,Tyre);
    Chassis.Rod(Rust,{0,.063,1.728},{0,.13,1.77},.039,.028,8,Grease);
    FBatch HandWheel,Shift,BladeControl;
    auto WheelPoint=[](double Phi){return FVector(.193*FMath::Cos(Phi),0,.193*FMath::Sin(Phi));};
    for(int I=0;I<24;I++)
        HandWheel.Rod(Rust,WheelPoint(I*PI/12.),WheelPoint((I+1)*PI/12.),.018,.018,6,Tyre);
    constexpr double SpokeAngles[] = {0., PI, 1.5 * PI};
    for(double Phi : SpokeAngles)
        HandWheel.Rod(Zinc,{0,0,0},WheelPoint(Phi),.018,.011,6,Grease);
    HandWheel.Rod(Rust,{0,-.026,0},{0,.03,0},.045,.055,9,Trim);
    HandWheel.Rod(Zinc,{0,.031,0},{0,.034,0},.022,.023,8,Ivory);
    PartAt(TEXT("steering"),HandWheel,D.Hub);
    for(double Side:{-1.,1.}){
        FBatch TractorNeedle,Pedal;
        const FVector DialCentre(Side*.088,.088,1.785);
        Chassis.Rod(Zinc,DialCentre,DialCentre+FVector(0,.011,0),.074,.074,20,Steel);
        Chassis.Rod(Rust,DialCentre+FVector(0,.012,0),DialCentre+FVector(0,.017,0),.069,.069,20,Tyre);
        for(int Mark=0;Mark<=16;Mark++){
            const double Angle=-2.3+4.6*Mark/16.;
            Chassis.Box(Paper,DialCentre+FVector(.056*FMath::Sin(Angle),.019,.056*FMath::Cos(Angle)),
                {.003,.002,Mark%4?.005:.012},Mark>13?WorkRed:Ivory);
        }
        TractorNeedle.Rod(Glass,{0,0,0},{0,0,.052},.004,.0018,5,Ink(0xF87E29));
        PartAt(Side<0.?TEXT("rpm"):TEXT("kmh"),TractorNeedle,{-11.1,Side*8.8,178.5});
        Pedal.Box(Rust,{0,0,0},{.083,.136,.026},Tyre);
        for(int Stripe=-2;Stripe<=2;Stripe++)Pedal.Box(Rust,{0,Stripe*.024,.014},{.077,.009,.005},Trim);
        PartAt(Side<0.?TEXT("pedal_brake"):TEXT("pedal_gas"),Pedal,{-3.,Side*12.,104.});
    }
    Shift.Rod(Zinc,{0,0,0},{0,0,.51},.016,.016,8,Steel);
    Shift.Blob(Rust,{0,0,.516},{.041,.039,.064},Tyre,9,4,.02);
    PartAt(TEXT("lever"),Shift,{-33.,34.,99.});
    Chassis.Box(Zinc,{.482,.29,1.246},{.131,.316,.48},BlueEnamel);
    BladeControl.Rod(Rust,{0,0,0},{0,0,.248},.012,.012,7,Trim);
    BladeControl.Rod(Zinc,{0,0,.241},{0,0,.328},.031,.033,9,PloughOrange);
    PartAt(TEXT("hydraulic"),BladeControl,{-29.,48.,148.});
    PartAt(TEXT("body"),Chassis,FVector::ZeroVector);
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
