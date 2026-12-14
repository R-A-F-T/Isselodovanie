    }else if(Item==TEXT("shawarma")){
        // Each ring follows the uneven lip. Eating unwraps the sleeve and
        // changes both the silhouette of the bite and the exposed filling.
        const int Portions=FMath::Clamp(Count,1,3);
        const double Height=.076+.051*Portions;
        const double Fold=.042+.022*Portions;
        constexpr int Sides=22;
        auto Rim=[&](int I,double T,double Padding){
            const double A=I*(2.*PI/Sides);
            const double Crimp=.0019*FMath::Sin(7.*A)+.0016*FMath::Cos(4.*A+T);
            const double Bite=Portions==3?0.:.024*FMath::Max(0.,FMath::Cos(A*2.+Portions));
            const double R=.036+.010*T+Padding+Crimp;
            return FVector(R*FMath::Cos(A),.85*R*FMath::Sin(A),
                T*(Height+.004*FMath::Sin(3.*A)+.003*FMath::Cos(9.*A)-Bite));
        };
        for(int I=0;I<Sides;++I){
            const double A=2.*PI*I/Sides;
            const FVector Normal(FMath::Cos(A),FMath::Sin(A),0.);
            const auto Upper=Rim(I,1.,0.),Next=Rim(I+1,1.,0.);
            B.Quad(Canvas,Rim(I,0.,0.),Rim(I+1,0.,0.),Next,Upper,Normal,Ink(I%4?0xE2B471:0xD6A058));
            B.Quad(Canvas,Upper,Next,Rim(I+1,1.,-.004),Rim(I,1.,-.004),Lift(1.),Ivory);
            B.Quad(Canvas,Rim(I,1.,-.004),Rim(I+1,1.,-.004),Rim(I+1,.78,-.004),Rim(I,.78,-.004),-Normal,Ink(0xB67A37));
            // Narrow interrupted parallel grill stripes follow the bread.
            for(int J=0;J<6;++J){
                const double Start=.55+.066*J+.052*FMath::Cos(A);
                const double End=.55+.066*J+.052*FMath::Cos(A+2.*PI/Sides);
                if((I*7+J*5)%13>1)
                    B.Quad(Canvas,Rim(I,Start,.00075),Rim(I+1,End,.00075),Rim(I+1,End+.023,.00075),
                            Rim(I,Start+.023,.00075),Normal,Ink((I+J)%3?0x9F5823:0x77411D));
            }
            const double F=Fold/Height;
            auto Sleeve=[&](double Low,double High,double Offset,uint32 Color){
                B.Quad(Paper,Rim(I,Low*F,Offset),Rim(I+1,Low*F,Offset),Rim(I+1,High*F,Offset),Rim(I,High*F,Offset),Normal,Ink(Color));
            };
            Sleeve(0.,1.,.003,I%3?0xF5E9CE:0xE2D6BA);
            Sleeve(.11,.15,.0037,0xBB3B2C);Sleeve(.63,.77,.0037,0xAA3521);
            Sleeve(.82,.845,.0037,0x23704C);
            Sleeve(.96,1.025,.0041,I%2?0xCBC6AE:0xE8E2CD);
            B.Face(Paper,FVector::ZeroVector,Rim(I,0.,.003),Rim(I+1,0.,.003),Lift(-1.),Ivory);
            B.Face(Canvas,Lift(Height-.014),Rim(I,.94,-.003),Rim(I+1,.94,-.003),Lift(1.),Ink(0x8B4625));
        }
        // Sliced chicken, ribbons of cabbage, tomato, herbs and garlic sauce.
        for(int I=0;I<29;++I){
            const double A=I*2.39996323+Portions,R=.005+.027*FMath::Sqrt(I/29.);
            const FVector V(R*FMath::Cos(A),R*.84*FMath::Sin(A),
                Height+(I%4)*.0025-(Portions<3?.021*FMath::Max(0.,FMath::Cos(2.*A+Portions)):0.));
            if(I%5==1)B.Box(Canvas,V,{.016,.005,.018},Ink(0xD94726),A+.81);
            else if(I%5==2||I%5==4){
                B.Box(Canvas,V,{.019,.003,.022},Ink(I%2?0x84A349:0xBCD36E),A);
                B.Box(Canvas,V+Lift(.01),{.012,.003,.008},Ink(0xE2DE9C),A-.7);
            }else{
                B.Blob(Canvas,V,{.011,.010,.012},Ink(I%2?0x914624:0xC4824B),6,4,.21);
                B.Box(Canvas,V+Lift(.009),{.014,.005,.004},Ivory,A);
            }
        }
    }else if(Item==TEXT("tarkhun")){
        const auto Emerald=Ink(0x156335),Gold=Ink(0xE9B745);
        B.Rod(Glass,{0,0,.002},{0,0,.015},.029,.034,20,Emerald);
        B.Rod(Glass,{0,0,.015},{0,0,.166},.034,.034,20,Emerald);
        B.Rod(Glass,{0,0,.166},{0,0,.202},.034,.016,20,Emerald);
        B.Rod(Glass,{0,0,.202},{0,0,.273},.016,.012,16,Emerald);
        B.Rod(Glass,{0,0,.264},{0,0,.274},.015,.015,16,Emerald);
        B.Rod(Glass,{0,0,.274},{0,0,.275},.010,.010,16,Ink(0x062412));
        if(!bOpen){
            B.Rod(Zinc,{0,0,.268},{0,0,.278},.016,.015,18,Gold);
            for(int I=0;I<18;++I)B.Box(Zinc,{.016*FMath::Cos(I*PI/9.),.016*FMath::Sin(I*PI/9.),.271},{.002,.002,.006},Amber,I*PI/9.);
        }
        if(Count>0)B.Rod(Glass,{0,0,.015},{0,0,.015+.0375*FMath::Min(4,Count)},.0342,.0342,20,Ink(0x255621));
        B.Rod(Paper,{0,0,.056},{0,0,.138},.035,.035,20,Ink(0xF9D673));
        for(double Level:{.059,.064,.130,.135})B.Rod(Paper,Lift(Level),Lift(Level+.002),.0356,.0356,20,Emerald);
        // Curved pixel lettering ТАРХУН is part of the mesh.
        const int Letters[6][5]={{7,2,2,2,2},{2,5,7,5,5},{6,5,6,4,4},{5,5,2,5,5},{5,5,7,1,6},{5,5,7,5,5}};
        for(int I=0;I<6;++I)for(int J=0;J<5;++J)for(int K=0;K<3;++K){
            if(!(Letters[I][J]&(4>>K)))continue;
            const double A=PI*.5+(I*4+K-11)*.086;
            B.Box(Canvas,{.0357*FMath::Cos(A),.0357*FMath::Sin(A),.107-J*.005},{.001,.00312,.0051},Emerald,A);
        }
        for(int K=-4;K<=4;++K)B.Box(Canvas,{K*.004,.0359-K*K*.00022,.077},{.003,.002,.009},Emerald,-K*.1);
    }else if(Item==TEXT("brush")){
        B.Rod(Zinc,{0,-.214,.032},{0,.214,.032},.009,.009,9,Steel);
        B.Rod(Rust,{0,-.197,.032},{0,-.043,.032},.016,.016,11,Ink(0x22343F));
        B.Box(Canvas,{0,.17,.035},{.035,.153,.022},Ink(0xE37323));
        for(int I=0;I<18;++I)B.Box(Canvas,{0,.10+I*.008,.015},{.03,.005,.03},Ink(I%2?0x293740:0x3D5363));
        B.Box(Canvas,{0,-.229,.029},{.09,.042,.006},Ink(0xDF6925));
        B.Box(Canvas,{0,-.25,.029},{.092,.007,.004},Ink(0x253139));
    }else if(Item==TEXT("snowball")){
        B.Blob(Canvas,{0,0,.044},{.047,.044,.044},Ink(0xD6E4EC),11,7,.13);
        for(int I=0;I<11;++I)B.Blob(Canvas,{.033*FMath::Cos(I*2.3),.031*FMath::Sin(I*2.3),.055+.016*FMath::Cos(I*3.1)},
            {.012,.011,.013},Ink(I%2?0xEFF6FB:0xBDCDDC),6,3,.12);
    }else if(Item==TEXT("spare")){
        const auto Rubber=Ink(0x222329);
        B.Rod(Rust,Lift(.004),Lift(.165),.277,.277,24,Rubber);
        B.Rod(Zinc,Lift(.166),Lift(.175),.177,.177,24,Steel);
        B.Rod(Rust,Lift(.176),Lift(.19),.056,.056,14,Rubber);
        for(int I=0;I<32;++I){
            const double A=I*PI/16.;
            const FVector D(FMath::Cos(A),FMath::Sin(A),0.);
            B.Box(Rust,D*.277+Lift(.083),{.009,.037,.14},Ink(0x34363A),A);
            if(I%4==0)B.Rod(Rust,D*.133+Lift(.175),D*.133+Lift(.178),.019,.019,7,Rubber);
            if(I%8==0)B.Rod(Zinc,D*.072+Lift(.175),D*.072+Lift(.189),.01,.01,6,Steel);
        }
    }else if(Item==TEXT("folding_grill")){
        const auto Soot=Ink(0x3A3934);
        B.Box(Rust,{0,0,.006},{.485,.254,.012},Soot);
        for(double Side:{-1.,1.}){
            B.Box(Rust,{.239*Side,0,.07},{.008,.25,.135},Soot);
            B.Box(Rust,{0,.125*Side,.064},{.485,.008,.124},Soot);
            for(int K=-4;K<=4;K++){
                B.Box(Zinc,{K*.051,Side*.125,.129},{.044,.009,.012},Steel);
                B.Rod(Rust,{K*.051,Side*.129,.045},{K*.051,Side*.131,.045},.01,.01,7,Ink(0x0B1114));
            }
            for(double End:{-1.,1.})B.Box(Rust,{Side*.216,End*.111,.032},{.021,.021,.064},Steel);
        }
