// Part of FAlderScenery. Coordinates and impulses live in leisure.js. Static
// details share a batch per location. A bounded pool serves all four players.
struct FRecreation {
    using Mesh=UProceduralMeshComponent;
    struct FCampsite { Mesh *Tent=nullptr,*Chairs=nullptr,*Brazier=nullptr,*Grill=nullptr; };
    struct FWaterToy { Mesh *Hull=nullptr,*FoamTrail=nullptr,*Float=nullptr; };
    FCampsite Camp[4];
    FWaterToy Boatlet[4];
    Mesh *Trim[3]={},*Bulbs=nullptr,*Flowers=nullptr,*Door=nullptr,*Dial=nullptr;
    Mesh *Football=nullptr,*Basketball=nullptr,*Shade[2]={},*Pin[10]={},*Bowling=nullptr,*Cursor=nullptr;
    Mesh *Globe=nullptr,*Pulse=nullptr,*Spray=nullptr,*Green=nullptr,*Red=nullptr;
    UPointLightComponent *Floor=nullptr,*Porch=nullptr,*Garage=nullptr;
    double Opening=0.;
} Rec;
void ResetLeisure(){ Rec=FRecreation{}; }
bool LeisurePaving(double X,double Y,double M)const{
    const auto In=[&](double A,double B,double W,double D){
        return FMath::Abs(X-A)<W+M&&FMath::Abs(Y-B)<D+M;
    };
    return In(14.5,85.5,5.,5.)||In(40,77,13.,15.)||In(24,-121.5,13.,8.)||
        In(0,-87,9.,10.)||In(-44,38,7.,4.)||In(400,-148,251.,11.);
}
// Two 36/13 m terrain cells beneath bay 17 are replaced with a four-sided
// flat apron. This leaves an actual opening above the pit, even from below.
bool LeisurePit(double X,double Y)const{
    return FMath::Abs(X-180./13.)<.01&&FMath::Abs(Y-1098./13.)<1.4;
}
UProceduralMeshComponent* LeisureMesh(const FBatch& Model,double Distance=12500.){
    auto* M=Emit(Model);
    M->SetCullDistance(float(Distance));M->SetCastShadow(false);M->SetHiddenInGame(true);
    return M;
}
UPointLightComponent* LeisureLamp(FVector P,float Range,uint32 RGB,float Power){
    auto* L=Make<UPointLightComponent>();
    L->SetRelativeLocation(Unreal(P)*100.);L->SetAttenuationRadius(Range);L->SetCastShadows(false);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetLightColor(Ink(RGB));L->SetIntensity(Power);
    L->SetVisibility(false);return L;
}
struct FLeisureSet {
    FBatch& B;
    FVector O;
    void Block(int S,double X,double Y,double H,double W,double D,double T,uint32 RGB,double Angle=0.)const{
        B.Box(S,O+FVector(X,Y,H),FVector(W,D,T),Ink(RGB),Angle);
    }
    void Pipe(int S,FVector A,FVector D,double R,uint32 RGB,int N=7)const{
        B.Rod(S,A+O,D+O,R,R,N,Ink(RGB));
    }
    void Band(int S,FVector C,double Radius,double R,uint32 RGB,int N=28)const{
        auto V=[&](int I){const double A=2.*PI*I/N;return C+FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),0);};
        for(int I=0;I<N;++I)Pipe(S,V(I),V(I+1),R,RGB,5);
    }
};
void LeisureGarage(FBatch& B){
    FLeisureSet Set{B,FVector(0,0,1.65)};
    auto Slab=[&](double A,double C,double D,double E){
        Set.Block(Concrete,(A+C)*.5,(D+E)*.5,-.064,C-A,E-D,.16,0x787675);
    };
    constexpr double X=198./13.,Y=1116./13.;
    Slab(10.,X-.56,81.,90.);Slab(X+.56,19.,81.,90.);
    Slab(X-.56,X+.56,81.,Y-2.34);Slab(X-.56,X+.56,Y+2.34,90.);
    Set.Block(Concrete,X,Y,-1.47,1.2,4.76,.10,0x474846);
    for(double K:{-1.,1.}){
        Set.Block(Concrete,X+K*.60,Y,-.74,.10,4.69,1.5,0x746A55);
        Set.Block(Oxide,X+K*.59,Y,.018,.102,4.74,.032,0xD29E45);
        Set.Block(Concrete,X,Y+K*2.39,-.74,1.20,.12,1.5,0x665B48);
        for(int J=0;J<10;J++)Set.Block(Zinc,X+K*.59,Y-2.07+J*.462,.036,.105,.17,.01,0x3D3C37,.32);
        Set.Block(Glass,X+K*.525,Y,-.56,.04,1.31,.076,0xFFDE9C);
        Set.Pipe(Zinc,FVector(X+K*.25,Y+1.94,-1.41),FVector(X+K*.25,Y+2.23,.03),.025,0xADA69C);
    }
    for(int I=0;I<5;I++)Set.Block(Zinc,X,Y+1.99+.055*I,-1.22+.276*I,.54,.049,.043,0x9B978E);
    // Limewashed brick with a worn turquoise wainscot.
    for(int I=0;I<2;I++){
        const double H=I?2.16:.48,T=I?2.4:.96;
        const uint32 C=I?0xC0B9A5:0x52756B;
        for(double A:{10.,19.})Set.Block(Concrete,A,85.5,H,.2,9.,T,C);
        Set.Block(Concrete,14.5,90,H,9,.2,T,C);
        Set.Block(Concrete,11.55,81,H,3.10,.2,T,C);
        Set.Block(Concrete,18.16,81,H,1.68,.2,T,C);
    }
    Set.Block(Zinc,14.5,85.5,3.44,9.5,9.6,.18,0x474947);
    Set.Block(Concrete,15.21,81,3.02,4.24,.21,.71,0x978A76);
    Set.Block(Oxide,15.21,80.87,3.02,2.38,.05,.49,0x305052);
    Inscription(TEXT("БОКС  17"),Set.O+FVector(15.21,80.834,3.02),FRotator(0,0,0),24);
    for(double K:{-1.,1.}){
        const double A=15.21+K*3.23;
        Set.Block(Oxide,A,80.81,1.34,2.10,.105,2.65,0x6C4033);
        for(int J=-4;J<=4;J++)Set.Block(Rust,A+.22*J,80.746,1.34,.04,.035,2.58,0x955445);
        for(double H:{.26,2.47})Set.Block(Zinc,A,80.70,H,2.07,.05,.082,0x3C3938);
        Set.Block(Glass,15.21+K*1.35,85.45,3.22,.13,2.01,.082,0xFDF8CB);
    }
    // Corduroy sofa, rolled arms, throw and little wooden feet.
    Set.Block(Board,10.72,84.6,.22,1.,2.52,.32,0x523528);
    Set.Block(Canvas,10.30,84.6,.62,.25,2.48,.64,0x723C2F);
    for(int I=-1;I<=1;I++){
        Set.Block(Canvas,10.81,84.60+.735*I,.428,.82,.717,.15,0x955944);
        Set.Block(Canvas,10.48,84.60+.735*I,.71,.18,.72,.44,I==1?0xBD935A:0x8B503F);
        for(int J=-2;J<=2;J++)Set.Block(Canvas,10.578,84.60+.735*I+.123*J,.72,.014,.025,.42,0xD29764);
    }
    for(double K:{-1.,1.})Set.Pipe(Canvas,FVector(10.31,84.6+K*1.17,.57),FVector(11.13,84.6+K*1.17,.57),.138,0x63372A,11);
    // Fridge, cabinet lip, wire shelves and distinct bottle silhouettes.
    Set.Block(Zinc,10.30,82.04,.91,.24,.83,1.74,0xDED9BE);
    for(double K:{-1.,1.}){
        Set.Block(Zinc,10.68,82.04+K*.386,.91,.60,.055,1.74,0xDBD7C2);
        Set.Block(Zinc,10.68,82.04,.91+K*.83,.60,.81,.077,0xE2DFD1);
    }
    for(int I=0;I<3;I++){
        const double H=.22+I*.44;
        Set.Block(Zinc,10.67,82.04,H,.56,.73,.02,0xB8B8AC);
        if(I==2){
            for(double Side:{-1.,1.}){
                const auto Plate=Set.O+FVector(10.78,82.04+.164*Side,H+.011);
                B.Rod(Canvas,Plate,Plate+Lift(.042),.107,.145,16,Ink(0xE2DFD1));
                B.Rod(Canvas,Plate+Lift(.04),Plate+Lift(.045),.146,.146,16,Ink(0x607D85));
                if(Side>0.){
                    B.Blob(Canvas,Plate+FVector(.029,0,.056),{.082,.10,.043},Ink(0xE2C991),9,4,0.);
                    B.Blob(Canvas,Plate+FVector(-.047,.015,.082),{.045,.077,.034},Ink(0x9C582C),9,4,0.);
                }else for(int J=0;J<10;++J){
                    const double T=J*.849,R=J<7?.087:.04;
                    const auto P=Plate+FVector(R*FMath::Cos(T),R*FMath::Sin(T),J<7?.056:.077);
                    B.Blob(Canvas,P,{.031,.033,.024},Ink(0xDBC796),8,4,0.);
                    B.Blob(Canvas,P+Lift(.012),{.023,.014,.017},Ink(0xF5EACC),7,4,0.);
                }
            }
            continue;
        }
        for(int J=-1;J<=1;J++){
            const FVector P=Set.O+FVector(10.8,82.04+.182*J,H+.014);
            const auto Tint=Ink((I+J)%2?0x923330:0x5495AD);
            B.Rod(Glass,P,P+Lift(.217),.062,.062,9,Tint);
            B.Rod(Glass,P+Lift(.21),P+Lift(.277),.062,.021,9,Tint);
            B.Rod(Zinc,P+Lift(.272),P+Lift(.312),.022,.022,9,Ink(0xDBD2A9));
            B.Rod(Paper,P+Lift(.082),P+Lift(.154),.063,.063,9,Ink(0xE9DAB5));
        }
    }
    FBatch Door;
    Door.Box(Zinc,FVector(.022,.414,.91),FVector(.088,.824,1.74),Ink(0xE3DDC8));
    Door.Box(Oxide,FVector(.08,.414,1.42),FVector(.035,.818,.025),Ink(0x4F504D));
    Door.Box(Zinc,FVector(.116,.71,1.15),FVector(.083,.041,.37),Ink(0xB2B4AB));
    Rec.Door=LeisureMesh(Door);
    // Workbench, pegboard, a portable cassette stereo with mesh speaker grilles.
    Set.Block(Board,11.92,89.41,.88,3.25,.84,.098,0xAB8557);
    for(double A:{10.48,13.33})for(double D:{89.14,89.7})Set.Block(Oxide,A,D,.45,.067,.067,.9,0x41423C);
    Set.Block(Board,12.04,89.84,1.86,3.29,.073,1.53,0x625746);
    for(int I=0;I<9;I++){
        const FVector A=Set.O+FVector(10.74+I*.34,89.75,2.27);
        B.Rod(Zinc,A,A-Lift(.33+.035*(I%4)),.023,.022,7,Ink(0xC2BDB2));
        B.Rod(Oxide,A-FVector(0,.02,0),A+FVector(0,.02,0),.064,.064,8,Ink(0x797C79));
    }
    Set.Block(Oxide,11.92,89.31,1.106,.84,.23,.36,0x232A30);
    Set.Block(Zinc,11.92,89.188,1.07,.29,.021,.14,0x636663);
    Set.Block(Canvas,11.92,89.172,1.08,.216,.013,.081,0x242225);
    for(double K:{-1.,1.}){
        const FVector A=Set.O+FVector(11.92+K*.278,89.194,1.11);
        B.Rod(Zinc,A,A-FVector(0,.018,0),.123,.123,16,Ink(0xA8A594));
        B.Rod(Oxide,A,A-FVector(0,.023,0),.104,.104,16,Ink(0x272C2D));
        Set.Block(Zinc,11.92+K*.16,89.32,1.35,.034,.039,.15,0x474846);
        Set.Block(Paper,11.92+K*.062,89.16,1.08,.034,.019,.036,0xD3CAB6);
    }
    Set.Block(Zinc,11.92,89.32,1.423,.355,.039,.028,0x474846);
    Set.Pipe(Zinc,FVector(12.25,89.32,1.26),FVector(12.64,89.32,1.92),.006,0xD2CCC2);
    // Enamel kettle, heating plate, spout and a stack of takeaway trays.
    Set.Block(Oxide,12.96,89.33,.956,.394,.387,.054,0x354A4C);
    Set.Block(Glass,12.96,89.131,.961,.037,.014,.017,0xFF9049);
    Set.Pipe(Canvas,{12.96,89.33,.982},{12.96,89.33,.999},.142,0x262724,14);
    const FVector Pot=Set.O+FVector(12.96,89.33,.995);
    B.Rod(Zinc,Pot,Pot+Lift(.13),.128,.134,14,Ink(0xB02F23));
    B.Rod(Zinc,Pot+Lift(.13),Pot+Lift(.193),.133,.091,14,Ink(0xC34431));
    B.Rod(Zinc,Pot+Lift(.193),Pot+Lift(.205),.094,.071,14,Ink(0xB1B6AB));
    B.Rod(Canvas,Pot+Lift(.202),Pot+Lift(.229),.017,.022,8,Ink(0x282E2B));
    B.Rod(Zinc,Pot+FVector(-.115,0,.083),Pot+FVector(-.217,0,.184),.048,.023,8,Ink(0xC3BEB6));
    for(double K:{-1.,1.})B.Rod(Zinc,Pot+FVector(0,.12*K,.134),Pot+FVector(0,.101*K,.311),.009,.008,6,Ink(0xB5B5AA));
    B.Rod(Canvas,Pot+FVector(0,-.106,.31),Pot+FVector(0,.106,.31),.019,.019,8,Ink(0x242629));
    for(int I=0;I<3;++I){
        Set.Block(Paper,10.947,89.26,.959+.059*I,.18,.126,.055,0xEBE1C5);
        Set.Block(Canvas,10.947,89.26,.974+.059*I,.184,.128,.021,0xBF4427);
    }
    for(int I=0;I<3;++I){
        Set.Pipe(Glass,{11.19+.108*I,89.26,.93},{11.19+.108*I,89.26,1.04},.037,0xB3C4C9,12);
        Set.Pipe(Zinc,{11.19+.108*I,89.26,.93},{11.19+.108*I,89.26,.995},.039,0x817E70,12);
    }
    FBatch Dial;
    Dial.Box(Glass,FVector::ZeroVector,FVector(.247,.021,.05),Ink(0xF7AB46));Rec.Dial=LeisureMesh(Dial);
    for(int I=0;I<4;I++)Set.Pipe(Canvas,FVector(18,89.36,.06+.22*I),FVector(18,89.36,.26+.22*I),.437,0x272828,14);
    Rec.Garage=LeisureLamp(Set.O+FVector(14.33,85.5,2.97),725.f,0xFFEAC1,47.f);
}
void LeisureCottage(FBatch& B){
    FLeisureSet A{B,FVector(0,0,1.65)};
    for(int I=0;I<13;I++){
        const double H=.117+.225*I;
        const uint32 C=I%3?0xB48151:0xAF7748;
        A.Block(Wood,0,-95,H,10,.21,.221,C);
        for(double K:{-1.,1.}){
            A.Block(Wood,K*5,-91,H,.21,8.33,.221,C);
            if(I<4||I>9)A.Block(Wood,K*3,-87,H,4,.21,.221,C);
            else for(double Sign:{-1.,1.})A.Block(Wood,K*3+Sign*1.47,-87,H,1.06,.21,.221,C);
        }
    }
    A.Block(Board,0,-87,2.59,2,.19,.68,0x805B3B);
    A.Block(Board,0,-87.5,-.068,10,15,.20,0xB18961);
    for(double K:{-1.,1.}){
        const FVector E=A.O+FVector(K*5.48,-95.48,2.96),R=A.O+FVector(0,-95.48,5.25);
        const FVector D(0,15.95,0),N(K*.42,0,1);
        for(double S:{-1.,1.})B.Quad(Oxide,E,E+D,R+D,R,N*S,Ink(S>0?0x466763:0x514333));
        B.Face(Board,E+D,R+D,A.O+FVector(0,-79.53,2.96),FVector(0,1,0),Ink(0xB68048));
        B.Face(Board,E,R,A.O+FVector(0,-95.48,2.96),FVector(0,-1,0),Ink(0xB68048));
        A.Pipe(Board,FVector(K*5.48,-79.49,2.96),FVector(0,-79.49,5.25),.095,0xE9DBB3);
        A.Block(Wood,K*4.74,-80,1.51,.19,.19,3.04,0xD3B17C);
        for(int I=0;I<48;I++)A.Block(Board,K*8,-95.9+I*.38,.665,.1,.326,1.32-.043*(I%3),0x897251);
        for(int I=0;I<15;I++)A.Block(Board,K*(2.5+.383*I),-78,.665,.325,.075,1.32-.043*(I%3),0x897251);
        A.Block(Board,K*3.1,-83.3,.24,1,.43,.48,0x835533);
        A.Block(Board,0,-83.3+K*1.16,.43,2.92,.43,.082,0xAE8054);
        for(double X:{-1.11,1.11}){
            A.Block(Board,X,-83.3+K*1.16,.21,.11,.31,.4,0x755137);
            A.Block(Wood,X,-83.3+K*.42,.4,.11,.11,.8,0x765034);
        }
    }
    A.Block(Board,0,-96,.665,16,.12,1.33,0x857451);
    A.Block(Board,0,-83.3,.76,3.13,1.22,.082,0xBD9162);
    // Enamel tea service for four and a brass pot with a bent spout.
    const FVector Pot=A.O+FVector(0,-83.3,.848);
    B.Rod(Zinc,Pot,Pot+Lift(.198),.175,.113,12,Ink(0xB68945));
    B.Rod(Oxide,Pot+Lift(.198),Pot+Lift(.239),.13,.043,12,Ink(0x4C4643));
    B.Rod(Zinc,Pot+FVector(.11,0,.066),Pot+FVector(.239,0,.195),.039,.026,8,Ink(0xBA8B54));
    for(double K:{-1.,1.}){
        B.Rod(Oxide,Pot+FVector(K*.14,0,.116),Pot+FVector(K*.074,0,.355),.012,.013,6,Ink(0x46423E));
        for(double J:{-1.,1.}){
            const FVector Cup=Pot+FVector(K*.64,J*.395,0);
            B.Rod(Paper,Cup,Cup+Lift(.013),.116,.122,12,Ink(0xE2D9CA));
            B.Rod(Canvas,Cup+Lift(.013),Cup+Lift(.107),.05,.061,10,Ink(J<0?0x3E6B77:0x9D5441));
            B.Rod(Glass,Cup+Lift(.107),Cup+Lift(.109),.055,.055,10,Ink(0x49271C));
        }
    }
    B.Rod(Board,Pot+FVector(-.09,0,.355),Pot+FVector(.09,0,.355),.018,.018,8,Ink(0x4D3926));
    A.Block(Board,0,-94.5,.4,7,.8,.83,0x94613C);
    for(int I=-4;I<=4;I++){
        const FVector Jar=A.O+FVector(.62*I,-94.33,.82);
        B.Rod(Glass,Jar,Jar+Lift(.258),.11,.1,9,Ink(I%2?0x754133:0x82712D));
        B.Rod(Zinc,Jar+Lift(.258),Jar+Lift(.282),.098,.097,9,Ink(0xCBA454));
    }
    for(int I=0;I<3;I++){
        FBatch Style;
        constexpr uint32 Dyes[]={0x35668D,0xAE4C37,0x958F64};
        FLeisureSet T{Style,FVector::ZeroVector};
        const uint32 C=Dyes[I];
        for(double K:{-1.,1.}){
            for(double H:{.89,2.25})T.Block(Board,3*K,-86.85,H,2.38,.14,.16,C);
            for(double J:{-1.,1.}){
                T.Block(Board,3*K+J*1.029,-86.85,1.57,.14,.14,1.35,C);
                T.Block(Canvas,3*K+J*.766,-87.02,1.58,.44,.066,1.34,C);
                for(int U=-1;U<=1;U++)T.Block(Paper,3*K+J*.766+U*.11,-86.98,1.58,.023,.02,1.34,0xF5E9CD);
            }
            T.Block(Board,K*3,-86.91,1.56,1.91,.068,.07,0xF4E9CE);
            T.Block(Board,K*3,-86.91,1.56,.07,.07,1.29,0xF4E9CE);
            T.Block(Board,K*4.74,-80,1.4,.207,.207,.55,C);
            for(int J=0;J<7;J++)T.Block(Board,K*3-.91+.304*J,-86.847,2.397,.185,.133,.18,0xEBDCB5,PI*.25);
        }
        T.Block(Canvas,0,-83.3,.816,3.22,1.28,.024,C);
        for(int J=-9;J<=9;J++)T.Block(Paper,J*.16,-83.3,.833,.018,1.26,.009,0xF1E3CE);
        for(int J=-3;J<=3;J++)T.Block(Paper,0,-83.3+.16*J,.836,3.19,.018,.012,0xF1E3CE);
        Rec.Trim[I]=LeisureMesh(Style,24000.);
    }
    FBatch Bulbs,Flowers;
    for(int I=-10;I<=10;I++){
        const FVector P(I*.462,-79.89,2.45+.0041*I*I);
        if(I<10)B.Rod(Zinc,A.O+P,A.O+FVector((I+1)*.462,-79.89,2.45+.0041*(I+1)*(I+1)),.009,.009,5,Ink(0x302C2A));
        Bulbs.Blob(Glass,P-Lift(.067),FVector(.064,.064,.08),Ink(I%3?I%2?0xF6CE77:0xD9644D:0x72C7C4),7,4,0.);
    }
    for(double K:{-1.,1.}){
        const FVector P(4.32*K,-80.28,1.74);
        Flowers.Rod(Board,P,P+Lift(.25),.125,.239,10,Ink(0xB35232));
        for(int I=-3;I<=3;I++){
            const FVector F=P+FVector(.063*I,.14*FMath::Cos(I*2.1),.31+.092*FMath::Sin(I*1.5));
            Flowers.Blob(Alder,F,FVector(.102,.102,.164),Ink(0x497144));
            Flowers.Blob(Paper,F+Lift(.148),FVector(.071),Ink(I%2?0xF57B75:0xE8DABE));
        }
        for(double S:{-1.,1.})Flowers.Rod(Zinc,P+FVector(S*.206,0,.238),P+Lift(1.38),.009,.009,5,Ink(0x554C43));
    }
    Rec.Flowers=LeisureMesh(Flowers);Rec.Bulbs=LeisureMesh(Bulbs);
    Rec.Porch=LeisureLamp(A.O+FVector(0,-81.9,2.54),660.f,0xFFB267,46.f);
    Inscription(TEXT("ЯБЛОНЬКА"),A.O+FVector(0,-79.49,3.56),FRotator(0,180,0),32);
}
void LeisureSports(FBatch& B){
    FLeisureSet S{B,FVector(0,0,1.65)};
    constexpr uint32 Line=0xE9E5CF;
    S.Block(Trail,40,71,.003,20.8,12.58,.027,0x75875A);
    S.Block(Concrete,37,86,.003,13.4,9.95,.027,0x54786F);
    S.Block(Concrete,40.31,86,.015,4.89,3.54,.014,0xA1634C);
    S.Band(Canvas,FVector(40,71,.026),1.81,.036,Line);
    S.Band(Canvas,FVector(37.88,86,.026),1.78,.036,Line);
    S.Block(Canvas,40,71,.027,.063,12,.015,Line);S.Block(Canvas,37.88,86,.027,.068,3.6,.015,Line);
    for(double K:{-1.,1.}){
        const double X=40+K*10.;
        S.Block(Canvas,40,71+6*K,.027,20,.065,.016,Line);
        S.Block(Canvas,X,71,.027,.065,12,.016,Line);
        S.Block(Canvas,X-2.7*K,71,.027,.065,6,.016,Line);
        S.Block(Canvas,37+6.46*K,86,.027,.063,9.56,.017,Line);
        S.Block(Canvas,37,86+4.74*K,.027,13,.065,.017,Line);
        S.Block(Canvas,40.33,86+1.79*K,.027,4.88,.059,.017,Line);
        for(double End:{-1.,1.}){
            const double Y=71+1.65*End;
            S.Block(Canvas,X-1.35*K,71+3*End,.027,2.7,.065,.016,Line);
            S.Pipe(Zinc,FVector(X,Y,.02),FVector(X,Y,2.1),.05,Line);
            S.Pipe(Zinc,FVector(X+K*.94,Y,.02),FVector(X,Y,2.1),.033,0x88978D);
            S.Pipe(Zinc,FVector(X,Y,.06),FVector(X+.94*K,Y,.06),.033,0x88978D);
        }
        S.Pipe(Zinc,FVector(X,69.35,2.1),FVector(X,72.65,2.1),.05,Line);
        for(int I=-8;I<=8;I++){
            const double Y=71+.20*I;
            S.Pipe(Canvas,FVector(X,Y,2.08),FVector(X+.94*K,Y,.065),.009,Line,4);
        }
        for(int I=0;I<=10;I++){
            const double A=X+.094*K*I,H=2.06-.202*I;
            S.Pipe(Canvas,FVector(A,69.35,H),FVector(A,72.65,H),.009,Line,4);
        }
        // Low painted kickboards with an opening on each touch line.
        for(double Side:{-1.,1.}){
            S.Block(Board,40+K*5.7,71+6.2*Side,.153,9.12,.08,.28,K>0?0x387187:0xA85238);
            S.Block(Board,40+K*10.25,71+3.97*Side,.153,.08,4.42,.28,K>0?0x387187:0xA85238);
        }
    }
    S.Pipe(Oxide,FVector(43.27,86,.01),FVector(43.27,86,3.36),.086,0x374C4E);
    S.Pipe(Zinc,FVector(43.27,86,2.35),FVector(42.89,86,3.14),.061,0x788783);
    S.Block(Board,42.85,86,3.36,.09,1.8,1.18,Line);
    for(double K:{-1.,1.}){
        S.Block(Oxide,42.796,86+.31*K,3.265,.019,.04,.47,0x923929);
        S.Block(Oxide,42.796,86,3.265+K*.215,.019,.61,.039,0x923929);
    }
    S.Block(Rust,42.72,86,3.05,.17,.12,.064,0xAF4326);
    S.Band(Rust,FVector(42.4,86,3.05),.24,.015,0xE25729,20);
    for(int I=0;I<12;I++)for(double K:{-1.,1.}){
        const double A=PI*I/6.;
        S.Pipe(Canvas,FVector(42.4+.24*FMath::Cos(A),86+.24*FMath::Sin(A),3.05),
            FVector(42.4+.143*FMath::Cos(A+.48*K),86+.143*FMath::Sin(A+.48*K),2.71),.005,Line,4);
    }
    for(int I=0;I<2;I++){
        FBatch Toy,Shadow;
        const double R=I?.12:.11;
        Toy.Blob(Canvas,FVector::ZeroVector,FVector(R),Ink(I?0xC95A25:0xF5EBDD),16,10,0.);
        if(I){
            for(int J=0;J<24;J++){
                const auto SeamPoint=[&](int K,int Axis){
                    const double A=2.*PI*K/24.,X=.12*FMath::Cos(A),Y=.12*FMath::Sin(A);
                    return Axis==0?FVector(X,Y,0):Axis==1?FVector(X,0,Y):FVector(0,X,Y);
                };
                for(int Axis=0;Axis<3;Axis++)Toy.Rod(Canvas,SeamPoint(J,Axis),SeamPoint(J+1,Axis),.0035,.0035,4,Ink(0x291F1B));
            }
        }else for(double Side:{-1.,1.}){
            Toy.Rod(Canvas,FVector(0,0,.098*Side),FVector(0,0,.111*Side),.039,.028,5,Ink(0x253238));
            for(int J=0;J<5;J++){
                const double A=2*PI*J/5.+Side*.314;
                const FVector V(.894*FMath::Cos(A),.894*FMath::Sin(A),.447*Side);
                Toy.Rod(Canvas,V*.099,V*.111,.039,.028,5,Ink(0x253238));
            }
        }
        Shadow.Blob(Canvas,FVector::ZeroVector,FVector(R*.85,R,.003),Ink(0x354137),9,3,0);
        Rec.Shade[I]=LeisureMesh(Shadow);
        if(I)Rec.Basketball=LeisureMesh(Toy);else Rec.Football=LeisureMesh(Toy);
    }
}
void LeisureHall(FBatch& B){
    FLeisureSet S{B,FVector(0,0,1.65)};
    S.Block(Board,24,-121.5,-.05,24,13,.156,0x98633F);
    S.Block(Concrete,24,-128,2.46,24,.24,4.95,0xB99274);
    S.Block(Zinc,24,-121.5,5.,24.86,13.72,.23,0x676455);
    S.Block(Concrete,24,-115,4.03,4,.26,2,0xE7CCA5);
    S.Block(Concrete,24,-114.13,3.03,8.52,2.28,.25,0xEAD3B6);
    S.Block(Oxide,24,-114.796,4.19,7.44,.22,1.15,0x38504F);
    Inscription(TEXT("ДК   ГОРНЯК"),S.O+FVector(24,-114.67,4.2),FRotator(0,180,0),61);
    for(double K:{-1.,1.}){
        S.Block(Concrete,24+K*12,-121.5,2.46,.24,13,4.95,0xDEC4A1);
        S.Block(Concrete,24+K*7,-115,2.46,10,.24,4.95,0xD6B08D);
        for(int I=0;I<4;I++){
            const double X=24+K*(4.1+I*2.08);
            S.Block(Concrete,X,-114.8,2.48,1.67,.17,3.43,0xF4DFC0);
            S.Block(Glass,X,-114.69,2.48,1.43,.094,3.21,0x415159);
            S.Block(Zinc,X,-114.63,2.48,.058,.04,3.22,0xF2DBBA);
            S.Block(Zinc,X,-114.63,3.21,1.43,.04,.06,0xF2DBBA);
        }
        // Speakers on stands and the pleated velvet stage curtain.
        S.Block(Canvas,30+K*4.2,-125.52,1.1,1.2,.9,2.2,0x27232C);
        for(double H:{.65,1.55})S.Pipe(Oxide,FVector(30+K*4.2,-125.06,H),FVector(30+K*4.2,-125.,H),.39,0x505054,15);
        for(int J=0;J<10;J++)S.Pipe(Canvas,FVector(30+K*(3+.24*J),-127.65,.43),
            FVector(30+K*(2.15+.32*J),-127.64,4.62),.186,J%2?0x893946:0xAB4850);
    }
    S.Block(Board,30,-126.8,.348,9,2.05,.7,0x604234);
    S.Block(Oxide,30,-127.803,2.64,6,.07,2.78,0x362741);
    Inscription(TEXT("ЛЕТО   2012"),S.O+FVector(30,-127.749,2.79),FRotator(0,180,0),43);
    for(int I=-4;I<=4;I++)for(int J=-3;J<=3;J++)
        S.Block(Glass,30+I,-121+.982*J,.037,.975,.959,.019,(I+J)%2?0x4C4557:0xA39389);
    FBatch Globe;
    Globe.Blob(Zinc,FVector::ZeroVector,FVector(.436),Ink(0x95AEBC),16,10,.0);
    for(int J=-3;J<=3;J++)for(int I=0;I<16;I++){
        const double A=I*PI/8.+(J%2)*.17,H=.102*J,R=FMath::Sqrt(.196-H*H);
        Globe.Box(Glass,FVector(R*FMath::Cos(A),R*FMath::Sin(A),H),FVector(.032,.119,.09),
            Ink((J+I)%3?0x926DB9:0xFFECCC),A);
    }
    Rec.Globe=LeisureMesh(Globe);
    S.Pipe(Zinc,FVector(30,-121,3.87),FVector(30,-121,4.95),.015,0x443946);
    Rec.Floor=LeisureLamp(S.O+FVector(30,-121,3.1),741.f,0xEF67BA,145.f);
    // Two coin-ops, recessed cathode ray tubes, bezels and red joysticks.
    for(double X:{20.,22.}){
        const uint32 C=X<21.?0xA34431:0x2F5159;
        S.Block(Board,X,-127.21,1.05,1.04,.93,2.1,C);
        S.Block(Canvas,X,-126.73,1.44,.936,.072,.75,0x1C292C);
        S.Block(Glass,X,-126.68,1.48,.834,.053,.51,0x27373E);
        S.Block(Zinc,X,-126.692,1.928,.959,.084,.173,0x382F38);
        Inscription(X<21.?TEXT("ОГОНЁК"):TEXT("ДУЭТ"),S.O+FVector(X,-126.626,1.93),FRotator(0,180,0),12);
        S.Block(Board,X,-126.672,.98,1.04,.35,.135,0x231F24);
        for(double K:{-1.,1.}){
            S.Pipe(Zinc,FVector(X+K*.26,-126.63,1.02),FVector(X+K*.26,-126.63,1.15),.017,0x9B9991);
            B.Blob(Canvas,S.O+FVector(X+K*.26,-126.63,1.15),FVector(.047),Ink(0xD34E2E));
            S.Block(Zinc,X+K*.067,-126.72,.72,.10,.079,.18,0x413C3A);
            S.Block(Paper,X+K*(X<21?.09:.28),-126.646,1.48,.018,.014,.363,0xECC179);
        }
    }
    FBatch Marker;
    Marker.Blob(Glass,FVector::ZeroVector,FVector(.048,.017,.048),Ink(0xF56C34));
    Rec.Pulse=LeisureMesh(Marker);
    S.Block(Board,15,-122.35,.067,1.68,9.49,.104,0x6C4132);
    for(int I=-5;I<=5;I++)S.Block(Board,15+I*.098,-122.35,.138,.097,9.49,.052,I%2?0xCF9A63:0xDDB477);
    for(double K:{-1.,1.}){
        S.Block(Oxide,15+K*.66,-122.35,.113,.237,9.49,.024,0x4C4239);
        S.Block(Board,15+K*.807,-122.35,.16,.069,9.49,.208,0xB37A4A);
    }
    S.Block(Oxide,15,-127.31,.91,2.85,.41,1.87,0x2F4747);
    Inscription(TEXT("КЕГЕЛЬБАН"),S.O+FVector(15,-127.088,1.32),FRotator(0,180,0),22);
    FBatch Pin,Orb,Aim;
    Pin.Rod(Paper,FVector::ZeroVector,Lift(.127),.044,.068,10,Ink(0xF4E9D1));
    Pin.Rod(Paper,Lift(.127),Lift(.258),.068,.022,10,Ink(0xF4E9D1));
    Pin.Rod(Canvas,Lift(.258),Lift(.292),.023,.024,10,Ink(0xB63829));
    Pin.Blob(Paper,Lift(.327),FVector(.039,.039,.061),Ink(0xF4E9D1),10,6,0.);
    for(auto& Piece:Rec.Pin)Piece=LeisureMesh(Pin);
    Orb.Blob(Canvas,FVector::ZeroVector,FVector(.108),Ink(0x334A6B),12,8,.0);
    for(double K:{-.032,.032})Orb.Blob(Oxide,FVector(K,0,.097),FVector(.013),Ink(0x1C2429));
    Rec.Bowling=LeisureMesh(Orb);
    Aim.Box(Paper,FVector::ZeroVector,FVector(.12,.23,.012),Ink(0xD3442E));
    Rec.Cursor=LeisureMesh(Aim);
}
void LeisureRunway(FBatch& B){
    FLeisureSet S{B,FVector(0,0,1.65)};
    // Old concrete slabs, rubber streaks in two lanes, a torn wind cone.
    for(int I=0;I<50;I++)for(double K:{-1.,1.}){
        S.Block(Concrete,155+I*10,-148+3.55*K,.027,9.968,7.07,.062,I%4?0x767670:0x807F78);
        S.Block(Paper,155+I*10,-148+6.54*K,.065,9.89,.122,.011,0xE6DBC3);
        if(I<9)for(double J:{-1.,1.})S.Block(Canvas,155+I*10,-148+2.88*K+.82*J,.063,9.83,.21,.007,0x555552);
        if(K>0)S.Block(Paper,155+I*10,-148,.065,4.75,.158,.016,0xEFE3C8);
    }
    for(double X:{175.,577.}){
        S.Block(Paper,X,-148,.076,.335,13.79,.019,0xEADDC6);
        for(double K:{-1.,1.}){
            const double Z=-148+7*K;
            S.Block(Zinc,X,Z,1.93,.32,.32,3.9,0x524E46);
            for(int J=0;J<4;J++)S.Block(Paper,X,Z,.49+.92*J,.334,.334,.37,0xECE2CC);
            if(X<180)S.Block(Oxide,X,Z,2.61,.62,.75,1.6,0x333333);
        }
        S.Block(Zinc,X,-148,4.05,.33,14.57,.79,0x704E3F);
        Inscription(X<180?TEXT("СТАРТ"):TEXT("402 м   ФИНИШ"),S.O+FVector(X-.19,-148,4.059),FRotator(0,-90,0),58);
    }
    S.Pipe(Zinc,FVector(166,-157,0),FVector(166,-157,6),.072,0xB7ABA0);
    for(int J=0;J<6;J++)B.Rod(Canvas,S.O+FVector(166+.45*J,-157,5.9-.099*J),
        S.O+FVector(166+.45*(J+1),-157,5.9-.099*(J+1)),.46-.052*J,.408-.052*J,9,Ink(J%2?0xD55535:0xF7E5CB));
    FBatch Red,Green;
    for(double K:{-7.,7.}){
        Red.Blob(Glass,FVector(0,K,.35),FVector(.09,.217,.217),Ink(0xFF3B26),10,5,0.);
        Green.Blob(Glass,FVector(0,K,-.35),FVector(.09,.217,.217),Ink(0x71DB58),10,5,0.);
    }
    Rec.Red=LeisureMesh(Red,30000.);Rec.Green=LeisureMesh(Green,30000.);
}
void LeisureBeach(FBatch& B){
    FLeisureSet A{B,FVector(-48,39,WaterLevel)};
    const double Shore=SurfaceHeight(-48,39)-WaterLevel;
    A.Block(Board,0,-4.18,4.935,1.67,2.52,.13,0xCEAF79);
    for(double K:{-1.,1.}){
        for(double D:{-3.23,-4.98})A.Pipe(Zinc,FVector(K*.72,D,-2.14),FVector(K*.72,D,5.83),.06,0x8B8D88);
        A.Pipe(Oxide,FVector(K*.72,-3.23,-.047),FVector(K*.72,-4.98,4.73),.035,0x6E5544);
        A.Pipe(Zinc,FVector(K*.72,-3.23,5.83),FVector(K*.72,-4.98,5.83),.044,0xDBDDCC);
        for(double H:{0.,.82})A.Pipe(Zinc,FVector(K*.49,-.12,Shore+H),FVector(K*.49,-3.15,5+H),.043,0xB28755);
    }
    for(int I=0;I<12;I++)A.Block(Board,0,-.12-.255*I,Shore+I*(5.-Shore)/12.,.99,.27,.078,0x907156);
    const FVector Desk(-39.8,39.9,SurfaceHeight(-39.8,39.9));
    FLeisureSet D{B,Desk};
    D.Block(Board,0,0,.49,1.85,.94,.98,0x36797E);
    D.Block(Board,0,0,1.01,2.02,.98,.08,0xCD995B);
    for(double K:{-1.,1.})D.Block(Wood,.82*K,0,1.28,.074,.074,2.53,0xB47E4E);
    for(int I=-4;I<=4;I++)D.Block(Canvas,I*.245,0,2.53,.245,1.56,.156,I%2?0xD7543C:0xEFE2C3);
    D.Block(Oxide,0,.281,2.27,1.76,.078,.457,0x304948);
    Inscription(TEXT("ПРОКАТ"),Desk+FVector(0,.334,2.28),FRotator(0,180,0),24);
    FBatch Spray;
    for(int J=0;J<19;J++){
        const double R=2*PI*J/19.;
        Spray.Rod(Foam,FVector(.24*FMath::Sin(R),.24*FMath::Cos(R),0),
            FVector(.96*FMath::Sin(R),.96*FMath::Cos(R),.38+.10*(J%6)),.073,.016,5,Ink(0xB9D2D7));
    }
    Rec.Spray=LeisureMesh(Spray);
}
void LeisureEquipment(FRecreation::FCampsite& C){
    FBatch Tent,Chairs,Grill,Meat;
    // Interior and exterior faces of an open two-person canvas ridge tent.
    const FVector Front(0,.87,0),Back(0,-.87,0),Peak(0,0,1.42);
    Tent.Box(Canvas,Lift(.026),FVector(2.16,1.75,.046),Ink(0x303C37));
    for(double K:{-1.,1.}){
        const FVector Edge(1.09*K,0,.021),N(K,0,.72),Flap(.83*K,0,.049);
        for(double J:{-1.,1.}){
            Tent.Quad(Canvas,Front+Edge,Back+Edge,Back+Peak,Front+Peak,N*J,Ink(J>0?0x447265:0x526555));
            Tent.Face(Canvas,Back+Edge,Back+Peak,Back,FVector(0,J,0),Ink(0x3D6252));
            Tent.Face(Canvas,Front+Peak,Front+Flap,Front+Edge,FVector(0,J,0),Ink(0xE2A74F));
        }
        Tent.Rod(Canvas,Front+Peak,Front+Flap,.026,.054,8,Ink(0xD59A46));
        Tent.Box(Canvas,FVector(K*.39,.04,.067),FVector(.70,1.57,.087),Ink(0x407790));
        Tent.Blob(Canvas,FVector(K*.39,-.55,.155),FVector(.298,.214,.069),Ink(0xCDBFA2));
        for(double S:{-1.,1.}){
            Tent.Rod(Zinc,S*Front+Peak,S*Front+Edge,.016,.016,5,Ink(0xD9C6A0));
            Tent.Rod(Zinc,S*Front+Edge,S*Front+Edge+Lift(.22),.023,.019,5,Ink(0x363C37));
        }
        const FVector P(K*.98,0,0);
        const auto Cloth=Ink(K<0?0x426388:0xA25335);
        Chairs.Box(Canvas,P+Lift(.441),FVector(.54,.536,.053),Cloth);
        Chairs.Box(Canvas,P+FVector(0,.251,.69),FVector(.525,.023,.24),Cloth);
        for(double J:{-1.,1.}){
            const FVector Side=P+FVector(J*.255,0,0);
            Chairs.Rod(Zinc,Side+FVector(0,-.24,.02),Side+FVector(0,.255,.825),.016,.016,6,Ink(0x91968F));
            Chairs.Rod(Zinc,Side+FVector(0,.25,.02),Side+FVector(0,-.224,.441),.016,.016,6,Ink(0x91968F));
            Chairs.Blob(Oxide,Side+FVector(0,-.07,.235),FVector(.028),Ink(0x282E2B));
        }
    }
    Tent.Rod(Zinc,Front+Peak,Back+Peak,.024,.024,7,Ink(0xC9BC99));
    FLeisureSet G{Grill,FVector::ZeroVector};
    G.Block(Oxide,0,0,.576,.937,.545,.034,0x2F3031);
    for(double K:{-1.,1.}){
        G.Block(Oxide,.456*K,0,.692,.022,.56,.235,0x3E3D3A);
        G.Block(Oxide,0,.262*K,.692,.92,.026,.235,0x3B3D3C);
        for(double J:{-1.,1.}){
            G.Block(Oxide,.424*K,.228*J,.292,.039,.037,.578,0x3B3C37);
            G.Pipe(Zinc,FVector(.465*K,.12*J,.732),FVector(.566*K,.12*J,.732),.013,0x919588);
        }
        G.Block(Zinc,.566*K,0,.732,.024,.264,.024,0x89887C);
    }
    for(int I=-3;I<=3;I++){
        G.Block(Canvas,I*.123,-.28,.666,.048,.016,.054,0x191B1C);
        Meat.Rod(Zinc,FVector(.12*I,-.356,0),FVector(.12*I,.418,0),.007,.007,5,Ink(0xABA9A2));
        Meat.Rod(Wood,FVector(.12*I,.308,0),FVector(.12*I,.461,0),.015,.021,7,Ink(0x7C4F30));
        for(int J=-2;J<=2;J++){
            Grill.Blob(Rock,FVector(.119*I,.092*J,.642),FVector(.069,.057,.073),Ink((J+I)%3?0x494848:0x8F4530));
            Meat.Box(Canvas,FVector(.12*I,.087*J,0),FVector(.095,.083,.086),Ink((I+J)%3?0x8E4328:0xBB6D39),.11*J);
        }
    }
    C.Tent=LeisureMesh(Tent,19400.);C.Chairs=LeisureMesh(Chairs);
    C.Brazier=LeisureMesh(Grill);C.Grill=LeisureMesh(Meat);
}
void LeisureCraft(FRecreation::FWaterToy& Toy){
    FBatch Jet,Raft,Wake;
    // Local north is the bow. A stepped chine, full-length rub rail, raised
    // cowling and narrow saddle keep the steering bar in front of the rider.
    struct FCross {double Y,W,H;};
    constexpr FCross Frames[]={{1.03,.389,.24},{.62,.49,.25},{-.45,.529,.31},{-.96,.44,.42},{-1.29,.23,.47},{-1.39,.043,.47}};
    for(double K:{-1.,1.}){
        for(int I=0;I<5;I++){
            const auto& A=Frames[I];const auto& B=Frames[I+1];
            const FVector U(A.W*K,A.Y,A.H),V(B.W*K,B.Y,B.H),L(0,A.Y,-.255),R(0,B.Y,-.255);
            Jet.Quad(Oxide,L,R,V,U,FVector(K,0,-1),Ink(0x1E373F));
            Jet.Quad(Canvas,U,V,FVector(0,B.Y,B.H),FVector(0,A.Y,A.H),FVector::UpVector,Ink(0xE1E0BD));
            Jet.Rod(Canvas,U,V,.035,.035,6,Ink(0xB65537));
            Jet.Rod(Paper,U-Lift(.091),V-Lift(.091),.014,.014,5,Ink(0xEDE4CD));
        }
        Jet.Rod(Canvas,FVector(.19*K,-.64,.961),FVector(.387*K,-.59,.938),.028,.031,7,Ink(0x303438));
        for(int I=0;I<11;I++)Wake.Blob(Foam,FVector(K*(.4+.12*I),.93+.269*I,.036),FVector(.105,.242,.031),Ink(0xC2DDDB));
    }
    Jet.Blob(Canvas,FVector(0,-.692,.47),FVector(.367,.543,.294),Ink(0xDB692F),14,7,0.);
    Jet.Blob(Canvas,FVector(0,.189,.481),FVector(.231,.661,.19),Ink(0x343D3D),14,7,.01);
    Jet.Rod(Oxide,FVector(0,-.798,.674),FVector(0,-.646,.961),.091,.056,8,Ink(0x35444A));
    Jet.Rod(Zinc,FVector(-.217,-.64,.961),FVector(.217,-.64,.961),.025,.025,7,Ink(0x7A898B));
    Jet.Box(Glass,FVector(0,-.597,.897),FVector(.238,.038,.123),Ink(0x1F3839));
    for(int J=-3;J<=3;J++){
        const auto Tint=Ink(J%2?0xDE9D44:0xF5D589);
        Raft.Rod(Canvas,FVector(.136*J,-.91,.083),FVector(.136*J,.91,.083),.078,.078,11,Tint);
    }
    Raft.Blob(Canvas,FVector(0,.73,.208),FVector(.455,.211,.12),Ink(0xD8743B),10,6,.01);
    Toy.Hull=LeisureMesh(Jet);Toy.FoamTrail=LeisureMesh(Wake);Toy.Float=LeisureMesh(Raft);
}
void BuildLeisure(FBatch& Static){
    LeisureRunway(Static);LeisureBeach(Static);
    // Keep dense interiors outside the long-range district batch.
    auto Local=[&](auto Build,float Cull){
        FBatch Section;
        Build(Section);Emit(Section)->SetCullDistance(Cull);
    };
    Local([&](FBatch& B){LeisureCottage(B);},35000.f);
    Local([&](FBatch& B){LeisureGarage(B);},27000.f);
    Local([&](FBatch& B){LeisureSports(B);},23000.f);
    Local([&](FBatch& B){LeisureHall(B);},36000.f);
}
void UpdateLeisure(const JPtr& State,float Dt){
    const auto G=Obj(Obj(State,TEXT("leisure")),TEXT("shared")),P=Obj(State,TEXT("player"));
    if(!G||!Rec.Door)return;
    const double X=Num(P,TEXT("x")),Z=Num(P,TEXT("z")),Time=Num(State,TEXT("elapsed"));
    auto Show=[&](UProceduralMeshComponent* M,FVector Pos,bool Visible=true,double Yaw=0.,double Pitch=0.,double Roll=0.){
        if(!M)return;
        M->SetHiddenInGame(!Visible);
        if(Visible)M->SetRelativeLocationAndRotation(Unreal(Pos)*100.,FRotator(Pitch,Yaw,Roll));
    };
    const FVector GroundZero(0,0,1.65);
    const int Decor=int(Num(G,TEXT("decor")));
    const bool Lit=Flag(G,TEXT("lights")),Disco=Flag(G,TEXT("disco"));
    for(int I=0;I<3;I++)Show(Rec.Trim[I],GroundZero,I==Decor);
    Show(Rec.Bulbs,GroundZero,Lit);Show(Rec.Flowers,GroundZero,Flag(G,TEXT("flowers")));
    Rec.Porch->SetVisibility(Lit&&FMath::Abs(X)<32.&&FMath::Abs(Z+83.)<34.);
    Rec.Garage->SetVisibility(FMath::Abs(X-14.)<34.&&FMath::Abs(Z-85.)<34.);
    Rec.Opening=FMath::FInterpTo(Rec.Opening,Flag(G,TEXT("fridge"))?1.:0.,double(Dt),10.);
    Show(Rec.Door,GroundZero+FVector(11,81.628,0),true,-94.*Rec.Opening);
    Show(Rec.Dial,GroundZero+FVector(11.92,89.164,1.22),Num(G,TEXT("radio"))>0.);
    const bool Nearby=FMath::Abs(X-24.)<38.&&FMath::Abs(Z+122.)<37.;
    Rec.Floor->SetVisibility(Nearby);
    if(Nearby){
        const double Glow=.5+.5*FMath::Sin(2.*PI*Time);
        Rec.Floor->SetLightColor(Disco?FLinearColor(.35f+.62f*float(Glow),.24f,.94f-.51f*float(Glow)):Ink(0xFFEACD));
        Rec.Floor->SetIntensity(Disco?122.f+28.f*float(FMath::Cos(4.*PI*Time)):69.f);
    }
    Show(Rec.Globe,GroundZero+FVector(30,-121,3.54),Nearby,Disco?Time*82:0.);
    const auto Arcade=Obj(G,TEXT("machine"));
    Show(Rec.Pulse,GroundZero+FVector(Num(Arcade,TEXT("x"))+Num(Arcade,TEXT("pos")),-126.621,1.48),Nearby&&bool(Arcade));
    const auto Alley=Obj(G,TEXT("alley")),Orb=Obj(Alley,TEXT("ball"));
    const auto& Rack=Array(Alley,TEXT("rack"));
    for(int I=0;I<10;I++){
        const auto Q=I<Rack.Num()?Rack[I]->AsObject():nullptr;
        const double Angle=Num(Q,TEXT("tilt"));
        Show(Rec.Pin[I],GroundZero+FVector(Num(Q,TEXT("x")),Num(Q,TEXT("z")),.166+.061*Angle),
            Nearby&&Q&&!Flag(Q,TEXT("swept")),0.,-FMath::RadiansToDegrees(Angle));
    }
    Show(Rec.Bowling,GroundZero+FVector(Num(Orb,TEXT("x"),15.),Num(Orb,TEXT("z"),-117.88),.275),
        Nearby&&Num(Orb,TEXT("z"),-117.88)>-127.,0.,Orb?-Time*515.:0.);
    Show(Rec.Cursor,GroundZero+FVector(15.+Num(Alley,TEXT("aim")),-124.77,.175),Nearby&&!Str(Alley,TEXT("owner")).IsEmpty()&&!Orb);
    for(int I=0;I<2;I++){
        const auto Q=Obj(G,I?TEXT("basket"):TEXT("foot"));
        const double A=Num(Q,TEXT("x")),D=Num(Q,TEXT("z")),H=Num(Q,TEXT("h"));
        const FVector Start(A,D,1.673);
        Show(I?Rec.Basketball:Rec.Football,Start+Lift(H),I!=0||!Winter,
            FMath::RadiansToDegrees(FMath::Atan2(Num(Q,TEXT("vx")),-Num(Q,TEXT("vz")))),-FMath::RadiansToDegrees(Num(Q,TEXT("spin"))));
        Show(Rec.Shade[I],Start+Lift(.006),I!=0||!Winter);
    }
    const auto Race=Obj(G,TEXT("race"));
    const bool Ready=!Array(Race,TEXT("runners")).IsEmpty()&&Time>=Num(Race,TEXT("go"));
    Show(Rec.Red,GroundZero+FVector(174.64,-148,2.61),!Ready);
    Show(Rec.Green,GroundZero+FVector(174.64,-148,2.61),Ready);
    const double Splash=Time-Num(G,TEXT("splash"),-10);
    if(Splash>=0.&&Splash<1.){
        const double Scale=FMath::Sin(PI*Splash);
        Rec.Spray->SetRelativeScale3D(FVector(1.+Splash,1.+Splash,Scale));
        Show(Rec.Spray,FVector(-48,Num(G,TEXT("splashZ")),WaterLevel));
    }else Rec.Spray->SetHiddenInGame(true);
    int Count=0;
    auto Visit=[&](const JPtr& Player){
        if(!Player||Count>=4||Str(Player,TEXT("id"))==TEXT("local"))return;
        const FString Key=Str(Player,TEXT("leisure"));
        const bool Jet=Key==TEXT("jet");
        if(!Jet&&Key!=TEXT("raft"))return;
        auto& Toy=Rec.Boatlet[Count++];
        if(!Toy.Hull)LeisureCraft(Toy);
        const FVector Pos(Num(Player,TEXT("x")),Num(Player,TEXT("z")),WaterLevel+.038*FMath::Sin(Time*3.1));
        const double Angle=FMath::RadiansToDegrees(Num(Player,TEXT("heading"))),Speed=Num(Player,TEXT("jetSpeed"));
        Show(Toy.Hull,Pos,Jet,Angle,.28*Speed);
        Show(Toy.FoamTrail,Pos,Jet&&Speed>1.8,Angle);
        Show(Toy.Float,Pos,!Jet,Angle);
    };
    Visit(P);
    for(const auto& FriendData:Array(State,TEXT("friends")))Visit(Obj(FriendData->AsObject(),TEXT("player")));
    // Before the first hire the display craft mark the launch point.
    if(!Count&&!Winter&&FMath::Abs(X+42.)<62.&&FMath::Abs(Z-35.)<62.){
        auto& Demo=Rec.Boatlet[Count++];
        if(!Demo.Hull)LeisureCraft(Demo);
        Show(Demo.Hull,FVector(-43.,33.,WaterLevel+.032*FMath::Sin(Time*2.7)));
        Show(Demo.Float,FVector(-40.,33.,WaterLevel+.021*FMath::Cos(Time*2.7)));
        Demo.FoamTrail->SetHiddenInGame(true);
    }
    for(;Count<4;Count++)for(auto* M:{Rec.Boatlet[Count].Hull,Rec.Boatlet[Count].FoamTrail,Rec.Boatlet[Count].Float})if(M)M->SetHiddenInGame(true);
    const auto& Camps=Array(G,TEXT("camps"));
    for(int I=0;I<4;I++){
        auto& Spot=Rec.Camp[I];
        if(I>=Camps.Num()){
            if(Spot.Tent)for(auto* M:{Spot.Tent,Spot.Chairs,Spot.Brazier,Spot.Grill})M->SetHiddenInGame(true);
            continue;
        }
        if(!Spot.Tent)LeisureEquipment(Spot);
        const auto V=Camps[I]->AsObject();
        auto GroundPoint=[&](double A,double D){
            A+=Num(V,TEXT("x"));D+=Num(V,TEXT("z"));
            return FVector(A,D,SurfaceHeight(A,D)+RoadHeight(A,D)+.012);
        };
        const FVector Brazier=GroundPoint(1.65,-1.15);
        Show(Spot.Tent,GroundPoint(-1.42,-1.05));Show(Spot.Chairs,GroundPoint(0,1.29));
        Show(Spot.Brazier,Brazier);Show(Spot.Grill,Brazier+Lift(.821),!Str(V,TEXT("dish")).IsEmpty(),0.,0.,Flag(V,TEXT("turned"))?180.:0.);
    }
}
