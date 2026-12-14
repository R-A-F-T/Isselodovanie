// Small active mechanisms share one neighbourhood clock. The lifts move
// from the host's floor coordinate, including on a late LAN join.
struct FNewPosad {
    struct FCarriage {
        UProceduralMeshComponent* Cab=nullptr;
        UProceduralMeshComponent* Leaves[2]={};
        UProceduralMeshComponent* Landing[9]={};
        UPointLightComponent* Bulb=nullptr;
        FVector Origin=FVector::ZeroVector;
        double LastLevel=-20.,LastGap=-1.;
    } Lifts[2];
    UProceduralMeshComponent* Vapour[2][6]={};
    UProceduralMeshComponent* Special=nullptr;
    UProceduralMeshComponent* Terminals[4]={};
    UProceduralMeshComponent* Film[4]={};
    UProceduralMeshComponent* WinterSpires=nullptr;
    UProceduralMeshComponent* Festoon[2]={};
    UProceduralMeshComponent* KilnGlow=nullptr;
    UProceduralMeshComponent* Rockers[2]={};
    UProceduralMeshComponent* YardBall=nullptr;
    double SwingAngle[2]={},NextSteam=0.;
    FVector LastBall=FVector::ZeroVector;
    UPointLightComponent* Passage=nullptr;
    UPointLightComponent* Hall=nullptr;
    UPointLightComponent* Landing=nullptr;
    FVector LastLanding=FVector::ZeroVector;
    UPointLightComponent* TerminalsLight=nullptr;
    UPointLightComponent* PoolLight[2]={};
    UProceduralMeshComponent* Televisions[3]={};
    UPointLightComponent* Forge=nullptr;
    UPointLightComponent* Shop=nullptr;
    UPointLightComponent* Video=nullptr;
} NewPosad;

void TowerLift(FVector P,int BlockIndex){
    auto& Rig=NewPosad.Lifts[BlockIndex];
    Rig.Origin=P;
    FBatch Shell,TrimBatch;
    const auto Wall=Ink(0xE2DDC7),Paint=Ink(BlockIndex?0x4A7D77:0x59748B);
    const auto FloorTile=Ink(0x95978C),Silver=Ink(0x9DA19D),Brown=Ink(0x765040),Dark=Ink(0x262F34);
    constexpr double Pitch=2.905;
    // The shaft is open right up to the ninth floor. Number stencils,
    // fuse boxes and worn paint alternate between floors.
    for(int FloorIndex=0;FloorIndex<9;++FloorIndex){
        const auto Q=P+Lift(FloorIndex*Pitch);
        auto Part=[&](int M,double X,double Y,double Z,double W,double D,double H,FLinearColor Tone){
            Shell.Box(M,Q+FVector(X,Y,Z),{W,D,H},Tone);
        };
        if(FloorIndex){
            Part(Concrete,0,2.973,-.012,3.04,4.031,.15,FloorTile);
            Part(Concrete,0,4.925,.51,3.04,.161,.913,Paint);
            Part(Concrete,0,4.925,2.69,3.04,.161,.428,Wall);
            for(double K:{-1.,1.}){
                Part(Concrete,K*1.272,4.922,1.711,.528,.168,1.573,Wall);
                Part(Oxide,K*1.472,2.929,.759,.104,3.829,1.476,Paint);
                Part(Oxide,K*1.398,2.886,1.11,.075,1.02,2.107,K>0.?Brown:Dark);
                Part(Oxide,K*1.374,2.886,1.133,.054,.825,1.886,Brown);
                Part(Zinc,K*1.288,2.574,1.119,.10,.176,.057,Silver);
                const auto Plate=Q+FVector(K*1.327,2.88,1.624);
                TrimBatch.Box(Oxide,Plate,{.025,.34,.163},Dark);
                StreetType(TrimBatch,FString::FromInt(1+FloorIndex*2+(K>0.?1:0)),Plate+FVector(-K*.019,0,0),.267,.106,K,0xF5DFAB,Paper,true);
            }
            Part(Zinc,0,4.829,.925,2.102,.242,.077,Silver);
            for(int I=-1;I<=1;I++)Part(Zinc,.973*I,4.916,1.715,.063,.17,1.556,Wall);
            Part(Zinc,0,4.928,2.199,2.128,.168,.069,Wall);
        }
        for(double K:{-1.,1.}){
            Part(Concrete,K*1.08,.965,1.411,.88,.137,2.842,Paint);
            Part(Zinc,K*.659,1.037,1.158,.085,.075,2.261,Silver);
            Part(Concrete,K*1.305,-.535,1.432,.421,2.89,2.913,Dark);
        }
        Part(Concrete,0,.965,2.562,1.4,.137,.666,Wall);
        Part(Oxide,0,1.045,2.456,.687,.042,.261,Dark);
        StreetType(TrimBatch,FString::FromInt(FloorIndex+1),Q+FVector(0,1.072,2.456),.233,.183,1.,0xEFC363);
        Part(Zinc,.901,1.054,1.083,.136,.072,.258,Silver);
        TrimBatch.Rod(Oxide,Q+FVector(.901,1.089,1.083),Q+FVector(.901,1.112,1.083),.037,.031,7,Dark);
        Part(Zinc,0,2.839,2.733,.879,.278,.102,Silver);
        Part(Paper,0,2.839,2.671,.811,.211,.047,Wall);
        const auto S=Q+FVector(-.98,1.057,1.47);
        TrimBatch.Box(Canvas,S,{.409,.049,.573},Ink(0xCBBD93));
        for(int J=0;J<6;J++)TrimBatch.Box(Paper,S+FVector(0,.031,.189-.054*J),{J==0?.318:.254,.023,J==0?.038:.014},J?Dark:Brown);
        FBatch Shutters;
        for(double K:{-1.,1.}){
            Shutters.Box(Oxide,Q+FVector(K*.316,.914,1.134),{.621,.063,2.228},Ink(0x746F66));
            Shutters.Box(Zinc,Q+FVector(K*.021,.951,1.134),{.017,.026,2.228},Dark);
        }
        Rig.Landing[FloorIndex]=Emit(Shutters);Rig.Landing[FloorIndex]->SetCullDistance(5900.f);
        if(!FloorIndex)Rig.Landing[FloorIndex]->SetVisibility(false);
    }
    Emit(Shell)->SetCullDistance(19600.f);
    auto* TrimMesh=Emit(TrimBatch);TrimMesh->SetCullDistance(5400.f);TrimMesh->SetCastShadow(false);
    FBatch Cab;
    Cab.Box(Concrete,{0,-.361,.011},{2.002,2.225,.112},FloorTile);
    Cab.Box(Zinc,{0,-.361,2.317},{2.002,2.225,.121},Silver);
    Cab.Box(Paper,{0,-.361,2.238},{.745,.483,.064},Ink(0xFFECB4));
    Cab.Box(Board,{0,-1.449,1.196},{2.002,.083,2.236},Brown);
    Cab.Box(Zinc,{0,-1.394,1.521},{1.466,.033,1.06},Silver);
    Cab.Box(Glass,{0,-1.371,1.521},{1.396,.022,.988},Ink(0x5D717A));
    Cab.Rod(Zinc,{-.891,-1.321,.977},{.891,-1.321,.977},.029,.029,7,Silver);
    for(double K:{-1.,1.}){
        Cab.Box(Board,{K*.985,-.361,1.196},{.084,2.194,2.236},Brown);
        Cab.Box(Oxide,{K*.844,.715,1.196},{.432,.083,2.236},Silver);
        for(int I=0;I<7;I++)Cab.Box(Oxide,{K*.938,-1.24+.286*I,1.131},{.012,.013,2.102},Dark);
        FBatch Leaf;
        Leaf.Box(Oxide,{0,0,1.145},{.632,.071,2.179},Ink(0x938B7E));
        Leaf.Box(Zinc,{-K*.307,.033,1.145},{.018,.032,2.179},Silver);
        Rig.Leaves[K>0.?1:0]=Emit(Leaf);
    }
    Cab.Box(Zinc,{.923,.063,1.326},{.059,.282,.921},Silver);
    for(int I=0;I<9;I++){
        const double Y=.018+.091*(I%2),Z=1.146+.088*(I/2);
        Cab.Rod(Oxide,{.894,Y,Z},{.865,Y,Z},.031,.029,7,Dark);
        Cab.Rod(Paper,{.866,Y,Z},{.858,Y,Z},.017,.016,7,Wall);
    }
    Rig.Cab=Emit(Cab);Rig.Cab->SetCullDistance(5400.f);
    Rig.Bulb=TownInteriorLight(P+FVector(0,-.38,2.08),18.f,287.f);
    MoveCarriage(Rig,0.,1.);
}

void MoveCarriage(FNewPosad::FCarriage& Rig,double FloorLevel,double Width){
    if(!Rig.Cab||(FMath::Abs(FloorLevel-Rig.LastLevel)<.00001&&FMath::Abs(Width-Rig.LastGap)<.0001))return;
    const auto P=Rig.Origin+Lift(FloorLevel*2.905);
    Rig.Cab->SetRelativeLocation(Unreal(P)*100.);
    Rig.Bulb->SetRelativeLocation(Unreal(P+FVector(0,-.38,2.08))*100.);
    for(int J=0;J<2;++J){
        auto* Leaf=Rig.Leaves[J];Leaf->SetCullDistance(5400.f);
        Leaf->SetRelativeLocation(Unreal(P+FVector((J?.318:-.318)*(1.+2.*Width),.808,0))*100.);
    }
    for(int I=0;I<9;++I){
        auto* Door=Rig.Landing[I];
        const bool Closed=FMath::Abs(FloorLevel-I)>.01;
        if(Door->IsVisible()!=Closed)Door->SetVisibility(Closed);
    }
    Rig.LastLevel=FloorLevel;Rig.LastGap=Width;
}

