// Disused lakeside sanatorium. The open shell, two landings and return
// flights share dimensions with sanatorium() and stairs() in tract.js.
void Infirmary(){
    const FVector P=Foot(577.,757.);
    FBatch Shell,Rooms;
    auto Block=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Shell.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    auto Item=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Rooms.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    auto Label=[&](const TCHAR* Name,double X,double Y,double Z,double Yaw,double Size){
        Inscription(Name,P+FVector(X,Y,Z),FRotator(0,Yaw,0),Size);
    };
    FRandomStream Wear(Seed^0x1862AF);
    constexpr uint32 Plaster=0xBAAE90,Grout=0x837C6C,Frame=0xC8C4B1,Boarding=0x675342;
    // Outward-facing strip windows with intact mullions, exposed brick,
    // boarded panes and missing glass. Interiors and lake remain in view.
    for(double Side:{-1.,1.}){
        Block(Concrete,Side*17.85,0,5.4,.30,13.,11.1,Plaster);
        Block(Concrete,Side*17.85,0,11.31,.30,13.,.96,Grout);
        Block(Zinc,Side*17.85,0,11.81,.36,13.,.073,0x646C6D);
        Block(Concrete,0,Side*6.36,11.31,36.,.28,.96,Plaster);
        Block(Zinc,0,Side*6.36,11.81,36.16,.37,.073,0x686D68);
        for(int I=-5;I<=5;++I){
            const double X=I*3.23,Y=Side*6.36;
            Block(Concrete,X+1.48,Y,5.45,.31,.316,10.96,Grout);
            for(int Storey=0;Storey<3;Storey++){
                const double Z=.12+Storey*3.60;
                const bool Door=I==0&&Side<0.&&Storey==0;
                Block(Concrete,X,Y,Z+3.16,3.23,.29,.88,Plaster);
                if(Door){
                    for(double Sign:{-1.,1.})Block(Oxide,Sign*1.126,Y,Z+1.36,.25,.34,2.72,0x3B5855);
                    Block(Oxide,0,Y,Z+2.55,2.21,.33,.36,0x46635E);
                    continue;
                }
                Block(Concrete,X,Y,Z+.47,3.23,.29,.94,Storey?Plaster:Grout);
                Block(Zinc,X,Y,Z+.94,3.24,.42,.072,Frame);
                for(double U:{-1.42,-.45,.56,1.31})
                    Block(Board,X+U,Y,Z+1.83,.085,.124,1.78,Frame);
                Block(Board,X,Y,Z+2.35,3.24,.126,.069,Frame);
                if(Wear.FRand()<.69f)
                    Block(Glass,X+.065,Y,Z+2.55,.933,.051,.292,0x3C4B4C);
                if(Wear.FRand()<.23f)
                    for(int K=-1;K<=1;++K)
                        Shell.Rod(Board,P+FVector(X-1.49,Y+Side*.236,Z+1.39+K*.28),
                            P+FVector(X+1.49,Y+Side*.236,Z+2.16+K*.35),.107,.097,4,Ink(Boarding));
                if(Storey==0||I%3)continue;
                Block(Concrete,X,Y+Side*.74,Z+.82,3.24,1.53,.14,Grout);
                Block(Rust,X,Y+Side*1.44,Z+1.86,3.22,.065,.067,0x6E5541);
                for(int K=-5;K<=5;++K)
                    Block(Oxide,X+K*.303,Y+Side*1.44,Z+1.358,.035,.038,1.016,0x545F58);
            }
        }
        for(int I=0;I<16;++I){
            const double X=Wear.FRandRange(-17.4f,17.4f),Z=Wear.FRandRange(3.1f,10.3f);
            const int Row=FMath::FloorToInt(Z/3.6);
            const double H=Row*3.6+3.2;
            for(int J=0;J<5;++J)Item(Concrete,X+.215*(J%3)+.1*(J/3),Side*6.52,H+.12*(J/3),
                .21,.036,.105,J%2?0x956453:0x9E7362);
        }
        for(double X:{-14.08,14.08})
            Shell.Rod(Zinc,P+FVector(X,Side*6.67,.32),P+FVector(X,Side*6.67,11.08),.081,.095,7,Ink(0x606966));
    }
    Block(Concrete,0,-7.42,3.23,8.52,2.87,.35,Grout);
    for(double X:{-3.74,3.74})Block(Concrete,X,-8.44,1.49,.32,.32,3.28,Frame);
    Block(Oxide,0,-8.86,3.25,8.43,.064,.67,0x455754);
    Label(TEXT("ГЛАВНЫЙ КОРПУС"),0,-8.91,3.25,0.,26.);
    Block(Rust,0,-6.37,11.63,13.2,.27,1.27,0x714F43);
    Label(TEXT("САНАТОРИЙ «СОСНЫ»"),0,-6.53,11.64,0.,58.);
    Block(Concrete,0,0,-.068,36.,13.,.37,Grout);
    for(int Storey=0;Storey<=3;++Storey){
        const double Z=.12+Storey*3.60;
        const bool Roof=Storey==3;
        if(Storey){
            Block(Concrete,-3.49,0,Z-.117,29.03,13.,.234,Roof?0x605F5B:0xA29B80);
            Block(Concrete,14.5,-5.60,Z-.117,7.,1.8,.234,Grout);
        }
        const uint32 Trim=Storey==0?0x4C7269:Storey==1?0x567573:0x8B6B57;
        // A low wall on the roof follows the bearing walls below it.
        auto Partition=[&](double X,double Y,double W,double D){
            Block(Concrete,X,Y,Z+.53,W,D,1.06,Trim);
            Block(Board,X,Y,Z+1.025,W+.042,D+.042,.095,0x594734);
            if(!Roof)Block(Concrete,X,Y,Z+2.3,W,D,2.48,0xC6BC9F);
        };
        for(double Side:{-1.,1.}){
            Partition(-9,Side*4.32,.22,4.36);
            Partition(-14.,Side*1.77,8.,.22);
            Partition(5.3,Side*1.77,5.25,.22);
        }
        Partition(11.,.9,.26,11.2);Partition(14.5,0,.16,9.4);
        Block(Board,-4.3,-3.3,Z+.47,4.4,.74,.94,0x715741);
        Block(Board,-4.3,-3.3,Z+.96,4.54,.8,.092,0x503E32);
        if(Roof){
            Block(Zinc,12.76,-4.69,Z+.53,3.35,.067,1.06,0x4E625E);
            for(double X:{-16.6,-13.9,-11.2}){
                Block(Concrete,X,-4.76,Z+.38,1.,2.,.76,0x8B8879);
                Block(Zinc,X,-4.76,Z+.82,1.11,2.11,.12,0x555C5B);
            }
            Block(Zinc,-4.3,-3.3,Z+1.3,4.5,.85,.66,0x7C827C);
            for(int J=0;J<6;++J)Item(Rust,-4.3,-2.86,Z+1.08+J*.087,4.32,.04,.039,0x464C47);
            break;
        }
        if(!Storey)Block(Zinc,16.18,-4.69,Z+.53,3.22,.067,1.06,0x4E625E);
        Block(Concrete,14.5,5.6,Z+1.705,7.,1.8,.19,Grout);
        for(int Flight=0;Flight<2;++Flight){
            const double Sign=Flight?-1.:1.,X=Flight?16.1:12.75;
            for(int I=0;I<15;++I){
                const double Y=Sign*(9.4*(I+.5)/15.-4.7);
                const double Top=Z+Flight*1.8+(I+1)*.12;
                Block(Concrete,X,Y,Top-.143,Flight?3.:3.2,.637,.286,0x97907D);
                Item(Zinc,X,Y-Sign*.285,Top+.009,Flight?3.:3.2,.057,.021,0x626960);
                if(I%2==0)Item(Oxide,X-1.34,Y,Top+.439,.042,.042,.88,0x485448);
            }
            Rooms.Rod(Board,P+FVector(X-1.34,-Sign*4.7,Z+Flight*1.8+.941),
                P+FVector(X-1.34,Sign*4.7,Z+Flight*1.8+2.741),.053,.053,7,Ink(0x614836));
        }
        Label(Storey==0?TEXT("1   КЛУБ"):Storey==1?TEXT("2   ПАЛАТЫ"):TEXT("3   НА КРЫШУ"),
            12.63,-6.16,Z+1.62,180.,21.);
        // Linoleum seams, broken ceiling strips and scattered patient files.
        for(int I=-17;I<11;I+=2)Item(Seam,I,0.,Z+.007,.021,12.43,.012,0x807961);
        for(int I=-3;I<=3;++I){
            Item(Zinc,I*4.,0.,Z+3.27,1.37,.35,.127,0x787B70);
            if(I%3)Item(Glass,I*4.,0.,Z+3.19,1.18,.27,.059,0xBBB99B);
        }
        for(int I=0;I<22;++I){
            const double U=Wear.FRandRange(-7.3f,-2.f),V=Wear.FRandRange(-4.f,.9f);
            Rooms.Box(Paper,P+FVector(U,V,Z+.018+.001*I),{.208,.286,.008},Ink(I%2?0xC3B688:0xE2D9B6),I*.811);
        }
        for(int I=0;I<6;++I){
            Item(Board,-5.3+.68*I,-3.3,Z+1.13,.14,.52,.33,I%2?0x714637:0x494D48);
            Item(Paper,-5.3+.68*I,-2.991,Z+1.13,.09,.031,.18,0xD5CFB7);
        }
        // West ward has enamel bed frames with missing mattresses.
        for(int I=0;I<3;++I){
            const double X=-16.6+I*2.7;
            for(double U:{-.47,.47})for(double Y:{-5.73,-3.79})
                Item(Oxide,X+U,Y,Z+.442,.051,.051,.89,0x7D867B);
            for(double Y:{-5.73,-3.79})Item(Oxide,X,Y,Z+.884,.96,.052,.059,0xA3A48E);
            Item(Rust,X,-4.76,Z+.404,1.,2.,.09,0x695849);
            if(I==Storey)continue;
            Item(Canvas,X,-4.76,Z+.54,.944,1.94,.18,0xB4A98F);
            Item(Canvas,X,-5.39,Z+.708,.722,.54,.144,0xC2B697);
            Item(Canvas,X,-4.28,Z+.659,.97,.85,.108,0x596760);
        }
        if(Storey){
            // Torn curtains and the low old assembly stage in the day room.
            Item(Board,-16.74,4.,Z+.193,1.91,4.14,.386,Boarding);
            for(double Side:{-1.,1.})for(int I=0;I<4;++I)
                Item(Canvas,-15.73+.06*(I%2),4.+Side*(1.9-I*.16),Z+1.79,.15,.17,2.89,
                    I%2?0x64383B:0x794340);
            Item(Paper,-17.62,4.,Z+1.74,.048,2.86,1.99,0xBFBBA9);
            continue;
        }
        Label(TEXT("РЕГИСТРАТУРА"),-4.3,-6.16,Z+2.84,180.,18.);
        Label(TEXT("ВОДОЛЕЧЕНИЕ"),-12.,1.63,Z+2.23,0.,18.);
        // Dry hydrotherapy bath. Steps on the corridor side are worn through
        // to concrete. The player can enter and walk over its tiled base.
        Item(Concrete,-13.6,4.,Z+.014,6.1,3.13,.027,0x6D8680);
        for(int I=-9;I<=9;++I)Item(Seam,-13.6+I*.315,4.,Z+.031,.021,3.11,.02,0xA0AA96);
        for(int I=-4;I<=4;++I)Item(Seam,-13.6,4.+I*.315,Z+.031,6.07,.021,.02,0xA0AA96);
        for(double Side:{-1.,1.})Item(Concrete,-13.6,4.+Side*1.62,Z+.199,6.38,.22,.398,0x81A199);
        Item(Concrete,-16.71,4.,Z+.199,.22,3.17,.398,0x81A199);
        for(double Y:{2.93,5.07})Item(Concrete,-10.51,Y,Z+.199,.22,.98,.398,0x81A199);
        for(double Y:{3.26,4.74}){
            Rooms.Rod(Zinc,P+FVector(-10.51,Y,.51),P+FVector(-10.51,Y,1.08),.039,.039,7,Ink(0x677771));
            Rooms.Rod(Zinc,P+FVector(-10.51,Y,1.08),P+FVector(-11.38,Y,.94),.039,.039,7,Ink(0x677771));
            Rooms.Rod(Zinc,P+FVector(-11.38,Y,.94),P+FVector(-11.38,Y,.16),.039,.039,7,Ink(0x677771));
        }
    }
    Emit(Shell)->SetCullDistance(67000.f);
    auto* Furnishings=Emit(Rooms);Furnishings->SetCullDistance(13500.f);Furnishings->SetCastShadow(false);
}
