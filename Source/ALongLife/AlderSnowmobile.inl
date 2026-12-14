// Inside ImportVehicle. One tracked rear bogie, two steerable skis.
// Local geometry uses metres with the nose along -Y. Rig pivots use UE cm.
if(Site.Sub==TEXT("sled")){
    FBatch Tunnel,Controls,StopLamp;
    const auto Petrol=Ink(0x266F73),Cream=Ink(0xDDDEC7),Amber=Ink(0xD6782F);
    const auto Web=Ink(0x171C1D),BeltEdge=Ink(0x35383A),Hide=Ink(0x392D27);
    // Closed stamped engine cowling. The shoulder crease and contrasting
    // stripe follow every cross section all the way around the grille.
    struct FCowlSection{double Y,Width,Lower,Upper;};
    const FCowlSection ShellSections[]={
        {-1.217,.226,.397,.607},{-1.153,.333,.33,.746},{-.968,.387,.288,.844},
        {-.715,.416,.258,.922},{-.436,.399,.233,.94},{-.192,.284,.248,.775},{-.082,.21,.328,.662}
    };
    auto CowlPoint=[&](int Row,int Col,double Side){
        const auto& Slice=ShellSections[Row];
        constexpr double Breadth[]={0.,.70,.96,1.,1.,.87,0.};
        constexpr double Level[]={1.,.972,.811,.642,.527,0.,0.};
        return FVector(Side*Slice.Width*Breadth[Col],Slice.Y,Slice.Lower+Level[Col]*(Slice.Upper-Slice.Lower));
    };
    for(double Side:{-1.,1.}){
        for(int Row=0;Row<6;++Row){
            for(int Col=0;Col<6;++Col){
                const auto A=CowlPoint(Row,Col,Side),B=CowlPoint(Row+1,Col,Side);
                const auto C=CowlPoint(Row+1,Col+1,Side),E=CowlPoint(Row,Col+1,Side);
                const FVector Out(Side,0.,Col==5?-2.:Col<2?2.:0.);
                Tunnel.Quad(Col==5?Rust:Zinc,A,B,C,E,Out,Col==3?Cream:Col>=4?Petrol*.72f:Petrol);
            }
            Tunnel.Rod(Zinc,CowlPoint(Row,4,Side),CowlPoint(Row+1,4,Side),.011,.011,5,Amber);
        }
        for(int Row:{0,6})for(int Col=0;Col<6;++Col){
            const auto& Slice=ShellSections[Row];
            const FVector HubCentre(0.,Slice.Y,(Slice.Lower+Slice.Upper)*.5);
            Tunnel.Face(Zinc,CowlPoint(Row,Col,Side),CowlPoint(Row,Col+1,Side),HubCentre,
                FVector(0.,Row?1.:-1.,0.),Petrol);
        }
        for(int Slot=0;Slot<5;++Slot){
            const double X=Side*(.385+.006*Slot),Y=-.952+.046*Slot;
            Tunnel.Rod(Rust,{X,Y,.559},{X*.987,Y+.027,.68},.009,.008,5,Web);
        }
        // Curved ski runner, raised tip, carbide runner underneath and an
        // open grab loop. Each piece turns about the lower spindle.
        FBatch Runner;
        constexpr double SkiY[]={-.677,-.652,-.55,-.436,-.276,.098,.332,.442};
        constexpr double SkiZ[]={.178,.134,.071,.032,.016,.014,.025,.052};
        constexpr double SkiW[]={.045,.071,.084,.085,.084,.083,.073,.054};
        auto EdgePoint=[&](int I,double K){return FVector(K*SkiW[I],SkiY[I],SkiZ[I]);};
        for(int I=0;I<7;++I){
            const FVector Up(0.,0.,.019);
            const auto A=EdgePoint(I,-1.),B=EdgePoint(I,1.),C=EdgePoint(I+1,1.),E=EdgePoint(I+1,-1.);
            Runner.Quad(Rust,A+Up,B+Up,C+Up,E+Up,FVector::UpVector,BeltEdge);
            Runner.Quad(Rust,A,B,C,E,-FVector::UpVector,Web);
            Runner.Quad(Rust,A,E,E+Up,A+Up,{-1.,0.,0.},Web);
            Runner.Quad(Rust,B,C,C+Up,B+Up,{1.,0.,0.},Web);
            Runner.Rod(Zinc,EdgePoint(I,0.),EdgePoint(I+1,0.),.013,.013,6,Steel);
            Runner.Rod(Rust,A+Up,E+Up,.009,.009,5,Petrol);
            Runner.Rod(Rust,B+Up,C+Up,.009,.009,5,Petrol);
        }
        const FVector Loop[]={{0.,-.66,.18},{0.,-.57,.253},{0.,-.461,.24},{0.,-.316,.048}};
        for(int I=0;I<3;++I)Runner.Rod(Zinc,Loop[I],Loop[I+1],.017,.017,7,Amber);
        Runner.Rod(Rust,{0.,0.,.039},{0.,0.,.195},.039,.028,8,Trim);
        Runner.Rod(Zinc,{-.058,0.,.078},{.058,0.,.078},.022,.022,7,Steel);
        PartAt(Side<0.?TEXT("ski_l"):TEXT("ski_r"),Runner,{77.5,47.*Side,0.});
        const FVector Knuckle(.47*Side,-.775,.174),Upper(.297*Side,-.513,.535);
        for(double Span:{-.18,.20}){
            Tunnel.Rod(Zinc,Knuckle,{.225*Side,-.775+Span,.292},.018,.021,7,Steel);
            Tunnel.Rod(Rust,Knuckle,{.235*Side,-.775+Span,.217},.022,.019,7,Trim);
        }
        Tunnel.Rod(Zinc,Knuckle,Upper,.025,.022,7,Steel);
        auto Coil=[&](int I){
            const double Theta=I*PI/3.;
            return Knuckle+(Upper-Knuckle)*(.1+I*.021)+FVector(.035*FMath::Cos(Theta),.035*FMath::Sin(Theta),0.);
        };
        for(int I=0;I<32;++I)Tunnel.Rod(Rust,Coil(I),Coil(I+1),.006,.006,4,Amber);
        // Tunnel stiffeners, perforated side steps and a tubular rear rack.
        Tunnel.Box(Zinc,{.257*Side,.546,.423},{.025,1.58,.185},Petrol);
        Tunnel.Box(Zinc,{.336*Side,.306,.283},{.213,1.032,.045},Trim);
        for(int I=0;I<10;++I)Tunnel.Box(Zinc,{.347*Side,-.137+.096*I,.31},{.178,.027,.014},Steel);
        for(int I=0;I<11;++I){
            const FVector Rivet(.27*Side,-.157+.14*I,.469);
            Tunnel.Rod(Zinc,Rivet,Rivet+FVector(.008*Side,0.,0.),.01,.008,6,Steel);
        }
        for(double Offset:{.806,1.286})
            Tunnel.Rod(Zinc,{Side*.222,Offset,.51},{Side*.269,Offset,.696},.015,.015,8,Steel);
        Tunnel.Rod(Zinc,{Side*.269,.806,.696},{Side*.269,1.286,.696},.015,.015,8,Steel);
        Tunnel.Rod(Zinc,{Side*.205,1.328,.488},{0.,1.405,.352},.018,.018,6,Steel);
        Controls.Rod(Zinc,{0.,0.,0.},{Side*.326,-.045,.039},.016,.016,8,Steel);
        Controls.Rod(Rust,{Side*.259,-.034,.036},{Side*.413,.045,.039},.028,.027,10,Web);
        Controls.Rod(Zinc,{Side*.26,-.048,.052},{Side*.385,-.082,.04},.008,.006,6,Steel);
        Controls.Box(Rust,{Side*.242,-.039,.038},{.048,.07,.07},Trim);
        Controls.Box(Canvas,{Side*.242,-.025,.081},{.027,.023,.016},Side<0.?Amber:Ink(0xA72D20));
    }
    Tunnel.Box(Zinc,{0.,.53,.506},{.55,1.631,.044},Petrol);
    Tunnel.Box(Rust,{0.,.984,.536},{.475,.56,.028},Web);
    for(int I=0;I<5;++I)Tunnel.Rod(Zinc,{-.231,.806+.108*I,.56},{.231,.806+.108*I,.56},.012,.012,6,Steel);
    Tunnel.Rod(Zinc,{-.269,1.286,.696},{.269,1.286,.696},.015,.015,8,Steel);
    Tunnel.Box(Rust,{0.,1.346,.386},{.449,.029,.226},Web);
    Tunnel.Box(Glass,{0.,1.37,.496},{.231,.028,.064},Ink(0x9F2622));
    StopLamp.Box(Glass,{0.,1.39,.496},{.213,.013,.056},Ink(0xFF4226));
    PartAt(TEXT("brake_lamps"),StopLamp,FVector::ZeroVector);
    // Rubber belt, overlapping grousers and roller train. The visible hubs
    // rotate with the drive wheel. The lower run sits on the snow plane.
    Tunnel.Box(Rust,{0.,.563,.065},{.442,1.353,.046},Web);
    Tunnel.Box(Rust,{0.,.563,.329},{.442,1.353,.046},Web);
    for(int I=0;I<19;++I)for(double Side:{-1.,1.}){
        const double Y=-.074+.071*I;
        Tunnel.Box(Rust,{Side*.109,Y,.031},{.209,.033,.049},BeltEdge,Side*.151);
        Tunnel.Box(Rust,{Side*.109,Y,.367},{.209,.033,.044},BeltEdge,-Side*.151);
    }
    for(double Side:{-1.,1.}){
        const double Y=Side<0.?-.11:1.236;
        for(int I=0;I<11;++I){
            auto Tread=[&](int J,double X){
                const double Phi=J*PI/11.;
                return FVector(X,Y+Side*.133*FMath::Sin(Phi),.197+.133*FMath::Cos(Phi));
            };
            Tunnel.Quad(Rust,Tread(I,-.221),Tread(I,.221),Tread(I+1,.221),Tread(I+1,-.221),
                {0.,Side,0.},Web);
            Tunnel.Rod(Rust,Tread(I,-.216),Tread(I,.216),.024,.024,5,BeltEdge);
        }
    }
    for(int I=0;I<5;++I){
        FBatch Roller;
        Roller.Rod(Rust,{-.195,0.,0.},{.195,0.,0.},.124,.124,14,Tyre);
        for(double Side:{-1.,1.}){
            Roller.Rod(Zinc,{Side*.195,0.,0.},{Side*.206,0.,0.},.086,.081,12,Steel);
            Roller.Rod(Rust,{Side*.206,0.,0.},{Side*.226,0.,0.},.037,.034,10,Trim);
            for(int J=0;J<5;++J){
                const FVector Bore(Side*.206,.056*FMath::Cos(J*.4*PI),.056*FMath::Sin(J*.4*PI));
                Roller.Rod(Rust,Bore,Bore+FVector(.003*Side,0.,0.),.013,.013,6,Web);
            }
        }
        const FString Id=I==4?FString(TEXT("wheel_rb")):FString::Printf(TEXT("wheel_rbogie%d"),I);
        PartAt(Id,Roller,{11.-I*33.65,0.,19.7});
    }
    Tunnel.Blob(Canvas,{0.,.162,.681},{.226,.619,.158},Hide,16,8,.009);
    for(int I=0;I<7;++I){
        const double Y=-.09+.09*I;
        const double Height=.681+.158*FMath::Sqrt(1.-FMath::Square((Y-.162)/.619));
        Tunnel.Rod(Canvas,{-.147,Y,Height-.044},{0.,Y,Height+.003},.006,.006,5,Trim);
        Tunnel.Rod(Canvas,{.147,Y,Height-.044},{0.,Y,Height+.003},.006,.006,5,Trim);
    }
    // A cut-down wraparound screen leaves the sightline to the trail clear.
    for(int I=-4;I<4;++I){
        auto Shield=[](int J,double Ht){
            const double K=J*.25;
            return FVector(.303*K,-.733+.129*K*K+Ht*.181,.885+Ht*(.391-.095*K*K));
        };
        Tunnel.Quad(Glass,Shield(I,0.),Shield(I+1,0.),Shield(I+1,1.),Shield(I,1.),{0.,-1.,.3},Ink(0x88A8A9));
        Tunnel.Rod(Rust,Shield(I,1.),Shield(I+1,1.),.009,.009,6,Web);
    }
    Tunnel.Rod(Zinc,{0.,-.276,.727},{0.,-.42,1.08},.036,.022,9,Steel);
    Controls.Rod(Rust,{0.,-.059,.055},{0.,.053,.055},.086,.081,14,Trim);
    Controls.Rod(Canvas,{0.,.053,.055},{0.,.059,.055},.073,.073,14,Ink(0xDED5AD));
    Controls.Rod(Rust,{0.,.062,.055},{-.045,.062,.083},.005,.003,5,Ink(0xAD3620));
    Tunnel.Rod(Rust,{0.,-1.16,.644},{0.,-1.236,.644},.14,.136,16,Web);
    Tunnel.Rod(Zinc,{0.,-1.236,.644},{0.,-1.25,.644},.121,.122,16,Steel);
    Tunnel.Rod(Glass,{0.,-1.25,.644},{0.,-1.272,.644},.112,.106,16,Ink(0xF9D694));
    for(int J=-3;J<=3;++J)Tunnel.Box(Rust,{J*.039,-1.224,.461},{.011,.019,.091},Web);
    PartAt(TEXT("body"),Tunnel,FVector::ZeroVector);
    PartAt(TEXT("handlebar"),Controls,D.Hub);
    auto* TrailLight=Make<USpotLightComponent>(Rig.Root);
    TrailLight->SetRelativeLocation({129.,0.,64.4});TrailLight->SetRelativeRotation(FRotator(-4.,0.,0.));
    TrailLight->SetIntensityUnits(ELightUnits::Candelas);TrailLight->SetIntensity(3400.f);
    TrailLight->SetInnerConeAngle(12);TrailLight->SetOuterConeAngle(31);TrailLight->SetAttenuationRadius(5300.f);
    TrailLight->SetCastShadows(false);TrailLight->SetVisibility(false);Rig.Lamps.Add(TrailLight);
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