// Black cut-paper outlines sit behind curtains. Their batch is visible
// within the same range as window sills and aerials.
void Neighbour(FBatch& B,FVector Q,double Face,int Spec){
    const auto S=Q+FVector(Spec%7<3?.436:-.295,Face*.066,-.15);
    const auto Coat=Ink(Spec%3?0x3B3538:0x4B443F);
    const FVector U(.095,0,0),V=Lift(.145),Out(0,Face,0);
    B.Quad(Canvas,S-U,S+U,S+U*.72+V,S-U*.72+V,Out,Coat);
    B.Quad(Canvas,S-U*.72+V,S+U*.72+V,S+U*.37+V*1.17,S-U*.37+V*1.17,Out,Coat);
    B.Quad(Canvas,S-U*.64,S+U*.64,S+U*2.07-V*.61,S-U*2.07-V*.61,Out,Coat);
    B.Quad(Canvas,S-U*2.07-V*.61,S+U*2.07-V*.61,S+U*2.59-V*3.93,S-U*2.59-V*3.93,Out,Coat);
}
void MarketFridge(FBatch& Stock,FVector P){
    const auto Green=Ink(0x397268),Trim=Ink(0xD4DDD1),Sheen=Ink(0x88AEB1);
    // Cold display cases on the eastern wall. Keep shelf packs visible
    // through the open strip between the twin sliding doors.
    for(double K:{-1.,1.}){
        const auto Q=P+FVector(5.545,K*1.025,0.);
        Stock.Box(Oxide,Q+Lift(1.957),{.969,2.043,.463},Green);
        Stock.Box(Paper,Q+FVector(-.48,0,1.747),{.069,1.926,.062},Trim);
        Stock.Box(Zinc,Q+FVector(-.483,K*.956,.876),{.091,.081,1.712},Trim);
        Stock.Box(Glass,Q+FVector(-.545,K*.542,.902),{.029,.861,1.594},Sheen);
        Stock.Box(Zinc,Q+FVector(-.572,K*.112,.962),{.055,.052,.517},Green);
        Stock.Box(Glass,Q+FVector(-.495,0,1.975),{.039,.594,.229},Ink(0x223631));
        StreetType(Stock,TEXT("04"),Q+FVector(-.525,0,1.977),.389,.168,1.,0xA3E5BB,Paper,true);
        for(int I=0;I<13;I++)Stock.Box(Concrete,Q+FVector(-.494,.09*I-.54,2.14),{.04,.031,.059},Trim);
    }
}

void OrbitFacade(){
    FBatch Shell,Casing,Neon,Furnishings;
    const auto P=Foot(453.,-100.);
    constexpr uint32 Brick=0x9E6953,Stucco=0xD5C9B6,Black=0x23292F,Frame=0x537177;
    auto Block=[&](int Mat,double X,double Z,double H,double W,double D,double A,uint32 Tone){
        Shell.Box(Mat,P+FVector(X,Z,H),{W,D,A},Ink(Tone));
    };
    Block(Concrete,0,0,-.076,34,14,.205,0x948E80);
    Block(Concrete,0,-7.,2.211,34.2,.244,4.542,Brick);
    Block(Zinc,0,0,4.462,34.83,14.86,.24,0x657277);
    for(double Side:{-1.,1.}){
        Block(Concrete,17.*Side,0,2.211,.244,14.,4.542,Brick);
        Block(Concrete,9.5*Side,7.,.511,15.,.246,1.203,Brick);
        Block(Oxide,5.5*Side,-4.,2.19,.224,6.,4.362,Frame);
        Block(Oxide,5.5*Side,1.9,2.19,.224,2.20,4.362,Frame);
        Block(Concrete,5.5*Side,-.1,3.519,.232,1.8,1.668,Stucco);
        for(double K:{-.98,.98})Block(Zinc,5.5*Side,K-.1,1.289,.254,.104,2.671,Stucco);
        for(double K:{-1.,1.}){
            const auto Q=P+FVector(Side*(9.25+3.45*K),6.88,2.15);
            Casing.Rod(Zinc,Q+Lift(1.13),Q-Lift(1.066),.024,.023,6,Ink(Frame));
            for(int J=0;J<10;J++)
                Casing.Box(Canvas,Q+FVector(.135*J,-.09,.86-.185*J),{1.702,.059,.044},Ink(0xB7B19B));
        }
        Block(Oxide,1.972*Side,7.,1.547,.143,.26,3.103,Frame);
        // Spandrels, metal mullions, sill vents and an inset glass lobby.
        for(int I=0;I<6;++I){
            const double X=Side*(3.25+2.5*I);
            Block(Zinc,X+1.178*Side,7.,2.003,.176,.26,2.11,Stucco);
            Block(Glass,X,7.,2.686,2.44,.093,.704,0x557483);
            Block(Zinc,X,7.045,2.345,2.436,.176,.059,Stucco);
            Block(Concrete,X,7.109,1.12,2.499,.382,.099,Stucco);
            Block(Zinc,X,7.,1.751,.058,.176,1.237,Stucco);
            Block(Oxide,X,7.152,.544,1.047,.063,.335,Frame);
            for(int J=-2;J<3;J++)Casing.Box(Zinc,P+FVector(X,7.19,.547+.057*J),{.997,.035,.019},Ink(0x979487));
        }
        SteelLeaf(Casing,P+FVector(Side*1.894,7.02,.049),-double(PI)*.5,1.678,2.711,Frame);
        for(int J=0;J<4;++J)Block(Concrete,Side*1.678,7.48+J*.486,.061,1.,.51,.114,0x958987);
    }
    Block(Concrete,8.9,-1.,2.173,6.8,.21,4.336,Frame);
    Block(Concrete,15.8,-1.,2.173,2.4,.21,4.336,Frame);
    Block(Concrete,13.45,-1.,3.574,2.476,.216,1.584,Stucco);
    Block(Oxide,0,7.,3.714,34.091,.39,1.393,0x325363);
    for(int I=-33;I<=33;I++)Block(Zinc,I*.506,7.191,3.714,.015,.045,1.365,Black);
    Block(Concrete,0,8.224,3.039,11.86,3.083,.174,Stucco);
    Block(Zinc,0,9.775,3.081,12.,.167,.25,Frame);
    for(double X:{-4.1,-1.7,1.7,4.1})Block(Paper,X,8.56,2.928,1.466,.566,.052,0xFAEABC);
    StreetType(Neon,TEXT("ОРБИТА"),P+FVector(0,7.231,3.786),8.51,.97,1.,0xF3AB57,Glass);
    StreetType(Neon,TEXT("КОМПЬЮТЕРЫ"),P+FVector(-10.72,7.231,3.761),9.412,.68,1.,0x8DE4D9,Glass);
    StreetType(Neon,TEXT("БИЛЬЯРД"),P+FVector(11.02,7.231,3.762),8.246,.726,1.,0x8DE4D9,Glass);
    // Perforated acoustic panels. Cheap strips avoid translucent ceiling cards.
    for(int I=-7;I<=7;I++)Block(Oxide,I*2.174,0,4.276,.098,13.88,.141,0x9F9F93);
    for(double X:{-13.,-8.,0.,9.2,13.85})for(double Y:{-4.,2.1}){
        Block(Zinc,X,Y,4.185,2.841,.532,.15,0xBDCDC6);
        for(double S:{-.114,.114})Block(Paper,X,Y+S,4.085,2.566,.127,.069,0xFFF0C8);
    }
    for(int I=-8;I<=8;I++)Block(Concrete,I*2.,0,.028,.021,13.7,.007,0x6E6860);
    for(int I=-3;I<=3;I++)Block(Concrete,0,I*2.,.028,33.89,.021,.007,0x6E6860);
    for(double Y:{-4.,2.}){
        auto Q=P+FVector(10.,Y,3.33);
        const auto Felt=Ink(Y<0?0x286F49:0x365482);
        for(double K:{-.88,0.,.88}){
            Furnishings.Rod(Zinc,Q+FVector(K,0,.09),Q+FVector(K,0,.931),.019,.019,5,Ink(Black));
            Furnishings.Rod(Oxide,Q+FVector(K,0,.09),Q+FVector(K,0,-.211),.081,.288,12,Felt);
            Neon.Rod(Glass,Q+FVector(K,0,-.211),Q+FVector(K,0,-.228),.258,.258,12,Ink(0xFFEAC1));
        }
        for(int J=0;J<5;J++){
            const auto Base=P+FVector(16.751,Y-.8+J*.39,.289);
            Furnishings.Rod(Board,Base,Base+FVector(.031,.077,1.69),.022,.013,6,Ink(0xC6A777));
            Furnishings.Rod(Canvas,Base,Base+FVector(.007,.017,.32),.024,.021,6,Ink(0x40222A));
        }
        Furnishings.Box(Board,P+FVector(16.814,Y,1.116),{.241,2.044,.078},Ink(0x80483A));
    }
    // Old beige towers, braided cables, CRTs, keyboard blocks and chairs.
    for(int I=0;I<4;I++){
        const auto Q=Foot(438.+2.24*I,-106.14,.033);
        auto Part=[&](int M,double X,double Z,double H,double W,double D,double A,uint32 Tone){
            Furnishings.Box(M,Q+FVector(X,Z,H),{W,D,A},Ink(Tone));
        };
        Part(Board,0,0,.743,1.96,1.047,.079,0x947354);
        Part(Board,.831,0,.359,.059,.977,.725,0x856850);
        Part(Board,-.831,0,.359,.059,.977,.725,0x856850);
        Part(Board,0,-.42,.574,1.603,.095,.297,0x4D4742);
        Part(Oxide,.533,.013,1.057,.278,.542,.546,0xABA796);
        for(int J=0;J<3;J++)Part(Zinc,.533,.296,1.268-.074*J,.222,.043,.049,J==2?Black:Stucco);
        Part(Paper,.599,.319,.934,.029,.012,.031,0x57A974);
        Part(Oxide,-.11,-.134,.838,.282,.312,.12,0xD5C9AB);
        Part(Oxide,-.11,-.172,1.146,.681,.483,.517,0xB6AF94);
        Part(Paper,-.11,.072,1.146,.681,.056,.517,0xDCD2B9);
        Part(Glass,-.11,.11,1.171,.566,.025,.392,Black);
        for(int J=-2;J<3;J++)Part(Oxide,-.053+.057*J,.104,.942,.03,.021,.018,Frame);
        FBatch Desktop;
        Desktop.Box(Glass,Q+FVector(-.11,.125,1.171),{.564,.009,.39},Ink(I%2?0x316389:0x44797A));
        Desktop.Box(Glass,Q+FVector(-.11,.134,1.004),{.562,.011,.036},Ink(0xA8A897));
        Desktop.Box(Glass,Q+FVector(-.11,.136,1.19),{.311,.008,.158},Ink(0xC5C6B9));
        Desktop.Box(Glass,Q+FVector(-.11,.143,1.248),{.302,.008,.032},Ink(0x345095));
        StreetType(Desktop,TEXT("СЕТЬ"),Q+FVector(-.11,.149,1.174),.216,.061,1.,0x263937,Canvas);
        NewPosad.Terminals[I]=CityLightMesh(Desktop,3150.f);
        Part(Paper,-.12,.342,.807,.581,.237,.044,0xE2CFAB);
        for(int J=0;J<5;J++)for(int K=0;K<4;K++)
            Part(Oxide,-.334+.142*K,.259+.043*J,.832,.126,.036,.014,J==4&&K==1?Black:0x989893);
        const auto Mouse=Q+FVector(.298,.397,.818);
        Furnishings.Blob(Oxide,Mouse,{.053,.081,.037},Ink(Stucco),7,4,.028);
        Furnishings.Rod(Rust,Mouse,Mouse+FVector(.07,-.379,-.017),.006,.006,4,Ink(Black));
        Part(Canvas,0,.88,.462,.557,.473,.101,I%2?0x475861:0x673F3F);
        Part(Canvas,0,1.09,.811,.528,.103,.681,I%2?0x475861:0x673F3F);
        Furnishings.Rod(Zinc,Q+FVector(0,.88,.04),Q+FVector(0,.88,.426),.044,.044,7,Ink(Black));
        for(int J=0;J<5;J++){
            const double Phi=J*1.256637;
            const auto End=Q+FVector(.25*FMath::Cos(Phi),.88+.25*FMath::Sin(Phi),.085);
            Furnishings.Rod(Oxide,Q+FVector(0,.88,.172),End,.021,.021,4,Ink(Black));
            Furnishings.Blob(Rust,End,{.048,.038,.053},Ink(Black),6,4,.014);
        }
    }
    const auto Screen=Foot(436.49,-99.3,.03);
    Furnishings.Box(Canvas,Screen+Lift(2.04),{.194,4.112,2.436},Ink(0x14202A));
    for(double K:{-1.,1.}){
        Furnishings.Box(Oxide,Screen+FVector(.03,2.308*K,1.347),{.413,.536,1.771},Ink(Black));
        for(double Z:{.94,1.769})Furnishings.Rod(Rust,Screen+FVector(.234,2.308*K,Z),
            Screen+FVector(.281,2.308*K,Z),.191,.191,10,Ink(0x353B41));
    }
    for(int I=0;I<4;I++){
        const auto Seat=Screen+FVector(4.08,.876*(I-1.5),0.);
        Furnishings.Box(Canvas,Seat+Lift(.46),{.92,.86,.186},Ink(0x87343B));
        Furnishings.Box(Canvas,Seat+FVector(.371,0,.79),{.18,.86,.88},Ink(0x622932));
        for(double K:{-1.,1.})Furnishings.Box(Board,Seat+FVector(0,K*.4,.481),{.88,.074,.83},Ink(0x824D35));
    }
    // Four offset exposures of one night ride. The mountain layers drift at
    // different speeds; the lower row of telephone poles crosses fastest.
    for(int FrameNo=0;FrameNo<4;FrameNo++){
        FBatch FrameMesh;
        auto Scene=[&](double X,double Z,double W,double H,double Depth,uint32 Tone){
            const auto Q=Screen+FVector(.119+Depth,X,2.04+Z);
            const auto U=FVector(0,W*.5,0),V=Lift(H*.5);
            FrameMesh.Quad(Glass,Q-U-V,Q+U-V,Q+U+V,Q-U+V,{1,0,0},Ink(Tone));
        };
        Scene(0,0,3.924,2.165,0,0x273148);Scene(0,-.15,3.924,1.21,.002,0x924D51);
        Scene(1.07,.561,.432,.411,.004,0xEEBB86);
        for(int J=0;J<23;J++){
            const double X=-1.87+J*.17;
            const double H=.274+.278*FMath::Sin(X*2.81+FrameNo*.092)+.058*FMath::Cos(X*18.6);
            Scene(X,-.32+H*.5,.176,.97+H,.005,0x414157);
            const double Height=.143+.242*FMath::Sin(X*3.48+FrameNo*.233);
            Scene(X,-.61+Height*.5,.179,.78+Height,.008,0x182637);
        }
        Scene(0,-.884,3.924,.354,.011,0x121D28);
        for(int I=0;I<9;I++){
            const double X=-1.83+I*.426+.102*FrameNo;
            Scene(X,-.75,.133,.046,.017,0xC5AA77);
        }
        for(int I=0;I<3;I++){
            const double X=-1.79+1.224*I+.294*FrameNo;
            Scene(X,-.295,.044,1.313,.018,0x13181F);Scene(X,.306,.259,.046,.019,0x13181F);
        }
        NewPosad.Film[FrameNo]=CityLightMesh(FrameMesh,2700.f);
    }
    Emit(Shell)->SetCullDistance(47300.f);
    Emit(Casing)->SetCullDistance(12100.f);
    auto* Details=Emit(Furnishings);Details->SetCullDistance(7300.f);
    CityLightMesh(Neon,33700.f);
    NewPosad.Hall=TownInteriorLight(P+Lift(3.84),116.f,1130.f);
    NewPosad.TerminalsLight=TownInteriorLight(P+FVector(-11.,-4.1,3.664),88.f,722.f);
    NewPosad.TerminalsLight->SetLightColor(Ink(0xC2DEDE),false);
    for(int I=0;I<2;I++)NewPosad.PoolLight[I]=TownInteriorLight(P+FVector(10.,I?2.:-4.,2.985),54.f,516.f);
    NewPosad.Landing=TownInteriorLight(Foot(333.,-113.1,2.38),24.f,372.f);
    NewPosad.Video=TownInteriorLight(Screen+FVector(.55,0,2.16),41.f,617.f);
}

