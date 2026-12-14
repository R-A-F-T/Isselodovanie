// Original coachwork lofts. Author east/south/height in metres, with each
// aperture, hinge, window, axle and latch in the same frame as the cab.
if(bDealer){
    const bool Nine=Site.Sub==TEXT("vaz2109"),Fourteen=Site.Sub==TEXT("vaz2114");
    const bool Six=Site.Sub==TEXT("vaz2106"),Five=Site.Sub==TEXT("vaz2105");
    const bool Oka=Site.Sub==TEXT("oka"),Classic4x4=Site.Sub==TEXT("niva21213"),Canvas4x4=Site.Sub==TEXT("uaz469");
    const bool G24=Site.Sub==TEXT("gaz24"),E39=Site.Sub==TEXT("e39"),SClass=Site.Sub==TEXT("w140");
    const bool Audi=Site.Sub==TEXT("audi100"),Chaser=Site.Sub==TEXT("chaser"),WRX=Site.Sub==TEXT("impreza");
    const bool Bavarian=Site.Sub==TEXT("bmw")||E39,Sedan=Site.Sub==TEXT("volga"),Japan=Site.Sub==TEXT("mark2")||Chaser;
    const bool TwoDoor=Oka||Classic4x4,Hatch=Nine||Fourteen||TwoDoor||Canvas4x4;
    const bool BrightTrim=Six||G24||SClass||Sedan;
    const auto Paint=Ink(Six?0xB67A47:Five?0x739595:Oka?0xAB3D2B:Classic4x4?0x50684D:
        Canvas4x4?0x595F43:G24?0xCAD1B5:SClass?0x282E34:WRX?0x215795:Audi?0x74393F:E39?0x455664:
        Nine?0x987C49:Fourteen?0x306C78:Sedan?0x4C6559:Bavarian?0x272D40:Japan?0xEEE9DD:0x883F44);
    const auto Chrome=Ink(0xCAD1CA),Rubber=Ink(0x181B20),Upholstery=Ink(BrightTrim?0x746052:Japan?0x9A8B77:WRX?0x242C4D:0x404552);
    const double Radius=Six||Five?.287:Oka?.252:Classic4x4?.344:Canvas4x4?.384:G24?.337:Chaser||WRX?.316:
        E39?.328:SClass?.344:Audi?.314:Nine?.283:Fourteen?.286:Sedan?.327:Bavarian?.319:Japan?.321:.29;
    const double Track=Six||Five?1.21:Oka?1.09:Classic4x4?1.10:Canvas4x4?1.19:WRX?1.265:E39?1.415:
        SClass?1.57:Audi?1.345:Hatch?1.23:Sedan||G24?1.40:Bavarian?1.38:Japan?1.365:1.245;
    const double FrontHub=-Track-(Hatch?.008:.032),BackHub=FrontHub+2*Track;
    const double WheelArch=Radius+.056,Floor=D.Niva?D.FloorHeight()*.01:.268,Sill=Belt-.032;
    const double A=-Front,ATop=A+D.WindRake*.01;
    const double BPost=Oka?.43:Classic4x4?.402:SClass?.129:Canvas4x4?.152:.167;
    const double CPost=Oka?.95:Classic4x4?1.12:Canvas4x4?1.05:Six||Five?.997:SClass?1.26:Hatch?1.04:1.087;
    const double CTop=Six||Five?.897:Oka?1.204:Classic4x4?1.355:Canvas4x4?1.874:G24?.959:SClass?1.111:
        WRX?.833:Audi?.947:Nine?1.21:Fourteen?1.30:Sedan?1.026:Japan?.852:Bavarian?1.036:.949;
    const double Deck=Hatch?L-.112:L-(G24?.934:SClass?.87:Sedan?.885:Bavarian?.84:Japan?.754:.737);
    const double RW=W-(Canvas4x4?.036:Classic4x4?.066:Six||Five?.093:Nine?.088:Sedan?.099:Japan?.147:.118);
    const double Fold=Six||Five||Canvas4x4?.034:Oka?.059:Audi?.126:Nine?.042:Fourteen?.084:Sedan?.061:Bavarian?.057:Japan?.09:.115;
    const double Crown=Six||Five?.035:Canvas4x4?.067:Nine?.032:Fourteen?.049:Sedan?.056:Bavarian?.042:Japan?.055:.061;
    FBatch Skin,Glasswork,Hood,Boot,LiftGlass;
    Skin.Box(Rust,{0,0,Floor-.041},{2*W-.26,2*L-.105,.1},Rubber);
    Skin.Box(Rust,{0,0,Floor+.02},{2*W-.34,2*L-.23,.049},Trim);
    // Cambered panels have flat central lands and a tightly radiused shoulder.
    auto DeckPanel=[&](FBatch& Batch,double Start,double Stop,double BeginZ,double EndZ,double Width,double Camber){
        for(int I=0;I<12;I++){
            auto Pnl=[&](int K,double Y,double Z){
                const double U=(K-6)/6.;
                return FVector(U*Width,Y,Z+Camber*(1.-U*U*U*U));
            };
            Batch.Quad(Zinc,Pnl(I,Start,BeginZ),Pnl(I+1,Start,BeginZ),
                Pnl(I+1,Stop,EndZ),Pnl(I,Stop,EndZ),FVector::UpVector,Paint);
        }
    };
    if(!Canvas4x4){
        // Roll the roof down into the screen and rear glass. Maintain a
        // straight drip rail along each operable window at the side.
        const double Prominence=Six||Five?.012:Oka?.024:Chaser||WRX?.045:.032;
        for(int Row=0;Row<7;Row++)for(int I=0;I<14;I++){
            auto Top=[&](int J,int K){
                const double T=J/7.,U=(K-7)/7.;
                const double Fall=FMath::Square(2.*T-1.)*Prominence;
                return FVector(RW*U,ATop+(CTop-ATop)*T,H-Crown*U*U*U*U-Fall*(1.-U*U));
            };
            Skin.Quad(Zinc,Top(Row,I),Top(Row,I+1),Top(Row+1,I+1),Top(Row+1,I),FVector::UpVector,Paint);
        }
        if(SClass||Chaser||E39){
            const double Mid=.46*ATop+.54*CTop;
            for(double Side:{-1.,1.})
                Skin.Rod(Rust,{Side*.303,Mid-.245,H+.003},{Side*.303,Mid+.186,H+.003},.006,.006,5,Rubber);
            for(double At:{Mid-.245,Mid+.186})
                Skin.Rod(Rust,{-.301,At,H+.003},{.301,At,H+.003},.006,.006,5,Rubber);
            Skin.Quad(Glass,{-.301,Mid-.244,H+.006},{.301,Mid-.244,H+.006},
                {.301,Mid+.185,H+.006},{-.301,Mid+.185,H+.006},FVector::UpVector,Ink(0x34434B));
        }
        if(WRX||Audi||Chaser||Fourteen){
            Skin.Box(Rust,{0.,CTop-.138,H-.004},{.067,.119,.047},Rubber);
            Skin.Rod(Rust,{0.,CTop-.141,H+.008},{0.,CTop+.123,H+.176},.009,.004,6,Rubber);
        }
    }else for(int I=0;I<12;I++){
        auto Top=[&](int K,double Y){
            const double U=(K-6)/6.;
            return FVector(RW*U,Y,H-Crown*U*U);
        };
        Skin.Quad(Canvas,Top(I,ATop),Top(I+1,ATop),Top(I+1,CTop),Top(I,CTop),FVector::UpVector,Ink(0x66614B));
    }
    for(double TrimY:{ATop,CTop}){
        Skin.Box(Rust,{0.,TrimY,H-.048},{2.*RW,.049,.043},Rubber);
    }
    Skin.Box(Canvas,{0,(ATop+CTop)*.5,H-.055},{RW*2.,CTop-ATop,.02},Upholstery);
    DeckPanel(Hood,-L-A,0,-.076,0,W-.088,.028);
    Hood.Box(Zinc,{0,-L-A+.011,-.072},{2*W-.179,.024,.041},Paint);
    for(int Vent=-5;Vent<=5;Vent++)
        Hood.Box(Rust,{Vent*.053,-.046,.028},{.034,.046,.006},Rubber);
    Hood.Rod(Zinc,{0.,-L-A+.047,-.045},{0.,-L-A+.047,-.039},.031,.029,12,Sedan?Chrome:Ink(0x1B364E));
    for(double Sign:{-1.,1.}){
        Hood.Rod(Zinc,{Sign*W*.59,-L-A+.055,-.047},{Sign*W*.56,-.07,.024},.007,.009,5,Paint*1.1f);
        // Continuous swage and a radiused corner on the wing.
        Skin.Rod(Zinc,{Sign*(W+.003),-L+.07,Sill-.138},{Sign*(W+.003),A-.003,Sill-.086},.007,.006,5,Paint*1.14f);
        Skin.Rod(Zinc,{Sign*(W+.003),CPost,Sill-.086},{Sign*(W+.003),L-.098,Sill-.101},.007,.006,5,Sedan?Chrome:Paint*1.14f);
        Skin.Box(Glass,{Sign*(W+.006),A-.127,Sill-.106},{.018,.091,.045},Ink(0xBD6D28));
        Skin.Box(Rust,{Sign*(W-.127),BackHub+WheelArch+.067,Floor-.064},{.168,.021,.206},Rubber);
        Skin.Rod(Zinc,{Sign*RW,ATop,H-.045},{Sign*RW,CTop,H-.048},.022,.028,7,Sedan?Chrome:Paint);
        if(Six||Five||G24||Classic4x4){
            Skin.Rod(Zinc,{Sign*(RW+.015),ATop,H-.056},{Sign*(RW+.015),CTop,H-.057},.011,.011,5,Chrome);
            Skin.Rod(Zinc,{Sign*(W-.018),A+.009,Sill+.014},{Sign*(RW+.007),ATop,H-.046},.008,.009,5,Steel);
        }
        Skin.Rod(Zinc,{Sign*(W-.029),A,Sill},{Sign*RW,ATop,H-.045},.043,.039,8,Paint);
        // Increasingly deep arch reveal, with a folded return inside the wheel well.
        for(int Axle=0;Axle<2;Axle++){
            const double Centre=Axle?BackHub:FrontHub;
            FBatch Wheel;
            const double HubW=Sign*(W-.102);
            Wheel.Rod(Rust,{-.098,0,0},{.098,0,0},Radius,Radius,28,Tyre);
            Wheel.Rod(Rust,{Sign*.098,0,0},{Sign*.103,0,0},Radius*.902,Radius*.82,28,Rubber);
            Wheel.Rod(Zinc,{Sign*.104,0,0},{Sign*.112,0,0},Radius*.72,Radius*.68,22,Steel);
            Wheel.Rod(Rust,{Sign*.113,0,0},{Sign*.115,0,0},Radius*.576,Radius*.576,22,Trim);
            const int Spokes=BrightTrim?14:WRX?10:Bavarian?8:Japan?5:6;
            for(int I=0;I<Spokes;I++){
                const double Phi=2.*PI*I/Spokes;
                const FVector Spoke(Sign*.116,.138*FMath::Cos(Phi),.138*FMath::Sin(Phi));
                Wheel.Rod(Zinc,{Sign*.122,0,0},Spoke,.036,.018,5,WRX?Ink(0xB99A51):Chrome);
            }
            if(Six||Five||Classic4x4||Oka||G24||Canvas4x4){
                // Punched steel wheels and convex polished centre caps.
                const bool Dome=Six||G24;
                Wheel.Rod(Zinc,{Sign*.119,0,0},{Sign*.128,0,0},.61*Radius,.578*Radius,22,Dome?Chrome:Steel);
                const int Holes=Oka?6:G24?12:8;
                for(int Hole=0;Hole<Holes;Hole++){
                    const double T=2.*PI*Hole/Holes;
                    const FVector Pinhole(Sign*.128,.47*Radius*FMath::Cos(T),.47*Radius*FMath::Sin(T));
                    Wheel.Rod(Rust,Pinhole,Pinhole+FVector(Sign*.006,0.,0.),.021,.02,6,Trim);
                }
                if(Dome)Wheel.Blob(Zinc,{Sign*.135,0,0},{.031,.126,.126},Chrome,12,6,0.);
            }
            Wheel.Rod(Zinc,{Sign*.117,0,0},{Sign*.135,0,0},.081,.064,14,Steel);
            Wheel.Rod(Rust,{Sign*.135,0,0},{Sign*.138,0,0},.028,.028,12,Rubber);
            FString Id=Axle?TEXT("wheel_r"):TEXT("wheel_f");Id+=Sign<0.?TEXT("l"):TEXT("r");
            PartAt(Id,Wheel,{-Centre*100,HubW*100,Radius*100});
            const double Begin=Axle?CPost:-L,End=Axle?L:A;
            auto Eave=[&](double Y){
                if(Y<A)return Sill-.076*(A-Y)/(L+A);
                if(Y>Deck)return Sill-.032*(Y-Deck)/(L-Deck);
                return Sill;
            };
            auto Edge=[&](double Y,double Z){return FVector(Sign*(W-.03*Ease(L-.23,L,FMath::Abs(Y))),Y,Z);};
            auto Span=[&](FVector From,FVector To,bool Arch){
                FVector HighA=Edge(From.Y,Eave(From.Y)),HighB=Edge(To.Y,Eave(To.Y));
                const FVector LipA=HighA-FVector(0,0,Fold),LipB=HighB-FVector(0,0,Fold);
                HighA.X-=Sign*.024;HighB.X-=Sign*.024;
                Skin.Quad(Zinc,From,To,LipB,LipA,{Sign,0,0},Paint);
                Skin.Quad(Zinc,LipA,LipB,HighB,HighA,{Sign,0,.4},Paint*1.08f);
                Skin.Quad(Zinc,HighA,HighB,HighB+FVector(-.115*Sign,0,.006),HighA+FVector(-.115*Sign,0,.006),FVector::UpVector,Paint);
                if(Arch){
                    Skin.Rod(Zinc,From,To,.014,.014,5,Nine?Rubber:Paint);
                    Skin.Quad(Rust,From,To,To-FVector(Sign*.19,0,0),From-FVector(Sign*.19,0,0),{0,0,-1},Rubber);
                }
            };
            const double Low=FMath::Max(Begin,Centre-WheelArch),High=FMath::Min(End,Centre+WheelArch);
            if(Low>Begin)Span(Edge(Begin,Floor),Edge(Low,Floor),false);
            auto Rim=[&](int I){
                const double T=PI*I/18.;
                const double Y=FMath::Clamp(Centre-WheelArch*FMath::Cos(T),Low,High);
                return Edge(Y,Radius+FMath::Sqrt(FMath::Max(0.,WheelArch*WheelArch-FMath::Square(Y-Centre))));
            };
            for(int I=0;I<18;I++)Span(Rim(I),Rim(I+1),true);
            if(High<End)Span(Edge(High,Floor),Edge(End,Floor),false);
            // Split each operable door just before the tyre, with a short
            // quarter panel above the rear wheel. Windows tuck behind trim.
            const double Hinge=Axle?BPost:A,Seam=Axle?CPost:BPost;
            const double TopA=Axle?BPost:ATop,TopB=Axle?FMath::Min(CTop,CPost):BPost;
            FBatch Door,Window;
            const double Width=Seam-Hinge;
            const double Delta=Sign*(W-.018);
            auto Local=[&](double Y,double Z,double Out=.0){
                return FVector(Sign*Out,Y-Hinge,Z-Floor);
            };
            auto Lower=[&](double Y){
                double Z=Floor;
                for(double Mid:{FrontHub,BackHub}){
                    const double D2=FMath::Square(Y-Mid);
                    if(D2<FMath::Square(WheelArch))Z=FMath::Max(Z,Radius+FMath::Sqrt(WheelArch*WheelArch-D2));
                }
                return Z;
            };
            for(int I=0;I<16;I++){
                const double K0=Hinge+.004+(Width-.008)*I/16.,K1=K0+(Width-.008)/16.;
                const double Z0=Lower(K0),Z1=Lower(K1);
                const FVector T0=Local(K0,Sill-Fold,.017),T1=Local(K1,Sill-Fold,.017);
                const FVector Kink0=Local(K0,Z0+(Sill-Fold-Z0)*.32,.014),Kink1=Local(K1,Z1+(Sill-Fold-Z1)*.32,.014);
                Door.Quad(Zinc,Local(K0,Z0,-.012),Local(K1,Z1,-.012),Kink1,Kink0,{Sign,0,-.32},Paint*.82f);
                Door.Quad(Zinc,Kink0,Kink1,T1,T0,{Sign,0,0},Paint);
                Door.Quad(Zinc,T0,T1,Local(K1,Sill,-.006),Local(K0,Sill,-.006),{Sign,0,.32},Paint*1.08f);
                Door.Quad(Canvas,Local(K0,Lower(K0),-.034),Local(K1,Lower(K1),-.034),Local(K1,Sill,-.034),Local(K0,Sill,-.034),{-Sign,0,0},Upholstery);
            }
            Door.Box(Rust,Local((Hinge+Seam)*.5,Sill-.012,-.018),{.051,Width-.012,.022},Trim);
            Door.Box(Zinc,Local((Hinge+Seam)*.5,Sill-.086,.018),{.006,Width-.012,.011},Sedan?Chrome:Paint*1.13f);
            if(!Axle||!TwoDoor){
                Door.Box(Rust,Local(Seam-.142,Sill-.127,.018),{.011,.168,.044},Trim);
                const auto Handle=Local(Seam-.148,Sill-.105,.034);
                Door.Box(Zinc,Handle,{.035,.166,.029},BrightTrim?Chrome:Rubber);
            }
            Door.Box(Rust,Local(Hinge+.32,Sill-.189,-.062),{.069,.36,.056},Trim);
            Door.Box(Zinc,Local(Hinge+.29,Sill-.151,-.061),{.031,.066,.015},Steel);
            const double BandA=Axle?0.:.09,BandB=Width-(Axle?.186:0.);
            Door.Box(Rust,{Sign*.028,(BandA+BandB)*.5,.196},{.032,BandB-BandA,.042},Rubber);
            if(!Nine)Door.Box(Zinc,{Sign*.046,(BandA+BandB)*.5,.201},{.013,BandB-BandA,.012},Chrome);
            const FVector PaneA=Local(Hinge+.019,Sill),PaneB=Local(Seam-.019,Sill);
            const FVector PaneC=Local(TopB-.023,H-.054,RW-W+.018),PaneD=Local(TopA+.022,H-.054,RW-W+.018);
            Window.Quad(Glass,PaneA,PaneB,PaneC,PaneD,{Sign,0,0},Ink(0x95BECE));
            Window.Quad(Glass,PaneA,PaneB,PaneC,PaneD,{-Sign,0,0},Ink(0xB9D2D7));
            Door.Rod(Rust,PaneB,PaneC,.021,.022,6,Rubber);
            Door.Rod(Zinc,PaneD,PaneC,.018,.018,6,Paint);
            Door.Rod(Rust,PaneD,PaneA,.018,.018,6,Rubber);
            if(BrightTrim){
                // The bright window surround, lock and velour door card follow
                // the hinge. Only the glass descends when the window is opened.
                const FVector Lip(Sign*.019,0.,0.);
                Door.Rod(Zinc,PaneD+Lip,PaneC+Lip,.008,.008,6,Chrome);
                Door.Rod(Zinc,PaneB+Lip,PaneC+Lip,.008,.008,6,Chrome);
                Door.Rod(Zinc,PaneA+Lip,PaneD+Lip,.008,.008,6,Chrome);
                Door.Rod(Zinc,Local(Seam-.256,Sill-.117,.019),Local(Seam-.256,Sill-.117,.034),.013,.013,8,Chrome);
                Door.Box(Rust,Local(Seam-.256,Sill-.117,.035),{.004,.003,.012},Rubber);
                Door.Box(Canvas,Local(Hinge+Width*.5,Sill-.132,-.04),{.011,Width-.085,.17},Ink(0x65594D));
                for(int Stitch=1;Stitch<10;Stitch++)
                    Door.Box(Canvas,Local(Hinge+Width*Stitch*.10,Sill-.13,-.048),{.005,.005,.135},Ink(0x847361));
                Door.Box(Zinc,Local(Hinge+Width*.5,Sill-.044,-.047),{.007,Width-.085,.009},Chrome);
            }
            if(Axle&&TwoDoor){
                // The rear quarter on three-door bodies stays fixed when
                // opening the front door or lowering the side glass.
                auto* Fixed=Emit(Door,Rig.Root);
                Fixed->SetRelativeLocation({-Hinge*100.,Delta*100.,Floor*100.});
                if(auto* Mist=VapourMaterial()){
                    auto* Pane=Emit(Window,Fixed);
                    Pane->SetMaterial(Glass,Mist);
                }
                continue;
            }
            const FVector CentrePin(-Hinge*100.,Delta*100.,Floor*100.);
            const TCHAR* Code=Axle?(Sign<0?TEXT("rl"):TEXT("rr")):(Sign<0?TEXT("fl"):TEXT("fr"));
            PartAt(FString(TEXT("door_"))+Code,Door,CentrePin);
            auto* Pane=PartAt(FString(TEXT("window_"))+Code,Window,CentrePin);
            if(auto* Mist=VapourMaterial())Pane->SetMaterial(Glass,Mist);else Pane->SetVisibility(false);
        }
        Skin.Box(Rust,{Sign*(W-.024),0,Floor-.008},{.073,Track*2-2*WheelArch,.094},Trim);
        Skin.Rod(Rust,{Sign*(W-.028),BPost,Sill},{Sign*RW,BPost,H-.05},.041,.039,7,Rubber);
        const FVector C1(Sign*(W-.027),CPost,Sill),C2(Sign*(W-.022),Deck,Sill),
                      C3(Sign*RW,CTop,H-.046),C4(Sign*RW,FMath::Min(CTop,CPost),H-.046);
        Skin.Quad(Zinc,C1,C2,C3,C4,{Sign,0,0},Paint);
        Skin.Rod(Zinc,C1,C4,.024,.024,6,Paint);
        Skin.Rod(Rust,C1,C2,.014,.014,5,Trim);
        Skin.Rod(Zinc,C2,C3,.057,.044,8,Paint);
        if(Hatch){
            Skin.Quad(Glass,C1+FVector(Sign*.018,.015,.037),C2+FVector(Sign*.019,-.14,.037),
                C3+FVector(Sign*.02,.018,-.054),C4+FVector(Sign*.02,.015,-.054),{Sign,0,0},Ink(0x4A646E));
        }
        for(double Row:{-DX,Oka?.565:SClass?.82:.65}){
            const double Side=Sign*FMath::Abs(DY);
            const double LiftSeat=D.Cushion()*.01-.52;
            Skin.Box(Canvas,{Side,Row,.453+LiftSeat},{.478,.487,.13},Upholstery);
            Skin.Box(Canvas,{Side,Row+.233,.713+LiftSeat},{.47,.094,.556},Upholstery);
            for(double Edge:{-.18,.18}){
                Skin.Blob(Canvas,{Side+Edge,Row+.172,.712+LiftSeat},{.057,.068,.269},Upholstery*.86f,8,5,.005);
                Skin.Rod(Zinc,{Side+Edge*.5,Row+.23,.956+LiftSeat},{Side+Edge*.5,Row+.23,1.08+LiftSeat},.009,.009,6,Steel);
            }
            Skin.Blob(Canvas,{Side,Row+.233,1.121+LiftSeat},{.153,.076,.106},Upholstery,12,7,.01);
            for(int Stitch=-3;Stitch<=3;Stitch++)Skin.Box(Canvas,{Side+Stitch*.038,Row+.182,.739+LiftSeat},{.007,.006,.374},Upholstery*1.22f);
        }
        Skin.Box(Rust,{Sign*(W-.137),L-.042,.622},{.24,.104,.229},Rubber);
        Skin.Box(Glass,{Sign*(W-.137),L+.014,.632},{.224,.022,.187},Ink(0x8B211B));
        Skin.Box(Glass,{Sign*(W-.137),L+.028,.675},{.225,.009,.054},Ink(Nine?0xB4621F:0xC4BCA2));
        // An uninterrupted rear quarter returns towards the latch aperture.
        Skin.Box(Zinc,{Sign*(W-.138),L-.069,Sill-.087},{.265,.137,.116},Paint);
        Skin.Box(Glass,{Sign*(W+.006),L-.137,.633},{.018,.201,.172},Ink(0x7B221A));
        Skin.Box(Glass,{Sign*(W+.017),L-.134,.677},{.009,.187,.041},Ink(Nine?0xB4621F:0xCAC1AC));
        if(Sedan)Skin.Box(Zinc,{Sign*W,L-.145,.802},{.028,.255,.018},Chrome);
        if(Bavarian||Japan)Boot.Box(Glass,{Sign*W*.473,L-Deck+.003,-.226},{.311,.018,.111},Ink(Japan?0xA13935:0x78221D));
        if(Fourteen||Japan){
            Boot.Box(Zinc,{Sign*W*.6,L-Deck-.105,.088},{.035,.103,.134},Paint);
        }
    }
    if(Hatch){
        Boot.Rod(Rust,{.42,.019,.014},{-.126,.008,.096},.009,.01,6,Rubber);
        Boot.Rod(Rust,{.151,.011,.089},{-.417,.011,.112},.009,.01,5,Rubber);
    }
    if(Fourteen||Japan)Boot.Box(Zinc,{0,L-Deck-.105,.155},{W*1.88,.124,.035},Paint);
    Glasswork.Quad(Glass,{-W+.04,A,Sill},{W-.04,A,Sill},{RW,ATop,H-.046},{-RW,ATop,H-.046},{0,-1,1},Ink(0x9CB7C0));
    (Hatch?LiftGlass:Glasswork).Quad(Glass,{-W+.04,Deck,Sill},{W-.04,Deck,Sill},{RW,CTop,H-.046},{-RW,CTop,H-.046},{0,1,1},Ink(0x9CB7C0));
    Skin.Box(Zinc,{0,-L+.046,(Floor+Sill-.076)*.5},{W*1.92,.092,Sill-.076-Floor},Paint);
    Skin.Box(Zinc,{0,L-.056,.387},{W*1.96,.11,.258},Paint);
    Skin.Box(Rust,{0,L-.11,.588},{W*1.34,.04,.151},Trim);
    Skin.Box(Rust,{0,-L-.009,Sill-.205},{W*1.84,.041,.197},Rubber);
    #include "AlderBadges.inl"
    else if(Bavarian||Sedan){
        const int Slats=Bavarian?5:19;
        for(int I=-Slats;I<=Slats;I++){
            const double X=I*(Bavarian?.027:.019);
            Skin.Box(Zinc,{X,-L-.033,Sill-.203},{.008,.016,.166},Chrome);
        }
        if(Bavarian)for(double X:{-.152,.0,.152})Skin.Box(Zinc,{X,-L-.04,Sill-.20},{.017,.022,.191},Chrome);
        for(double K:{-1.,1.}){
            Skin.Box(Zinc,{0,-L-.047,Sill-.201+.089*K},{Bavarian?.318:.753,.026,.014},Chrome);
            if(Sedan)Skin.Box(Zinc,{K*.371,-L-.047,Sill-.201},{.019,.024,.193},Chrome);
        }
        if(Sedan){
            Skin.Box(Rust,{0,-L-.051,Sill-.198},{.081,.021,.097},Ink(0x742628));
            Skin.Box(Zinc,{0,-L-.063,Sill-.154},{.088,.009,.011},Chrome);
            Skin.Box(Zinc,{0,-L-.063,Sill-.181},{.01,.009,.055},Chrome);
        }
    }else{
        for(int I=0;I<4;I++)Skin.Box(Zinc,{0,-L-.034,Sill-.17-I*.029},{W*.92,.012,.011},Nine?Trim:Steel);
        Skin.Box(Zinc,{0,-L-.045,Sill-.211},{.084,.018,.054},Chrome);
        if(!Nine)for(double K:{-1.,1.}){
            const FVector Lip(K*.315,-L-.049,Sill-.309);
            Skin.Rod(Zinc,Lip,{K*(Japan?.403:.471),-L-.049,Sill-.116},.029,.016,7,Paint);
            Skin.Rod(Zinc,Lip,{0.,-L-.049,Sill-.309},.028,.028,7,Paint);
            Skin.Box(Glass,{K*.575,-L-.031,.285},{.154,.019,.055},Ink(Japan?0xF9D673:0xCFD8D6));
        }
    }
    Skin.Box(Rust,{0,-L-.023,.259},{W*1.19,.049,.107},Tyre);
    for(int I=0;I<8;I++)Skin.Box(Rust,{0,A-.122+I*.026,.718},{.736,.014,.05},Trim);
    Skin.Box(Rust,{0,A-.52,.533},{.732,.67,.433},Trim);
    Skin.Box(Zinc,{0,A-.52,.758},{.37,.48,.035},Steel);
    Skin.Rod(Zinc,{.48,L-.297,.229},{.48,L+.061,.21},.038,.036,10,Steel);
    DeckPanel(Boot,0,L-Deck,0,-.032,W-.107,.018);
    Boot.Box(Zinc,{0,L-Deck-.029,-.183},{W*1.40,.061,.302},Paint);
    Boot.Box(Rust,{0,L-Deck+.01,-.166},{.166,.021,.028},Trim);
    Boot.Box(Zinc,{0,L-Deck+.007,-.072},{W*1.32,.018,.018},Sedan||Japan?Chrome:Paint*1.09f);
    Boot.Rod(Zinc,{0,L-Deck+.008,-.116},{0,L-Deck+.028,-.116},.029,.026,10,Steel);
    Skin.Box(Rust,{0,Deck-.15,Sill-.057},{W*1.5,.35,.052},Trim);
    if(Sedan){
        // 3110 rear demister, tail trim and folded roof gutters.
        for(int Wire=1;Wire<10;Wire++){
            const double T=Wire*.10;
            const double Across=(W-.084)*(1.-T)+(RW-.031)*T;
            const double At=Deck*(1.-T)+CTop*T+.004;
            const double Up=Sill*(1.-T)+(H-.046)*T;
            Skin.Rod(Canvas,{-Across,At,Up},{Across,At,Up},.0015,.0015,4,Ink(0x805C38));
        }
        for(double K:{-1.,1.}){
            Skin.Rod(Zinc,{K*RW,ATop,H-.028},{K*RW,CTop,H-.029},.009,.009,6,Chrome);
            Skin.Rod(Zinc,{K*RW,CTop,H-.029},{K*(W-.018),Deck,Sill},.011,.012,6,Chrome);
            Skin.Rod(Zinc,{K*(W-.006),CPost+.02,.477},{K*(W-.022),L-.057,.477},.008,.008,5,Chrome);
            Skin.Box(Glass,{K*.577,-L-.039,.302},{.17,.029,.074},Ink(0xE2CC93));
            Hood.Box(Rust,{K*.329,-.133,.029},{.028,.028,.013},Trim);
            Boot.Box(Glass,{K*.514,L-Deck+.011,-.205},{.207,.018,.131},Ink(0x912A23));
            Boot.Box(Glass,{K*.514,L-Deck+.021,-.207},{.182,.009,.038},Ink(0xE1CCC0));
            for(int Groove=0;Groove<7;Groove++)
                Boot.Box(Glass,{K*(.439+Groove*.025),L-Deck+.03,-.205},{.003,.009,.125},Ink(0x782920));
        }
        Boot.Box(Zinc,{0.,L-Deck+.018,-.095},{1.335,.016,.018},Chrome);
        Boot.Box(Rust,{0.,L-Deck+.015,-.174},{.21,.026,.044},Rubber);
        Boot.Box(Zinc,{0.,L-Deck+.029,-.158},{.185,.009,.011},Chrome);
        // Embossed 3110 badge. The number plate itself stays on the bumper.
        for(int Digit=0;Digit<4;Digit++){
            const double X=.237+.037*Digit;
            const double Y=L-Deck+.023;
            Boot.Box(Zinc,{X+.011,Y,-.194},{.005,.009,.046},Chrome);
            if(Digit==0||Digit==3){
                for(double Height:{-.171,-.217})Boot.Box(Zinc,{X,Y,Height},{.027,.009,.006},Chrome);
                if(Digit==3)Boot.Box(Zinc,{X-.011,Y,-.194},{.005,.009,.046},Chrome);
                else Boot.Box(Zinc,{X,Y,-.194},{.027,.009,.005},Chrome);
            }
        }
        // Ribbed alloy valve cover, leads, battery terminals and radiator cap.
        for(int Rib=-3;Rib<=3;Rib++)
            Skin.Box(Zinc,{Rib*.043,A-.52,.781},{.013,.438,.013},Chrome);
        for(int Lead=0;Lead<4;Lead++){
            const double Y=A-.352-Lead*.105;
            Skin.Rod(Rust,{-.15,Y,.794},{-.273,Y-.026,.721},.013,.013,6,Rubber);
            Skin.Rod(Zinc,{.19,Y,.726},{.304,Y-.063,.687},.025,.027,6,Steel);
        }
        Skin.Box(Rust,{-.488,A-.437,.59},{.211,.305,.218},Trim);
        Skin.Box(Rust,{-.488,A-.437,.706},{.224,.311,.019},Rubber);
        Skin.Box(Oxide,{-.488,A-.34,.725},{.049,.057,.021},Ink(0xA53524));
        Skin.Box(Zinc,{-.488,A-.518,.725},{.049,.057,.021},Steel);
        Skin.Rod(Zinc,{0.,A-.965,.635},{0.,A-.965,.697},.041,.041,12,Chrome);
        Skin.Rod(Rust,{.138,A-.717,.699},{.194,A-.964,.674},.026,.028,8,Rubber);
    }
    PartAt(TEXT("body"),Skin,FVector::ZeroVector);
    PartAt(TEXT("hood"),Hood,{-A*100,0,Sill*100});
    if(Hatch){
        // Keep the rear glass, seal, wiper, wing and lower panel together.
        // Shift the local origin to the actual roof hinge, preserving all UVs.
        for(double K:{-1.,1.}){
            Boot.Rod(Zinc,{K*(W-.079),.006,.002},{K*(RW-.043),CTop-Deck,H-.046-Sill},.028,.024,7,Paint);
            Boot.Rod(Rust,{0.,.004,.003},{K*(W-.074),.004,.003},.017,.017,6,Rubber);
        }
        const FVector Hinge(-CTop*100,0.,(H-.046)*100.);
        const FVector Correction=FVector(-Deck*100,0.,Sill*100)-Hinge;
        for(auto& Section:Boot.Sections)for(auto& Vertex:Section.P)Vertex+=Correction;
        auto* Tailgate=PartAt(TEXT("trunk"),Boot,Hinge);
        if(auto* Mist=VapourMaterial()){
            auto* Pane=Emit(LiftGlass,Tailgate);
            Pane->SetRelativeLocation(-Hinge);
            Pane->SetMaterial(Glass,Mist);
        }
    }else PartAt(TEXT("trunk"),Boot,{-Deck*100,0,Sill*100});
    if(auto* Mist=VapourMaterial())Emit(Glasswork,Rig.Root)->SetMaterial(Glass,Mist);
}
