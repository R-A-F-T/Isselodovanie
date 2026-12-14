// The new hill loop shares the road height sampler and visibility grid.
// A handful of moving parts are kept apart from the static roadside props.
UProceduralMeshComponent* PassSignals[2][2]={};
UProceduralMeshComponent* PassExtras[5]={};
void ResetPass(){
    for(auto& Pair:PassSignals)for(auto& Part:Pair)Part=nullptr;
    for(auto& Part:PassExtras)Part=nullptr;
}
static bool ReserveTract(double X,double Y,double M){
    return (FMath::Abs(X+1320.)<=24.+M&&FMath::Abs(Y-33.)<=28.+M)
        ||(FMath::Abs(X+1093.)<=7.+M&&FMath::Abs(Y+1508.)<=5.+M)
        ||(FMath::Abs(X+360.)<=43.+M&&FMath::Abs(Y+1152.)<=23.+M)
        ||(FMath::Abs(X-1726.)<=15.+M&&FMath::Abs(Y+1068.)<=17.+M)
        ||(FMath::Abs(X-816.)<=72.+M&&FMath::Abs(Y-1763.)<=9.+M)
        ||(FMath::Abs(X+1564.)<=5.+M&&FMath::Abs(Y+48.)<44.+M)
        ||(FMath::Abs(X+1564.)<=5.+M&&FMath::Abs(Y+289.)<34.+M)
        ||(FMath::Abs(X-156.)<=12.+M&&FMath::Abs(Y+712.)<20.+M)
        ||(FMath::Abs(X-273.)<=26.+M&&FMath::Abs(Y+17.)<=12.+M);
}
void PassWorks(){
    FBatch Works;
    for(int I=0;I<2;++I){
        const double Sign=I?1.:-1.;
        const auto Root=Foot(816.+Sign*75.,1763.85-5.3*Sign);
        const auto Axis=FVector(Sign,0,0);
        Works.Box(Zinc,Root+Lift(.29),{.71,.68,.57},Ink(0xDB8A22));
        Works.Rod(Zinc,Root,Root+Lift(2.33),.054,.05,6,Ink(0x383B3F));
        Works.Box(Rust,Root+Lift(2.04),{.28,.45,.93},Ink(0x252A2D));
        for(int J=0;J<2;++J){
            const auto Bulb=Root+Lift(J?1.84:2.24)+Axis*.16;
            Works.Box(Rust,Bulb+Lift(.182)+Axis*.1,{.34,.4,.043},Ink(0x172023));
            Works.Rod(Rust,Bulb-Axis*.03,Bulb,.166,.167,12,Ink(0x111618));
            FBatch Lens;
            Lens.Rod(Glass,Bulb,Bulb+Axis*.025,.145,.143,12,Ink(J?0x46FC97:0xFF3D2B));
            PassSignals[I][J]=Emit(Lens);
            PassSignals[I][J]->SetCastShadow(false);
            PassSignals[I][J]->SetCullDistance(19000.f);
        }
        // Approach board and a broken white stop line in each lane.
        const auto BoardRoot=Foot(816.+Sign*83.,1763.87-5.48*Sign);
        Works.Rod(Concrete,BoardRoot,BoardRoot+Lift(1.87),.049,.042,6,Ink(0x7A7A73));
        Works.Box(Oxide,BoardRoot+Lift(1.69),{.06,2.13,.77},Ink(0xAC4425));
        Inscription(TEXT("ОБЪЕЗД"),BoardRoot+Lift(1.69)+Axis*.05,FRotator(0,Sign*90.,0),28.);
        for(int K=0;K<8;++K){
            const double X=816.+Sign*74.,Y=1763.86-Sign*(K+.5)*.436;
            Works.Box(Paper,Foot(X,Y,RoadHeight(X,Y)+.027),{.36,.428,.035},Ink(0xE2D588));
        }
    }
    for(int I=0;I<28;++I){
        const double X=789.+I*2.;
        const auto Q=Foot(X,1761.81,RoadHeight(X,1761.81)+.018);
        Works.Box(Oxide,Q+Lift(.21),{1.93,.36,.48},Ink(I%2?0xBC4D28:0xD4D4C5));
        Works.Box(Oxide,Q+Lift(.54),{1.85,.21,.23},Ink(I%2?0xA34027:0xB6B6A9));
        if(I%4==0){
            Works.Rod(Rust,Q+Lift(.59),Q+Lift(.83),.086,.072,7,Ink(0x36393A));
            Works.Rod(Glass,Q+Lift(.83),Q+Lift(.96),.092,.071,7,Ink(0xFFBC43));
        }
        const auto Centre=Foot(X,1760.6,RoadHeight(X,1760.6)+.02);
        Works.Box(Rock,Centre,{2.,1.61,.11},Ink(0x46392F));
        for(int K=0;K<4;++K){
            const double H=.11+.06*FMath::Sin(I*3.4+K*.87);
            Works.Blob(Rock,Centre+FVector((K-1.5)*.45,FMath::Sin(I*11.+K)*.49,H*.48),{.28,.205,H},Ink(0x7E7567),5,2,.19);
        }
    }
    Emit(Works)->SetCullDistance(23500.f);
}
void PassDacha(){
    FBatch Shell,Fittings,Coals,PassVapour;
    const auto LightWood=Ink(0xB89467),DarkWood=Ink(0x624434),Pale=Ink(0xE5D9BD);
    auto Lodge=[&](double X,double Y,double W,double D,bool Sauna){
        const auto P=Foot(X,Y);
        auto At=[&](double A,double B,double H){return P+FVector(A,B,H);};
        Shell.Box(Concrete,P-Lift(.26),{2.*W,2.*D,.55},Ink(0x676A66));
        const int Count=Sauna?30:45;
        for(int I=0;I<Count;++I){
            const double U=(I+.5)*.2-W;
            Shell.Box(Board,At(U,0,.026),{.195,2.*D,.046},LightWood*float(.88+.04*(I%4)));
        }
        // Corner tails, paired windows and the clear two metre entry.
        for(int I=0;I<14;++I){
            const double Z=.099+I*.2;
            const auto Tint=LightWood*float(.84+.08*FMath::Cos(X+I*3.));
            for(double S:{-1.,1.}){
                Shell.Rod(Wood,At(W*S,-D-.19,Z),At(W*S,D+.19,Z),.121,.121,6,Tint);
                if(I>=5&&I<=10){
                    Shell.Rod(Wood,At(W*S,-D,Z),At(1.01*S,-D,Z),.121,.121,6,Tint);
                }
                if(I<11)Shell.Rod(Wood,At(S*1.,D,Z),At(S*(W+.21),D,Z),.125,.125,6,Tint);
            }
            if(I<5||I>10)Shell.Rod(Wood,At(-W-.21,-D,Z),At(W+.21,-D,Z),.122,.122,6,Tint);
            if(I>=11)Shell.Rod(Wood,At(-W-.21,D,Z),At(W+.21,D,Z),.122,.122,6,Tint);
        }
        for(double S:{-1.,1.}){
            const auto Middle=At(0,-D-.06,1.61);
            Fittings.Box(Board,Middle+FVector(1.04*S,0,0),{.133,.26,1.48},Pale);
            Fittings.Box(Board,Middle+Lift(.63*S),{2.32,.26,.12},Pale);
            Fittings.Box(Board,At(1.06*S,D+.01,1.12),{.14,.28,2.24},Ink(Sauna?0x814E32:0x487773));
            Shell.Box(Wood,At(0,D*S,2.91),{2.*W,.15,.25},DarkWood);
            Shell.Face(Board,At(-W,D*S,2.78),At(W,D*S,2.78),At(0,D*S,4.32),{0,S,0},LightWood);
            const auto A=At(0,-D-.45,4.38),B=At((W+.48)*S,-D-.45,2.72);
            const auto Span=FVector(0,2.*D+.9,0);
            Shell.Quad(Zinc,A,B,B+Span,A+Span,FVector(.4*S,0,1),Ink(Sauna?0x685D56:0x54726C));
            for(int J=0;J<19;++J){
                const auto Along=Span*(J/18.);
                Fittings.Rod(Zinc,A+Along,B+Along,.034,.034,4,Ink(0x757B73));
            }
            Fittings.Box(Board,At(0,D*S,2.79),{2.*W+.21,.22,.11},Pale);
        }
        Shell.Box(Glass,At(0,-D-.02,1.59),{2.,.06,1.23},Ink(0x62777F));
        Fittings.Box(Board,At(0,-D-.063,1.59),{.074,.136,1.27},Pale);
        Fittings.Box(Board,At(0,-D-.07,1.8),{2.05,.11,.06},Pale);
        const auto Stove=At(Sauna?2.:3.3,Sauna?-1.9:-2.5,0);
        Shell.Box(Rust,Stove+Lift(.5),{.89,.9,1.},Ink(0x3E3A34));
        Fittings.Rod(Zinc,Stove+Lift(.89),Stove+Lift(4.41),.107,.11,8,Ink(0x514E48));
        Fittings.Rod(Rust,Stove+Lift(4.35),Stove+Lift(4.49),.25,.04,8,Ink(0x3C3937));
        Fittings.Box(Rust,Stove+FVector(-.46,0,.53),{.063,.68,.55},Ink(0x23201D));
        if(Sauna){
            Coals.Box(Glass,Stove+FVector(-.503,0,.55),{.038,.39,.225},Ink(0xF87D31));
            for(int I=0;I<9;++I){
                Fittings.Blob(Rock,Stove+FVector((I%3-1.)*.253,(I/3-1.)*.24,1.04+.04*(I%2)),
                    {.17,.146,.11},Ink(0x595A56),6,3,.18);
            }
            for(int I=0;I<7;++I)Fittings.Box(Board,At(-2.74+I*.109,0,.69),{.099,3.98,.084},LightWood);
            for(double A:{-1.62,1.62}){
                Fittings.Box(Board,At(-2.38,A,.34),{.63,.105,.69},DarkWood);
                Fittings.Box(Board,At(-2.85,A,1.17),{.085,.121,1.75},DarkWood);
            }
            Fittings.Box(Board,At(-2.79,0,1.13),{.073,3.87,.21},LightWood);
            const auto Pail=At(-2.35,-1.34,.75);
            Fittings.Rod(Board,Pail,Pail+Lift(.31),.156,.184,10,LightWood);
            for(double H:{.072,.26})Fittings.Rod(Zinc,Pail+Lift(H),Pail+Lift(H+.026),.188,.188,10,Ink(0x80776B));
            Fittings.Rod(Water,Pail+Lift(.309),Pail+Lift(.316),.15,.15,10,Ink(0x6B8992));
            Fittings.Rod(Board,Pail+Lift(.18),Pail+FVector(.28,.11,.546),.021,.014,5,LightWood);
            for(int I=0;I<8;++I)PassVapour.Blob(Canvas,{.24*FMath::Cos(I*1.95),.27*FMath::Sin(I*1.95),.11*I},
                {.14+.023*I,.19,.093},Ink(0xCFD2CC),6,3,.18);
        }else{
            Shell.Box(Board,At(-3.25,-2.3,.33),{1.91,1.28,.58},DarkWood);
            Fittings.Box(Canvas,At(-3.25,-2.3,.65),{1.96,1.29,.17},Ink(0x6C7E78));
            Fittings.Box(Canvas,At(-3.96,-2.3,.778),{.41,.84,.13},Pale);
            for(int I=0;I<5;++I)Fittings.Box(Canvas,At(-3.58+I*.271,-2.3,.745),{.078,1.28,.044},Ink(0xCDD0AE));
            Shell.Box(Board,At(-4.3,.53,1.55),{.08,2.1,1.35},Ink(0x923F34));
            for(int I=0;I<5;++I)for(int J=0;J<5;++J){
                const double U=.53+(I-2)*.38,V=1.55+(J-2)*.24;
                Fittings.Quad(Canvas,At(-4.24,U-.15,V),At(-4.24,U,V+.09),At(-4.24,U+.15,V),
                    At(-4.24,U,V-.09),{1,0,0},Ink((I+J)%2?0xEAC892:0x662A27));
            }
        }
        Inscription(Sauna?TEXT("БАНЯ"):TEXT("ДОМИК  7"),At(0,D+.176,2.47),FRotator(0,180,0),18.);
    };
    Lodge(-1332.5,32.5,4.5,3.5,false);
    Lodge(-1308.,25.,3.,3.,true);
    for(double S:{-1.,1.}){
        for(int J=0;J<3;++J){
            const int Count=J==0?202:J==1?77:86;
            const double Step=(J==0?52.:J==1?20.:21.4)/Count;
            for(int I=0;I<Count;++I){
                const double T=Step*(I+.5);
                const auto A=J==0?Foot(-1320.+S*23.4,7.+T):Foot(-1320.+S*((J==1?3.4:2.)+T),J==1?59.:7.);
                Shell.Box(Board,A+Lift(.65),{J==0?.104:.219,J==0?.219:.104,1.42+.043*(I%3)},Ink(0x5C786A));
            }
        }
        for(double H:{.4,1.01}){
            Shell.Box(Wood,Foot(-1320.+S*23.4,33.,H),{.18,52.,.117},DarkWood);
            Shell.Box(Wood,Foot(-1320.+S*13.4,59.,H),{20.,.18,.117},DarkWood);
        }
    }
    for(int I=0;I<17;++I){
        const double Y=4.63+.229*I;
        Shell.Box(Board,Foot(-1320.,Y,.078),{2.14,.215,.11},I%2?LightWood:DarkWood);
    }
    for(double Offset:{-.96,.96})for(double Y:{5.,7.})
        Shell.Rod(Wood,Foot(-1320.+Offset,Y,-.45),Foot(-1320.+Offset,Y,.6),.089,.09,7,DarkWood);
    Emit(Shell)->SetCullDistance(33200.f);
    Emit(Fittings)->SetCullDistance(9500.f);
    PassExtras[0]=Emit(Coals);PassExtras[1]=Emit(PassVapour);
    for(int I=0;I<2;I++){PassExtras[I]->SetCastShadow(false);PassExtras[I]->SetVisibility(false);}
}
void PassMarket(){
    FBatch Kiosk,Goods,Spares;
    auto Booth=[&](double X,double Y,int Kind){
        const auto Root=Foot(X,Y);
        const uint32 C=Kind==0?0x447872:Kind==1?0xAC5234:0x42618C;
        Kiosk.Box(Board,Root+Lift(.38),{3.91,1.43,1.02},Ink(0x805E44));
        Kiosk.Box(Zinc,Root+Lift(.89),{4.,1.52,.08},Ink(0xB4B5AF));
        for(double Sign:{-1.,1.}){
            Kiosk.Box(Board,Root+FVector(Sign*1.91,0.,1.71),{.13,.14,1.91},Ink(0x634736));
            Kiosk.Box(Zinc,Root+FVector(0,Sign*.41,2.31),{4.11,.07,.45},Ink(C));
        }
        for(int I=0;I<19;++I)
            Kiosk.Box(Canvas,Root+FVector((I-9.)*.23,0,2.62),{.23,2.32,.081},Ink(I%2?0xD6CEAE:C));
        Inscription(Kind==0?TEXT("Р-17    24,55 км"):Kind==1?TEXT("ЯГОДЫ  •  МОРС"):TEXT("БАРАХОЛКА"),
            Root+FVector(0,.462,2.34),FRotator(0,180,0),25.);
        if(Kind==0){
            for(int I=0;I<6;++I){
                const auto Q=Root+FVector(.032*I,.35,.938+.015*I);
                Goods.Box(Paper,Q,{.312,.35,.012},Ink(0xE2DFD1));
                if(I==5)for(int J=0;J<8;++J)
                    Goods.Box(Zinc,Q+FVector(0,(J-3.5)*.032,.008),{.226,.009,.006},Ink(0x4F5553));
            }
            Goods.Box(Wood,Root+FVector(-.98,.241,1.115),{.21,.17,.398},Ink(0x584239));
            Goods.Rod(Zinc,Root+FVector(-.917,.213,1.23),Root+FVector(-.917,.213,1.69),.011,.008,5,Ink(0x857E74));
        }else if(Kind==1){
            for(int I=0;I<6;++I){
                auto Q=Root+FVector((I-2.5)*.59,.189,.94);
                Goods.Box(Wood,Q,{.56,.71,.12},Ink(0xBC9867));
                if(I<3){
                    for(int J=0;J<6;++J){
                        auto Jar=Q+FVector((J%2-.5)*.2,(J/2-1.)*.215,.062);
                        Goods.Rod(Glass,Jar,Jar+Lift(.236),.079,.088,7,Ink(I%2?0x7D2630:0xBC6A34));
                        Goods.Rod(Paper,Jar+Lift(.082),Jar+Lift(.17),.09,.09,7,Ink(0xDBCFAE));
                        Goods.Rod(Zinc,Jar+Lift(.236),Jar+Lift(.26),.086,.086,7,Ink(0xC59436));
                    }
                }else{
                    for(int J=0;J<15;++J)Goods.Blob(Canvas,Q+FVector((J%3-1.)*.149,(J/3-2.)*.131,.096),
                        {.079,.076,.073},Ink(I==4?0xC2A553:J%3?0x783B41:0xA84631),5,2,.09);
                }
            }
        }else{
            for(int K=0;K<12;++K){
                const double U=(K-5.5)*.282;
                Spares.Box(Rust,Root+FVector(U,.077,1.),{.252,.31,.149},Ink(K%3?0x423734:0xA96F36));
                for(double D:{-.063,.063})
                    Spares.Rod(Zinc,Root+FVector(U+D,.23,1.),Root+FVector(U+D,.247,1.),.05,.048,8,Ink(0xAFA78D));
                Spares.Box(Paper,Root+FVector(U,.35,.942),{.152,.127,.013},Ink(0xE4DFC7));
            }
            for(int K=0;K<3;++K){
                const auto Z=Root+FVector(-1.22,.29,.957+.044*K);
                Spares.Rod(Wood,Z,Z+FVector(2.55,0,.1),.029,.005,6,Ink(0x947656));
            }
        }
    };
    Booth(-346.,-1147.,0);Booth(-374.,-1149.,1);Booth(-385.,-1149.,2);
    // Roadside kitchen, a serving hatch, stacked diner trays, aluminium
    // stockpot and a curtain of faded vertical cladding above the counter.
    const auto P=Foot(-363.,-1165.);
    for(double Sign:{-1.,1.}){
        Kiosk.Box(Board,P+FVector(Sign*5.,0.,1.43),{.16,8.,3.4},Ink(0x863A2A));
        Kiosk.Box(Oxide,P+FVector(Sign*3.,4.,1.38),{4.,.15,3.33},Ink(0xC7B283));
        Kiosk.Box(Glass,P+FVector(Sign*3.,4.1,1.68),{2.78,.11,1.35},Ink(0x495C66));
        for(int J=-2;J<=2;++J)Kiosk.Box(Paper,P+FVector(Sign*3.+J*.688,4.173,1.68),{.079,.066,1.45},Ink(0xD9D4BC));
        for(double H:{1.012,2.38})Kiosk.Box(Paper,P+FVector(Sign*3.,4.173,H),{2.94,.063,.071},Ink(0xE5DECB));
    }
    Kiosk.Box(Concrete,P-Lift(.21),{10.,8.,.54},Ink(0xA29584));
    Kiosk.Box(Oxide,P+FVector(0,-4,1.46),{10.,.15,3.39},Ink(0xC7B283));
    Kiosk.Box(Zinc,P+Lift(3.13),{10.83,8.94,.26},Ink(0x47535B));
    Kiosk.Box(Oxide,P+FVector(0,4.31,2.86),{7.,.19,.71},Ink(0x9C3222));
    Inscription(TEXT("СТОЛОВАЯ   ПОПУТЧИК"),P+FVector(0,4.424,2.86),FRotator(0,180,0),34.);
    Kiosk.Box(Board,P+FVector(0,-2.,.57),{6.,.81,1.06},Ink(0x7C6047));
    Goods.Box(Zinc,P+FVector(0,-2.,1.138),{6.11,.86,.084},Ink(0xAAAEAC));
    for(int I=0;I<15;++I){
        Goods.Box(Board,P+FVector((I-7.)*.4,-1.58,.565),{.35,.067,.89},Ink(0xAB855B));
        Goods.Box(Paper,P+FVector(-2.39,-1.92,1.19+.019*I),{.46,.32,.022},Ink(I%2?0xB64930:0xD49D4A));
    }
    for(int I=0;I<3;++I){
        const auto Pot=P+FVector(-1.36+1.07*I,-1.98,1.184);
        Goods.Rod(Zinc,Pot,Pot+Lift(.262),.194,.232,12,Ink(0xA19C8E));
        Goods.Rod(Canvas,Pot+Lift(.262),Pot+Lift(.285),.233,.213,12,Ink(0xC27F40));
        Goods.Rod(Wood,Pot+Lift(.18),Pot+FVector(.31,0,.51),.019,.024,6,Ink(0x7C5E43));
        for(double Sign:{-1.,1.})Goods.Box(Zinc,Pot+FVector(.269*Sign,0,.213),{.148,.074,.046},Ink(0x8B8D88));
    }
    Goods.Box(Rust,P+FVector(0,-3.89,2.),{4.42,.09,1.66},Ink(0x2D403C));
    Inscription(TEXT("ПЕЛЬМЕНИ      КОТЛЕТА"),P+FVector(0,-3.795,2.24),FRotator(0,180,0),19.);
    Inscription(TEXT("СМОРОДИНОВЫЙ  МОРС"),P+FVector(0,-3.795,1.84),FRotator(0,180,0),17.);
    Emit(Kiosk)->SetCullDistance(32000.f);
    Emit(Goods)->SetCullDistance(9300.f);
    PassExtras[2]=Emit(Spares);PassExtras[2]->SetCullDistance(9900.f);
}
void PassPump(){
    FBatch Roof,Debris;
    const auto Core=Foot(1727.,-1068.);
    for(double U:{-4.,4.}){
        const auto Pump=Foot(1727.,-1068.+U);
        Roof.Box(Concrete,Pump-Lift(.18),{2.4,1.23,.62},Ink(0x7D7771));
        Roof.Box(Rust,Pump+Lift(1.09),{.68,.74,2.18},Ink(0x704232));
        Roof.Box(Oxide,Pump+Lift(1.48),{.71,.76,1.07},Ink(0xC0B9A5));
        Roof.Box(Rust,Pump+FVector(.367,0,1.63),{.052,.517,.29},Ink(0x242C31));
        for(int T=0;T<7;++T)Debris.Box(Paper,Pump+FVector(.401,(T-3.)*.063,1.635),{.019,.055,.098},Ink(T%5?0xD7CEAB:0xAF5133));
        for(int I=0;I<7;++I)Debris.Box(Zinc,Pump+FVector(.369,0,1.036+.035*I),{.037,.42,.019},Ink(0x847362));
        Roof.Box(Rust,Pump+FVector(-.781,0,2.14),{.18,.215,5.1},Ink(0x6E5547));
        auto Hose=[&](int K){
            const double T=K/19.;
            return Pump+FVector(.21+.29*FMath::Sin(T*6.),.43+.263*T,1.86-T*.37-1.42*FMath::Sin(T*PI));
        };
        for(int I=0;I<19;++I)Debris.Rod(Rust,Hose(I),Hose(I+1),.037,.037,5,Ink(0x222421));
    }
    Roof.Box(Zinc,Core+Lift(4.74),{5.44,12.58,.55},Ink(0x607A79));
    Roof.Box(Oxide,Core+FVector(2.74,0,4.742),{.16,12.7,.67},Ink(0x883F2B));
    Inscription(TEXT("А З С      7 6"),Core+FVector(2.836,0,4.73),FRotator(0,90,0),34.);
    for(int J=0;J<12;++J){
        const auto A=Core+FVector(2.843,(J-6.)*.92,4.77);
        Debris.Face(Rust,A,A+FVector(0,.41,.11),A+FVector(0,.03,-.21),{1,0,0},Ink(0x59382C));
    }
    Emit(Roof)->SetCullDistance(34000.f);
    Emit(Debris)->SetCullDistance(8300.f);
}
void PassLookout(){
    // Steel triangulated fire lookout. The storage hut at its foot
    // occupies the same footprint the collision system reserves.
    FBatch Frame,Trim;
    const auto P=Foot(-1094.,-1508.);
    const auto Paint=Ink(0x844734),Pale=Ink(0xCDC7AC),Metal=Ink(0x42413A);
    auto Leg=[&](double X,double Y,double H){
        const double Width=2.24-.087*H;
        return P+FVector(X*Width,Y*Width,H);
    };
    for(double X:{-1.,1.})for(double Y:{-1.,1.}){
        const auto Footing=Leg(X,Y,0.);
        Frame.Box(Concrete,Footing-Lift(.14),{.51,.51,1.31},Ink(0x8E8275));
        Frame.Rod(Rust,Footing,Leg(X,Y,14.),.152,.096,6,Paint);
        for(int I=1;I<5;++I){
            const auto A=Leg(X,Y,2.77*I),B=Leg(-X,Y,2.77*(I+1)),C=Leg(X,-Y,2.77*(I+1));
            Frame.Rod(Rust,A,B,.048,.045,5,Paint);
            Frame.Rod(Rust,A,C,.048,.045,5,Paint);
        }
        for(int I=1;I<=5;++I){
            const auto A=Leg(X,Y,2.77*I);
            if(X>0.)Frame.Rod(Rust,A,Leg(-X,Y,2.77*I),.078,.072,5,Metal);
            if(Y>0.)Frame.Rod(Rust,A,Leg(X,-Y,2.77*I),.078,.072,5,Metal);
        }
    }
    Frame.Box(Board,P+Lift(1.13),{4.24,4.24,3.03},Ink(0x86664B));
    Frame.Box(Zinc,P+Lift(2.69),{4.73,4.73,.19},Ink(0x525E58));
    Trim.Box(Board,P+FVector(2.18,0,1.13),{.119,1.19,2.26},Ink(0x48716B));
    Trim.Box(Glass,P+FVector(2.26,0,1.73),{.048,.78,.62},Ink(0x4C535D));
    Trim.Box(Rust,P+FVector(2.32,.42,.95),{.13,.052,.273},Metal);
    Trim.Box(Board,P+FVector(2.18,-1.34,1.75),{.094,1.18,.73},Pale);
    Inscription(TEXT("ЛЕСХОЗ"),P+FVector(2.239,-1.34,1.754),FRotator(0,90,0),17.);
    Frame.Box(Zinc,P+Lift(13.9),{4.18,4.18,.25},Metal);
    Frame.Box(Board,P+Lift(14.46),{2.57,2.57,.96},Ink(0x697758));
    Frame.Box(Glass,P+Lift(15.49),{2.52,2.52,1.19},Ink(0x51616B));
    Frame.Box(Zinc,P+Lift(16.13),{3.37,3.37,.21},Paint);
    for(double S:{-1.,1.}){
        for(int I=-2;I<=2;++I){
            Frame.Box(Board,P+FVector(S*1.29,I*.63,15.48),{.1,.07,1.16},Pale);
            Frame.Box(Board,P+FVector(I*.63,S*1.29,15.48),{.07,.1,1.16},Pale);
            Trim.Box(Rust,P+FVector(S*2.,I,14.51),{.041,.039,1.13},Metal);
            Trim.Box(Rust,P+FVector(I,S*2.,14.51),{.041,.039,1.13},Metal);
        }
        for(double Z:{14.58,15.07}){
            Trim.Box(Rust,P+FVector(S*2.,0,Z),{.051,4.06,.051},Metal);
            Trim.Box(Rust,P+FVector(0,S*2.,Z),{4.06,.051,.051},Metal);
        }
        Trim.Box(Rust,P+FVector(.2,S*.34,8.35),{.061,.061,11.31},Metal);
    }
    for(int I=0;I<35;++I)Trim.Box(Rust,P+FVector(.2,0,3.+.307*I),{.044,.72,.041},Metal);
    Frame.Rod(Zinc,P+Lift(16.),P+Lift(19.2),.052,.028,5,Metal);
    Frame.Rod(Glass,P+Lift(19.2),P+Lift(19.33),.106,.094,6,Ink(0xF44424));
    // Open forest supply chest with a folded tarpaulin and a spade.
    const auto BoxBase=Foot(-1090.34,-1507.);
    Trim.Box(Board,BoxBase+Lift(.312),{.8,1.51,.68},Ink(0x74654C));
    Trim.Box(Board,BoxBase+FVector(-.36,0,1.007),{.094,1.51,.75},Ink(0x7B6649));
    for(double Y:{-.54,.54})Trim.Box(Zinc,BoxBase+FVector(.4,Y,.309),{.041,.061,.67},Metal);
    Trim.Box(Canvas,BoxBase+Lift(.649),{.61,1.36,.109},Ink(0x526554));
    Trim.Rod(Wood,BoxBase+FVector(-.13,-.78,.26),BoxBase+FVector(.34,-.88,1.46),.026,.024,6,Pale);
    Trim.Box(Zinc,BoxBase+FVector(-.13,-.78,.19),{.27,.055,.36},Metal);
    Emit(Frame)->SetCullDistance(97400.f);
    Emit(Trim)->SetCullDistance(13600.f);
}
void PassEmergency(){
    // A single pooled assembly travels with the stranded vehicle. Local
    // coordinates use the same axle convention as the vehicle rigs.
    FBatch Warning;
    const auto Rim=Ink(0x4D4C47);
    const FVector First(.53,3.45,.12),Second(1.173,3.45,.12),Apex(.852,3.45,.67);
    for(const auto& Leg:{First,Second}){
        Warning.Rod(Oxide,Leg,Apex,.049,.043,5,Ink(0xEF4E22));
        Warning.Box(Zinc,Leg-Lift(.064),{.11,.29,.12},Rim);
    }
    Warning.Rod(Oxide,First,Second,.044,.044,5,Ink(0xEC5022));
    const auto Hub=FVector(1.66,1.79,0.);
    Warning.Rod(Rust,Hub+Lift(.015),Hub+Lift(.196),.325,.325,14,Ink(0x292925));
    Warning.Rod(Zinc,Hub+Lift(.196),Hub+Lift(.211),.193,.193,12,Rim);
    for(int I=0;I<5;++I){
        const double T=I*1.256637;
        const auto U=Hub+FVector(FMath::Cos(T)*.103,FMath::Sin(T)*.103,.21);
        Warning.Rod(Zinc,U,U+Lift(.018),.02,.02,5,Ink(0xBAAE9F));
    }
    for(double S:{-1.,1.})
        Warning.Rod(Zinc,{1.44,.94-S*.19,.027},{1.81,.94+S*.19,.027},.016,.016,5,Ink(0x9A9894));
    PassExtras[4]=Emit(Warning);PassExtras[4]->SetCullDistance(11900.f);
}
void PassNight(){
    // Small emissive planes in a single mesh. These read as yard lights
    // while cresting the western hill and add no per-light shadow work.
    FBatch Glow;
    int K=0;
    for(const FBuilding& B:Buildings){
        if(B.X<110.||B.X>501.||B.Y< -146.||B.Y>191.||B.H<8.||B.W<12.)continue;
        // Put each pair on a real upper storey. A small offset is needed
        // at distance to clear the sill and its snow cap.
        for(double Side:{-1.,1.}){
            const auto A=Foot(B.X,B.Y,B.H-1.64)+FVector(Side*B.W*.29,Side*(B.D*.5+.27),0.);
            const auto O=FVector(.52,0,0),H=Lift(.37);
            Glow.Quad(Glass,A-O-H,A+O-H,A+O+H,A-O+H,{0,Side,0},Ink(K%4?0xF9B25C:0xC4E8FF));
            ++K;
        }
    }
    if(!K)return;
    PassExtras[3]=Emit(Glow);PassExtras[3]->SetCastShadow(false);
    PassExtras[3]->SetCullDistance(185000.f);
}
void BuildPassStops(){
    PassWorks();PassDacha();PassMarket();PassPump();PassNight();PassLookout();PassEmergency();
}
void UpdatePass(const JPtr& State,const FVector& Position,bool Lit){
    const double Time=Num(State,TEXT("elapsed")),Cycle=FMath::Fmod(Time,46.);
    auto Show=[](UProceduralMeshComponent* M,bool Visible){
        if(M&&M->IsVisible()!=Visible)M->SetVisibility(Visible);
    };
    for(int I=0;I<2;++I){
        const bool Green=I?Cycle<13.:Cycle>=23.&&Cycle<36.;
        Show(PassSignals[I][0],!Green);Show(PassSignals[I][1],Green);
    }
    const auto Rest=Obj(State,TEXT("highway"));
    bool Alert=false;
    if(PassExtras[4]&&Flag(Rest,TEXT("stalled"))){
        for(const auto& Value:Array(State,TEXT("traffic"))){
            const auto Car=Value->AsObject();
            if(!Flag(Car,TEXT("assist")))continue;
            const double X=Num(Car,TEXT("x")),Y=Num(Car,TEXT("z"));
            Alert=FMath::Square(X-Position.X)+FMath::Square(Y-Position.Y)<FMath::Square(117.);
            if(Alert)PassExtras[4]->SetRelativeLocationAndRotation(Unreal(Foot(X,Y,RoadHeight(X,Y)+.03))*100.,
                FRotator(0.,FMath::RadiansToDegrees(Num(Car,TEXT("heading"))),0.));
            break;
        }
    }
    Show(PassExtras[4],Alert);
    const double Since=Time-Num(Rest,TEXT("steam"),-99.);
    Show(PassExtras[0],Flag(Rest,TEXT("fire")));
    const bool Hot=Since>=0.&&Since<1.92&&FMath::Abs(Position.X+1308.)<36.&&FMath::Abs(Position.Y-25.)<36.;
    Show(PassExtras[1],Hot);
    if(Hot&&PassExtras[1]){
        const auto Top=Foot(-1306.-Since*.42,23.1+.19*Since,1.2+Since*.57);
        PassExtras[1]->SetRelativeLocation(Unreal(Top)*100.);
        PassExtras[1]->SetRelativeRotation(FRotator(0,Since*69.,0));
    }
    const double Hour=Num(State,TEXT("hour"));
    Show(PassExtras[2],FMath::Fmod(Num(State,TEXT("day"))-1.,7.)>=5.&&Hour>=6.&&Hour<20.);
    const bool Far=FMath::Square(Position.X-330.)+FMath::Square(Position.Y-61.)>FMath::Square(530.);
    Show(PassExtras[3],Lit&&Far&&(Hour>17.||Hour<7.));
}