void ServiceTunnel(){
    FBatch Shelter,Interior,Lighting;
    const auto Wall=Ink(0xBEBAA2),Stone=Ink(0x767975),Pipe=Ink(0x778686),Sign=Ink(0x214C87),Dark=Ink(0x213237);
    const auto Centre=Foot(250.,-56.);
    for(double Side:{-1.,1.}){
        const auto Mouth=Centre+FVector(0,Side*10.,0.);
        Shelter.Box(Concrete,Mouth+Lift(1.158),{3.62,3.994,2.371},Dark);
        Shelter.Box(Zinc,Mouth+Lift(2.435),{4.142,5.641,.229},Pipe);
        Shelter.Box(Oxide,Mouth+FVector(0,Side*2.477,2.504),{4.296,.537,.542},Sign);
        StreetType(Shelter,TEXT("ПЕРЕХОД"),Mouth+FVector(0,Side*2.76,2.509),3.181,.344,Side,0xF5EFE1);
        for(double K:{-1.,1.}){
            const auto Q=Mouth+FVector(1.814*K,Side*.411,0);
            Shelter.Box(Concrete,Q+Lift(1.113),{.268,4.633,2.442},Wall);
            Shelter.Box(Oxide,Q+Lift(.476),{.305,4.675,1.08},Ink(0x4D7677));
            Shelter.Rod(Zinc,Q+FVector(-.184*K,Side*1.52,.715),Q+FVector(-.184*K,Side*2.336,1.11),.041,.041,6,Pipe);
            Shelter.Box(Paper,Q+FVector(0,Side*2.328,1.627),{.28,.031,.74},Ink(0xF2E6BF));
        }
        // Tiled shadow-box recess seen from the street.
        for(int I=0;I<9;++I){
            const auto Q=Mouth+FVector(0,Side*(2.03+I*.022),.41-I*.041);
            Shelter.Box(Concrete,Q,{2.97-I*.096,.046,.039},I%2?Stone:Pipe);
        }
    }
    const auto P=Centre-Lift(3.52);
    Interior.Box(Concrete,P-Lift(.056),{3.98,22.26,.112},Stone);
    Interior.Box(Concrete,P+Lift(2.768),{4.071,22.256,.213},Ink(0xA79C85));
    for(double S:{-1.,1.}){
        Interior.Box(Concrete,P+FVector(S*1.823,0,1.266),{.161,22.243,2.791},Wall);
        Interior.Box(Oxide,P+FVector(S*1.71,0,.752),{.069,22.23,1.481},Ink(0x49676D));
        Interior.Rod(Zinc,P+FVector(1.43*S,-11.,2.46),P+FVector(1.43*S,11.,2.46),.065,.065,7,Pipe);
        Interior.Box(Concrete,P+FVector(0,S*11.,1.35),{3.711,.151,2.78},Stone);
        Interior.Box(Oxide,P+FVector(0,S*10.91,2.07),{3.392,.119,.445},Sign);
        StreetType(Interior,S>0.?TEXT("К ТЦ УРАЛ"):TEXT("К ПОЧТЕ"),P+FVector(0,S*10.834,2.07),2.412,.296,-S,0xFFF9E6);
        for(int I=0;I<4;++I){
            Interior.Box(Concrete,P+FVector(0,S*(10.411+.162*I),.072+.127*I),{3.277,.174,.144},Wall);
            Interior.Box(Oxide,P+FVector(0,S*(10.335+.162*I),.113+.127*I),{3.265,.028,.034},Ink(0xE2B964));
        }
        for(int I=-24;I<=24;I++){
            Interior.Box(Zinc,P+FVector(S*1.676,.44*I,.753),{.013,.018,1.49},Dark);
            Interior.Box(Concrete,P+FVector(S*1.0,.44*I,.003),{1.764,.011,.007},Dark);
        }
        for(int I=0;I<6;I++)Interior.Box(Zinc,P+FVector(S*1.674,0,.244*(I+1)),{.016,21.822,.014},Dark);
        for(int I=-3;I<=3;I++){
            if(!I)continue;
            const auto Q=P+FVector(1.649*S,2.77*I,1.968);
            Interior.Box(Oxide,Q,{.116,1.63,.829},Dark);
            Interior.Box(Paper,Q-FVector(.071*S,0,0),{.039,1.536,.725},Ink(I%2?0xC25943:0x438686));
            StreetType(Interior,I%2?TEXT("ОРБИТА"):TEXT("МОРС"),Q-FVector(.098*S,0,0),1.353,.292,S,0xF5EBCE,Paper,true);
        }
    }
    for(int I=-2;I<=2;I++){
        const auto Q=P+FVector(0,4.272*I,2.56);
        Interior.Box(Zinc,Q,{1.447,.576,.193},Stone);
        for(double K:{-.106,.106})Lighting.Box(Glass,Q+FVector(0,K,-.108),{1.27,.079,.087},Ink(0xFFEAC3));
    }
    Interior.Box(Board,P+FVector(1.724,0,1.286),{.683,3.061,2.38},Ink(0x2F6963));
    Interior.Box(Zinc,P+FVector(1.382,0,1.034),{.409,3.122,.086},Pipe);
    StreetType(Interior,TEXT("НАПИТКИ"),P+FVector(1.351,0,2.127),2.619,.368,1.,0xFFEBC4,Paper,true);
    for(int I=-6;I<7;I++){
        auto Q=P+FVector(1.322,.216*I,1.078);
        const auto Color=Ink(I%2?0x56A071:0x517695);
        Interior.Rod(Glass,Q,Q+Lift(.402),.081,.072,6,Color);
        Interior.Rod(Paper,Q+Lift(.089),Q+Lift(.249),.085,.08,6,Wall);
        Interior.Rod(Glass,Q+Lift(.402),Q+Lift(.494),.069,.026,6,Color);
    }
    Emit(Shelter)->SetCullDistance(24500.f);
    auto* Hall=Emit(Interior);Hall->SetCullDistance(4400.f);Hall->SetCastShadow(false);
    CityLightMesh(Lighting,4400.f);
    NewPosad.Passage=TownInteriorLight(P+Lift(2.24),47.f,1380.f);
}

