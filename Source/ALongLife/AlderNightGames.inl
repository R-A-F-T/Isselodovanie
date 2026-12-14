// Build each set only when first approached. Movers retain their mesh and
// material for the entire session, with bounded pools for the public room.
UProceduralMeshComponent* BuildSofaSled(){
    FBatch B;
    FLeisureSet A{B,FVector::ZeroVector};
    A.Block(Board,0,0,.135,1.77,.68,.19,0x56372B);
    A.Block(Canvas,0,.28,.52,1.76,.17,.72,0x704638);
    for(double Side:{-1.,1.}){
        A.Pipe(Zinc,{Side*.64,.42,.056},{Side*.64,-.42,.056},.043,0x777677);
        A.Pipe(Zinc,{Side*.64,-.42,.056},{Side*.64,-.48,.13},.043,0x777677);
        A.Pipe(Canvas,{Side*.82,.23,.51},{Side*.82,-.38,.49},.114,0x874737,12);
        A.Block(Canvas,Side*.82,-.05,.34,.18,.61,.27,0x7B3A2C);
        A.Pipe(Canvas,{Side*.68,-.34,.16},{0,-.54,.12},.013,0xCF9540);
        A.Block(Canvas,Side*.355,-.092,.32,.69,.58,.18,0x9E5945);
        A.Block(Canvas,Side*.355,.18,.64,.69,.12,.43,0xA05D4D);
        for(int I=-3;I<=3;++I){
            A.Block(Canvas,Side*.355+I*.086,.112,.643,.009,.013,.412,0xCE8862);
            A.Block(Canvas,Side*.355+I*.086,-.111,.412,.009,.52,.008,0xCC855D);
        }
        for(int I=-1;I<=1;++I)A.Pipe(Board,{Side*.355+I*.20,.104,.615},{Side*.355+I*.20,.116,.615},.016,0x512F25);
    }
    return LeisureMesh(B);
}
UProceduralMeshComponent* NightClubToys(const FVector& Origin){
    FBatch B;
    FLeisureSet A{B,Origin};
    constexpr uint32 Paint=0x304E57,Red=0xCE5135,Blue=0x1F759C,Trim=0xB7BAB4;
    // The full-size puck table has open mouths at both ends.
    for(double X:{-.51,.51})for(double Y:{-.91,.91}){
        A.Block(Oxide,X,Y,.35,.146,.146,.69,Paint);
        A.Block(Canvas,X,Y,.041,.184,.184,.082,0x212321);
        A.Block(Zinc,X,Y,.44,.155,.155,.055,Trim);
    }
    A.Block(Oxide,0,0,.734,1.35,2.22,.264,Paint);
    A.Block(Paper,0,0,.866,1.25,2.14,.02,0xE2E9D7);
    for(double Side:{-1.,1.}){
        const uint32 C=Side>0?Red:Blue;
        A.Block(Canvas,Side*.65,0,.89,.074,2.22,.085,0x243336);
        A.Block(Zinc,Side*.65,0,.938,.075,2.22,.016,Trim);
        A.Block(Paper,Side*.68,0,.74,.012,2.18,.068,0xD39C3D);
        A.Block(Oxide,0,Side*1.117,.737,.44,.042,.154,0x151F23);
        A.Block(Zinc,0,Side*1.17,.648,.49,.136,.042,Trim);
        A.Block(Paper,0,Side*.64,.879,1.19,.015,.003,C);
        for(double K:{-.432,.432})A.Block(Oxide,K,Side*1.078,.9,.389,.072,.077,C);
        for(double K:{-.38,.38})A.Band(Paper,{K,Side*.49,.88},.119,.0054,C,16);
        A.Band(Paper,{0,Side*.76,.88},.206,.006,C,20);
    }
    A.Block(Paper,0,0,.879,1.21,.016,.004,Red);
    A.Band(Paper,{0,0,.88},.188,.0056,Red,20);
    for(int I=-8;I<=8;++I)for(int J=-15;J<=15;++J)
        A.Block(Paper,.067*I,.065*J,.878,.005,.005,.002,0x516468);
    // Laminated sides, vent slots, coin return, gate restrictor and ball-top stick.
    A.Block(Oxide,3,-3.8,.78,.74,.66,1.51,0x1C2729);
    A.Block(Canvas,3,-3.444,1.37,.717,.102,.626,0x0B1819);
    A.Block(Glass,3,-3.382,1.36,.62,.015,.478,0x1C332F);
    A.Block(Oxide,3,-3.75,1.741,.785,.70,.18,0x284C50);
    A.Block(Glass,3,-3.385,1.743,.709,.032,.124,0xE5A742);
    for(int I=0;I<12;++I)A.Block(Oxide,2.717+.05*I,-3.361,1.74+.02*FMath::Sin(I*1.5),.05,.016,.038,0x385F36);
    A.Block(Board,3,-3.38,.996,.76,.319,.082,0x713C2C);
    A.Block(Zinc,3,-3.38,1.043,.74,.318,.021,0xBAA067);
    for(double Side:{-1.,1.}){
        A.Block(Board,3+.381*Side,-3.799,.956,.047,.72,1.82,0x603422);
        A.Block(Oxide,3+.381*Side,-3.432,.944,.048,.032,1.85,Red);
        for(int I=0;I<2;++I)A.Pipe(Canvas,{3.193+.069*Side,-3.32-I*.086,1.058},{3.193+.069*Side,-3.32-I*.086,1.087},.032,I?Blue:Red,10);
    }
    A.Pipe(Canvas,{2.812,-3.32,1.059},{2.812,-3.32,1.073},.058,0x151815);
    A.Pipe(Zinc,{2.812,-3.32,1.068},{2.812,-3.32,1.153},.009,Trim);
    B.Blob(Oxide,Origin+FVector(2.812,-3.32,1.159),{.032,.032,.032},Ink(Red),10,6,0);
    A.Block(Zinc,3,-3.448,.67,.196,.053,.346,0x414A45);
    A.Block(Canvas,3,-3.415,.736,.012,.021,.086,0x080D0D);
    A.Block(Glass,3,-3.414,.586,.071,.02,.026,Red);
    for(int I=0;I<7;++I)A.Block(Canvas,3,-3.462,.1+.04*I,.51,.023,.013,0x0B1212);
    // A microphone with a metal grille and cable leading to a carpeted speaker.
    const FVector Mic(5,-1.1,0);
    A.Pipe(Canvas,Mic,Mic+Lift(.038),.217,0x202728,18);
    A.Pipe(Zinc,Mic+Lift(.028),Mic+Lift(1.37),.017,Trim);
    A.Pipe(Canvas,Mic+Lift(.83),Mic+Lift(.957),.025,0x29302E);
    A.Pipe(Canvas,Mic+FVector(0,-.092,1.31),Mic+FVector(0,.134,1.42),.023,0x202326);
    B.Blob(Zinc,Origin+Mic+FVector(0,.165,1.435),{.044,.061,.044},Ink(Trim),10,7,0);
    for(int I=0;I<6;++I)A.Pipe(Canvas,Mic+FVector(.045*FMath::Sin(static_cast<double>(I)),-.08,1.31-I*.212),
        Mic+FVector(.045*FMath::Sin(static_cast<double>(I+1)),-.08,1.31-(I+1)*.212),.006,0x292023);
    A.Pipe(Canvas,Mic+FVector(0,-.08,.038),{6,-1.4,.035},.008,0x202123);
    A.Block(Canvas,6,-1.4,.445,.515,.43,.854,0x1B2227);
    for(double Height:{.264,.647}){
        A.Pipe(Zinc,{6,-1.194,Height},{6,-1.162,Height},.181,0x665D53,18);
        A.Pipe(Canvas,{6,-1.165,Height},{6,-1.151,Height},.155,0x242829,18);
        A.Pipe(Canvas,{6,-1.152,Height},{6,-1.144,Height},.068,0x413F39,12);
    }
    return LeisureMesh(B,6800.);
}
UProceduralMeshComponent* DartboardAndLane(double H,double Lane){
    FBatch B;
    const FVector Core(-111.759,66.75,H+1.6);
    B.Rod(Board,Core-FVector(.063,0,0),Core,.343,.343,36,Ink(0x302421));
    auto Edge=[&](double Radius,int I,double Along){
        const double A=(I-.5)*.314159265359;
        return Core+FVector(Along,Radius*FMath::Sin(A),Radius*FMath::Cos(A));
    };
    constexpr double Bands[]={.036,.14,.156,.251,.27,.325};
    for(int I=0;I<20;++I){
        for(int J=0;J<5;++J){
            const auto Shade=Ink(J==4?0x302D2A:J%2?(I%2?0x347D52:0xBE4935):(I%2?0xD3CAAB:0x24282A));
            B.Quad(Canvas,Edge(Bands[J],I,.008),Edge(Bands[J+1],I,.008),Edge(Bands[J+1],I+1,.008),Edge(Bands[J],I+1,.008),{1,0,0},Shade);
        }
        B.Rod(Zinc,Edge(.036,I,.009),Edge(.27,I,.009),.0014,.0014,4,Ink(0xAAAC9D));
        B.Rod(Zinc,Edge(.284,I,.009),Edge(.296,I,.009),.002,.002,4,Ink(0xEADDBE));
    }
    B.Rod(Canvas,Core,Core+FVector(.017,0,0),.04,.04,20,Ink(0x427D50));
    B.Rod(Canvas,Core,Core+FVector(.019,0,0),.017,.017,16,Ink(0xBF4F37));
    B.Box(Paper,{-109.43,66.75,H+.052},{.048,1.39,.009},Ink(0xE2B854));
    B.Box(Paper,{-121.,67.37,Lane+.027},{1.45,.074,.012},Ink(0xDFB876));
    for(double K:{-.91,.91}){
        B.Box(Board,{-121.+K,64.7,Lane+.064},{.054,5.25,.126},Ink(0x81573A));
        for(int J=0;J<9;J++)B.Box(Paper,{-121.+K,62.43+.547*J,Lane+.132},{.05,.119,.008},Ink(0xDAA454));
    }
    return LeisureMesh(B,6100.);
}
// A single material per package keeps the update cost bounded. Only
// rebuild if a bottle breaks or another layer of icing slides off.
void NightCargo(FBatch& B,bool bCrate,int Remaining){
    B.Box(Canvas,{0,0,.009},{.357,.322,.016},Ink(bCrate?0x603E2D:0xF5D79C));
    if(bCrate){
        for(double K:{-1.,1.}){
            for(double Level:{.045,.121}){
                B.Box(Canvas,{K*.175,0,Level},{.012,.326,.047},Ink(0x875B3D));
                B.Box(Canvas,{0,K*.157,Level},{.342,.012,.047},Ink(0xA57A52));
            }
            for(double End:{-1.,1.})B.Box(Canvas,{K*.161,End*.145,.085},{.015,.014,.151},Ink(0x5E3E2C));
        }
        for(int I=0;I<12;++I){
            const int Slot=I*5%12;
            const double X=.078*((Slot%4)-1.5),Y=.089*((Slot/4)-1.);
            if(I>=Remaining){
                B.Rod(Canvas,{X,Y,.015},{X,Y,.042},.032,.03,6,Ink(0x373D1E));
                B.Box(Canvas,{X+.011,Y-.018,.049},{.022,.005,.041},Ink(0x70784B));
                continue;
            }
            const auto Brown=Ink(I%2?0x462B1E:0x354223);
            B.Rod(Canvas,{X,Y,.017},{X,Y,.183},.031,.031,9,Brown);
            B.Rod(Canvas,{X,Y,.108},{X,Y,.162},.032,.032,9,Ink(0xE2B75C));
            B.Rod(Canvas,{X,Y,.132},{X,Y,.144},.033,.033,9,Ink(0x903A2C));
            B.Rod(Canvas,{X,Y,.183},{X,Y,.211},.031,.013,9,Brown);
            B.Rod(Canvas,{X,Y,.211},{X,Y,.264},.013,.011,9,Brown);
            B.Rod(Canvas,{X,Y,.26},{X,Y,.269},.014,.014,9,Ink(0xECBD55));
        }
        return;
    }
    const double Crushed=(10.-Remaining)*.1,Height=.021*(1.-.69*Crushed);
    const auto Offset=[&](int N){return FVector(.009*N*Crushed,.004*N*Crushed,.017+N*Height);};
    for(int I=0;I<6;++I)
        B.Rod(Canvas,Offset(I),Offset(I+1),.124,.124,20,Ink(I%2?0xF9DEC1:0x7B4031));
    for(int I=0;I<12;++I){
        const double T=I*.52359878;
        const auto Point=Offset(6)+FVector(.098*FMath::Cos(T),.098*FMath::Sin(T),0.);
        B.Blob(Canvas,Point,{.021,.021,.014},Ink(0xFFEEE1),7,4,0.);
        if(!(I%2))B.Blob(Canvas,Point+FVector(0,0,.017),{.012,.012,.013},Ink(0x9E282E),7,4,0.);
    }
}

