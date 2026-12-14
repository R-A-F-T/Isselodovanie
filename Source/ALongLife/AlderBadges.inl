// Grilles, corner panels and coachwork. Door trim follows door hinges,
// scoop follows the bonnet and wings pivot with the boot.
if(Six||Five||G24||Oka||Classic4x4||Canvas4x4){
    const double ZFace=Canvas4x4?.92:Classic4x4?.79:Sill-.202;
    const auto LightTrim=Six||G24?Chrome:Trim;
    if(Canvas4x4){
        Skin.Box(Zinc,{0.,-L-.04,.895},{.937,.056,.478},Paint);
        for(double K:{-1.,1.}){
            for(int I=0;I<5;I++){
                const FVector Tab(.228*K,-L-.072,.745+.07*I);
                Skin.Box(Rust,Tab,{.368,.027,.039},Rubber);
                Skin.Box(Zinc,Tab+FVector(0.,-.013,.012),{.369,.027,.019},Paint*1.14f);
            }
            Skin.Box(Zinc,{K*.555,-L-.061,.58},{.057,.069,.214},Steel);
            Skin.Box(Zinc,{K*.774,-1.23,1.005},{.289,.92,.07},Paint);
            Skin.Rod(Zinc,{K*.79,-1.607,.984},{K*.79,-L,.771},.054,.045,7,Paint);
            Skin.Box(Rust,{K*.881,.02,.359},{.269,1.18,.076},Trim);
            Skin.Box(Zinc,{K*.841,.027,.402},{.178,1.127,.012},Steel);
            // Duck canvas over a tubular frame with tie-down tabs.
            for(double Y:{-.42,.06,.58,1.01,1.55,1.826}){
                const double Top=H-.015;
                Skin.Rod(Canvas,{K*RW,Y,H-.051},{0.,Y,Top},.017,.015,6,Ink(0x5D5941));
                Skin.Box(Canvas,{K*(RW+.015),Y,H-.062},{.016,.063,.133},Ink(0x807558));
            }
            for(int I=0;I<5;I++)Hood.Box(Rust,{K*.646,-.25-.072*I,-.006},{.097,.037,.017},Rubber);
        }
        // Spare wheel carried on the exterior of the tailgate.
        Boot.Rod(Rust,{.21,.087,-.165},{.21,.289,-.165},.355,.347,24,Tyre);
        Boot.Rod(Zinc,{.21,.288,-.165},{.21,.298,-.165},.212,.204,20,Paint);
        Boot.Rod(Zinc,{.21,.298,-.165},{.21,.362,-.165},.112,.083,12,Steel);
    }else{
        const double FaceW=G24?.478:Oka?.275:Classic4x4?.436:Six?.358:.37;
        Skin.Box(Rust,{0.,-L-.052,ZFace},{FaceW*2.,.044,.195},Rubber);
        if(G24||Six){
            const int Bars=G24?18:12;
            for(int I=-Bars;I<=Bars;I++){
                const double X=FaceW*.96*I/Bars;
                Skin.Box(Zinc,{X,-L-.078,ZFace},{.011,.016,.176},G24?Steel:Trim);
                if(G24)Skin.Box(Zinc,{X-.003,-L-.087,ZFace},{.004,.003,.174},Chrome);
            }
        }
        for(int I=0;I<(G24?2:6);I++)
            Skin.Box(Zinc,{0,-L-.082,ZFace+.086-.034*I},{2*FaceW,.014,.009},G24?Chrome:Five?Trim:Steel);
        for(double K:{-1.,1.}){
            Skin.Box(Zinc,{0,-L-.075,ZFace+K*.097},{FaceW*2+.018,.025,.014},LightTrim);
            Skin.Box(Zinc,{K*FaceW,-L-.075,ZFace},{.017,.025,.199},LightTrim);
            if(G24||Six){
                Skin.Box(Rust,{K*.497,-L-.105,.389},{.068,.103,.155},Rubber);
                Skin.Box(Zinc,{K*.474,-L-.124,.389},{.012,.094,.155},Chrome);
                Skin.Box(Zinc,{K*(W+.008),A-.398,Sill-.117},{.012,.72,.014},Chrome);
                Skin.Box(Zinc,{K*(W+.008),L-.494,Sill-.117},{.012,.756,.014},Chrome);
            }
            if(Five||Oka)Skin.Box(Glass,{K*(W-.088),-L-.089,ZFace-.09},{.096,.037,.039},Ink(0xEA9C2D));
            if(Classic4x4){
                Skin.Box(Rust,{K*.596,-L-.041,.932},{.24,.037,.085},Trim);
                Skin.Box(Glass,{K*.596,-L-.065,.933},{.214,.021,.061},Ink(0xECAF41));
            }
        }
        Skin.Box(Zinc,{0.,-L-.09,ZFace},{.07,.015,.079},Chrome);
        Skin.Box(Oxide,{0.,-L-.10,ZFace},{.056,.012,.066},Ink(G24?0x8E2B1F:0x1C3342));
    }
    if(Classic4x4||Canvas4x4){
        for(double K:{-1.,1.})for(double Y:{FrontHub,BackHub}){
            auto ArchPoint=[&](int I,double R){return FVector(K*(W+.016),Y-R*FMath::Cos(PI*I/15.),Radius+R*FMath::Sin(PI*I/15.));};
            for(int I=0;I<15;I++){
                const auto P0=ArchPoint(I,WheelArch+.007),P1=ArchPoint(I+1,WheelArch+.007);
                Skin.Quad(Rust,P0,P1,ArchPoint(I+1,WheelArch+.06),ArchPoint(I,WheelArch+.06),{K,0,0},Trim);
            }
        }
    }
}else if(SClass||Audi||Chaser||WRX||E39){
    const double Y=-L-.061,Z=Sill-.196;
    const auto Inlay=Ink(0x605D57);
    if(E39){
        for(double K:{-1.,1.}){
            const FVector Kidney(K*.126,Y,Z);
            Skin.Box(Zinc,Kidney,{.224,.037,.162},Chrome);
            Skin.Box(Rust,Kidney-FVector(0,.026,0),{.204,.024,.141},Tyre);
            for(int I=-5;I<=5;I++)Skin.Box(Zinc,Kidney+FVector(I*.017,-.036,0.),{.007,.018,.137},Inlay);
        }
    }else{
        const double G=SClass?.357:Chaser?.327:.348;
        const double Height=SClass?.127:.088;
        Skin.Box(Zinc,{0,Y,Z},{G*2,.056,Height*2},SClass?Chrome:Paint);
        Skin.Box(Rust,{0,Y-.035,Z},{2*G-.037,.023,2*Height-.027},Rubber);
        const int Bars=SClass?4:Chaser?2:3;
        for(int I=-Bars;I<=Bars;I++)
            Skin.Box(Zinc,{0,Y-.049,Z+I*(Height-.02)/Bars},{2*G-.039,.008,.007},SClass||Chaser?Chrome:Inlay);
        if(SClass||Audi){
            const int Count=Audi?4:1;
            for(int I=0;I<Count;I++){
                auto Ring=[&](int J){
                    const double T=J*PI/8.;
                    return FVector((I-(Count-1)*.5)*.069+.045*FMath::Cos(T),Y-.059,Z+.045*FMath::Sin(T));
                };
                for(int J=0;J<16;J++)Skin.Rod(Zinc,Ring(J),Ring(J+1),.006,.006,5,Chrome);
                if(SClass)for(int J:{4,9,15})Skin.Rod(Zinc,{0,Y-.059,Z},Ring(J),.007,.005,5,Chrome);
            }
            if(SClass){
                Skin.Box(Zinc,{0,Y-.052,Z},{.014,.016,.237},Chrome);
                Skin.Box(Zinc,{0,Y-.084,Z+.127},{.117,.02,.013},Chrome);
                Hood.Rod(Zinc,{0,-L-A+.085,-.055},{0,-L-A+.085,.012},.016,.011,7,Chrome);
            }
        }else if(Chaser){
            for(double K:{-1.,1.})Skin.Rod(Zinc,{K*.034,Y-.062,Z+.041},{0,Y-.062,Z-.044},.009,.006,5,Chrome);
        }
    }
    // Rally air intake, oversized fog lamps and elevated twin-pylon spoiler.
    if(WRX){
        const double Y0=-(L-Front)*.43;
        Hood.Box(Zinc,{0,Y0,.045},{.57,.304,.034},Paint);
        Hood.Box(Rust,{0,Y0-.151,.022},{.535,.027,.062},Rubber);
        for(int I=-3;I<=3;I++)Hood.Box(Zinc,{I*.068,Y0-.168,.022},{.008,.009,.061},Trim);
        for(double K:{-1.,1.}){
            Hood.Box(Zinc,{K*.274,Y0,.012},{.033,.309,.077},Paint);
            Skin.Rod(Zinc,{K*.517,Y,.333},{K*.517,Y-.077,.333},.107,.11,18,Paint);
            Skin.Rod(Glass,{K*.517,Y-.078,.333},{K*.517,Y-.084,.333},.088,.083,18,Ink(0xF5D87D));
            Boot.Box(Zinc,{K*.568,L-Deck-.145,.083},{.047,.182,.238},Paint);
            Boot.Box(Zinc,{K*.589,L-Deck-.145,.203},{.061,.191,.043},Paint);
        }
        Boot.Box(Zinc,{0,L-Deck-.145,.214},{1.31,.176,.039},Paint);
        Boot.Box(Glass,{0,L-Deck-.049,.211},{.314,.011,.021},Ink(0xAA2824));
    }
    for(double K:{-1.,1.}){
        Skin.Box(Rust,{K*(W-.012),.005,Floor-.013},{.073,Track*2-2*WheelArch,.085},Paint);
        Skin.Box(Zinc,{K*(W+.007),A-.41,Sill-.10},{.014,.73,.011},SClass?Chrome:Paint*1.1f);
        Skin.Box(Rust,{K*.627,Y,.295},{.178,.028,.067},Trim);
        if(!WRX)Skin.Box(Glass,{K*.627,Y-.02,.295},{.143,.029,.049},Ink(0xD5D5BC));
    }
}
