// Service yard. One local coordinate system for the cabin, suspension and load.
// X points to the right, Y goes aft, Z is height. FBatch converts to UE cm.
if(bFreight){
    const bool Bus=Site.Sub==TEXT("paz"),SixWheel=Site.Sub==TEXT("kamaz");
    const bool Bonneted=Site.Sub==TEXT("zil130"),LightTruck=Site.Sub==TEXT("gazelle");
    const double CabW=LightTruck?.971:Bonneted?1.013:W-.022;
    const double Back=Bus?L-.083:-D.CabRear*.01;
    const double CargoDeckZ=D.CargoHeight()*.01,Floor=D.FloorHeight()*.01;
    const double Sill=Belt-.036,GlassTop=H-(Bus?.25:.103),Rake=D.WindRake*.01;
    const double FrontHub=Bus?-1.90:SixWheel?-2.25:LightTruck?-1.77:-2.09;
    const double RearHub=Bus?1.70:SixWheel?2.45:LightTruck?1.13:1.71;
    const double TyreR=Bus?.469:SixWheel?.601:LightTruck?.342:.492;
    const double TyreW=Bus?.118:SixWheel?.172:LightTruck?.099:.124;
    const double RailZ=SixWheel?.936:Bonneted?.822:Bus?.618:.584;
    const auto Coat=Ink(Bus?0xE2D9B6:LightTruck?0xF5EFE1:SixWheel?0xBD532C:0x58959C);
    const auto BedTone=Ink(Bonneted?0x51736A:SixWheel?0x54583A:0x577391);
    const auto Edge=Ink(0xB9BDB6),Oiled=Ink(0x383B38),FrameHue=Ink(0x212429);
    const auto RedBand=Ink(0x934135),Bronze=Ink(0xE89F34),Varnish=Ink(0x907658);
    const auto Bench=Ink(Bus?0x845341:Bonneted?0x483C33:0x3D4447);
    FBatch Shell,Pane,Mechanical,SoftGoods,Bonnet,Gate;
    auto Glaze=[&](FVector A,FVector B,FVector C,FVector E,FVector N){
        Pane.Quad(Glass,A,B,C,E,N,Ink(0xA1B3B7));
        Pane.Quad(Glass,A,B,C,E,-N,Ink(0xAEB9BA));
        Shell.Rod(Rust,A,B,.026,.026,6,Trim);
        Shell.Rod(Rust,B,C,.026,.026,6,Trim);
        Shell.Rod(Rust,C,E,.026,.026,6,Trim);
        Shell.Rod(Rust,E,A,.026,.026,6,Trim);
    };
    // Pressed roof with rolled rain gutter, curved eaves, ribbed centre.
    for(int I=0;I<16;I++){
        auto Crown=[&](int J,double Y){
            const double T=(J-8.)/8.;
            return FVector(T*CabW,Y,H-.076*T*T*T*T);
        };
        Shell.Quad(Zinc,Crown(I,-Front+Rake),Crown(I+1,-Front+Rake),Crown(I+1,Back),Crown(I,Back),FVector::UpVector,Coat);
    }
    const double CabStart=-Front+Rake,CabDepth=Back-CabStart,CabCentre=.5*(Back+CabStart);
    Shell.Box(Canvas,{0,CabCentre,H-.077},{2.*CabW-.046,CabDepth,.073},Ink(0xB6AF9A));
    for(int I=-3;I<=3;I++)
        Shell.Box(Zinc,{I*.201,CabCentre,H-.002},{.029,CabDepth-.144,.012},Coat*1.03f);
    const double FrontGlassW=CabW-.083;
    for(double K:{-1.,1.}){
        Glaze({0,-Front,Belt},{K*FrontGlassW,-Front,Belt},{K*(FrontGlassW-.019),CabStart,GlassTop},
              {0,CabStart,GlassTop},{0,-1,.3});
        Shell.Rod(Zinc,{K*(CabW-.041),-Front,Belt-.03},{K*(CabW-.066),CabStart,GlassTop+.025},.062,.056,8,Coat);
        Shell.Rod(Zinc,{K*CabW,CabStart,H-.061},{K*CabW,Back,H-.061},.023,.023,7,Coat);
        Shell.Box(Zinc,{K*(CabW-.019),CabCentre,H-(Bus?.164:.09)},{.066,CabDepth,Bus?.196:.084},Coat);
        Shell.Box(Zinc,{K*(CabW-.041),-Front+.037,(Sill+Floor)*.5},{.089,.091,Sill-Floor},Coat);
        Shell.Box(Zinc,{K*(CabW-.071),Back,(H+Floor)*.5-.045},{.151,.13,H-Floor-.093},Coat);
        if(!LightTruck){
            Shell.Box(Glass,{K*.872,CabStart+.131,H+.041},{.153,.125,.061},Bronze);
            Shell.Box(Rust,{K*.872,CabStart+.131,H+.013},{.173,.145,.023},FrameHue);
        }
    }
    if(!LightTruck)Shell.Rod(Zinc,{0,-Front,Belt},{0,CabStart,GlassTop},.026,.028,8,Coat);
    Shell.Box(Zinc,{0,CabStart,GlassTop+.027},{2.*CabW-.11,.077,H-GlassTop-.022},Coat);
    Shell.Box(Zinc,{0,-Front+.067,(Floor+Belt)*.5},{2*CabW-.1,.108,Belt-Floor},Coat);
    Shell.Box(Rust,{0,(Back-Front)*.5,Floor-.037},{2*CabW-.09,Back+Front,.084},FrameHue);
    const double BackBelt=Bus?1.446:Sill+.079;
    Shell.Box(Zinc,{0,Back,(Floor+BackBelt)*.5},{2*CabW-.092,.089,BackBelt-Floor},Coat);
    Shell.Box(Zinc,{0,Back,H-(Bus?.224:.111)},{2*CabW-.13,.094,Bus?.32:.173},Coat);
    Glaze({-CabW+.14,Back,BackBelt},{CabW-.14,Back,BackBelt},{CabW-.14,Back,H-(Bus?.38:.19)},
        {-CabW+.14,Back,H-(Bus?.38:.19)},{0,1,0});
    // Transit rails, axles and prop shaft are visible through the chassis.
    for(double K:{-1.,1.}){
        Shell.Box(Rust,{K*.422,0,RailZ},{.126,2*L-.228,.172},FrameHue);
        Mechanical.Box(Zinc,{K*.492,0,RailZ},{.022,2*L-.344,.126},Oiled);
    }
    for(int Index=0;Index<(SixWheel?3:2);Index++){
        const double Y=Index==0?FrontHub:Index==1?RearHub:1.05;
        Shell.Rod(Rust,{-W+.164,Y,TyreR},{W-.164,Y,TyreR},.083,.083,8,Oiled);
        Shell.Blob(Rust,{0,Y,TyreR},{.171,.17,.138},Oiled,8,5,.008);
        for(double K:{-1.,1.}){
            const bool Duplex=Index>0&&!SixWheel;
            const double HubAt=K*(W-TyreW-.033);
            FBatch Wheel;
            for(int TyreIndex=0;TyreIndex<(Duplex?2:1);TyreIndex++){
                const double C=-K*TyreIndex*TyreW*2.05;
                Wheel.Rod(Rust,{C-TyreW,0,0},{C+TyreW,0,0},TyreR,TyreR,24,Tyre);
                Wheel.Rod(Rust,{C+K*TyreW,0,0},{C+K*(TyreW+.016),0,0},TyreR*.938,TyreR*.856,24,Trim);
            }
            const double Disc=K*(TyreW+.019);
            Wheel.Rod(Zinc,{Disc-.008*K,0,0},{Disc+.006*K,0,0},TyreR*.645,TyreR*.581,20,Steel);
            Wheel.Rod(Rust,{Disc+.007*K,0,0},{Disc+.01*K,0,0},TyreR*.499,TyreR*.499,20,Oiled);
            const int Studs=LightTruck?6:8;
            for(int Bolt=0;Bolt<Studs;Bolt++){
                const double A=Bolt*2.*PI/Studs;
                const FVector V(0.,FMath::Cos(A),FMath::Sin(A));
                const FVector Head=V*(TyreR*.233)+FVector(Disc+.067*K,0,0);
                Wheel.Rod(Zinc,Head,Head+FVector(.018*K,0,0),.021,.021,6,Edge);
                Wheel.Rod(Zinc,V*(TyreR*.25)+FVector(Disc+.028*K,0,0),V*(TyreR*.527)+FVector(Disc+.011*K,0,0),
                            TyreR*.118,TyreR*.066,5,SixWheel?BedTone:Steel);
            }
            Wheel.Rod(Zinc,{Disc,0,0},{Disc+.064*K,0,0},TyreR*.35,TyreR*.322,12,SixWheel?BedTone:Steel);
            Wheel.Rod(Rust,{Disc+.064*K,0,0},{Disc+.112*K,0,0},TyreR*.177,TyreR*.167,12,Oiled);
            if(SixWheel)for(int Grip=0;Grip<24;Grip++){
                const double T=Grip*PI/12.;
                const FVector Rad(0,FMath::Sin(T),FMath::Cos(T));
                const FVector Crest=Rad*(TyreR+.003);
                const FVector End(0.,(TyreR+.002)*FMath::Sin(T+.10),(TyreR+.002)*FMath::Cos(T+.10));
                for(double Side:{-1.,1.})Wheel.Rod(Rust,Crest,End+FVector(.145*Side,0.,0.),.024,.031,4,Trim);
            }
            const TCHAR* Key=Index==0?(K<0.?TEXT("wheel_fl"):TEXT("wheel_fr")):Index==1?
                (K<0.?TEXT("wheel_rl"):TEXT("wheel_rr")):(K<0.?TEXT("wheel_ml"):TEXT("wheel_mr"));
            PartAt(Key,Wheel,{-100.*Y,100.*HubAt,TyreR*100.});
            auto Arch=[&](int I,double Shift){
                const double T=(.12+.76*I/16.)*PI;
                return FVector(K*(W+Shift),Y-(TyreR+.083)*FMath::Cos(T),TyreR+(TyreR+.083)*FMath::Sin(T));
            };
            for(int I=0;I<16;I++){
                Shell.Quad(Rust,Arch(I,-.02),Arch(I+1,-.02),Arch(I+1,-TyreW*2.042),Arch(I,-TyreW*2.042),FVector::UpVector,Oiled);
                const FVector P0=Arch(I,-.018),P1=Arch(I+1,-.018);
                Shell.Quad(Zinc,P0,P1,P1-Lift(.053),P0-Lift(.053),{K,0,0},Bus?RedBand:Index?Oiled:Coat);
            }
            Shell.Box(Rust,{HubAt,Y+TyreR+.118,TyreR*.89},{TyreW*2.12,.024,TyreR*1.19},Tyre);

        }
    }
    Shell.Rod(Zinc,{0,FrontHub,TyreR+.069},{0,RearHub,TyreR},.062,.062,8,Oiled);
    const double DoorEnd=Bus?-2.092:Back-.11;
    for(double K:{-1.,1.}){
        const double DoorSpan=DoorEnd+Front;
        const double AngleSign=K>0.?1.:-1.;
        const double FloorBase=Bus?.794:Floor;
        FBatch Leaf,GlassPart;
        auto Panel=[&](double X,double Y,double Z){return FVector(K*X,Y,Z-FloorBase);};
        auto Lower=[&](double Offset){
            const double Delta=Offset-Front-FrontHub;
            return FMath::Max(FloorBase,TyreR+FMath::Sqrt(FMath::Max(0.,FMath::Square(TyreR+.087)-Delta*Delta)));
        };
        for(int I=0;I<18;I++){
            const double U=.007+(DoorSpan-.014)*I/18.,V=U+(DoorSpan-.014)/18.;
            Leaf.Quad(Zinc,Panel(.011,U,Lower(U)),Panel(.011,V,Lower(V)),Panel(.022,V,Sill),Panel(.022,U,Sill),
                {K,0,0},Coat);
            Leaf.Quad(Rust,Panel(-.041,U,Lower(U)),Panel(-.041,V,Lower(V)),Panel(-.041,V,Sill),Panel(-.041,U,Sill),
                {-K,0,0},Bench);
        }
        Leaf.Box(Rust,Panel(-.014,DoorSpan*.48,Sill),{.082,DoorSpan*.941,.056},Trim);
        Leaf.Box(Rust,Panel(.025,DoorSpan-.203,Sill-.158),{.033,.206,.066},FrameHue);
        Leaf.Box(Zinc,Panel(.041,DoorSpan-.203,Sill-.139),{.038,.171,.033},Edge);
        Leaf.Rod(Zinc,Panel(-.086,.126,Sill-.207),Panel(-.086,.477,Sill-.207),.024,.027,6,Edge);
        Leaf.Box(Canvas,Panel(-.055,.416,Sill-.173),{.036,.138,.078},Trim);
        if(Bus)Leaf.Box(Oxide,Panel(.024,DoorSpan*.5,Sill-.19),{.013,DoorSpan-.026,.173},RedBand);
        const FVector A=Panel(0,.026,Sill),B=Panel(0,DoorSpan-.032,Sill),
            C=Panel(-.021,DoorSpan-.032,GlassTop),E=Panel(-.021,Rake+.033,GlassTop);
        Leaf.Rod(Zinc,B,C,.043,.039,6,Coat);
        Leaf.Rod(Zinc,C,E,.043,.039,6,Coat);
        Leaf.Rod(Zinc,A,E,.042,.04,6,Coat);
        GlassPart.Quad(Glass,A,B,C,E,{K,0,0},Ink(0x98B5C0));
        GlassPart.Quad(Glass,A,B,C,E,{-K,0,0},Ink(0xB1BBBD));
        const FVector Origin(Front*100.,K*(CabW-.022)*100.,FloorBase*100.);
        PartAt(K<0.?TEXT("door_fl"):TEXT("door_fr"),Leaf,Origin);
        auto* Moving=PartAt(K<0.?TEXT("window_fl"):TEXT("window_fr"),GlassPart,Origin);
        if(auto* Mist=VapourMaterial())Moving->SetMaterial(Glass,Mist);else Moving->SetVisibility(false);
        const double SeatZ=D.Cushion()*.01-.072,SeatX=FMath::Abs(DY)*AngleSign;
        SoftGoods.Box(Canvas,{SeatX,-DX,SeatZ},{.52,.493,.144},Bench);
        SoftGoods.Box(Canvas,{SeatX,-DX+.237,SeatZ+.279},{.53,.125,.58},Bench);
        for(int I=-3;I<=3;I++){
            SoftGoods.Box(Canvas,{SeatX+I*.058,-DX,SeatZ+.072},{.01,.421,.009},Bench*1.18f);
            SoftGoods.Box(Canvas,{SeatX+I*.058,-DX+.172,SeatZ+.276},{.012,.013,.484},Bench*1.18f);
        }
        SoftGoods.Box(Rust,{SeatX,-DX,Floor+.103},{.412,.37,.163},FrameHue);
        if(!Bus){
            for(int I=0;I<(SixWheel?3:2);I++){
                const double High=Floor-(I+1)*(SixWheel?.303:.195);
                Mechanical.Box(Zinc,{K*(CabW-.059),DoorEnd-.215,High},{.217,.4,.046},Oiled);
                for(int R=-3;R<=3;R++)Mechanical.Box(Zinc,{K*(CabW-.059),DoorEnd-.215+R*.053,High+.024},{.176,.016,.009},Edge);
            }
        }
    }
    if(Bus){
        // A central aisle continues all the way to the broad rear bench.
        for(double K:{-1.,1.}){
            const double X=K*(CabW-.014);
            const double Width=(Back-DoorEnd)/6.;
            for(int I=0;I<6;I++){
                const double A=DoorEnd+Width*I,B=A+Width;
                Glaze({X,A,Sill},{X,B,Sill},{X,B,GlassTop},{X,A,GlassTop},{K,0.,0.});
                Shell.Box(Zinc,{X,A,(Sill+GlassTop)*.5},{.089,.082,GlassTop-Sill},Coat);
                Shell.Box(Rust,{X,A+Width*.5,GlassTop-.286},{.036,Width,.033},Trim);
                Shell.Box(Zinc,{X,A+Width*.454,GlassTop-.143},{.036,.034,.286},Edge);
                const double SeatY=A+.344;
                SoftGoods.Box(Canvas,{K*.772,SeatY,1.235},{.805,.443,.113},Bench);
                SoftGoods.Box(Canvas,{K*.772,SeatY+.208,1.511},{.802,.097,.545},Bench);
                for(double Rail:{.369,1.16}){
                    SoftGoods.Rod(Zinc,{Rail*K,SeatY,.85},{Rail*K,SeatY,1.21},.019,.02,6,Steel);
                    SoftGoods.Rod(Zinc,{Rail*K,SeatY+.207,1.29},{Rail*K,SeatY+.207,1.861},.018,.018,6,Steel);
                }
                SoftGoods.Rod(Zinc,{.369*K,SeatY+.207,1.861},{1.16*K,SeatY+.207,1.861},.021,.021,7,Bronze);
                if(I%2==0)SoftGoods.Rod(Zinc,{K*.379,A,.849},{K*.379,A,H-.07},.024,.024,6,Bronze);
            }
            Shell.Box(Zinc,{X,(Back+DoorEnd)*.5,Sill-.173},{.079,Back-DoorEnd,.368},Coat);
            Shell.Box(Oxide,{X+.041*K,(Back+DoorEnd)*.5,Sill-.192},{.011,Back-DoorEnd,.173},RedBand);
            Shell.Box(Oxide,{X+.041*K,(Back+DoorEnd)*.5,Sill-.064},{.012,Back-DoorEnd,.036},RedBand);
            for(double Y:{FrontHub,RearHub}){
                Shell.Box(Rust,{K*.937,Y,.968},{.528,1.092,.247},Oiled);
            }
            auto Span=[&](double A,double B){
                Shell.Box(Zinc,{X,(A+B)*.5,.792},{.069,B-A,.521},Coat);
                Shell.Box(Rust,{X+.037*K,(A+B)*.5,.588},{.012,B-A,.103},Trim);
                Shell.Box(Rust,{X+.039*K,(A+B)*.5,.942},{.017,B-A,.027},Trim);
            };
            Span(FrontHub+.533,RearHub-.533);Span(RearHub+.533,Back);
            Shell.Box(Zinc,{K*(CabW-.186),-L+.092,.856},{.36,.184,.917},Coat);
            Shell.Box(Glass,{K*.907,L-.022,.996},{.187,.02,.446},Ink(0x853535));
            SoftGoods.Rod(Zinc,{K*.379,DoorEnd,H-.365},{K*.379,Back-.18,H-.365},.026,.025,7,Bronze);
        }
        for(double Y:{-.85,1.57}){
            Shell.Box(Rust,{0.,Y,H+.031},{.884,.727,.052},Trim);
            Shell.Box(Zinc,{0.,Y,H+.074},{.838,.691,.057},Coat);
        }
        Shell.Box(Zinc,{0.,-L+.081,.829},{2*CabW-.01,.188,.84},Coat);
        Shell.Box(Oxide,{0.,-L-.021,1.18},{2*CabW-.026,.016,.196},RedBand);
        Shell.Box(Glass,{0.,CabStart-.043,H-.141},{1.138,.108,.188},Ink(0x2F3931));
        for(int I=0;I<7;I++){
            const double X=.076*I;
            SoftGoods.Box(Glass,{X-.32,CabStart-.104,H-.135},{.048,.013,I%3?.079:.122},Ink(0xEADEBA));
        }
        // Display a big route seven in the front destination board.
        SoftGoods.Box(Paper,{.351,CabStart-.103,H-.079},{.134,.014,.026},Edge);
        SoftGoods.Rod(Paper,{.407,CabStart-.105,H-.08},{.354,CabStart-.105,H-.207},.014,.014,5,Edge);
        Gate.Box(Zinc,{0.,-.016,-.277},{1.62,.092,.571},Coat);
        for(int I=0;I<8;I++)Gate.Box(Rust,{0.,.044,-.071-I*.054},{1.225,.027,.019},Trim);
        PartAt(TEXT("trunk"),Gate,{-L*100,0.,137.});
    }else{
        const double A=-Back-.11,B=LightTruck?2.57:L-.137;
        const double Start=-A,Half=LightTruck?.973:W-.039;
        const double CentreY=(Start+B)*.5,Depth=B-Start;
        const double Plank=SixWheel?.203:Bonneted?.144:.126;
        // Real flatbed with an unobstructed loading volume, retracting latch
        // rods, bolted side planks and a separately hinged tailgate.
        Shell.Box(Rust,{0,CentreY,CargoDeckZ-.098},{2*Half,Depth,.137},Oiled);
        for(int I=-5;I<=5;I++)
            Shell.Box(Board,{Half*I/5.5,CentreY,CargoDeckZ-.015},{Half/5.5-.008,Depth,.03},I%2?Varnish:Varnish*.88f);
        Shell.Box(Zinc,{0.,Start,CargoDeckZ+Plank*1.5},{2*Half,.06,3*Plank},BedTone);
        for(double K:{-1.,1.}){
            for(int I=0;I<3;I++){
                Shell.Box(LightTruck?Zinc:Board,{K*Half,CentreY,CargoDeckZ+(.5+I)*Plank},{.049,Depth,Plank-.006},BedTone);
                Shell.Box(Zinc,{K*(Half+.025),CentreY,CargoDeckZ+(.18+I)*Plank},{.017,Depth,.016},BedTone*1.22f);
            }
            for(int I=0;I<=3;I++){
                const double Y=Start+.036+(Depth-.072)*I/3.;
                Mechanical.Box(Zinc,{K*(Half+.026),Y,CargoDeckZ+Plank*1.38},{.037,.066,Plank*3.35},Oiled);
                for(int J=0;J<3;J++)Mechanical.Rod(Zinc,{K*(Half+.046),Y,CargoDeckZ+Plank*(.5+J)},
                    {K*(Half+.057),Y,CargoDeckZ+Plank*(.5+J)},.015,.014,6,Edge);
            }
            for(double Y:{Start+.29,B-.26}){
                Shell.Box(Zinc,{K*.47,Y,CargoDeckZ-.171},{.057,.128,.187},Oiled);
                if(SixWheel){
                    Shell.Rod(Zinc,{K*Half,Y,CargoDeckZ+.03},{K*Half,Y,CargoDeckZ+1.33},.029,.026,7,BedTone);
                    Shell.Rod(Zinc,{K*Half,Y,CargoDeckZ+1.33},{0,Y,CargoDeckZ+1.67},.026,.024,7,BedTone);
                }
            }
            // The number plate, stop lamp and amber lens sit on one
            // underride bar. Two gusseted hangers tie it to the chassis.
            const double Upright=CargoDeckZ-.609;
            Shell.Box(Rust,{K*.517,B-.128,.609+Upright*.5},{.074,.12,Upright},FrameHue);
            Shell.Box(Rust,{K*.517,(L+B-.128)*.5,.616},{.085,L-B+.155,.115},FrameHue);
            Shell.Rod(Rust,{K*.517,B-.42,CargoDeckZ-.083},{K*.517,B-.128,.629},.038,.052,6,Oiled);
            Shell.Box(Rust,{K*W*.811,L+.075,.635},{.232,.039,.14},Tyre);
            Shell.Box(Glass,{K*W*.805,L+.096,.609},{.175,.017,.068},RedBand);
            Shell.Box(Glass,{K*W*.827,L+.096,.669},{.167,.017,.049},Bronze);
            Gate.Rod(Zinc,{K*.41,0,.022},{K*.64,0,.022},.037,.037,8,Steel);
            Gate.Box(Zinc,{K*(Half-.053),.039,1.5*Plank},{.061,.022,2.83*Plank},Oiled);
        }
        for(int I=0;I<3;I++)Gate.Box(LightTruck?Zinc:Board,{0,0,(.5+I)*Plank},{2*Half,.059,Plank-.008},BedTone);
        PartAt(TEXT("trunk"),Gate,{-B*100,0.,CargoDeckZ*100.});
        Shell.Box(Rust,{-.703,.067,RailZ},{.417,1.113,.421},Oiled);
        for(double Offset:{-.38,.373})
            Mechanical.Box(Zinc,{-.703,.067+Offset,RailZ},{.439,.069,.439},Steel);
        if(SixWheel||Bonneted){
            Shell.Rod(Rust,{.837,Back+.14,RailZ-.079},{.837,Back+.14,H+.113},.062,.061,12,Oiled);
            Shell.Rod(Zinc,{.837,Back+.14,H+.113},{.837,Back+.29,H+.224},.061,.061,12,Steel);
        }
    }
    const double RadiatorTop=Bonneted?1.436:SixWheel?1.928:Bus?1.298:1.111;
    const double RadiatorBase=SixWheel?.777:Bus?.578:LightTruck?.581:.745;
    const double GrilleW=Bonneted?.539:LightTruck?.417:Bus?.611:.917;
    Shell.Box(Zinc,{0,-L+.155,(RadiatorBase+RadiatorTop)*.5},{CabW*1.946,.22,RadiatorTop-RadiatorBase},Coat);
    Shell.Box(Rust,{0,-L-.016,(RadiatorBase+RadiatorTop)*.5},{GrilleW*2,.031,RadiatorTop-RadiatorBase-.046},FrameHue);
    const int Slots=Bonneted?12:SixWheel?11:5;
    for(int Bar=0;Bar<=Slots;Bar++){
        const double T=Bar/double(Slots);
        if(Bonneted)Shell.Box(Zinc,{(T-.5)*GrilleW*1.921,-L-.046,1.077},{.045,.032,.577},Ink(0xD5D5BC));
        else Shell.Box(Zinc,{0,-L-.041,RadiatorBase+.035+T*(RadiatorTop-RadiatorBase-.07)},
            {GrilleW*1.94,.028,LightTruck?.032:.041},SixWheel?Trim:Steel);
    }
    if(SixWheel){
        for(int I=0;I<5;I++)Shell.Box(Zinc,{(I-2)*.116,-L-.084,1.637},{.063,.023,.092},Edge);
        Shell.Box(Rust,{0.,-L-.051,.881},{W*1.958,.157,.296},Trim);
        for(double K:{-1.,1.}){
            Shell.Box(Rust,{K*.79,-L-.115,.861},{.643,.055,.207},Oiled);
            for(int I=0;I<4;I++)
                Shell.Box(Rust,{K*(.574+.051*I),-L-.151,.879},{.029,.026,.154},Tyre);
            Shell.Box(Zinc,{K*.42,-L-.112,.775},{.077,.094,.222},Edge);
        }
    }
    for(double K:{-1.,1.}){
        const double DeckWidth=Bonneted?.568:CabW-.011;
        const FVector Shoulder(K*DeckWidth,-L+.037,RadiatorTop);
        const FVector RearEdge(K*DeckWidth,-Front,Sill);
        const FVector LowA(K*CabW,-L+.038,RadiatorBase),LowB(K*CabW,-Front,RadiatorBase);
        Shell.Quad(Zinc,Shoulder,RearEdge,LowB,LowA,{K,0,0},Coat);
        if(Bonneted){
            Shell.Box(Zinc,{K*.889,-L+.329,1.058},{.641,.627,.196},Coat);
            Shell.Box(Zinc,{K*.994,FrontHub-.21,1.129},{.464,.923,.091},Coat);
            Shell.Rod(Zinc,{K*.559,-L+.033,1.388},{K*.572,-Front,1.681},.043,.054,8,Coat);
            for(int J=0;J<8;J++)Mechanical.Box(Rust,{K*.614,-Front-.194-J*.062,1.389},{.034,.024,.153},Trim);
        }
        Bonnet.Quad(Zinc,{0.,-L+Front+.037,RadiatorTop-Sill},{0.,0.,.008},
            {K*DeckWidth,0.,0.},{K*DeckWidth,-L+Front+.037,RadiatorTop-Sill},{0,0,1},Coat);
    }
    PartAt(TEXT("hood"),Bonnet,{Front*100.,0.,Sill*100.});
    PartAt(TEXT("body"),Shell,FVector::ZeroVector);
    Emit(Mechanical,Rig.Root)->SetCullDistance(5800.f);
    Emit(SoftGoods,Rig.Root)->SetCullDistance(4200.f);
    if(auto* Mist=VapourMaterial())Emit(Pane,Rig.Root)->SetMaterial(Glass,Mist);
}