void NightPlay(const JPtr& State,const JPtr& Data,double East,double South,double Time){
    auto& A=SnowGames.Toys;
    const auto Game=Obj(Data,TEXT("party"));
    if(!Game)return;
    const auto Spot=[&](double E,double S,double H=0.){
        return FVector(E,S,Owner->GroundAt(-100.*S,100.*E)*.01+H);
    };
    const auto Near=[&](double X,double Z,double D){return FMath::Abs(East-X)<D&&FMath::Abs(South-Z)<D;};
    const auto Toggle=[](UProceduralMeshComponent* M,bool Show){if(M)M->SetHiddenInGame(!Show);};
    auto Refresh=[&](UProceduralMeshComponent*& M,const FBatch& B){
        if(!M)M=LeisureMesh(B,9500.);
        else B.Install(M,[this](int Index)->UMaterialInterface*{return Palette[Index].M;});
        M->SetHiddenInGame(false);
    };
    const bool InClub=Near(453,-101,54.),InGarage=Near(-115,65,41.);
    const auto IceMatch=Obj(Game,TEXT("air")),Snake=Obj(Game,TEXT("snake"));
    if(InClub&&!A.Club)A.Club=NightClubToys(Spot(451,-101,.025));
    Toggle(A.Club,InClub);
    Toggle(A.Screen,InClub);
    if(!InClub)for(auto* M:A.Paddles)Toggle(M,false);
    if(InClub){
        const auto Origin=Spot(451,-101,.025);
        // A 12 by 9 dot CRT updates once per snake step.
        const auto& Segments=Array(Snake,TEXT("body"));
        const int Head=Segments.IsEmpty()?-1:int(Segments[0]->AsNumber());
        if(Head!=A.LastHead){
            FBatch B;
            auto Dot=[&](int N,uint32 Colour){
                B.Box(Glass,Origin+FVector(2.727+.0496*(N%12),-3.368,1.56-.05*(N/12)),
                    {.042,.011,.043},Ink(Colour));
            };
            if(Head<0){for(int I=0;I<9;++I)Dot(48+I+1-(I==3||I==4?12:0),0x92CD56);Dot(58,0xE96C43);}
            else{
                for(int I=0;I<Segments.Num();++I)Dot(int(Segments[I]->AsNumber()),I?0x92CD56:0xC8F988);
                Dot(int(Num(Snake,TEXT("food"))),0xF24D3A);
            }
            Refresh(A.Screen,B);A.LastHead=Head;
        }
        for(int I=0;I<3;++I){
            auto*& M=A.Paddles[I];
            const bool Disc=I==2;
            if(!M){
                FBatch B;
                const auto Tint=Ink(Disc?0x181D22:I?0x3672B2:0xDE5442);
                B.Rod(Canvas,Lift(.002),Lift(.029),Disc?.054:.091,Disc?.054:.091,16,Tint);
                if(!Disc){
                    B.Rod(Canvas,Lift(.023),Lift(.08),.043,.026,10,Tint);
                    B.Blob(Zinc,Lift(.086),{.036,.036,.034},Tint,10,6,.01);
                }
                M=LeisureMesh(B,3400.);
            }
            const auto Bat=Obj(IceMatch,Disc?TEXT("ball"):I?TEXT("blue"):TEXT("red"));
            const FVector Offset(Num(Bat,TEXT("x")),Num(Bat,TEXT("z"),Disc?0.:I?-.76:.76),.884);
            M->SetWorldLocation(Unreal(Origin+Offset)*100.);Toggle(M,true);
        }
    }
    if(InGarage&&!A.Games)A.Games=DartboardAndLane(Spot(-109.,66.75).Z,Spot(-121.,64.).Z);
    const auto Dart=Obj(Game,TEXT("dart")),Orb=Obj(Game,TEXT("ball"));
    Toggle(A.Games,InGarage);
    if(!InGarage||!Dart)Toggle(A.Arrow,false);
    if(!InGarage||!Orb)Toggle(A.Ball,false);
    if(!InGarage)for(auto* M:A.Bottle)Toggle(M,false);
    if(InGarage){
        if(Dart){
            if(!A.Arrow){
                FBatch B;
                B.Rod(Zinc,{0,0,0},{.17,0,.01},.002,.005,6,Ink(0xA9A9A8));
                B.Box(Canvas,{.145,0,.01},{.055,.03,.004},Ink(0xDF703D));
                B.Box(Canvas,{.145,0,.01},{.055,.004,.03},Ink(0xDF703D));
                A.Arrow=LeisureMesh(B,1200.);
            }
            A.Arrow->SetWorldLocation(100.*Unreal(Spot(-111.725,Num(Dart,TEXT("z")),Num(Dart,TEXT("h")))));Toggle(A.Arrow,true);
        }
        const int Knocked=int(Num(Game,TEXT("pins")));
        for(int I=0,K=0;I<4;++I)for(int J=0;J<=I;++J,++K){
            auto*& M=A.Bottle[K];
            if(!M){
                FBatch B;
                const auto Tint=Ink(K%3==1?0x355937:0x6E452A);
                B.Rod(Glass,Lift(.01),Lift(.193),.046,.044,10,Tint);
                B.Rod(Paper,Lift(.06),Lift(.13),.047,.047,10,Ink(K%2?0xC6954A:0xBEB38A));
                B.Rod(Glass,Lift(.19),Lift(.232),.044,.017,10,Tint);
                B.Rod(Glass,Lift(.23),Lift(.297),.017,.017,8,Tint);
                B.Rod(Glass,Lift(.288),Lift(.306),.023,.022,8,Tint);
                M=LeisureMesh(B,2600.);
            }
            const bool Down=(Knocked&(1<<K))!=0;
            const auto Base=Spot(-121.+(J-I*.5)*.255,62.7-I*.23,Down?.065:.01);
            M->SetWorldLocationAndRotation(Unreal(Base)*100.,FRotator(Down?87.:0.,Down?31.*K:0.,0.).Quaternion());Toggle(M,true);
        }
        if(Orb){
            if(!A.Ball){
                FBatch B;B.Blob(Canvas,FVector::ZeroVector,{.145,.145,.145},Ink(0x465888),12,8,.01);
                A.Ball=LeisureMesh(B,2500.);
            }
            A.Ball->SetWorldLocation(100.*Unreal(Spot(Num(Orb,TEXT("x")),Num(Orb,TEXT("z")),.15)));Toggle(A.Ball,true);
        }
    }
    // Course gates are paired flexible flags. Geometry updates on placement
    // or removal only, while a two-colour cone singles out the next gate.
    const auto& Gates=Array(Game,TEXT("tags"));
    const int GateCount=FMath::Min(16,Gates.Num());
    for(int I=0;I<16;++I){
        auto*& M=A.Arch[I];
        if(I>=GateCount){Toggle(M,false);continue;}
        const auto Tag=Gates[I]->AsObject();
        const double X=Num(Tag,TEXT("x")),Z=Num(Tag,TEXT("z"));
        if(!Near(X,Z,132.)){Toggle(M,false);continue;}
        if(!M){
            FBatch B;
            FLeisureSet S{B,FVector::ZeroVector};
            for(double K:{-1.,1.}){
                const double Side=K*2.7;
                S.Block(Zinc,Side,0,.042,.38,.38,.084,0x353433);
                S.Pipe(Zinc,{Side,0,.071},{Side,0,1.94},.023,0xBBBBB2);
                for(int J=0;J<6;J++)S.Pipe(Canvas,{Side,0,.125+J*.21},{Side,0,.24+J*.21},.025,0xC7592B);
                S.Block(Canvas,Side+.23*K,0,1.66,.47,.02,.57,I%2?0x487496:0xAF482D);
                S.Block(Paper,Side+.23*K,0,1.66,.36,.025,.086,0xF5E9CA);
            }
            M=LeisureMesh(B,13000.);
        }
        Toggle(M,true);M->SetWorldLocationAndRotation(Unreal(Spot(X,Z))*100.,FRotator(0.,FMath::RadiansToDegrees(Num(Tag,TEXT("heading"))),0.).Quaternion());
    }
    const auto& Holes=Array(Game,TEXT("holes"));
    for(int I=0;I<8;++I){
        auto*& M=A.Hole[I];
        if(!Winter||I>=Holes.Num()){Toggle(M,false);continue;}
        const auto Hole=Holes[I]->AsObject();
        const double X=Num(Hole,TEXT("x")),Z=Num(Hole,TEXT("z"));
        if(!Near(X,Z,25.)){Toggle(M,false);continue;}
        if(!M){
            FBatch B;
            B.Rod(Canvas,Lift(.016),Lift(.029),.141,.135,17,Ink(0x1C3342));
            B.Rod(Ice,Lift(.028),Lift(.032),.123,.122,17,Ink(0x285065));
            for(int J=0;J<21;++J){
                const double T=J*.2992;
                B.Blob(Ice,{.156*FMath::Cos(T),.156*FMath::Sin(T),.036},
                    {.035,.032,.018+.012*(J%3)},Ink(J%2?0xB7D1DC:0x8FA9B9),6,4,.09);
            }
            B.Box(Board,{-.214,.189,.036},{.08,.32,.034},Ink(0xAB784B),.41);
            B.Rod(Oxide,{-.214,.189,.052},{-.214,.189,.225},.015,.01,8,Ink(0xC78436));
            M=LeisureMesh(B,2500.);
        }
        Toggle(M,true);M->SetWorldLocation(Unreal(Spot(X,Z))*100.);
    }
    const auto Player=Obj(State,TEXT("player")),Activity=Obj(Player,TEXT("party"));
    const FString Active=Str(Activity,TEXT("kind"));
    const bool Fishing=Active==TEXT("bite");
    if(!Fishing)Toggle(A.Rod,false);
    if(Fishing){
        if(!A.Rod){
            FBatch B;
            B.Rod(Board,{0,0,0},{0,-.17,.032},.021,.021,9,Ink(0xD29A65));
            B.Rod(Canvas,{0,-.17,.032},{0,-.54,-.061},.012,.003,7,Ink(0x272D31));
            B.Rod(Zinc,{-.026,-.175,.044},{.026,-.175,.044},.045,.045,10,Ink(0xAEAFAA));
            B.Rod(Oxide,{0,-.546,-.08},{0,-.553,-.022},.011,.005,7,Ink(0xE45732));
            B.Rod(Canvas,{0,-.54,-.06},{0,-.54,-.96},.002,.002,4,Ink(0x263336));
            A.Rod=LeisureMesh(B,800.);
        }
        const double Bite=Time>Num(Activity,TEXT("when"))?-7.+4.*FMath::Sin(Time*23.):0.;
        const double Heading=Num(Player,TEXT("heading"));
        const auto Tip=Spot(East+.21*FMath::Sin(Heading),South-.21*FMath::Cos(Heading),.94);
        Toggle(A.Rod,true);A.Rod->SetWorldLocationAndRotation(Unreal(Tip)*100.,FRotator(Bite,FMath::RadiansToDegrees(Heading),0.).Quaternion());
    }
    bool bSpraying=false;
    auto Spray=[&](const JPtr& Person){
        if(Num(Person,TEXT("spray"))<=Time)return;
        if(!A.Wash){
            FBatch B;
            B.Rod(Zinc,{0,0,0},{0,-.39,.015},.025,.016,8,Ink(0xD39B25));
            B.Rod(Canvas,{0,0,-.15},{0,-.054,0},.027,.023,7,Ink(0x24242B));
            for(int I=0;I<14;++I){
                const double T=I*.4488;
                B.Rod(Water,{0,-.38,0},{FMath::Cos(T)*.23,-4.8,FMath::Sin(T)*.19-.55},.005,.014,4,Ink(0xA7CFD3));
            }
            A.Wash=LeisureMesh(B,3400.);
        }
        const double T=Num(Person,TEXT("heading"));
        const auto Nozzle=Spot(Num(Person,TEXT("x"))+.4*FMath::Sin(T),Num(Person,TEXT("z"))-.4*FMath::Cos(T),1.024);
        bSpraying=true;Toggle(A.Wash,true);A.Wash->SetWorldLocationAndRotation(Unreal(Nozzle)*100.,
            FRotator(.44*FMath::Cos(Time*29.),FMath::RadiansToDegrees(T),1.4*Time).Quaternion());
    };
    Spray(Player);for(const auto& Peer:Array(State,TEXT("friends")))Spray(Obj(Peer->AsObject(),TEXT("player")));
    if(!bSpraying)Toggle(A.Wash,false);
    // Only the participant sees the marked parking target. Jump ramps
    // appear while a session is active, keeping the 402 m strip clear.
    bool bTargetShown=false,bRampShown=false;
    const auto Driver=Str(Player,TEXT("id"));
    int Packages=0;
    for(const auto& Part:Array(Game,TEXT("jobs"))){
        const auto J=Part->AsObject();
        const FString Type=Str(J,TEXT("kind"));
        if(Type==TEXT("jump")&&Near(294,-147,138.)){
            if(!A.Ramp){
                FBatch B;
                const auto P=Spot(291.,-147.,.017);
                auto Deck=[&](double X,double Y){return P+FVector(X,Y,.18*X);};
                B.Quad(Board,Deck(0,-2.05),Deck(6,-2.05),Deck(6,2.05),Deck(0,2.05),FVector::UpVector,Ink(0x917455));
                for(int I=0;I<24;++I){
                    const double X=.24+I*.25;
                    B.Rod(Zinc,Deck(X,-2.05),Deck(X,2.05),.012,.012,4,Ink(0x5C5249));
                }
                for(double Y:{-2.,0.,2.})for(int I=1;I<=6;++I){
                    B.Rod(Board,P+FVector(I,Y,0),Deck(I,Y),.068,.068,5,Ink(0x735A43));
                    B.Rod(Oxide,Deck(I-1,Y),Deck(I,Y),.054,.054,5,Ink(I%2?0xE2B652:0x3B3533));
                }
                A.Ramp=LeisureMesh(B,14500.);
            }
            bRampShown=true;Toggle(A.Ramp,true);
        }
        const bool bCrate=Type==TEXT("beer");
        if(Packages<4&&(bCrate||Type==TEXT("cake"))){
            const auto* Rig=Rigs.Find(Str(J,TEXT("car")));
            if(Rig&&Near(Num(J,TEXT("east")),Num(J,TEXT("south")),28.)){
                const auto& Transform=Rig->Root->GetComponentTransform();
                const auto Fit=CabinLayout(Rig->Model);
                const int I=Packages++,Remaining=int(Num(J,TEXT("score")))/(bCrate?1:10);
                const int Code=(bCrate?100:1)+Remaining;
                auto*& M=A.Delivery[I];
                if(A.Contents[I]!=Code){
                    FBatch B;
                    NightCargo(B,bCrate,Remaining);
                    Refresh(M,B);
                    A.Contents[I]=Code;
                }
                const FVector Where=Flag(J,TEXT("roof"))?FVector(Fit.Eye.X,0.,Fit.Roof+1.):
                    FVector(Fit.Eye.X+10.,-Fit.Eye.Y,Fit.Cushion()+2.);
                M->SetWorldLocationAndRotation(Transform.TransformPosition(Where),Transform.GetRotation());
                Toggle(M,true);
            }
        }
        if(Str(J,TEXT("id"))!=Driver)continue;
        const auto Target=Obj(J,TEXT("finish"));
        if(!Target||Type==TEXT("jump")||Type==TEXT("route"))continue;
        const double X=Num(Target,TEXT("x")),Z=Num(Target,TEXT("z"));
        if(!Near(X,Z,90.))continue;
        if(!A.Target){
            FBatch B;
            for(double S:{-1.,1.})for(double Y:{-1.,1.}){
                B.Box(Paper,{S*1.36,Y*2.28,.045},{.114,1.056,.009},Ink(0xEABD49));
                B.Box(Paper,{S*.93,Y*2.78,.045},{.926,.106,.009},Ink(0xEABD49));
                B.Rod(Canvas,{S*1.57,Y*2.94,.035},{S*1.57,Y*2.94,.412},.141,.042,10,Ink(0xE76D2D));
                B.Rod(Paper,{S*1.57,Y*2.94,.209},{S*1.57,Y*2.94,.303},.102,.083,10,Ink(0xFFF9E3));
            }
            A.Target=LeisureMesh(B,10000.);
        }
        bTargetShown=true;Toggle(A.Target,true);A.Target->SetWorldLocationAndRotation(100.*Unreal(Spot(X,Z)),FRotator(0.,FMath::RadiansToDegrees(Num(J,TEXT("heading"))),0.).Quaternion());
    }
    if(!bTargetShown)Toggle(A.Target,false);
    if(!bRampShown)Toggle(A.Ramp,false);
    for(int I=Packages;I<4;++I)Toggle(A.Delivery[I],false);
    int Drawn=0,AshCount=0;
    for(const auto& Value:Array(State,TEXT("vehicles"))){
        const auto Car=Value->AsObject();
        const int Doodle=int(Num(Car,TEXT("doodle")));
        const bool Dirty=Num(Car,TEXT("ashStains"))>0.;
        if((!Doodle&&!Dirty)||!Near(Num(Car,TEXT("x")),Num(Car,TEXT("z")),15.))continue;
        const auto* Rig=Rigs.Find(Str(Car,TEXT("id")));if(!Rig)continue;
        const auto Fit=CabinLayout(Rig->Model);
        const auto& Transform=Rig->Root->GetComponentTransform();
        if(Doodle&&Drawn<8&&Winter){
            const int I=Drawn++;
            auto*& M=A.HoodArt[I];
            const int Pattern=Doodle==3?3+int(Num(Car,TEXT("lineId"))):Doodle;
            if(A.Picture[I]!=Pattern){
                FBatch B;
                auto Trace=[&](double T){
                    const double C=FMath::Cos(T),S=FMath::Sin(T);
                    if(Doodle==1)return FVector(.186*C,.186*S,0.);
                    return FVector(.204*S*S*S,-.012*(13.*C-5.*FMath::Cos(2.*T)-2.*FMath::Cos(3.*T)-FMath::Cos(4.*T)),0.);
                };
                if(Doodle==3){
                    FVector Last=FVector::ZeroVector;
                    for(const auto& Segment:Array(Car,TEXT("sketch"))){
                        const auto Mark=Segment->AsObject();
                        const FVector End(Num(Mark,TEXT("x")),Num(Mark,TEXT("z")),0.);
                        if(FVector::DistSquared(Last,End)>.00001)
                            B.Rod(Canvas,Last,End,.012,.012,5,Ink(0x46525C));
                        Last=End;
                    }
                    B.Blob(Canvas,Last,{.018,.018,.009},Ink(0x354352),7,4,0.);
                }else for(int K=0;K<38;++K)B.Rod(Canvas,Trace(.165347*K),Trace(.165347*(K+1)),.013,.013,5,Ink(0x45535A));
                if(Doodle==1)for(double Side:{-1.,1.}){
                    B.Blob(Canvas,{Side*.073,-.044,0.},{.019,.031,.009},Ink(0x41494D),7,4,0.);
                    B.Rod(Canvas,{0,.114,0.},{Side*.104,.062,0.},.013,.013,6,Ink(0x47535B));
                }
                Refresh(M,B);A.Picture[I]=Pattern;
            }
            const double X=.58*Fit.WindBase+.42*Fit.HalfLength;
            M->SetWorldLocationAndRotation(Transform.TransformPosition({X,0.,Fit.WindHeight+1.5}),Transform.GetRotation());
            Toggle(M,true);
        }
        if(Dirty&&AshCount<4){
            auto*& M=A.Ash[AshCount++];
            if(!M){
                FBatch B;
                for(int I=0;I<22;++I)B.Box(Canvas,{.088*FMath::Sin(4.7*I),.065*FMath::Cos(1.7*I),0.},
                    {.004,.007,.003},Ink(I%3?0xCDBFAE:0x544B45));
                M=LeisureMesh(B,880.);
            }
            M->SetWorldLocationAndRotation(Transform.TransformPosition({Fit.Eye.X+12.,Fit.Eye.Y,Fit.Cushion()+1.}),Transform.GetRotation());
            Toggle(M,true);
        }
    }
    for(int I=Drawn;I<8;++I)Toggle(A.HoodArt[I],false);
    for(int I=AshCount;I<4;++I)Toggle(A.Ash[I],false);
}
