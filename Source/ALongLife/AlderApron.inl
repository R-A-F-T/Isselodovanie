// Body-coloured moulded bumpers replace the older car's narrow chrome bars.
// Built in the bumper's local coordinates so the complete assembly can sag,
// fold or detach with its plate and reflectors after a heavy impact.
if(!Socket&&bDealer&&(Site.Sub==TEXT("e39")||Site.Sub==TEXT("chaser")||
   Site.Sub==TEXT("w140")||Site.Sub==TEXT("impreza")||Site.Sub==TEXT("audi100"))){
    const bool S600=Site.Sub==TEXT("w140"),Rally=Site.Sub==TEXT("impreza");
    const bool Touring=Site.Sub==TEXT("e39"),FourRings=Site.Sub==TEXT("audi100");
    const auto Colour=Ink(S600?0x282E34:Touring?0x455664:Rally?0x215795:FourRings?0x74393F:0xEEE9DD);
    const auto Dark=Ink(0x12161B),Edge=Ink(0xA8A99D);
    const double CornerDepth=S600?.41:Touring?.465:Rally?.346:.413;
    const double Lip=Rally?-.223:Touring?-.21:FourRings?-.165:-.174;
    for(double K:{-1.,1.}){
        // Cross-section from the bottom splitter to the locating tab at
        // the top edge. The bumper returns wrap around each wheel arch.
        const double Cross[][2]={
            {Lip+.022,-.042},{Lip,.043},{Lip+.034,Rally?.098:.079},
            {-.049,.064},{.023,.067},{.041,.083},{.073,.081},
            {.081,.063},{.125,.055},{.157,.006},{.157,-.063}
        };
        auto Point=[&](int I,int Row){
            const double T=FMath::Min(1.,I/9.);
            const double U=FMath::Max(0.,1.-FMath::Square(T));
            const double Depth=Cross[Row][1],Z=Cross[Row][0];
            const double Curve=FMath::Max(0.,(T-.53)/.47);
            const double Sweep=Curve*Curve;
            const double Radius=FMath::Min(1.,1.-.49*U*U);
            const double Rise=(End?.036:.015)*T*T;
            const double X=I<5?W*T*1.41:I==5?W*.783:I==6?W*.887:I==7?W*.958:I==8?W*.99:W;
            const double Width=X+(Depth-.028)*Sweep*.27;
            const double Recess=I<=9?.205*Sweep*(.63+.37*Radius):CornerDepth;
            return FVector(K*Width,Side*(Depth-Recess),Z+Rise);
        };
        for(int I=0;I<10;I++){
            for(int Row=0;Row<10;Row++){
                const bool Mould=Row==4||Row==5||Row==6;
                const double Up=Row==0?-1.:Row>7?.74:0.;
                const int Surface=Mould&&!S600?Rust:Zinc;
                const auto Tint=Mould?(S600&&Row==6?Edge:Trim):Row<2?Dark:Colour;
                Bar.Quad(Surface,Point(I,Row),Point(I+1,Row),Point(I+1,Row+1),Point(I,Row+1),
                    {K*I*.14,Side,Up},Tint);
            }
        }
        if(!End){
            if(!Rally){
                Bar.Box(Rust,{K*.555,-.084,-.086},{.239,.031,.081},Dark);
                Bar.Box(Glass,{K*.555,-.105,-.084},{.172,.023,.058},Ink(0xD5D5BC));
                for(int Line=-3;Line<=3;Line++)Bar.Box(Zinc,{K*.555+Line*.021,-.118,-.084},{.003,.004,.046},Steel);
            }
            Bar.Box(Rust,{K*.194,-.079,-.102},{.389,.034,.084},Dark);
            for(double Level:{-.124,-.103,-.082})Bar.Box(Zinc,{K*.195,-.099,Level},{.387,.009,.006},Trim);
        }else Bar.Box(Glass,{K*.632,.085,-.066},{.156,.011,.036},Ink(0x8B211B));
    }
}else if(!Socket){
    const bool Bright=Classic||Site.Sub==TEXT("vaz2106")||Site.Sub==TEXT("gaz24");
    const auto FaceTone=Bright?Steel:Trim;
    Bar.Box(Bright?Zinc:Rust,{0,0,0},{W*1.912,.125,.134},FaceTone);
    Bar.Box(Zinc,{0,Side*.068,.025},{W*1.83,.014,.026},Bright?Tyre:Steel);
    for(double K:{-1.,1.}){
        Bar.Box(Rust,{K*W*.932,-.086*Side,0},{.097,.268,.127},FaceTone);
        if(Bright){
            Bar.Box(Rust,{K*W*.592,Side*.065,-.006},{.058,.09,.186},Tyre);
            Bar.Box(Zinc,{K*W*.59,Side*.109,-.012},{.048,.013,.169},Steel);
        }
    }
}