void ParcelStation(){
    FBatch Shell,Goods,Light;
    const auto P=Foot(485.,-100.);
    constexpr uint32 Tart=0x67396A,Beige=0xD6CEC1,Dark=0x31313D,Berry=0xB94470;
    auto Block=[&](int Mat,double X,double Z,double H,double W,double D,double A,uint32 Tone){
        Shell.Box(Mat,P+FVector(X,Z,H),{W,D,A},Ink(Tone));
    };
    Block(Concrete,0,0,-.071,10.,8.,.18,0x9F9FA0);
    Block(Concrete,0,-4,1.873,10.,.231,3.889,Beige);
    for(double S:{-1.,1.}){
        Block(Concrete,S*5,0,1.873,.204,8.212,3.889,Beige);
        Block(Zinc,S*3.,4,.52,4.014,.226,1.16,Tart);
        Block(Glass,S*3.,4.,1.899,3.72,.085,1.59,0x587387);
        for(int I=0;I<4;++I)Block(Zinc,S*(1.09+1.261*I),4.,1.908,.107,.232,1.776,Beige);
        Block(Oxide,S*3.,4.129,1.14,4.07,.343,.087,Berry);
        Block(Concrete,S*3.,4.101,.261,4.022,.127,.258,0x646565);
    }
    Block(Oxide,0,4.037,3.212,10.177,.424,1.063,Tart);
    Block(Oxide,0,0,3.785,10.478,8.811,.235,Dark);
    Block(Oxide,0,4.46,2.705,2.431,1.006,.17,Berry);
    StreetType(Light,TEXT("ПУНКТ ВЫДАЧИ   УРАЛ"),P+FVector(0,4.27,3.268),9.24,.551,1.,0xFFEDD3,Glass);
    // Fitting rooms, locker keypad and packing bench, with hand-labelled
    // parcels and different levels of wear on the corrugated cardboard.
    for(double X:{1.44,3.18})Block(Oxide,X,-3.,1.174,.122,2.,2.328,Tart);
    for(double X:{2.32,4.02}){
        Block(Glass,X,-3.824,1.258,1.344,.134,1.864,0x8B9F9C);
        for(int I=0;I<5;I++)Block(Canvas,X-.67+.125*I,-1.96+.057*(I%2),1.166,.152,.113,2.231,I%2?Berry:Tart);
        Block(Zinc,X,-1.95,2.312,1.692,.094,.072,Dark);
    }
    Block(Oxide,4.47,1.,1.111,.912,2.534,2.222,Tart);
    for(int I=0;I<5;I++)for(int J=0;J<6;J++){
        auto Q=P+FVector(3.987,.022+.488*I,.228+J*.354);
        Goods.Box(Oxide,Q,{.063,.461,.328},Ink((I+J)%7?Berry:Tart));
        Goods.Box(Zinc,Q+FVector(-.047,.17,.041),{.044,.051,.035},Ink(Beige));
        if(I==2&&J==3){
            Goods.Box(Glass,Q+FVector(-.044,0,0),{.043,.283,.292},Ink(Dark));
            for(int U=-1;U<=1;U++)for(int V=-1;V<=1;V++)
                Goods.Box(Paper,Q+FVector(-.073,.068*U,.068*V),{.016,.039,.037},Ink(Beige));
        }
    }
    Block(Board,-2,-1.86,.533,5.78,.877,1.111,Tart);
    Block(Board,-2,-1.86,1.124,5.914,.966,.083,Beige);
    Block(Concrete,-2,-3.668,1.225,5.788,.126,2.45,0x8A816D);
    for(int I=0;I<4;I++){
        Block(Zinc,-2,-3.54,.22+I*.662,5.812,.8,.087,Dark);
        for(int J=0;J<6;J++){
            const double Width=.58+.115*((I+J)%3),Height=.229+.104*((I*3+J)%4);
            const auto Q=P+FVector(-4.32+.92*J,-3.468,.264+I*.662+Height*.5);
            Goods.Box(Board,Q,{Width,.541,Height},Ink(I%2?0xB38D5F:0xCBA272));
            Goods.Box(Canvas,Q,{.109,.554,Height+.016},Ink(0xE4C089));
            Goods.Box(Paper,Q+FVector(.114,.287,0),{.142,.018,.116},Ink(0xE7E1CE));
            for(int K=-1;K<2;++K)Goods.Box(Canvas,Q+FVector(.114,.301,.027*K),{.087,.014,.014},Ink(Dark));
        }
    }
    for(double X:{-4.77,-2.14,.77})Block(Zinc,X,-3.48,1.328,.094,.785,2.662,Tart);
    for(double X:{-3.,1.8})Light.Box(Glass,P+FVector(X,.432,3.597),{1.724,.434,.084},Ink(0xFFF6DE));
    Block(Oxide,-1.,-1.94,1.291,.64,.313,.279,Dark);
    Block(Oxide,-1.,-1.94,1.642,.873,.121,.394,Dark);
    Block(Glass,-1.,-1.872,1.642,.807,.029,.326,0x528885);
    Emit(Shell)->SetCullDistance(27400.f);
    Emit(Goods)->SetCullDistance(6100.f);
    CityLightMesh(Light,21900.f);
    NewPosad.Shop=TownInteriorLight(P+Lift(3.344),72.f,733.f);
}

