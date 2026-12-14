// The stopBox rectangles in the rules follow these wall centres. Keep the
// access lanes, open doors and hangar throat free of decorative collision.
void OldAirfieldBay()
{
    const FVector P=Foot(312.,-179.);
    FBatch Shell,Fit;
    const auto Steel=Ink(0x485754),Rivet=Ink(0x806253),Guide=Ink(0xC59D50);
    auto Block=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        Shell.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(RGB));
    };
    // Offset expansion joints lead out to the runway. Keep the service
    // stripe on the apron and stop it before the threshold markings.
    Block(Asphalt,0,6.8,-.074,30,33.6,.184,0x535553);
    for(int I=-3;I<=2;++I)for(int J=-2;J<=3;++J){
        const double X=5.*I+2.5,Y=5.*J+2.5;
        Block(J<2?Rust:Concrete,X,Y,-.017,4.963,4.951,.094,J<2?0x68675F:(I+J)%3?0x8B8B81:0x85867F);
        if((I+J)%4==0){
            const auto Q=P+FVector(X-2.45,Y+.35,.034);
            Fit.Rod(Rust,Q,Q+FVector(1.37,.71,0),.021,.009,3,Ink(0x474944));
            Fit.Rod(Rust,Q+FVector(1.37,.71,0),Q+FVector(2.89,.38,0),.014,.005,3,Ink(0x474944));
        }
    }
    for(int I=0;I<13;++I)Shell.Box(Paper,P+FVector(0,21.8-2.21*I,.034),{.17,1.58,.009},Guide);
    for(double S:{-1.,1.}){
        Shell.Box(Paper,P+FVector(S*6.92,5.,.034),{.097,24,.009},Guide);
        Shell.Box(Paper,P+FVector(S*2.39,-5.7,.034),{4.78,.14,.009},Guide);
    }
    // Segmental steel bowstrings: double skin, alternating diagonals and
    // a lower tie bar on each portal frame. Each end is closed to the arc.
    auto Arc=[&](int K,double Y,double Z=0.){
        const double T=K/8.-1.;
        return P+FVector(15.*T,Y,5.9+3.66*(1.-T*T)+Z);
    };
    for(int K=0;K<16;++K){
        const auto A=Arc(K,-10.28),B=Arc(K+1,-10.28);
        const FVector Depth(0.,20.56,0.);
        auto Sheet=[&](double Start,double Stop){
            const FVector Front(0,Start,0),Back(0,Stop,0),Soffit=Lift(.095);
            Shell.Quad(Zinc,A+Front,B+Front,B+Back,A+Back,FVector::UpVector,Ink(K%3?0x69736D:0x767970));
            Shell.Quad(Rust,A+Front-Soffit,B+Front-Soffit,B+Back-Soffit,A+Back-Soffit,-FVector::UpVector,Steel);
        };
        if(K==5||K==10){
            // Alternating broken roof lights let daylight reach the drums.
            Sheet(0.,2.85);
            Sheet(17.71,20.56);
            for(int I=0;I<=8;++I){
                const FVector Rung(0.,2.85+1.8575*I,0.);
                Shell.Rod(Zinc,A+Rung,B+Rung,.067,.067,4,Steel);
                if(I==8||(I+K)%3)continue;
                const auto C=A+Rung,D=B+Rung;
                const FVector Slot(0,1.8575,0);
                Shell.Quad(Glass,C,D,D+Slot,C+Slot,FVector::UpVector,Ink(0x788D8E));
            }
        }else Sheet(0.,20.56);
        Shell.Rod(Oxide,A,A+Depth,.084,.084,4,Steel);
        for(double S:{-1.,1.}){
            const auto C=Arc(K,S*9.93),D=Arc(K+1,S*9.93);
            const FVector Normal(0,S,0);
            Shell.Quad(Oxide,C,D,{D.X,D.Y,P.Z+5.88},{C.X,C.Y,P.Z+5.88},Normal,Ink(0x5D766F));
            const auto InnerC=C-Normal*.054,InnerD=D-Normal*.054;
            Shell.Quad(Rust,InnerC,InnerD,{D.X,InnerD.Y,P.Z+5.88},{C.X,InnerC.Y,P.Z+5.88},-Normal,Steel);
            Shell.Rod(Zinc,C+Normal*.27,D+Normal*.27,.127,.127,4,Rivet);
        }
        for(int I=-2;I<=2;++I){
            const double Y=4.8*I;
            const auto C=Arc(K,Y,-.23),D=Arc(K+1,Y,-.23);
            const auto End=K%2?D:C;
            const FVector BasePoint(End.X,End.Y,P.Z+5.81);
            Shell.Rod(Rust,C,D,.115,.115,4,Rivet);
            Shell.Rod(Rust,BasePoint,K%2?C:D,.059,.059,4,Rivet);
            if(K%2)Shell.Rod(Rust,BasePoint,End,.05,.05,4,Steel);
        }
    }
    Block(Concrete,0,-9.84,2.95,30,.32,6,0x726D5D);
    for(int I=-2;I<=2;++I){
        Block(Rust,0,4.8*I,5.81,30,.21,.19,0x6C5141);
        for(double S:{-1.,1.}){
            const auto H=P+FVector(S*5.7,4.8*I,5.8);
            Fit.Rod(Zinc,H,H-Lift(.61),.012,.012,4,Steel);
            Fit.Rod(Zinc,H-Lift(.6),H-Lift(.84),.06,.32,9,Steel);
            const bool Active=I==-1&&S>0.;
            Fit.Rod(Glass,H-Lift(.84),H-Lift(.87),.21,.2,9,Ink(Active?0xFFCE8B:0xABA592));
            if(Active)StreetLamps.Add(LeisureLamp(H-Lift(1.02),1650.f,0xFFCE8B,207.f));
        }
    }
    for(double S:{-1.,1.}){
        Block(Concrete,S*14.77,0,1.94,.39,20,4.04,0x88816E);
        for(int I=-2;I<=2;++I)Block(Rust,S*14.69,4.8*I,2.96,.29,.26,6.,0x755B47);
        Block(Oxide,S*14.77,0,5.59,.41,20,.75,0x697673);
        for(int I=0;I<20;++I){
            const double Y=I-9.5;
            if((I+int(S))%7)Block(Glass,S*14.77,Y,4.59,.063,.95,1.23,I%3?0x597073:0x416066);
            Block(Zinc,S*14.77,Y-.48,4.59,.18,.061,1.29,0xC8BFA4);
        }
        // Open sliding leaves with inset wicket, diagonal stiffening and
        // roller tracks, 14 m clear between the inner door stiles.
        Block(Oxide,S*11.,9.77,2.94,8,.35,5.88,0x496663);
        Block(Rust,S*11.,9.97,.45,8,.064,.85,0x714A36);
        for(int I=0;I<=19;++I)Block(Zinc,S*(7.1+.41*I),10.02,2.95,.067,.095,5.8,I%3?0x59736E:0x4B5D58);
        for(double Z:{.16,2.93,5.72})Block(Oxide,S*11.,10.1,Z,8,.12,.17,0x435856);
        for(double Z:{.18,2.97})Shell.Rod(Rust,P+FVector(S*7.1,10.11,Z),
            P+FVector(S*14.8,10.11,Z+2.71),.097,.097,4,Rivet);
        Block(Oxide,S*8.46,10.23,1.18,1.19,.11,2.32,0x38564D);
        Block(Glass,S*8.46,10.301,1.76,.81,.053,.48,0x22393D);
        Block(Zinc,S*8.86,10.344,.97,.18,.11,.041,0x92896E);
        for(int I=0;I<13;++I){
            const auto Q=P+FVector(S*(9.17+.41*I),10.074,5.63);
            const double Run=.7+.58*FMath::Cos(4.1*I+S);
            Fit.Face(Rust,Q,Q+FVector(.114,0,0),Q-Lift(Run),{0,1,0},Ink(I%2?0x795843:0x634731));
            const auto Bolt=Q+FVector(0,.098,.09);
            Fit.Rod(Zinc,Bolt,Bolt+FVector(0,.045,0),.045,.047,6,Steel);
        }
        for(int I=0;I<10;++I)Block(Paper,S*7.106,10.24,.31+.53*I,.205,.048,.51,I%2?0xD4B660:0x312F2A);
    }
    Block(Rust,0,10.17,5.92,30.22,.27,.25,0x644E40);
    Block(Oxide,0,10.05,7.19,8.35,.24,1.41,0x314D56);
    Inscription(TEXT("АЭРОКЛУБ   03"),P+FVector(0,10.185,7.2),FRotator(0,180,0),77.f);
    // A winged clock still reads quarter past five over the service bay.
    const auto Dial=P+FVector(0,-9.6,3.54);
    for(double S:{-1.,1.})for(int I=0;I<3;++I){
        const double Span=3.57-.65*I;
        const auto A=Dial+FVector(.56*S,-.043,.39-.39*I);
        Fit.Quad(Oxide,A,A+Lift(.29),A+FVector(Span*S,0,.29),A+FVector((Span-.48)*S,0,0),
            {0,1,0},Ink(I==1?0xA64A31:0xCEC2A1));
    }
    Fit.Rod(Rust,Dial,Dial+FVector(0,.098,0),1.08,1.08,28,Steel);
    Fit.Rod(Paper,Dial+FVector(0,.099,0),Dial+FVector(0,.112,0),.985,.985,28,Ink(0xCDC299));
    for(int I=0;I<12;++I){
        const double T=I*PI/6.;
        const FVector Tick(FMath::Cos(T),0,FMath::Sin(T));
        Fit.Rod(Rust,Dial+FVector(0,.124,0)+Tick*.79,Dial+FVector(0,.124,0)+Tick*.93,.026,.026,4,Steel);
    }
    const auto Spindle=Dial+FVector(0,.15,0);
    Fit.Rod(Rust,Spindle,Spindle+FVector(.77,0,0),.048,.027,4,Steel);
    Fit.Rod(Rust,Spindle,Spindle+FVector(.24,0,-.52),.054,.035,4,Steel);
    // Stacked oil drums, a bare workbench and an old striped windsock.
    for(int I=0;I<7;++I){
        const auto Q=P+FVector(-12.42+I*.81,-8.99+.25*(I%2),.03);
        Fit.Rod(Rust,Q,Q+Lift(1.02),.35,.36,12,Ink(I%2?0x864A31:0x315960));
        for(double Z:{.12,.73,.996})Fit.Rod(Zinc,Q+Lift(Z),Q+Lift(Z+.044),.372,.372,12,Steel);
        Fit.Rod(Paper,Q+Lift(.44),Q+Lift(.56),.363,.365,12,Ink(0xCEBA8B));
    }
    for(double X:{10.,14.1})for(double Y:{-9.5,-8.25})Fit.Box(Oxide,P+FVector(X,Y,.46),{.095,.095,.92},Steel);
    Fit.Box(Board,P+FVector(12.05,-8.88,.956),{4.66,1.57,.14},Ink(0x8F724D));
    Fit.Box(Zinc,P+FVector(12.05,-9.6,1.54),{4.61,.062,1.08},Steel);
    for(int I=0;I<8;++I)Fit.Box(Oxide,P+FVector(10.47+I*.44,-9.38,1.246),{.42,.34,.43},Ink(I%3?0x85482B:0xA48C61));
    const auto Pole=P+FVector(14.8,9.5,0);
    Shell.Rod(Zinc,Pole,Pole+Lift(10.8),.082,.054,7,Steel);
    for(int I=0;I<7;++I){
        auto Sock=[&](double T){return Pole+FVector(.39*T,.124*T,10.79-.025*T*T);};
        Shell.Rod(Canvas,Sock(I),Sock(I+1),.42-.036*I,.384-.036*I,10,Ink(I%2?0xE7D7B3:0xBC4D2B));
    }
    Emit(Shell)->SetCullDistance(55000.f);
    Emit(Fit)->SetCullDistance(11500.f);
}

