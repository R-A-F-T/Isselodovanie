#include "AlderLunch.inl"
    // Small hand props also appear on seats, at the grill and inside the open boot.
    }else if(Item==TEXT("tea")){
        // Cut-glass tumbler with a fluted nickel holder and rolled wire handle.
        B.Rod(Zinc,Lift(.002),Lift(.009),.043,.044,16,Steel);
        B.Rod(Glass,Lift(.006),Lift(.111),.031,.037,16,Ink(0xB4C7B5));
        B.Rod(Canvas,Lift(.078),Lift(.098),.033,.035,16,Ink(0x8B421B));
        B.Rod(Glass,Lift(.109),Lift(.114),.038,.038,16,Ink(0xDEDDCF));
        B.Rod(Zinc,Lift(.012),Lift(.017),.037,.037,16,Steel);
        B.Rod(Zinc,Lift(.057),Lift(.066),.038,.038,16,Steel);
        for(int I=0;I<16;++I){
            const auto Wall=[&](double K,double H){
                return FVector(.036*FMath::Cos(.392699*K),.036*FMath::Sin(.392699*K),H);
            };
            B.Rod(Zinc,Wall(I,.016),Wall(I+.5,.057),.0014,.0016,5,Steel);
            B.Rod(Zinc,Wall(I+.5,.057),Wall(I+1,.016),.0014,.0016,5,Steel);
        }
        B.Rod(Zinc,{.034,0,.056},{.071,0,.085},.005,.004,6,Steel);
        B.Rod(Zinc,{.071,0,.085},{.069,0,.042},.004,.005,6,Steel);
        B.Rod(Zinc,{.069,0,.042},{.035,0,.017},.005,.004,6,Steel);
        B.Rod(Paper,{-.009,.005,.098},{-.009,.005,.103},.019,.02,11,Ink(0xE8CC45));
        for(int I=0;I<7;++I)B.Rod(Paper,{-.009,.005,.104},
            {-.009+.018*FMath::Cos(.8976*I),.005+.018*FMath::Sin(.8976*I),.104},.001,.001,4,Ivory);
    }else if(Item==TEXT("noodles")){
        // Rectangular packet, broken foil flap and a comb of fork tines.
        B.Box(Paper,{0,0,.028},{.161,.112,.053},Ivory);
        B.Box(Canvas,{0,0,.029},{.162,.113,.028},Ink(0xA32F20));
        B.Box(Paper,{0,0,.056},{.177,.124,.006},Ivory);
        B.Box(Canvas,{0,0,.059},{.155,.107,.005},Ink(0xCA8A38));
        for(int I=-4;I<=4;++I)for(int J=-5;J<5;++J){
            auto Curve=[&](int K){return FVector(.014*K,.010*I+.004*FMath::Cos(1.7*K+I),.063+.003*FMath::Sin(static_cast<double>(K+I)));};
            B.Rod(Paper,Curve(J),Curve(J+1),.0025,.0024,4,I%2?Ink(0xE5C47A):Ink(0xEACC92));
        }
        for(int I=0;I<19;++I)B.Box(Canvas,{.059*FMath::Sin(I*3.48),.042*FMath::Cos(I*6.92),.067},
            {.005,.007,.004},Ink(I%3?0x466830:0xCA6523),I*.63);
        B.Quad(Paper,{-.088,.062,.059},{.088,.062,.059},{.088,.083,.101},{-.088,.083,.101},{0,-1,1},Ink(0xC44324));
        B.Rod(Paper,{.032,-.017,.07},{.107,-.048,.145},.006,.005,6,Ivory);
        for(int I=0;I<4;++I)B.Rod(Paper,{.033,-.027+.006*I,.072},{.01,-.015+.006*I,.067},.0014,.0015,4,Ivory);
    }else if(Item==TEXT("shovel")){
        // Short car shovel. The curved pressed scoop has separate upper and
        // lower skins, a zinc wear strip, stamped ribs and a red D grip.
        const auto Enamel=Ink(0x447089),RedGrip=Ink(0xC64327),WearEdge=Ink(0xBCC6C6);
        auto Bowl=[](int Row,double Side){
            const double T=Row/5.;
            return FVector(Side*(.132-.031*T*T),-.457+.249*T,.004+.045*T*T+.014*Side*Side*T);
        };
        for(int I=0;I<5;++I){
            for(int J=0;J<6;++J){
                const double U=J/3.-1.,V=(J+1)/3.-1.;
                const auto A=Bowl(I,U),E=Bowl(I,V),F=Bowl(I+1,V),G=Bowl(I+1,U);
                const FVector Thick(0,0,.004);
                B.Quad(Zinc,A,E,F,G,{0,0,1},Enamel);
                B.Quad(Zinc,A-Thick,E-Thick,F-Thick,G-Thick,{0,0,-1},Ink(0x294962));
                if(I==4)B.Quad(Zinc,G,F,F-Thick,G-Thick,{0,1,0},WearEdge);
            }
            for(double Side:{-1.,1.}){
                const auto A=Bowl(I,Side),Z=Bowl(I+1,Side);
                B.Rod(Zinc,A,Z,.004,.004,6,Enamel);
                B.Rod(Zinc,Bowl(I,.49*Side),Bowl(I+1,.49*Side),.003,.004,6,Ink(0x6292A5));
            }
        }
        B.Box(Zinc,{0,-.453,.005},{.271,.017,.007},WearEdge);
        for(int I=-2;I<=2;++I)B.Box(Rust,{I*.052,-.45,.009},{.006,.005,.002},Steel);
        B.Rod(Board,{0,-.254,.047},{0,.062,.032},.014,.016,10,Ink(0xD6A263));
        B.Rod(Zinc,{0,-.336,.016},{0,-.179,.053},.009,.019,10,Steel);
        B.Rod(Zinc,{-.021,-.207,.047},{.021,-.207,.047},.003,.003,6,WearEdge);
        for(double Side:{-1.,1.})
            B.Rod(Canvas,{0,.05,.032},{Side*.058,.114,.032},.014,.011,7,RedGrip);
        B.Rod(Canvas,{-.064,.114,.032},{.064,.114,.032},.014,.014,10,RedGrip);
        B.Rod(Canvas,{-.042,.114,.032},{.042,.114,.032},.015,.015,10,Ink(0x272D33));
    }else if(Item==TEXT("planks")){
        // Two sawn pine boards, split end grain and an old luggage strap.
        const auto PineTone=Ink(0xCB9257),Scuff=Ink(0x875934);
        for(int I=0;I<2;++I){
            const double X=I?.008:-.008,Z=.017+I*.034;
            B.Box(Board,{X,0,Z},{.164,.544,.034},I?PineTone:Ink(0xAB7643));
            for(double Side:{-1.,1.}){
                B.Box(Board,{X,Side*.272,Z},{.163,.002,.033},Ink(0xDEA366));
                B.Box(Board,{X+Side*.081,0,Z+.015},{.003,.54,.003},Ink(0xEFBC81));
                B.Box(Board,{X+Side*.043,Side*.274,Z},{.002,.002,.026},Scuff);
                B.Box(Board,{X+Side*.043,Side*.236,Z+.017},{.002,.071,.001},Scuff);
            }
        }
        for(int I=0;I<8;++I){
            const double X=-.061+.019*I,Y=.16*FMath::Sin(I*1.6);
            B.Box(Board,{X,Y,.0683},{.002,.135+.02*(I%3),.001},I%2?Scuff:Ink(0xF5C488),.018);
        }
        B.Blob(Board,{.046,-.091,.068},{.009,.021,.0018},Scuff,9,4,.02);
        for(double Side:{-1.,1.}){
            B.Box(Canvas,{0,.118*Side,.035},{.182,.022,.072},Ink(0x425560));
            B.Box(Zinc,{.033,.118*Side,.072},{.033,.025,.006},Steel);
            B.Box(Canvas,{.033,.118*Side,.076},{.015,.017,.003},Ink(0x232B2E));
        }
    }else if(Item==TEXT("jump_leads")){
        // Paired insulated cables with four crimped copper jaws.
        for(double Side:{-1.,1.}){
            const auto Jacket=Side<0?Ink(0x242B31):Ink(0xCA3D2D);
            auto Loop=[Side](int I){
                const double T=I*(2.*PI/20.);
                return FVector(.025*Side+.103*FMath::Cos(T),.132*FMath::Sin(T),.023+.019*Side+.028*I/40.);
            };
            for(int I=0;I<40;++I)B.Rod(Canvas,Loop(I),Loop(I+1),.006,.006,5,Jacket);
            for(double End:{-1.,1.}){
                const double X=Side*.133,Y=.055*End;
                B.Rod(Canvas,Loop(End<0?0:40),{X,Y,.025},.006,.006,6,Jacket);
                for(double Jaw:{-1.,1.}){
                    const double Z=.023+Jaw*.009;
                    B.Rod(Canvas,{X,Y,Z},{X,Y+.049*End,Z},.01,.007,7,Jacket);
                    B.Rod(Zinc,{X,Y+.041*End,Z},{X,Y+.083*End,.023+.003*Jaw},.006,.004,6,Ink(0xD48B47));
                }
                B.Rod(Zinc,{X-.013,Y+.05*End,.023},{X+.013,Y+.05*End,.023},.006,.006,7,Steel);
            }
        }
        B.Box(Paper,{0,.13,.036},{.054,.024,.073},Ivory);
        B.Box(Paper,{0,.13,.074},{.034,.015,.003},Ink(0x3A5962));
    }else if(Item==TEXT("shashlik")){
        B.Rod(Zinc,{0,-.25,.04},{0,.16,.04},.003,.006,8,Steel);
        B.Rod(Board,{0,.095,.04},{0,.195,.04},.013,.014,9,Amber);
        for(int I=0;I<5;I++){
            const double T=-.194+I*.058;
            B.Blob(Board,{0,T,.042},{.036,.033,.031},Ink(I%2?0xA44823:0x83371B),9,7,.11);
            B.Blob(Canvas,{0,T+.028,.04},{.031,.006,.029},Ink(0xE2B77A),9,6,.06);
            B.Rod(Rust,{-.018,T,.069},{.016,T,.069},.002,.003,6,Ink(0x422316));
        }
    }else if(Item==TEXT("grilled_fish")){
        B.Blob(Board,{0,0,.033},{.031,.126,.041},Ink(0xC8793D),12,8,.03);
        for(double K:{-1.,1.})B.Rod(Canvas,{0,.095,.03},{0,.17,.028+K*.027},.016,.005,7,Ink(0x8B4628));
        for(int I=-2;I<=2;I++)B.Rod(Rust,{-.023,I*.027-.008,.061},{.023,I*.027+.008,.061},.003,.003,6,Ink(0x5D2F17));
    }else if(Item==TEXT("mors")||Item==TEXT("soup")||Item==TEXT("mushroom_mix")){
        B.Rod(Canvas,{0,0,.004},{0,0,.096},.053,.06,18,Ivory);
        B.Rod(Zinc,{0,0,.094},{0,0,.1},.061,.061,18,Ink(0x32677F));
        B.Rod(Canvas,{0,0,.099},{0,0,.101},.056,.056,18,Item==TEXT("mors")?Ink(0x952336):Ink(0xA9652D));
        for(int I=0;I<7;I++){
            auto Grip=[](double A){return FVector(.054+.034*FMath::Sin(A),0,.05+.034*FMath::Cos(A));};
            B.Rod(Zinc,Grip(PI*I/7.),Grip(PI*(I+1)/7.),.005,.005,7,Ivory);
        }
    }else if(Item==TEXT("mushroom")){
        B.Rod(Canvas,{0,0,0},{.006,0,.067},.023,.015,10,Ivory);
        B.Blob(Board,{.006,0,.071},{.059,.063,.029},Ink(0x9B4D26),12,7,.05);
        B.Rod(Canvas,{.005,0,.051},{.005,0,.057},.043,.051,12,Ivory);
    }else if(Item==TEXT("berries")){
        for(int I=0;I<11;I++){
            const double A=I*2.4,R=.014*FMath::Sqrt(double(I));
            B.Blob(Glass,{R*FMath::Cos(A),R*FMath::Sin(A),.015+.003*(10-I)},{.016,.016,.018},Ink(I%3?0xA52936:0x6B1D36),8,5,.06);
        }
    }else if(Item==TEXT("antler")){
        for(int I=0;I<4;I++){
            FVector Tip(0,-.04*I,.011+.014*I);
            B.Rod(Board,Tip+FVector(0,.04,-.014),Tip,.014-.002*I,.012-.002*I,9,Amber);
            B.Rod(Board,Tip,Tip+FVector(.027,-.024,.062),.009,.002,8,Ivory);
        }
    }else if(Item==TEXT("fur")||Item==TEXT("mittens")){
        for(double Side:{-1.,1.}){
            B.Blob(Canvas,{Side*.052,0,.028},{.051,.109,.032},Ink(0x94613A),11,7,.07);
            if(Item==TEXT("mittens")){
                B.Blob(Canvas,{Side*.094,.005,.028},{.019,.044,.02},Ink(0xAF835F));
                B.Rod(Canvas,{Side*.052,.074,.028},{Side*.052,.113,.028},.041,.039,10,Ivory);
            }
        }
    }else if(Item==TEXT("feather")||Item==TEXT("case_rod")||Item==TEXT("lucky_charm")){
        B.Rod(Board,{0,.076,.01},{0,-.084,.01},.003,.001,6,Ivory);
        for(double Side:{-1.,1.})for(int I=0;I<13;I++){
            const double T=.04-I*.008;
            B.Rod(Canvas,{0,T,.01},{Side*.023,T-.017,.015},.005,.002,5,I%4?Ivory:Ink(0x536560));
        }
        if(Item!=TEXT("feather"))B.Blob(Canvas,{0,.039,.014},{.014,.028,.014},Ink(0xD04420),10,6,.02);
    }else if(Item==TEXT("camera")){
        // Enamel top plate, shutter, advance knob and a ridged lens barrel.
        const auto Rubber=Ink(0x23262B),Trim=Ink(0xB4B7AF),Black=Ink(0x151A20);
        B.Box(Canvas,{0,0,.044},{.146,.053,.077},Rubber);
        for(double K:{-1.,1.}){
            B.Box(Zinc,{0,0,.044+K*.038},{.147,.054,.009},Trim);
            B.Rod(Canvas,{K*.071,0,.008},{K*.071,0,.08},.017,.017,12,Rubber);
            B.Rod(Zinc,{K*.054,0,.087},{K*.054,0,.095},.012,.013,16,Black);
            B.Rod(Zinc,{K*.054,0,.095},{K*.054,0,.097},.009,.009,14,K>0?Ink(0xCB4431):Trim);
            B.Box(Zinc,{K*.079,.009,.067},{.014,.009,.009},Trim);
            B.Rod(Canvas,{K*.083,.009,.066},{K*.091,.033,.015},.003,.003,6,Ink(0x744632));
        }
        B.Rod(Canvas,{-.091,.033,.015},{0,.068,.011},.003,.003,6,Ink(0x744632));
        B.Rod(Canvas,{.091,.033,.015},{0,.068,.011},.003,.003,6,Ink(0x744632));
        B.Box(Zinc,{0,0,.09},{.051,.045,.018},Trim);
        B.Box(Glass,{0,.023,.09},{.03,.004,.013},Black);
        B.Box(Glass,{0,-.023,.09},{.036,.003,.012},Ink(0xAED9E0));
        B.Box(Zinc,{-.046,-.027,.058},{.024,.004,.008},Ivory);
        B.Box(Glass,{0,.027,.044},{.081,.004,.049},Ink(0x203D45));
        for(int I=0;I<4;I++)B.Box(Zinc,{.05,.027,.023+I*.012},{.008,.005,.006},Steel);
        auto Ring=[&](double A,double Z,double Radius,FLinearColor Tint){
            B.Rod(Zinc,{0,-A,.042},{0,-Z,.042},Radius,Radius,20,Tint);
        };
        Ring(.026,.034,.036,Steel);Ring(.034,.083,.032,Black);
        for(int I=0;I<5;I++)Ring(.04+I*.007,.043+I*.007,.034,Rubber);
        Ring(.078,.08,.033,Amber);Ring(.083,.084,.028,Ink(0x50687C));
        Ring(.084,.085,.023,Ink(0x203241));Ring(.085,.086,.013,Black);
        B.Blob(Glass,{-.013,-.086,.053},{.006,.002,.003},Ink(0x86B0DC),9,5,.02);
    }else if(Item==TEXT("speaker")){
        const auto Hull=Ink(0x243138),Trim=Ink(0x11191E),Face=Ink(0x343F42);
        B.Box(Canvas,{0,0,.078},{.266,.091,.149},Hull);
        B.Box(Canvas,{0,-.048,.078},{.247,.01,.131},Trim);
        B.Box(Canvas,{0,.048,.077},{.243,.008,.125},Face);
        for(double Side:{-1.,1.}){
            B.Box(Canvas,{Side*.105,0,.011},{.034,.073,.021},Trim);
            B.Rod(Canvas,{Side*.126,0,.012},{Side*.126,0,.144},.025,.025,12,Hull);
            B.Rod(Rust,{Side*.084,0,.143},{Side*.074,0,.194},.009,.011,8,Trim);
            const double X=Side*.061;
            B.Rod(Zinc,{X,-.052,.078},{X,-.057,.078},.057,.057,20,Amber);
            B.Rod(Canvas,{X,-.057,.078},{X,-.06,.078},.054,.052,20,Trim);
            B.Rod(Canvas,{X,-.06,.078},{X,-.064,.078},.047,.024,18,Face);
            B.Blob(Canvas,{X,-.064,.078},{.018,.006,.018},Trim,12,6,.01);
            for(int I=-5;I<=5;I++){
                const double Z=.078+.009*I;
                const double Half=FMath::Sqrt(.051*.051-FMath::Square(.009*I));
                B.Rod(Zinc,{X-Half,-.071,Z},{X+Half,-.071,Z},.00125,.00125,5,Ink(0x536064));
            }
        }
        B.Rod(Canvas,{-.074,0,.194},{.074,0,.194},.013,.013,10,Trim);
        for(int I=0;I<5;I++){
            B.Box(Canvas,{.022*(I-2),-.010,.154},{.016,.016,.008},I==2?Ink(0xE79744):Face);
            B.Box(Paper,{.022*(I-2),-.010,.158},{.007,.002,.001},Ivory);
        }
        B.Box(Canvas,{0,-.057,.026},{.036,.009,.012},Ink(0xDB6D31));
        B.Box(Glass,{.101,0,.154},{.019,.005,.003},Ink(0x5DCCB2));
        for(int I=0;I<7;I++)B.Box(Canvas,{.009*(I-3),.053,.081},{.005,.003,.041},Trim);
    }else if(Item==TEXT("coupon")||Item==TEXT("trophy")){
        const auto Brass=Ink(0xCE9347);
        B.Rod(Zinc,{0,0,.001},{0,0,.007},.03,.03,22,Brass);
        B.Rod(Canvas,{0,0,.007},{0,0,.008},.026,.026,22,Ink(0x1B4245));
        for(int I=0;I<3;I++){
            const double X=.012*(1-I*.25);
            B.Rod(Zinc,{-X,-.009+I*.007,.009},{0,.002+I*.007,.009},.0015,.0015,6,Brass);
            B.Rod(Zinc,{X,-.009+I*.007,.009},{0,.002+I*.007,.009},.0015,.0015,6,Brass);
        }
        B.Box(Zinc,{0,-.011,.009},{.003,.008,.002},Brass);
        if(Item==TEXT("trophy"))for(double Side:{-1.,1.})
            B.Box(Canvas,{Side*.009,.036,.004},{.013,.039,.004},Ink(0x993927),-.22*Side);
    }else if(Item==TEXT("field_bow")||Item==TEXT("field_zoom")||Item==TEXT("field_tool")){
        // The Trail Club issues its three games in coloured, sealed canvas cases.
        const auto Cordura=Item==TEXT("field_bow")?Ink(0x345D52):Item==TEXT("field_zoom")?Ink(0x414669):Ink(0x73442D);
        const auto Edge=Ink(0x272D2C);
        B.Box(Canvas,{0,0,.055},{.28,.132,.102},Cordura);
        B.Box(Canvas,{0,0,.059},{.283,.134,.009},Edge);
        for(double Side:{-1.,1.}){
            B.Rod(Canvas,{Side*.135,0,.006},{Side*.135,0,.105},.032,.032,9,Cordura);
            B.Box(Canvas,{Side*.09,0,.056},{.019,.136,.107},Edge);
            B.Box(Zinc,{Side*.09,.07,.058},{.024,.008,.022},Steel);
            B.Box(Canvas,{Side*.09,.075,.058},{.015,.002,.012},Edge);
            B.Box(Canvas,{Side*.05,0,.113},{.016,.016,.019},Edge);
        }
        B.Box(Canvas,{0,0,.123},{.116,.016,.015},Edge);
        B.Box(Paper,{0,.069,.056},{.077,.003,.043},Ivory);
        for(int I=0;I<3;I++)B.Box(Paper,{-.014+I*.014,.071,.056},{.008,.002,.01+I*.006},Cordura);