// An open drive-through rolling shop on Industrial Street. The trusses,
// crane and piping clear a full-height van. Columns and conveyors have
// their own footprints in town.js rather than a solid building box.
void MillFloor(){
    FBatch Main,Detail,Lit;
    const auto P=Foot(-360.,990.);
    const auto Red=Ink(0x995B44),Pale=Ink(0xB0A992),Beam=Ink(0x6E6860),Rusty=Ink(0x755343),Black=Ink(0x383937);
    auto Part=[&](int Mat,double X,double Z,double H,double W,double D,double A,FLinearColor Tone){
        Main.Box(Mat,P+FVector(X,Z,H),{W,D,A},Tone);
    };
    Part(Concrete,0,0,-.168,30.,20.,.415,Ink(0x818076));
    for(int I=-8;I<=8;I++)Part(Asphalt,0,I*1.17,.045,29.61,.021,.011,Beam);
    for(double S:{-1.,1.}){
        Part(Concrete,15.*S,0,4.282,.45,20.,9.366,Red);
        Part(Concrete,10.*S,10.,3.276,10.,.446,7.144,Red);
        Part(Concrete,9.*S,-10.,3.276,12.,.446,7.144,Red);
        Part(Concrete,0,10.*S,7.785,30.34,.546,2.447,Red);
        Part(Concrete,0,10.*S,9.082,30.886,.707,.404,Pale);
        Part(Oxide,0,10.22*S,6.544,12.,.264,.512,Beam);
        for(int I=0;I<4;I++){
            const double Y=-7.5+5.*I;
            Part(Concrete,S*8.,Y,4.655,1.548,1.575,9.928,Beam);
            Part(Concrete,S*8.,Y,.854,1.664,1.733,1.681,Pale);
            Part(Rust,S*8.,Y,6.18,2.014,1.711,.682,Rusty);
            const auto Node=P+FVector(8.*S,Y,8.514);
            Main.Rod(Rust,Node,Node+FVector(-8.*S,0,2.583),.192,.174,4,Rusty);
            Main.Rod(Rust,Node,Node+FVector(-8.*S,0,0),.122,.096,4,Rusty);
            for(int J=1;J<=4;J++){
                const auto A=Node-FVector(2.*S*J,0,0),B=A+Lift(.64575*J);
                Main.Rod(Zinc,A,B,.061,.061,4,Rusty);
                Main.Rod(Rust,A+FVector(2.*S,0,0),B,.049,.049,4,Beam);
            }
            Part(Glass,15.246*S,Y,5.543,.059,3.966,3.8,Ink(I%2?0x435151:0x566268));
            for(int J=-2;J<3;J++){
                Part(Zinc,15.293*S,Y+.791*J,5.54,.069,.061,3.817,Pale);
                Part(Zinc,15.293*S,Y,5.54+.755*J,.069,3.935,.061,Pale);
            }
            for(int K=-3;K<=3;K++){
                const auto A=Node-Lift(6.7)+FVector(-.795*S,K*.188,.11+.14*K);
                Detail.Rod(Oxide,A,A+Lift(.503),.084,.084,4,Ink(K%2?0xBCA047:0x413834));
            }
        }
        // Two receding lines of unpowered roller beds and sheet metal coils.
        Part(Rust,S*11.7,0,.817,3.7,8.4,1.46,Beam);
        for(int I=0;I<13;I++){
            const auto A=P+FVector(S*11.7,-3.88+I*.628,1.611);
            Detail.Rod(Zinc,A-FVector(1.69,0,0),A+FVector(1.69,0,0),.224,.226,9,Ink(I%4?0x777871:0x8B6C5B));
        }
        Part(Rust,S*5,0,.261,.182,7.88,.522,Rusty);
        for(int I=-3;I<=3;I++){
            const auto A=P+FVector(S*5,I*1.214,.351);
            Detail.Rod(Zinc,A,A+Lift(.33),.069,.069,6,Beam);
        }
        for(double K:{-1.,1.}){
            const auto A=P+FVector(S*11.917,K*2.176,2.847);
            Main.Rod(Zinc,A-FVector(1.26,0,0),A+FVector(1.26,0,0),1.03,1.03,14,Ink(0x8D7762));
            Main.Rod(Rust,A-FVector(1.273,0,0),A+FVector(1.273,0,0),.41,.41,14,Black);
        }
        const auto Strip=P+FVector(S*12.,0,9.31);
        Main.Quad(Zinc,Strip+FVector(-5.*S,-10.26,0),Strip+FVector(3.55*S,-10.26,0),
            Strip+FVector(3.55*S,10.26,0),Strip+FVector(-5.*S,10.26,0),FVector::UpVector,Beam);
        for(int I=-5;I<=5;++I){
            if(I==2&&S<0.)continue;
            const auto A=P+FVector(0,1.951*I-.976,11.24);
            Main.Quad(Zinc,A,A+FVector(8.42*S,0,-2.019),A+FVector(8.42*S,1.952,-2.019),
                A+FVector(0,1.952,0),FVector::UpVector,I%3?Beam:Rusty);
        }
    }
    Part(Oxide,0,10.336,7.799,10.069,.184,1.663,Ink(0x416267));
    StreetType(Main,TEXT("ПРОКАТ   ЦЕХ  8"),P+FVector(0,10.448,7.82),9.48,.802,1.,0xE2DDC6);
    Part(Zinc,0,-.14,6.41,16.293,2.481,.684,Ink(0xB0793E));
    for(double K:{-1.,1.}){
        const auto A=P+FVector(K*2.08,0,6.24);
        Detail.Rod(Rust,A,A-Lift(1.291),.054,.054,6,Black);
        Detail.Box(Oxide,A-Lift(1.304),{.534,.449,.345},Ink(0xC49550));
        for(double Z:{-6.,6.}){
            const auto Fixture=P+FVector(K*4.452,Z,7.746);
            Main.Rod(Zinc,Fixture,Fixture+Lift(.812),.034,.034,5,Black);
            Main.Rod(Zinc,Fixture,Fixture-Lift(.411),.131,.388,10,Black);
            Lit.Rod(Glass,Fixture-Lift(.415),Fixture-Lift(.431),.349,.349,10,Ink(0xFFDC94));
        }
    }
    Emit(Main)->SetCullDistance(46700.f);
    Emit(Detail)->SetCullDistance(11400.f);
    NewPosad.KilnGlow=CityLightMesh(Lit,18900.f);
    NewPosad.Forge=TownInteriorLight(P+Lift(6.02),277.f,1740.f);
}

void CoolingYard(){
    FBatch ConcreteShell,Service,Lamps;
    const auto Cream=Ink(0xB2B0A0),Brick=Ink(0xAB564D),Steel=Ink(0x56595C);
    for(int Index=0;Index<2;++Index){
        const auto P=Foot(Index?-115.:-132.,-138.);
        // Bell mouths flare towards the base. Exposed crossed struts below
        // the first course leave gaps where air is drawn into the tower.
        auto Node=[&](int Azimuth,int Tier){
            const double Angle=Azimuth*.31415926535;
            const double R=4.009+2.318*FMath::Square((Tier-7.)/7.);
            return P+FVector(R*FMath::Cos(Angle),R*FMath::Sin(Angle),2.72+3.24*Tier);
        };
        for(int I=0;I<20;I++){
            for(int Level=0;Level<11;++Level){
                const auto A=Node(I,Level),D=Node(I+1,Level+1);
                const auto Normal=A-P-Lift(A.Z-P.Z);
                ConcreteShell.Quad(Concrete,A,Node(I+1,Level),D,Node(I,Level+1),Normal,
                    (Level==9?Brick:Cream)*(I%3?.931f:1.f));
                if(I%2==0)Service.Rod(Zinc,A,Node(I,Level+1),.059,.064,4,Steel);
            }
            const auto A=Node(I,0)-Lift(2.84);
            for(int K:{-1,1})ConcreteShell.Rod(Concrete,A,Node(I+K,0),.22,.19,5,Cream);
            ConcreteShell.Rod(Concrete,Node(I,11),Node(I+1,11),.233,.233,5,Brick);
            if(I%5==1)Lamps.Rod(Glass,Node(I,11)+Lift(.25),Node(I,11)+Lift(.621),.153,.131,6,Ink(0xF74227));
        }
        for(int I=0;I<6;I++){
            FBatch Mist;
            Mist.Blob(Canvas,{0,0,0},{3.99+.461*I,4.14+.476*I,3.2+.49*I},Ink(I%3?0xCAC7BA:0xDBCCB8),8,5,.099,Index*9+I);
            auto* V=SkyMesh(Mist,.236f).Mesh;
            if(V){V->SetCullDistance(97000.f);V->SetCastShadow(false);}
            NewPosad.Vapour[Index][I]=V;
        }
    }
    // A feed line turns back to the heat exchanger. Separate supports and
    // black joins make the yellow branch legible even in blowing snow.
    for(double X:{-135.,-111.}){
        const auto A=Foot(X,-133.57,2.89),B=Foot(X,-128.001,2.89);
        Service.Rod(Oxide,A,B,.246,.246,9,Ink(0xD29F29));
        for(int J=0;J<3;J++){
            const auto C=A+FVector(0,2.14*J,0);
            Service.Rod(Rust,C,C+FVector(0,.141,0),.279,.279,8,Steel);
            Service.Rod(Concrete,C-Lift(2.92),C-Lift(.25),.139,.125,7,Cream);
        }
    }
    Emit(ConcreteShell)->SetCullDistance(94900.f);
    Emit(Service)->SetCullDistance(21900.f);
    CityLightMesh(Lamps,95700.f);
}