void CedarPioneerCamp()
{
    const FVector P=Foot(-325.,-180.);
    FBatch Lodges,Relics,Grove;
    FRandomStream Weathering(Seed^0x7C2323);
    const auto CedarWood=Ink(0x795E49),Enamel=Ink(0xE0D3AC),Iron=Ink(0x534F3F);
    auto Block=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        Lodges.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(RGB));
    };
    auto Detail=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        Relics.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(RGB));
    };
    // Broken paling on either side of the entrance. The four raised timber
    // letters are readable beyond the text renderer's cut-off.
    for(double S:{-1.,1.}){
        Block(Concrete,5*S,-19.8,.34,.72,.72,.78,0x84806E);
        Block(Board,5*S,-19.8,2.54,.56,.52,3.8,0x38716E);
        for(double Z:{.81,3.49,4.35})Block(Wood,5*S,-19.8,Z,.73,.68,.13,0xCDBB8C);
        for(double Z:{.42,1.04})Block(Board,13.4*S,-19.8,Z,16.,.12,.093,0x6E5B42);
        for(int I=0;I<76;++I){
            if(I%11==3||I%17==0)continue;
            const double X=S*(5.48+.21*I),H=I%9==2?.91:1.28+.055*FMath::Cos(.49*I);
            const auto Shade=Ink(I%6?0x5D7968:0x85694C);
            const auto Q=P+FVector(X,-19.87,H);
            Relics.Box(Board,Q-Lift(.5*H),{.154,.075,H},Shade);
            Relics.Face(Board,Q+FVector(-.077,-.037,0),Q+FVector(.077,-.037,0),
                Q+FVector(0,-.037,.11),{0,-1,0},Shade);
        }
    }
    Block(Board,0,-19.8,4.07,9.85,.31,1.18,0x356163);
    for(double Z:{3.49,4.68})Block(Zinc,0,-19.8,Z,10.76,.66,.105,0x776853);
    auto Stroke=[&](double X1,double Z1,double X2,double Z2){
        // The visitor faces south on the forest road: right is west.
        Lodges.Rod(Board,P+FVector(-X1,-20.01,Z1+3.68),P+FVector(-X2,-20.01,Z2+3.68),.086,.086,4,Enamel);
    };
    for(double X:{-2.27,-1.02,1.56})Stroke(X,0,X,.8);
    Stroke(-2.27,.36,-1.51,.8);Stroke(-2.08,.46,-1.49,0);
    for(double Z:{0.,.4,.8})Stroke(-1.02,Z,-.33,Z);
    Stroke(.05,0,1.24,0);Stroke(.2,0,.4,.8);Stroke(.4,.8,1.,.8);Stroke(1.,.8,1.,0);
    for(double X:{.05,1.24})Stroke(X,-.16,X,.03);
    Stroke(1.56,.8,2.25,.8);Stroke(2.25,.8,2.25,.37);Stroke(2.25,.37,1.56,.37);
    for(double S:{-1.,1.})for(int I=0;I<3;++I){
        const auto Q=P+FVector((3.1+.49*I)*S,-19.99,4.07);
        Lodges.Face(Canvas,Q+FVector(-.27,0,-.33),Q+FVector(.27,0,-.33),
            Q+Lift(.38),{0,-1,0},Ink(I==1?0xCEA55F:0xC56C4C));
    }
    // A faded timetable is still pinned to the fence. One missing sheet
    // has left the board lighter beneath its four tacks.
    for(double X:{6.45,8.52})Block(Wood,X,-19.82,1.,.112,.139,2.11,0x675945);
    Block(Board,7.48,-19.95,1.431,2.26,.11,1.302,0x406466);
    Block(Zinc,7.48,-19.99,2.135,2.46,.46,.092,0x796351);
    Inscription(TEXT("РАСПОРЯДОК  ДНЯ"),P+FVector(7.48,-20.024,1.89),FRotator(0,0,0),16.f);
    for(int I=0;I<4;++I){
        const double X=6.767+.467*I;
        Detail(I==2?Board:Paper,X,-20.014,1.346,.409,.013,.624,I==2?0x5E8070:0xC7B590);
        for(double A:{-1.,1.})for(double B:{-1.,1.})
            Detail(Rust,X+.17*A,-20.026,1.346+.277*B,.018,.022,.018,0x503B2A);
        if(I==2)continue;
        for(int J=0;J<6;++J)Detail(Canvas,X,-20.024,1.539-J*.073,
            .239+.065*FMath::Sin((I+1.)*J),.006,J?.013:.04,J?0x776451:0xA5533B);
    }
    // A cross of old concrete paving rather than an empty grass rectangle.
    for(int I=0;I<18;++I)for(int J=-1;J<=1;++J){
        if(I==13&&J==1)continue;
        Block(Concrete,J*1.52,-19.8+I*1.53,.002,1.49,1.49,.045,
            (I+J)%5?0x978C76:0x807E6C);
    }
    for(double S:{-1.,1.}){
        for(int I=0;I<6;++I)Block(Concrete,S*(3.04+I*1.52),-1.,.002,1.49,1.77,.044,0x938B79);
        const uint32 Paint=S<0?0x57807A:0xA66E52;
        const uint32 Wash=S<0?0x39685E:0x775042;
        // Front wall has a real central opening. Three windows looking in
        // each direction, transoms, sill drip caps, two boarded-up panes.
        const double X=15.*S,Inside=11.5*S;
        Block(Wood,X,-1.,-.054,7.2,14.4,.19,0x76604D);
        Block(Board,X+3.5*S,-1.,1.53,.21,14.4,3.09,Paint);
        Block(Board,Inside,-1.,2.74,.22,14.4,.67,Paint);
        Block(Board,Inside,-1.,2.38,.26,2.32,.14,0xE1D2AA);
        Block(Board,Inside-.02*S,-1.,2.79,.245,.83,.47,Wash);
        Inscription(S<0?TEXT("01"):TEXT("02"),P+FVector(Inside-.164*S,-1.,2.79),FRotator(0,-S*90.,0),32.f);
        Block(Zinc,Inside-.49*S,-1.,2.512,1.23,2.62,.076,0x756B56);
        for(double T:{-1.,1.}){
            const auto End=P+FVector(X,-1.+T*7.1,3.04);
            Block(Wood,X,End.Y-P.Y,1.5,7.2,.22,3.08,Paint);
            for(double N:{-1.,1.}){
                const auto Gable=End+FVector(0,N*.098,0);
                Lodges.Face(Wood,Gable+FVector(-3.62,0,0),Gable+FVector(3.62,0,0),
                    Gable+Lift(1.57),{0,T*N,0},Ink(Wash));
            }
            for(int I=0;I<15;++I)Detail(Board,X,-1.+T*7.218,.18+I*.193,7.15,.036,.027,Wash);
            for(int I=-2;I<=2;++I)Detail(Board,X,-1.+T*7.224,3.55+.093*I,1.08,.053,.066,0xCAB68F);
            for(double U:{-1.,1.})Block(Board,X+U*3.48,-1.+T*7.11,1.54,.25,.27,3.2,0xC2B991);
            // Sloped double-sided roofs drain away from the long ridge.
            const auto Eave=P+FVector(X+T*3.92,-8.63,2.96),Ridge=P+FVector(X,-8.63,4.69);
            const FVector Along(0,15.26,0);
            Lodges.Quad(Oxide,Eave,Eave+Along,Ridge+Along,Ridge,FVector::UpVector,Ink(S<0?0x675E51:0x4A645F));
            const auto Lining=Lift(.048);
            Lodges.Quad(Board,Eave-Lining,Eave+Along-Lining,Ridge+Along-Lining,Ridge-Lining,-FVector::UpVector,CedarWood);
            Lodges.Rod(Zinc,Eave,Eave+Along,.091,.091,6,Iron);
            for(int I=0;I<=20;++I){
                const auto Q=Along*(I*.05);
                Relics.Rod(Zinc,Eave+Q,Ridge+Q,.046,.046,4,Iron);
            }
            const double Y=-1.+T*4.12;
            Block(Wood,Inside,Y,.463,.21,6.12,.93,Wash);
            Block(Wood,Inside,-1.+T*1.055,1.2,.28,.16,2.4,0xD5C8A1);
            for(double U:{1.23,3.24,5.25,7.})Block(Board,Inside,-1.+T*U,1.65,.24,.31,1.51,Paint);
            for(int I=0;I<3;++I){
                const double WY=-1.+T*(2.23+1.996*I);
                const bool Broken=(I==1&&T==S)||(I==2&&S<0.);
                for(double N:{-.854,0.,.854})Block(Board,Inside,WY+N,1.66,.14,.075,1.46,0xCEBF9B);
                for(double H:{.93,2.01,2.357})Block(Board,Inside,WY,H,.18,1.82,.072,0xCEBF9B);
                Block(Zinc,Inside-.098*S,WY,.924,.37,1.9,.05,0x8B8E7F);
                if(!Broken)Block(Glass,Inside,WY,2.18,.045,1.66,.29,0x344D52);
                else for(int J=0;J<3;++J){
                    const auto Q=P+FVector(Inside-.14*S,WY,1.19+J*.41);
                    Relics.Rod(Board,Q+FVector(0,-.96,-.21),Q+FVector(0,.96,.16),.101,.093,4,CedarWood);
                }
                // Rusting steel bunks, springs, rolled linen and enamel ends.
                const auto Bed=P+FVector(S*17.27,-1.+T*(1.9+2.08*I),.048);
                for(double A:{-1.,1.}){
                    for(double B:{-1.,1.})Relics.Box(Zinc,Bed+FVector(A*.98,B*.404,.398),{.052,.052,.795},Iron);
                    for(double H:{.38,.77})Relics.Box(Zinc,Bed+FVector(A*.98,0,H),{.042,.842,.052},Iron);
                    Relics.Box(Rust,Bed+FVector(0,.404*A,.37),{1.96,.053,.079},Iron);
                }
                if(I==1&&T!=S){
                    Relics.Box(Canvas,Bed+Lift(.466),{1.91,.775,.109},Ink(0x92725B));
                    Relics.Blob(Canvas,Bed+FVector(.67*S,.04,.578),{.25,.34,.086},Enamel,7,3,.019);
                }else for(int J=-6;J<=6;++J)Relics.Box(Rust,Bed+FVector(J*.145,0,.394),{.033,.808,.023},Iron);
            }
            // Bench rows face the stage with a clear 2.5 m aisle.
            const double BY=T>0?11.4:9.;
            for(double U:{-1.,1.})Block(Concrete,3.55*S+U*1.7,BY,.22,.21,.53,.44,0x786F5C);
            for(int I=-1;I<=1;++I)Block(Board,3.55*S,BY+.173*I,.465,4.6,.16,.077,I?Wash:Paint);
        }
    }
    // Summer cinema. Stepped apron, folded side curtains, a faded mountain
    // mural and the horn pair left pointing towards the empty benches.
    Block(Board,0,17.4,.275,12.,5.8,.59,0x644E3A);
    Block(Wood,0,20.,2.42,12.,.2,3.88,0x3B5E5D);
    Block(Zinc,0,17.47,4.51,12.44,6.21,.22,0x655548);
    for(double S:{-1.,1.}){
        Block(Board,S*5.72,17.35,2.43,.2,5.7,3.79,0x6B4E3A);
        for(int I=0;I<6;++I){
            const double Y=14.75+.114*FMath::Cos(I*2.7);
            Block(Canvas,S*(4.44+.24*I),Y,2.51,.292,.315,3.76,I%2?0x8E3B30:0x6C3028);
        }
        const auto Horn=P+FVector(S*5.48,14.46,3.86);
        Lodges.Rod(Zinc,Horn,Horn+FVector(0,-.454,-.19),.084,.294,10,Iron);
        Lodges.Rod(Rust,Horn+FVector(0,-.454,-.19),Horn+FVector(0,-.483,-.2),.247,.248,10,Ink(0x211F1B));
    }
    Block(Canvas,0,14.47,4.15,12.,.16,.52,0x874238);
    Inscription(TEXT("ЛЕТНИЙ  КИНОТЕАТР"),P+FVector(0,14.372,4.17),FRotator(0,0,0),34.f);
    Lodges.Rod(Canvas,P+FVector(2.07,19.84,3.02),P+FVector(2.07,19.81,3.02),.84,.84,20,Ink(0xD9974A));
    for(int I=0;I<5;++I){
        const auto Q=P+FVector(-3.55+1.72*I,19.78-I*.036,.58);
        Lodges.Face(Canvas,Q+FVector(-2.1,0,0),Q+FVector(2.31,0,0),Q+Lift(I%2?1.67:2.55),
            {0,-1,0},Ink(I%2?0x356260:0x6C9284));
    }
    // One seat has gone missing. Two uneven suspension chains are all
    // that remain on the far end of this A-frame.
    const auto Swings=P+FVector(15.,13.,2.7);
    Lodges.Rod(Rust,Swings-FVector(2.64,0,0),Swings+FVector(2.64,0,0),.079,.079,7,Iron);
    for(double S:{-1.,1.}){
        const auto Apex=Swings+FVector(2.48*S,0,0);
        for(double T:{-1.,1.})Lodges.Rod(Oxide,Apex,Apex+FVector(0,T*1.06,-2.74),.079,.083,7,Ink(0x467368));
        for(double T:{-1.,1.}){
            const auto Pin=Swings+FVector(S*1.13+T*.425,0,0);
            Lodges.Rod(Zinc,Pin,Pin-Lift(S<0.?2.21:1.58+.29*T),.015,.015,5,Iron);
        }
    }
    Lodges.Box(Board,Swings+FVector(-1.13,0,-2.21),{.99,.372,.088},Ink(0xBD7542));
    // Loose pennants sag on the guy lines between the two gables.
    for(double Y:{-8.4,6.37}){
        auto Cord=[&](int K){const double T=K/15.-1.;return P+FVector(15.*T,Y,3.63+.87*T*T);};
        for(int I=0;I<30;++I){
            const auto A=Cord(I),B=Cord(I+1);
            Relics.Rod(Zinc,A,B,.011,.011,4,Iron);
            if(I%7==3)continue;
            const auto Tail=(A+B)*.5+FVector(.083,.136,-.36-.04*(I%3));
            for(double S:{-1.,1.})Relics.Face(Canvas,A,B,Tail,{0,S,0},Ink(I%3==0?0xBB5340:I%3==1?0xD1AF55:0x659387));
        }
    }
    for(double S:{-1.,1.})for(const FVector2D Offset:{FVector2D(8.7,-14.5),FVector2D(19.2,-16.2),
            FVector2D(21.3,-4.8),FVector2D(21.6,8.5),FVector2D(10.2,17.9),FVector2D(19.,19.5)}){
        const auto Root=P+FVector(S*Offset.X,Offset.Y,-.07);
        const double H=Weathering.FRandRange(7.5f,14.f);
        WindbreakTree(Grove,Root,H,Weathering,true,true);
        TreeTrunk(FVector(Root.X,Root.Y,.016*H));
        for(int I=0;I<9;++I){
            const auto Tuft=Root+FVector(.8*FMath::Cos(I*2.39),.72*FMath::Sin(I*2.39),.02);
            Sedge(Relics,Tuft,Weathering,.36+.17*FMath::Cos(1.6*I),6);
        }
    }
    Emit(Lodges)->SetCullDistance(39500.f);
    Emit(Grove)->SetCullDistance(43000.f);
    Emit(Relics)->SetCullDistance(10800.f);
}

void MillDriftPad()
{
    const FVector P=Foot(-404.,1046.);
    const auto Strut=Ink(0x424B4D),Dust=Ink(0xBBB698),Rubber=Ink(0x2B3032);
    FBatch Circuit,Finish;
    // The parking lot is 56 x 44. Stay below the seasonal black ice
    // surface (17 mm at its edge) from BuildWeatherMarks.
    Circuit.Box(Asphalt,P-Lift(.053),{56,44,.12},Ink(0x595757));
    for(double S:{-1.,1.})for(int I=0;I<7;++I){
        const auto Line=P+FVector(24.68*S,(I-3.)*5.12,.009);
        Finish.Box(Paper,Line,{4.48,.105,.004},Dust);
        Finish.Box(Paper,Line+FVector(-2.2*S,.44,0),{.09,.92,.004},Dust);
    }
    for(int I=0;I<24;++I)for(int J=0;J<2;++J)
        Circuit.Box(Paper,P+FVector((I-11.5)*.49,-17.29+.49*J,.01),
           {.49,.49,.005},(I+J)%2?Rubber:Dust);
    // Faded pairs of non-concentric rubber traces left by the two axles.
    for(int K=0;K<5;++K)for(double TyreOffset:{-.719,.719}){
        auto Track=[&](int I,double Side){
            const double T=K*2.7+I*.089;
            const double R=6.4+.85*K+.036*I+TyreOffset+.076*Side+.21*FMath::Cos(T*2.61);
            return P+FVector((K-2.)*5.48+R*FMath::Cos(T),4.97*FMath::Sin(4.1*K)+R*FMath::Sin(T),.011+.001*K);
        };
        for(int I=0;I<67;++I){
            if((I+4*K)%18==0)continue;
            Finish.Quad(Asphalt,Track(I,-1.),Track(I,1.),Track(I+1,1.),Track(I+1,-1.),
                FVector::UpVector,Ink((I+K)%3?0x39393A:0x43403E));
        }
    }
    // Tapered precast safety walls with lifting eyes and sloped skirts.
    // The north and south openings are both twelve metres clear.
    auto Wall=[&](FVector Start,FVector Direction,FVector Inward,double Span,int Count){
        const double Step=Span/Count;
        for(int I=0;I<Count;++I){
            const auto Q=Start+Direction*((I+.5)*Step),Edge=Direction*(Step*.5-.018);
            const auto Tone=Ink(I%3?0x878578:0x958F81);
            auto Pair=[&](double X1,double Z1,double X2,double Z2,const FVector& Out){
                const auto A=Q+Inward*X1+Lift(Z1),B=Q+Inward*X2+Lift(Z2);
                Circuit.Quad(Concrete,A+Edge,A-Edge,B-Edge,B+Edge,Out,Tone);
            };
            for(double S:{-1.,1.}){
                Pair(.359*S,-.02,.359*S,.208,Inward*S);
                Pair(.359*S,.208,.18*S,.49,Inward*S+Lift(.5));
                Pair(.18*S,.49,.119*S,.96,Inward*S);
                const auto End=Q+Edge*S;
                for(double D:{-1.,1.}){
                    const auto A=End+Inward*(D*.359),B=End+Inward*(D*.18)+Lift(.49);
                    Circuit.Quad(Concrete,End,A,A+Lift(.208),B,Direction*S,Tone);
                    Circuit.Quad(Concrete,End,B,End+Inward*(D*.119)+Lift(.96),End+Lift(.96),Direction*S,Tone);
                }
            }
            Pair(-.119,.96,.119,.96,FVector::UpVector);
            for(double U:{-.69,.69}){
                const auto Eye=Q+Direction*U+Lift(.95);
                for(double T:{-1.,1.})Finish.Rod(Rust,Eye+Direction*(.07*T),Eye+Lift(.102),.014,.014,4,Strut);
            }
            const auto A=Q+Inward*.196+Lift(.5),B=Q+Inward*.149+Lift(.9);
            Circuit.Quad(Rust,A-Edge,A+Edge,B+Edge,B-Edge,Inward,Ink(I%2?0x9D3A21:0xD4CAB2));
            if(I%3==0)for(double S:{-1.,1.}){
                const auto Peg=Q+Inward*(S*.169)+Lift(.756);
                Finish.Quad(Glass,Peg-Direction*.127,Peg+Direction*.127,Peg+Direction*.127+Lift(.08),
                            Peg-Direction*.127+Lift(.08),Inward*S,Ink(0xE2A252));
            }
        }
    };
    for(double S:{-1.,1.}){
        Wall(P+FVector(S*27.64,-21.5,0),{0,1,0},{-S,0,0},43.,15);
        for(double T:{-1.,1.})Wall(P+FVector(S*6.,T*21.64,0),{S,0,0},{0,-T,0},22.,8);
    }
    // Used tyres hang vertically on the concrete returns. The open centre
    // and sloping sidewall keep them legible even under the headlamps.
    for(double S:{-1.,1.})for(double T:{-1.,1.})for(int I=0;I<3;++I){
        const auto Hub=P+FVector(S*27.294,T*(13.15+I*1.03),.592);
        auto Rim=[&](int K,double Width,double Radius){
            const double Phi=K*PI/6.;
            return Hub+FVector(S*Width,Radius*FMath::Cos(Phi),Radius*FMath::Sin(Phi));
        };
        for(int K=0;K<12;++K){
            const auto Axis=Rim(K,0.,1.)-Hub;
            Finish.Quad(Canvas,Rim(K,.101,.346),Rim(K+1,.101,.346),Rim(K+1,-.078,.346),
                Rim(K,-.078,.346),Axis,Rubber);
            Finish.Quad(Canvas,Rim(K,-.078,.346),Rim(K+1,-.078,.346),Rim(K+1,-.102,.204),
                Rim(K,-.102,.204),{-S,0,0},Ink(I==1?0xB0563D:0x363434));
            Finish.Quad(Canvas,Rim(K,-.102,.204),Rim(K+1,-.102,.204),Rim(K+1,.12,.204),
                Rim(K,.12,.204),-Axis,Rubber);
        }
        Finish.Rod(Rust,Hub+Lift(.219),Hub+FVector(.342*S,0,.411),.028,.028,5,Strut);
    }
    // Two pools of light use the street-light budget, power cut and
    // distance check already shared with the town's other fixtures.
    for(double S:{-1.,1.}){
        const auto Root=P+FVector(S*27.64,3.8*S,0),Arm=Root+FVector(-S*2.15,0,9.12);
        Circuit.Rod(Concrete,Root,Root+Lift(9.26),.226,.112,8,Ink(0x81796B));
        Circuit.Rod(Zinc,Root+Lift(9.08),Arm,.083,.069,5,Strut);
        Circuit.Rod(Oxide,Root+Lift(7.44),Arm,.05,.05,5,Strut);
        Circuit.Box(Zinc,Arm,{.24,2.4,.136},Strut);
        for(int I=-1;I<=1;++I){
            const auto Body=Arm+FVector(0,.813*I,-.186);
            Circuit.Box(Oxide,Body,{.83,.764,.295},Strut);
            Circuit.Box(Glass,Body-Lift(.166),{.746,.666,.062},Ink(S>0?0xFFD797:0xD9EDE8));
            for(int J=-2;J<=2;++J)Finish.Box(Zinc,Body+FVector(J*.145,0,-.196),{.022,.76,.019},Strut);
        }
        StreetLamps.Add(LeisureLamp(Arm-Lift(.58),2520.f,S>0?0xFFD191:0xDAEAFF,480.f));
        const auto Post=P+FVector(6.26*S,-21.64,0);
        Circuit.Box(Zinc,Post+Lift(2.94),{.315,.331,5.88},Strut);
        for(int J=0;J<7;++J)Circuit.Box(Canvas,Post+Lift(1.16+.42*J),{.332,.35,.209},Ink(0xE6933C));
        // Outer route plates with black-and-amber chevrons.
        for(double T:{-1.,1.}){
            const auto Q=P+FVector(22.*S,21.64*T,0);
            for(double X:{-1.6,1.6})Circuit.Box(Oxide,Q+FVector(X,0,1.6),{.079,.077,1.47},Strut);
            Circuit.Box(Rust,Q+Lift(1.87),{4.68,.105,.984},Ink(0x242729));
            for(int I=-2;I<=2;++I)for(double U:{-1.,1.}){
                const auto V=Q+FVector(I*.9,-.064*T,1.87);
                const auto A=V+FVector(.31*S,0,.446*U);
                Circuit.Quad(Paper,V,V-FVector(.32*S,0,0),A-FVector(.32*S,0,0),A,{0,-T,0},Ink(0xD39337));
            }
        }
    }
    for(double Z:{4.61,5.84})Circuit.Box(Zinc,P+FVector(0,-21.64,Z),{12.94,.459,.164},Strut);
    Circuit.Box(Oxide,P+FVector(0,-21.64,5.227),{12.48,.24,1.14},Ink(0x314047));
    Inscription(TEXT("ЗА  ЦЕХАМИ    /    74"),P+FVector(0,-21.78,5.23),FRotator(0,0,0),70.f);
    Inscription(TEXT("ВЫЕЗД"),P+FVector(0,-21.49,5.23),FRotator(0,180,0),60.f);
    Emit(Circuit)->SetCullDistance(33000.f);
    auto* Trim=Emit(Finish);
    Trim->SetCullDistance(10800.f);
    Trim->SetCastShadow(false);
}

void BuildWinterStops()
{
    OldAirfieldBay();
    CedarPioneerCamp();
    MillDriftPad();
}