void IceTown(){
    FBatch Timber,WinterPieces,FairLights[2];
    const auto FloorBase=Foot(445.,-81.);
    const auto PineWood=Ink(0x927756),WoodEnd=Ink(0xC8A774),Frost=Ink(0xB6CEDE),LakeBlue=Ink(0x729CAF);
    for(double X:{-1.6,1.6})for(double Y:{-1.,-3.1}){
        const auto Q=FloorBase+FVector(X,Y,0.);
        Timber.Box(Board,Q+Lift(1.393),{.219,.224,2.872},PineWood);
        Timber.Box(Concrete,Q+Lift(.108),{.352,.382,.221},Ink(0x6F746C));
    }
    for(int I=0;I<11;I++){
        Timber.Box(Board,FloorBase+FVector(0,-3.16+.189*I,1.982),{3.56,.177,.155},WoodEnd);
        Timber.Box(Board,FloorBase+FVector(0,-5.77+.249*I,.107+.178*I),{2.25,.264,.187},PineWood);
    }
    for(double K:{-1.,1.}){
        auto StartPost=FloorBase+FVector(1.51*K,-3.184,2.799);
        Timber.Rod(Wood,StartPost,StartPost+FVector(0,2.107,0),.071,.071,6,PineWood);
        Timber.Rod(Wood,StartPost+FVector(-.531*K,0,0),StartPost+FVector(-.531*K,-2.658,-2.02),.081,.084,6,PineWood);
        Timber.Rod(Board,FloorBase+FVector(K*1.393,-1.,1.98),FloorBase+FVector(K*1.393,3.31,.056),.13,.13,4,WoodEnd);
        for(int I=0;I<5;I++){
            auto A=FloorBase+FVector(K*1.615,-3.+I*.49,2.007);
            Timber.Rod(Wood,A,A+Lift(.814),.056,.059,5,PineWood);
        }
    }
    for(int I=0;I<17;I++)Timber.Box(Board,FloorBase+FVector(0,-.9+I*.248,1.89-I*.112),{2.75,.267,.152},PineWood);
    const auto End=FloorBase+FVector(0,3.29,.19),Begin=FloorBase+FVector(0,-1.,2.136);
    for(double S:{-1.,1.}){
        const auto U=FVector(S*1.354,0,0);
        WinterPieces.Quad(Ice,Begin,Begin+U,End+U,End,FVector::UpVector,S>0.?Frost:Ink(0xBED6E3));
        WinterPieces.Rod(Ice,Begin+U,End+U,.186,.181,5,LakeBlue);
        WinterPieces.Quad(Ice,End,End+U,End+U+FVector(0,10.448,-.15),End+FVector(0,10.448,-.15),FVector::UpVector,Frost);
        for(double Z:{-82.,-70.}){
            const auto Q=Foot(445.+S*5.7,Z);
            // The pennant masts and concrete sockets remain in summer.
            Timber.Rod(Concrete,Q-Lift(.066),Q+Lift(.346),.934,.872,8,Ink(0x919788));
            Timber.Rod(Zinc,Q+Lift(.31),Q+Lift(.403),.873,.896,8,WoodEnd);
            Timber.Rod(Zinc,Q+Lift(.407),Q+Lift(4.723),.069,.043,7,LakeBlue);
            Timber.Rod(Oxide,Q+Lift(4.68),Q+Lift(4.842),.076,.048,7,WoodEnd);
            for(int J=1;J<9;J++){
                const double H=2.561+J*.13;
                WinterPieces.Rod(Ice,Q+Lift(.311*J),Q+Lift(.311*J+.298),.848,.833,8,J%2?Frost:LakeBlue);
                const double Angle=J*.69813;
                WinterPieces.Box(Ice,Q+FVector(.659*FMath::Cos(Angle),.659*FMath::Sin(Angle),H),{.256,.254,.74},Frost,Angle);
            }
            WinterPieces.Rod(Ice,Q+Lift(2.7),Q+Lift(4.674),.865,.034,8,Frost);
            FairLights[0].Rod(Glass,Q+Lift(4.653),Q+Lift(4.952),.064,.026,6,Ink(0x9DE4EC));
        }
        const auto Upright=Foot(445.+S*1.84,-67.);
        Timber.Box(Board,Upright+Lift(1.608),{.473,.476,3.246},PineWood);
        Timber.Rod(Zinc,Upright+Lift(3.887),Upright+Lift(4.216),.042,.031,6,WoodEnd);
        Timber.Box(Concrete,Upright+Lift(.102),{.521,.525,.212},Ink(0x818478));
    }
    const auto Banner=Foot(445.,-67.,3.481);
    Timber.Box(Oxide,Banner,{5.11,.426,.816},Ink(0x29707E));
    StreetType(Timber,TEXT("ЛЕДОВЫЙ ГОРОДОК"),Banner+FVector(0,.262,0),4.829,.371,1.,0xF2EBD8);
    // Segmented festoon cable. Only two lamp batches flicker in alternation.
    const double Positions[][4]={{261.4,-104.,278.6,-104.},{261.4,-85.,278.6,-85.},{261.4,-75.,278.6,-75.},
        {439.3,-82.,450.7,-82.},{443.16,-67.,446.84,-67.}};
    for(const auto& Ends:Positions){
        auto PointAt=[&](int I){
            const double T=I/30.;
            const double Sag=Ends[1]==-67.?.093:.747;
            return Foot(Ends[0]*(1.-T)+Ends[2]*T,Ends[1],4.164-4.*T*(1.-T)*Sag);
        };
        for(int I=0;I<30;I++){
            const auto A=PointAt(I);
            Timber.Rod(Rust,A,PointAt(I+1),.012,.013,4,Ink(0x383F43));
            FairLights[I%2].Rod(Glass,A,A-Lift(.159),.074,.042,6,Ink(I%3==0?0xFFD088:I%3==1?0xF6463C:0x8AD8C1));
        }
    }
    Emit(Timber)->SetCullDistance(24800.f);
    NewPosad.WinterSpires=Emit(WinterPieces);NewPosad.WinterSpires->SetCullDistance(18400.f);
    for(int J=0;J<2;++J)NewPosad.Festoon[J]=CityLightMesh(FairLights[J],27400.f);
}

void EveningCourt(){
    FBatch Sports,PitchLights;
    const auto P=Foot(486.,-117.);
    const auto White=Ink(0xEAE8DC),Steel=Ink(0x466763),Rim=Ink(0x8B6B42);
    Sports.Box(Asphalt,P-Lift(.026),{18.,16.,.11},Ink(0x496C60));
    Sports.Box(Paper,P+Lift(.039),{.096,15.46,.013},White);
    for(double K:{-1.,1.}){
        Sports.Box(Paper,P+FVector(0,7.675*K,.039),{17.428,.106,.013},White);
        Sports.Box(Paper,P+FVector(8.67*K,0,.039),{.106,15.46,.013},White);
        Sports.Box(Paper,P+FVector(6.414*K,0,.039),{.073,7.432,.013},White);
        for(double J:{-1.,1.}){
            Sports.Box(Paper,P+FVector(7.538*K,3.717*J,.039),{2.262,.073,.013},White);
            const auto Q=P+FVector(K*8.224,2.035*J,.05);
            Sports.Rod(Zinc,Q,Q+Lift(2.07),.054,.054,8,White);
            for(double H:{0.,2.07})Sports.Rod(Zinc,Q+Lift(H),Q+Lift(H)+FVector(.681*K,0,0),.044,.044,7,White);
            const auto Pole=P+FVector(9.*K,8.*J,0.);
            Sports.Rod(Oxide,Pole,Pole+Lift(5.036),.118,.103,6,Steel);
            Sports.Box(Zinc,Pole+Lift(5.113),{.921,.617,.292},Steel);
            PitchLights.Box(Glass,Pole+Lift(4.936),{.841,.557,.081},White);
        }
        Sports.Rod(Zinc,P+FVector(8.224*K,-2.035,2.12),P+FVector(8.224*K,2.035,2.12),.054,.054,8,White);
        for(int I=-9;I<=9;I++)Sports.Rod(Paper,P+FVector(8.882*K,.203*I,.054),P+FVector(8.882*K,.203*I,2.034),.011,.011,4,White);
        for(int I=1;I<=9;I++)Sports.Rod(Paper,P+FVector(8.882*K,-2.028,.204*I),P+FVector(8.882*K,2.028,.204*I),.011,.011,4,White);
        for(int I=-9;I<=9;I++){
            Sports.Box(Board,P+FVector(K*9.,.83*I,.51),{.143,.816,.96},(I+10)%3?Rim:Steel);
            if(K<0.||I< -1||I>1)Sports.Box(Board,P+FVector(.936*I,K*8.,.51),{.923,.156,.96},(I+10)%3?Rim:Steel);
        }
        for(int I=-5;I<=5;I++){
            Sports.Box(Oxide,P+FVector(K*9.,1.45*I,1.98),{.052,.051,3.92},Steel);
            if(K<0.||I)Sports.Box(Oxide,P+FVector(1.63*I,K*8.,1.98),{.052,.051,3.92},Steel);
        }
        for(int I=0;I<9;I++){
            Sports.Box(Zinc,P+FVector(K*9.,0,1.012+I*.365),{.029,16.,.021},Steel);
            for(double J:{-1.,1.})Sports.Box(Zinc,P+FVector(5.219*J,K*8.,1.012+I*.365),{7.57,.026,.021},Steel);
        }
    }
    for(int I=0;I<32;I++){
        auto Mark=[&](int J,double R){return P+FVector(R*FMath::Cos(J*.19634954),R*FMath::Sin(J*.19634954),.046);};
        Sports.Quad(Paper,Mark(I,2.06),Mark(I,2.13),Mark(I+1,2.13),Mark(I+1,2.06),FVector::UpVector,White);
    }
    Emit(Sports)->SetCullDistance(19900.f);WindowGlow.Add(CityLightMesh(PitchLights,18500.f));
    FBatch Ball;
    Ball.Blob(Paper,{0,0,0},{.121,.121,.121},Ink(0xF5A24F),10,6,.009);
    for(int I=0;I<8;I++){
        const double A=.785398*I;
        const auto U=FVector(FMath::Cos(A),FMath::Sin(A),I%2?.28:-.28);
        Ball.Rod(Canvas,U*.109,U*.116,.034,.031,5,Ink(0x362E2C));
    }
    NewPosad.YardBall=Emit(Ball,nullptr,P+Lift(.14));
    NewPosad.YardBall->SetCullDistance(6100.f);
}

void CourtyardLife(){
    FBatch Props,Signboards;
    const auto Grey=Ink(0x878677),Bright=Ink(0xF6EDD1),Red=Ink(0xA94E3E),Blue=Ink(0x256282),Steel=Ink(0x545F62);
    for(int Index=0;Index<2;Index++){
        const auto P=Foot(Index?398.:340.,-88.);
        for(double S:{-1.,1.}){
            const auto Tip=P+FVector(1.05*S,0,2.15);
            for(double K:{-1.,1.})Props.Rod(Zinc,P+FVector(S*1.092,.671*K,0.),Tip,.061,.061,6,Blue);
            Props.Box(Concrete,P+FVector(S*1.083,0,.091),{.218,1.404,.183},Grey);
        }
        Props.Rod(Zinc,P+FVector(1.17,0,2.15),P+FVector(-1.17,0,2.15),.057,.057,7,Red);
        FBatch Pendulum;
        Pendulum.Box(Board,{0,0,-1.68},{.89,.43,.076},Red);
        for(double K:{-1.,1.}){
            Pendulum.Rod(Zinc,{K*.398,0,0},{K*.398,0,-1.686},.022,.021,6,Steel);
            Pendulum.Box(Zinc,{K*.398,0,-1.622},{.054,.418,.058},Grey);
        }
        NewPosad.Rockers[Index]=Emit(Pendulum,nullptr,P+Lift(2.15));
        NewPosad.Rockers[Index]->SetCullDistance(10600.f);
        // Yellow risers arc above the side paths between the valve box
        // and the façade. Their posts coincide with the bin enclosure.
        const auto Base=Foot(Index?406.:348.,-92.);
        for(double K:{-1.,1.}){
            const auto Q=Base+FVector(K*1.773,-.77,0);
            Props.Rod(Oxide,Q,Q+Lift(3.541),.061,.061,8,Ink(0xD49934));
            Props.Rod(Oxide,Q+Lift(3.541),Q+FVector(0,-18.404,3.541),.059,.063,8,Ink(0xCA902F));
            for(int J=1;J<6;J++){
                const auto Bolt=Q+FVector(0,-J*3.,3.541);
                Props.Rod(Rust,Bolt,Bolt+FVector(0,-.093,0),.097,.097,6,Steel);
            }
            Props.Box(Oxide,Q+Lift(1.842),{.342,.414,.59},Ink(0xC7943E));
            Props.Box(Rust,Q+FVector(0,.224,1.855),{.119,.053,.318},Steel);
        }
        Props.Box(Zinc,Base+FVector(0,-.041,2.042),{4.48,2.036,.123},Blue);
        for(double K:{-1.,1.})Props.Box(Zinc,Base+FVector(K*2.06,0,1.18),{.059,1.886,1.79},Steel);
        Props.Box(Paper,Base+FVector(0,.015,2.341),{3.121,.113,.591},Bright);
        StreetType(Props,TEXT("ВЫВОЗ   08  00"),Base+FVector(0,.089,2.349),2.89,.213,1.,0x32674A);
    }
    const double Stops[][3]={{158.8,-63.,1.},{144.,-98.6,1.},{163.,-125.,-1.},{192.,-93.5,-1.}};
    for(const auto& Stop:Stops){
        const double Sign=Stop[2];
        const auto A=Foot(Stop[0],Stop[1],1.53);
        Props.Box(Oxide,A,{.742,.135,.961},Blue);
        Props.Box(Paper,A+FVector(0,.082*Sign,0),{.657,.043,.867},Bright);
        StreetType(Props,TEXT("МАРШРУТ 7"),A+FVector(0,.112*Sign,.329),.608,.077,Sign,0x234D76);
        for(int I=0;I<6;I++){
            const double H=.194-.103*I;
            Props.Box(Oxide,A+FVector(0,.107*Sign,H),{.601,.019,.008},I%2?Grey:Blue);
            StreetType(Props,FString::FromInt(6+3*I),A+FVector(-.217*Sign,.121*Sign,H-.046),.096,.051,Sign,0xA34633);
            for(int J=-1;J<=2;J++)Props.Box(Zinc,A+FVector(.115*J,.114*Sign,H-.047),{.077,.018,.019},Steel);
        }
        Props.Box(Board,A+FVector(.067,.098*Sign,-.548),{.301,.014,.219},Ink(0xBCBA96),.082);
        Props.Box(Paper,A+FVector(-.058,.114*Sign,-.474),{.167,.013,.21},Bright,-.074);
    }
    for(double X:{433.,472.}){
        const auto P=Foot(X,-87.);
        Signboards.Rod(Zinc,P,P+Lift(4.463),.122,.113,7,Grey);
        Signboards.Box(Oxide,P+Lift(3.856),{5.861,.272,2.314},Steel);
        Signboards.Box(Concrete,P+Lift(.162),{.928,.925,.324},Grey);
        for(double Side:{-1.,1.}){
            const auto Q=P+FVector(0,Side*.151,3.847);
            Signboards.Box(Paper,Q,{5.656,.055,2.152},X<450.?Red:Blue);
            StreetType(Signboards,X<450.?TEXT("ТРОИЦКИЙ ХЛЕБ"):TEXT("ВЫДАЧА ЗАКАЗОВ"),Q+FVector(0,.034*Side,.353),5.24,.516,Side,0xF7E5CB);
            StreetType(Signboards,X<450.?TEXT("ПЕКАРНЯ НА ПОБЕДЫ"):TEXT("УРАЛ   24 ЧАСА"),Q+FVector(0,.036*Side,-.51),4.773,.331,Side,0xF7CC75);
        }
    }
    auto* Trim=Emit(Props);Trim->SetCullDistance(9900.f);
    Emit(Signboards)->SetCullDistance(27400.f);
}

void NeighbourTVs(){
    FBatch Receivers[3];
    int Number=0;
    for(const auto& H:UrbanBlocks){
        const int BlockNo=Number++;
        if(H.Type!=TEXT("slab"))continue;
        const int Bays=int(H.W/2.99);
        for(double S:{-1.,1.})for(int I=0;I<Bays;I++){
            const double X=(I+.5)*H.W/Bays-H.W*.5;
            if(FMath::Abs(X)<2.)continue;
            for(int J=1;J<H.Floors;J++){
                const int Spec=I*51+J*37+BlockNo*23+(S>0.?5:0);
                if(Spec%5<3||Spec%7!=4)continue;
                const int Group=Spec%3;
                auto& B=Receivers[Group];
                const auto Q=Foot(H.X,H.Y)+FVector(X,S*H.D*.5,(J+.575)*2.905);
                const auto Out=FVector(0,S,0);
                auto Pane=[&](double A,double Z,double W,double D,double Layer,uint32 Tone,int Material=Glass){
                    const auto M=Q+FVector(A,0,Z)+Out*Layer;
                    const auto U=FVector(W*.5,0,0),V=Lift(D*.5);
                    B.Quad(Material,M-U-V,M+U-V,M+U+V,M-U+V,Out,Ink(Tone));
                };
                Pane(-.353,0,.955,1.467,.056,Group?0x51728C:0x44627B);
                Pane(-.382,-.319,.707,.482,.065,0x151E28,Canvas);
                Pane(-.382,-.311,.608,.373,.068,Group==1?0x9CC3CC:0x7EA4C8);
                Pane(-.382,-.414,.608,.053,.071,Group?0xBF7960:0x3B6C96);
                Pane(-.457,-.414,.343,.014,.073,0xF2EDE3);
                Pane(-.159,-.184,.079,.049,.073,0xEEE6CC);
                Pane(-.382,-.654,.809,.185,.066,0x302724,Board);
            }
        }
    }
    for(int I=0;I<3;I++)if(!Receivers[I].Sections[Glass].I.IsEmpty())
        NewPosad.Televisions[I]=CityLightMesh(Receivers[I],12100.f);
}
void ShopWindows(){
    FBatch Stalls,Objects;
    const auto Ivory=Ink(0xECE2CC),Iron=Ink(0x4B524E),WoodTrim=Ink(0x80563C);
    for(int I=0;I<3;I++){
        const auto P=Foot(184.45+20.*I,44.5);
        const auto Accent=Ink(I==0?0x367563:I==1?0x8B3E38:0x37536F);
        Stalls.Box(Board,P+FVector(0,.239,1.49),{2.25,.42,2.57},Accent);
        Stalls.Box(Glass,P+FVector(0,.452,1.681),{2.131,.024,1.242},Ink(0x222C32));
        Stalls.Box(Board,P+FVector(0,.446,.559),{2.223,.459,.989},WoodTrim);
        Stalls.Box(Board,P+FVector(0,.612,1.026),{2.243,.411,.077},Ivory);
        Stalls.Box(Zinc,P+FVector(0,.669,2.81),{2.461,1.19,.079},Iron);
        Stalls.Box(Canvas,P+FVector(0,1.221,2.674),{2.461,.111,.254},Accent);
        for(int J=-3;J<=3;J++)Stalls.Box(Canvas,P+FVector(.376*J,1.287,2.674),{.145,.037,.254},Ivory);
        for(double K:{-1.,1.})Stalls.Rod(Zinc,P+FVector(K,.371,2.273),P+FVector(K,1.104,2.807),.026,.028,5,Iron);
        StreetType(Stalls,I==0?TEXT("ЧАЙ С СОБОЙ"):I==1?TEXT("БУКИНИСТ"):TEXT("ФОТОПРОКАТ"),P+FVector(0,.464,2.483),1.996,.203,1.,0xF5D79B);
        if(I==0){
            const auto Q=P+FVector(-.664,.597,1.064);
            Objects.Rod(Zinc,Q,Q+Lift(.056),.166,.152,9,Iron);
            Objects.Rod(Zinc,Q+Lift(.059),Q+Lift(.551),.196,.181,10,Ink(0xAB7849));
            Objects.Rod(Zinc,Q+Lift(.554),Q+Lift(.63),.21,.151,9,Iron);
            Objects.Rod(Zinc,Q+Lift(.63),Q+Lift(.704),.048,.052,7,WoodTrim);
            Objects.Rod(Zinc,Q+FVector(0,.156,.208),Q+FVector(.119,.279,.198),.026,.031,7,Iron);
            for(int J=0;J<5;J++){
                const auto A=P+FVector(.177*J-.22,.646,1.064);
                Objects.Rod(Glass,A,A+Lift(.145),.052,.059,8,Ink(0x9A5524));
                Objects.Rod(Zinc,A,A+Lift(.069),.058,.064,8,Iron);
                Objects.Rod(Zinc,A+FVector(.055,0,.034),A+FVector(.098,0,.093),.013,.018,6,Iron);
            }
        }else if(I==1){
            for(int J=0;J<19;J++){
                constexpr uint32 Covers[]={0x6E8253,0x935344,0x577585,0x926941};
                const auto A=P+FVector(.087*J-.751,.65,1.064);
                const double Tall=.333+.056*((J*3+1)%4);
                Objects.Box(Canvas,A+Lift(Tall*.5),{.084,.229,Tall},Ink(Covers[J%4]));
                Objects.Box(Paper,A+Lift(Tall+.004),{.064,.215,.014},Ivory);
                for(double Z:{.131,.18})Objects.Box(Oxide,A+FVector(0,.123,Z),{.062,.019,.016},Ivory);
            }
        }else{
            for(int J=0;J<3;J++){
                const auto A=P+FVector(.506*J-.506,.594,1.174);
                Objects.Box(Zinc,A,{.362,.194,.217},Iron);
                Objects.Box(Oxide,A+Lift(.125),{.127,.117,.059},Ivory);
                Objects.Rod(Oxide,A,A+FVector(0,.191,0),.089,.078,11,Ink(0x272927));
                Objects.Rod(Glass,A+FVector(0,.191,0),A+FVector(0,.205,0),.064,.054,10,Ink(0x789BA0));
            }
        }
    }
    Emit(Stalls)->SetCullDistance(13400.f);
    Emit(Objects)->SetCullDistance(4400.f);
}
void BuildPosad(){
    ShopWindows();NeighbourTVs();
    OrbitFacade();ServiceTunnel();ParcelStation();MillFloor();
    CoolingYard();IceTown();EveningCourt();CourtyardLife();
    // A small holiday programme replaces channel two's colour bars.
    FBatch HolidayCard;
    const auto T=Foot(28.111,55.4,7.19);
    HolidayCard.Box(Glass,T,{.014,1.049,.621},Ink(0x2D4759));
    HolidayCard.Box(Glass,T-Lift(.244),{.019,1.046,.129},Ink(0xC4D8D6));
    for(int I=0;I<5;I++){
        const auto A=T+FVector(-.018,.273,-.175+.077*I);
        const auto U=FVector(0,.204-.035*I,0);
        HolidayCard.Face(Glass,A-U,A+U,A+Lift(.164),{-1,0,0},Ink(I%2?0x457A5F:0x4C8D6C));
        HolidayCard.Box(Glass,A+FVector(-.009,.069*FMath::Cos(3.*I),.013),{.009,.031,.023},Ink(0xFFBD6A));
    }
    HolidayCard.Box(Glass,T+FVector(-.032,.273,.259),{.009,.057,.061},Ink(0xFF5743));
    StreetType(HolidayCard,TEXT("С НОВЫМ"),T+FVector(-.021,-.207,.099),.527,.106,1.,0xFFE6A5,Glass,true);
    StreetType(HolidayCard,TEXT("ГОДОМ"),T+FVector(-.021,-.207,-.064),.488,.118,1.,0xFFCB7A,Glass,true);
    NewPosad.Special=CityLightMesh(HolidayCard,4100.f);
}

void UpdatePosad(const JPtr& State){
    const auto District=Obj(State,TEXT("town")),Avatar=Obj(State,TEXT("player"));
    const double X=Num(Avatar,TEXT("x")),Y=Num(Avatar,TEXT("z")),Time=Num(State,TEXT("elapsed"));
    const bool Supply=!DistrictOutage(Time),Celebrating=Flag(Obj(State,TEXT("settings")),TEXT("newYear"));
    auto Show=[](USceneComponent* Part,bool Visible){
        if(Part&&Part->IsVisible()!=Visible)Part->SetVisibility(Visible,true);
    };
    auto Near=[&](double A,double D,double Radius){return FMath::Square(X-A)+FMath::Square(Y-D)<FMath::Square(Radius);};
    const auto& Cabins=Array(District,TEXT("lifts"));
    const auto& Seats=Array(District,TEXT("swings"));
    for(int I=0;I<2;++I){
        auto& Rig=NewPosad.Lifts[I];
        const bool Here=I<Cabins.Num()&&Near(I?391.:333.,-116.,59.);
        if(Here){
            const auto Cab=Cabins[I]->AsObject();
            MoveCarriage(Rig,Num(Cab,TEXT("level")),Num(Cab,TEXT("opened")));
        }
        Show(Rig.Bulb,Here&&Supply&&Near(I?391.:333.,-116.,10.));
        if(I<Seats.Num()&&Near(I?398.:340.,-88.,114.)&&NewPosad.Rockers[I]){
            const double A=Num(Seats[I]->AsObject(),TEXT("angle"));
            if(FMath::Abs(A-NewPosad.SwingAngle[I])>.0001){
                NewPosad.SwingAngle[I]=A;
                NewPosad.Rockers[I]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(A),0,0));
            }
        }
        Show(NewPosad.Festoon[I],Supply&&Celebrating&&FMath::Fmod(Time+I*.71,2.4)>.52);
    }
    Show(NewPosad.Special,Supply&&Celebrating&&Flag(District,TEXT("tv"))&&Num(District,TEXT("channel"))==1);
    Show(NewPosad.WinterSpires,Winter);
    const bool Cinema=Supply&&Near(438.7,-99.3,25.)&&Flag(District,TEXT("movie"));
    const int FrameNo=int(FMath::Fmod(FMath::Max(0.,Time-Num(District,TEXT("reelStart")))*7.,4.));
    const int PCs=int(Num(District,TEXT("terminals")));
    for(int I=0;I<4;++I){
        Show(NewPosad.Terminals[I],Supply&&(PCs&(1<<I))!=0);
        Show(NewPosad.Film[I],Cinema&&FrameNo==I);
    }
    const bool InLiftLobby=Supply&&(Near(333.,-113.,3.7)||Near(391.,-113.,3.7))&&!Flag(Avatar,TEXT("inCabin"));
    if(InLiftLobby&&NewPosad.Landing){
        const auto LandingPosition=Foot(X>360.?391.:333.,-113.1,2.38+Num(Avatar,TEXT("lift")));
        if((LandingPosition-NewPosad.LastLanding).SizeSquared()>.0001){
            NewPosad.LastLanding=LandingPosition;
            NewPosad.Landing->SetRelativeLocation(Unreal(LandingPosition)*100.);
        }
    }
    Show(NewPosad.Landing,InLiftLobby);
    Show(NewPosad.Passage,Str(Avatar,TEXT("flat"))==TEXT("passage"));
    Show(NewPosad.Hall,Supply&&Near(453.,-100.,24.));
    Show(NewPosad.TerminalsLight,Supply&&Near(442.,-104.,14.));
    for(int I=0;I<2;I++)Show(NewPosad.PoolLight[I],Supply&&Near(463.,I?-98.:-104.,10.4));
    const double Hour=Num(State,TEXT("hour"));
    for(int I=0;I<3;I++){
        const double Programme=FMath::Fmod(Time+I*3.93,15.92);
        const bool Watching=Hour>17.3+I*.37||Hour<1.6-I*.38;
        Show(NewPosad.Televisions[I],Supply&&Watching&&Programme>.36&&!(Programme>7.44&&Programme<7.79));
    }
    Show(NewPosad.Video,Cinema);Show(NewPosad.Shop,Supply&&Near(485.,-100.,19.));
    const bool On=Supply&&Flag(District,TEXT("shops"));
    Show(NewPosad.KilnGlow,On);Show(NewPosad.Forge,On&&Near(-360.,990.,46.));
    if(NewPosad.YardBall&&Near(486.,-117.,76.)){
        const auto Ball=Obj(District,TEXT("streetBall"));
        if(Ball){
            const auto Centre=Foot(Num(Ball,TEXT("x")),Num(Ball,TEXT("z")),Num(Ball,TEXT("h"))+.033);
            if((Centre-NewPosad.LastBall).SizeSquared()>.000001){
                NewPosad.LastBall=Centre;
                NewPosad.YardBall->SetRelativeLocation(Unreal(Centre)*100.);
                NewPosad.YardBall->SetRelativeRotation(FRotator(FMath::Fmod(Time*Num(Ball,TEXT("spin"))*194.,360.),0,0));
            }
        }
    }
    // Sharing six cached wisps per tower lets the skyline read from the
    // main road. Keep updates local and only sample the height once.
    if(!Near(-123.,-138.,984.)||Time<NewPosad.NextSteam)return;
    NewPosad.NextSteam=Time+(Near(-123.,-138.,134.)?.04:.154);
    for(int I=0;I<2;++I){
        const auto Source=Foot(I?-115.:-132.,-138.,38.23);
        for(int J=0;J<6;++J)if(auto* Mist=NewPosad.Vapour[I][J]){
            const double T=FMath::Fmod(Time*.062+I*.082+J/6.,1.);
            const double Size=(1.03+1.57*T)*(1.-Ease(.72,1.,T));
            const auto Position=Source+FVector(31.*T*T,1.94*FMath::Sin(3.38*T+I),24.7*T);
            Mist->SetRelativeLocation(Unreal(Position)*100.);
            Mist->SetRelativeScale3D(FVector(Size,Size,Size));
        }
    }
}
