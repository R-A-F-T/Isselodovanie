// City plans come from the host's map, as do the physical footprints.
// House numbers, glazing and small props are deterministic for LAN guests.
struct FUrbanBlock {
    FString Type,Title;
    double X=0,Y=0,W=0,D=0,Facing=1;
    int Floors=0;
    bool Lobby=false;
};
struct FCrosswalk {
    double X=0,Y=0;
    bool Horizontal=false;
    UProceduralMeshComponent* Bulbs[5]={};
};
TArray<FUrbanBlock> UrbanBlocks;
TArray<TArray<FVector2D>> PosadLines;
FVector2D MarketJunction=FVector2D(199.,-56.);
UProceduralMeshComponent* JunctionLights[2][3]={};
TArray<FCrosswalk> Crosswalks;
TArray<UProceduralMeshComponent*> Icicles,VehicleSnow,ClockHands;
UProceduralMeshComponent *Roast=nullptr,*Monitor=nullptr,*RadioDial=nullptr,*Festival=nullptr,*Baubles=nullptr;
UPointLightComponent *KioskLight=nullptr,*FestiveLight=nullptr;
UPointLightComponent* YardCounterLight=nullptr;
UProceduralMeshComponent* YardSpit=nullptr;
UMaterialInstanceDynamic* StreetGlow=nullptr;
UProceduralMeshComponent* BoilerSteam[6]={};
void ClearCity(){
    UrbanBlocks.Reset();Crosswalks.Reset();Icicles.Reset();VehicleSnow.Reset();ClockHands.Reset();
    Roast=Monitor=RadioDial=Festival=Baubles=nullptr;KioskLight=FestiveLight=nullptr;
    StreetGlow=nullptr;YardCounterLight=nullptr;YardSpit=nullptr;
    for(auto& Puff:BoilerSteam)Puff=nullptr;
    PosadLines.Reset();
    for(auto& Approach:JunctionLights)for(auto& Part:Approach)Part=nullptr;
}
void ReadCity(const JPtr& World){
    ClearCity();
    const auto Junction=Obj(World,TEXT("junction"));
    if(Junction)MarketJunction=FVector2D(Num(Junction,TEXT("x")),Num(Junction,TEXT("z")));
    for(const auto& Value:Array(World,TEXT("powerLines"))){
        TArray<FVector2D> Row;
        for(const auto& Entry:Value->AsArray()){
            const auto Node=Entry->AsObject();
            if(Node)Row.Add(FVector2D(Num(Node,TEXT("x")),Num(Node,TEXT("z"))));
        }
        PosadLines.Add(Row);
    }
    for(const auto& Value:Array(World,TEXT("blocks"))){
        const auto B=Value->AsObject();
        if(!B)continue;
        FUrbanBlock H;
        H.Type=Str(B,TEXT("kind"));H.Title=Str(B,TEXT("title"));
        H.X=Num(B,TEXT("x"));H.Y=Num(B,TEXT("z"));
        H.W=Num(B,TEXT("w"));H.D=Num(B,TEXT("d"));
        H.Facing=Num(B,TEXT("door"));H.Lobby=Flag(B,TEXT("lobby"));H.Floors=int(Num(B,TEXT("n")));
        UrbanBlocks.Add(H);
    }
    for(const auto& Value:Array(World,TEXT("signals"))){
        const auto Q=Value->AsObject();
        if(!Q)continue;
        FCrosswalk Site;
        Site.X=Num(Q,TEXT("x"));Site.Y=Num(Q,TEXT("z"));
        Site.Horizontal=Num(Q,TEXT("axis"))!=0;
        Crosswalks.Add(Site);
    }
}
UProceduralMeshComponent* CityLightMesh(const FBatch& B,float Range){
    auto* M=Emit(B);M->SetCastShadow(false);M->SetCullDistance(Range);
    if(auto* Tint=LampGlass(StreetGlow,FLinearColor(2.42f,2.14f,1.94f,1.f)))M->SetMaterial(Glass,Tint);
    return M;
}
// Six-row original shop lettering, built from joined horizontal strips. This
// makes Cyrillic legible on systems where the default world font lacks it.
static void StreetType(FBatch& B,const FString& Title,FVector Centre,double Width,double Height,double Facing,uint32 Tint,int Material=Paper,bool SideWall=false){
    const FString Alphabet=TEXT("АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ0123456789Ё№");
    static constexpr int Letters[][6]={
        {14,17,17,31,17,17},{31,16,30,17,17,30},{30,17,30,17,17,30},{31,16,16,16,16,16},
        {6,10,10,10,31,17},{31,16,30,16,16,31},{21,21,14,21,21,21},{30,1,14,1,1,30},
        {17,19,21,25,17,17},{14,17,19,21,25,17},{17,18,28,20,18,17},{7,9,9,9,9,17},
        {17,27,21,17,17,17},{17,17,31,17,17,17},{14,17,17,17,17,14},{31,17,17,17,17,17},
        {30,17,17,30,16,16},{15,16,16,16,16,15},{31,4,4,4,4,4},{17,17,15,1,1,30},
        {4,14,21,21,14,4},{17,10,4,4,10,17},{18,18,18,18,31,1},{17,17,15,1,1,1},
        {21,21,21,21,21,31},{21,21,21,21,31,1},{24,8,14,9,9,14},{17,17,29,21,21,29},
        {16,16,30,17,17,30},{30,1,15,1,1,30},{18,21,29,21,21,18},{15,17,17,15,9,17},
        {14,17,17,17,17,14},{4,12,4,4,4,14},{14,17,2,4,8,31},{30,1,14,1,1,30},
        {2,6,10,18,31,2},{31,16,30,1,1,30},{14,16,30,17,17,14},{31,1,2,4,8,8},
        {14,17,14,17,17,14},{14,17,17,15,1,14},{10,31,16,30,16,31},{21,29,25,23,21,21}};
    const int Count=Title.Len();
    if(Count<1)return;
    const double DX=Facing*FMath::Min(Width/(Count*6.-1.),Height*.148),DY=Height/6.;
    const FVector Along=SideWall?FVector(0,1,0):FVector(1,0,0),Out=SideWall?FVector(-Facing,0,0):FVector(0,Facing,0);
    for(int I=0;I<Count;I++){
        int32 Index=0;
        if(!Alphabet.FindChar(Title[I],Index))continue;
        for(int J=0;J<6;J++){
            const int Bits=Letters[Index][J];
            for(int K=0;K<5;){
                if(!(Bits&(16>>K))){K++;continue;}
                const int Start=K++;
                while(K<5&&(Bits&(16>>K)))K++;
                const auto A=Centre+Along*((I*6+Start-(6*Count-1)*.5)*DX)+Lift((2-J)*DY);
                const FVector U=Along*(DX*(K-Start)),V=Lift(DY*1.003);
                B.Quad(Material,A,A+U,A+U+V,A+V,Out,Ink(Tint));
            }
        }
    }
}
void BuildCrosswalk(FCrosswalk& Site){
    // U follows the road, V points to the right in the forward lane.
    const FVector U=Site.Horizontal?FVector(1,0,0):FVector(0,1,0);
    const FVector V=Site.Horizontal?FVector(0,1,0):FVector(1,0,0);
    auto At=[&](double A,double K,double Height){
        const double X=Site.X+U.X*A+V.X*K,Y=Site.Y+U.Y*A+V.Y*K;
        return Foot(X,Y,Height+RoadHeight(X,Y));
    };
    FBatch Hardware,Phase[5];
    const auto Black=Ink(0x282E33),Grey=Ink(0x778387),White=Ink(0xECE2CE);
    auto Box=[&](int Mat,FVector P,double W,double D,double H,FLinearColor Colour){
        Hardware.Box(Mat,P,U*W+V*D+Lift(H),Colour);
    };
    // Broken stripe edges reveal the road through the paint. Each half
    // follows the road crown rather than hovering above a flat centre.
    for(int I=0;I<15;I++){
        const double K=(I-7)*.565;
        const double A=-1.87+.03*((I*17)%5),D=1.89-.05*((I*3)%4);
        for(int J=0;J<2;J++){
            const double L=J?0.:A,R=J?D:-.012;
            Hardware.Quad(Paper,At(L,K-.163,.019),At(R,K-.163,.019),At(R,K+.157,.019),At(L,K+.157,.019),
                          FVector::UpVector,I%2?White:Ink(0xE0B345));
        }
    }
    for(double S:{-1.,1.}){
        const double Lane=S*(Site.Horizontal?1.:-1.);
        const auto Footing=At(-2.8*Lane,5.7*S,0.);
        Hardware.Rod(Zinc,Footing-Lift(.14),Footing+Lift(4.49),.083,.062,9,Grey);
        Hardware.Rod(Rust,Footing,Footing+Lift(.45),.125,.094,9,Black);
        for(int I=0;I<3;I++)Hardware.Rod(Paper,Footing+Lift(.49+.24*I),Footing+Lift(.601+.24*I),.085,.085,9,White);
        const auto Head=Footing+Lift(3.87);
        Box(Oxide,Head,.25,.388,1.11,Black);
        constexpr uint32 On[]={0x43F69C,0xFFC52F,0xFE3521};
        for(int I=0;I<3;I++){
            const auto Axis=U*(-Lane),P=Head+Lift((I-1)*.339);
            Hardware.Rod(Zinc,P+Axis*.12,P+Axis*.186,.148,.144,13,Black);
            Hardware.Rod(Glass,P+Axis*.186,P+Axis*.191,.119,.119,14,Ink(0x353934));
            Box(Oxide,P+Axis*.201+Lift(.147),.27,.28,.038,Black);
            Phase[I].Rod(Glass,P+Axis*.191,P+Axis*.203,.115,.118,15,Ink(On[I]));
        }
        // Pedestrian head with two distinct illuminated pictograms.
        const auto Ped=Footing+Lift(1.95);
        Box(Zinc,Ped,.35,.26,.716,Black);
        for(int I=0;I<2;I++){
            const auto Body=Ped+Lift(I?.16:-.16)-V*(S*.14);
            const auto Tint=Ink(I?0xFE3E20:0x5DFF97);
            auto Stick=[&](double X1,double Z1,double X2,double Z2){
                Phase[I+3].Rod(Glass,Body+U*X1+Lift(Z1),Body+U*X2+Lift(Z2),.016,.016,5,Tint);
            };
            Phase[I+3].Blob(Glass,Body+Lift(.098),{.032,.032,.032},Tint,7,4,.02);
            Stick(0,.071,0,-.013);
            for(double K:{-1.,1.}){Stick(0,-.013,(I?.033:.076)*K,-.125);Stick(0,.041,(I?.051:.097)*K,-.028);}
        }
        // Reflective yellow-green border and real triangular warning sign.
        const auto Sign=Footing+Lift(2.88)-V*(S*.58);
        Hardware.Rod(Zinc,Footing+Lift(2.88),Sign,.03,.03,6,Grey);
        Box(Oxide,Sign,.097,.94,.94,Ink(0xD4DB4B));Box(Oxide,Sign-U*(Lane*.053),.057,.784,.784,Ink(0x20539B));
        const auto Mid=Sign-U*(Lane*.085);
        Hardware.Face(Paper,Mid+Lift(.344),Mid-V*.36-Lift(.282),Mid+V*.36-Lift(.282),-U*Lane,White);
        const auto Body=Mid-U*(Lane*.02);
        Hardware.Blob(Zinc,Body+Lift(.119),{.038,.038,.038},Black,8,5,.02);
        Hardware.Rod(Zinc,Body+Lift(.082),Body-Lift(.059),.034,.036,7,Black);
        for(double K:{-1.,1.}){
            Hardware.Rod(Zinc,Body-Lift(.054),Body+V*(K*.093)-Lift(.201),.023,.022,6,Black);
            Hardware.Rod(Zinc,Body+Lift(.021),Body+V*(K*.079)-Lift(.036),.018,.017,6,Black);
        }
        Hardware.Quad(Paper,At(-4.4*Lane,0.,.019),At(-4.1*Lane,0.,.019),At(-4.1*Lane,3.8*S,.019),At(-4.4*Lane,3.8*S,.019),FVector::UpVector,White);
        for(int J=0;J<4;J++)for(int K=0;K<9;K++)
            Box(Concrete,At((K-4)*.36,S*(5.03+J*.298),.07),.34,.285,.054,Ink(0xDCA94C));
        for(double End:{-1.,1.}){
            for(int K=0;K<3;K++){
                const auto A=At(End*(3.52+K*1.74),5.24*S,0);
                Hardware.Rod(Zinc,A,A+Lift(.96),.032,.032,5,Ink(0x2F7381));
                if(K==2)continue;
                const auto C=At(End*(5.26+K*1.74),5.24*S,0);
                for(double H:{.24,.91})Hardware.Rod(Zinc,A+Lift(H),C+Lift(H),.031,.031,5,Ink(0x377F8C));
                Hardware.Rod(Zinc,A+Lift(.24),C+Lift(.91),.02,.02,5,Ink(0x377F8C));
            }
        }
    }
    Emit(Hardware)->SetCullDistance(24500.f);
    for(int I=0;I<5;I++)Site.Bulbs[I]=CityLightMesh(Phase[I],29500.f);
}
void NightStand(bool AtGarages=false){
    // Narrow green stall by the starting garages, wider red night counter
    // by the market. Both have a working spit, shelving and hot window.
    const auto P=AtGarages?FVector(0,0,0):Foot(168,-71.7);
    const auto YardPad=Foot(-19.,68.52);
    constexpr double Narrow=.758;
    FBatch K,Heat,Spit;
    const uint32 Red=AtGarages?0x1D635C:0x932B25;
    constexpr uint32 Linen=0xECE2C9,Chrome=0xA7B0AE,Blue=0x1B3136;
    auto Panel=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        K.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    if(AtGarages){
        // The extra metre at the back is the store cupboard.
        Panel(Zinc,0,-1.828,1.56,5.49,1.101,3.04,0x506969);
        Panel(Concrete,0,-1.89,3.183,5.81,1.206,.146,0x5C615F);
        for(int I=-8;I<=8;++I)Panel(Oxide,I*.304,-2.39,1.56,.034,.045,2.98,0x254842);
        Panel(Board,1.,-2.418,1.068,1.28,.078,2.13,0x477470);
        Panel(Zinc,.52,-2.46,1.087,.205,.068,.04,Chrome);
    }
    Panel(Concrete,0,0,.048,5.61,2.88,.21,0x776F64);
    Panel(Oxide,0,-1.295,1.66,5.5,.15,3.2,0xE2B358);
    Panel(Concrete,0,0,3.26,5.88,3.12,.175,0x666560);
    Panel(Zinc,0,1.258,.574,5.42,.175,1.04,Red);
    Panel(Paper,0,1.361,.877,5.43,.04,.113,Linen);
    Panel(Oxide,0,1.325,2.837,5.61,.266,.807,Red);
    Panel(Zinc,0,1.377,1.085,5.64,.63,.084,Chrome);
    Panel(Concrete,0,1.565,.147,4.52,.83,.278,0x96948A);
    for(double S:{-1.,1.}){
        Panel(Oxide,S*2.689,0,1.58,.129,2.74,3.01,Linen);
        for(int I=0;I<16;I++)Panel(Zinc,S*2.749,-1.265+I*.17,1.57,.026,.057,3.01,Chrome);
        Panel(Oxide,S*2.657,1.415,1.8,.12,.143,1.47,Blue);
        Panel(Oxide,S*1.168,1.297,1.8,.081,.084,1.47,Blue);
        Panel(Zinc,S*2.326,1.54,2.13,.027,1.02,.04,Chrome);
        K.Rod(Zinc,P+FVector(S*2.327,1.44,2.45),P+FVector(S*2.327,2.19,2.236),.032,.032,5,Ink(Chrome));
    }
    // A stitched canvas awning, scalloped edge and a continuous strip light.
    for(int I=0;I<19;I++){
        const double X=(I-9)*.3;
        const auto A=P+FVector(X-.15,1.42,2.51),B=A+FVector(.30,0,0),D=FVector(0,.84,-.23);
        const auto Col=Ink(I%2?Linen:Red);
        K.Quad(Canvas,A,B,B+D,A+D,{0,0,1},Col);
        K.Quad(Canvas,A,B,B+D,A+D,{0,0,-1},Col);
        K.Quad(Canvas,A+D,B+D,B+D-Lift(.125),A+D-Lift(.125),{0,1,0},Col);
        K.Face(Canvas,A+D-Lift(.125),B+D-Lift(.125),A+D+FVector(.15,0,-.181),{0,1,0},Col);
    }
    Heat.Box(Glass,P+FVector(0,1.462,2.44),{4.98,.039,.037},Ink(0xFFCE8A));
    StreetType(Heat,TEXT("ШАУРМА"),P+FVector(-.481,1.473,2.907),3.774,.498,1,Linen,Glass);
    Panel(Oxide,2.1,1.464,2.894,1.014,.047,.601,Blue);
    StreetType(Heat,AtGarages?TEXT("01"):TEXT("24"),P+FVector(2.1,1.493,2.902),.856,.414,1,0xFAAA61,Glass);
    // Stainless steel vertical rotisserie with a rotating stack of seared
    // meat, a wide drip pan, loop handle, and radiant ceramic elements.
    const auto Grill=P+FVector(-1.81,.681,1.151);
    Panel(Zinc,-1.81,.41,1.141,1.09,1.373,.081,Chrome);
    Panel(Rust,-1.81,.277,1.732,.928,.117,1.087,Blue);
    for(int I=0;I<3;I++){
        const auto A=Grill+FVector(0,-.341,.225+I*.317);
        Heat.Box(Glass,A,{.836,.045,.276},Ink(0xE56024));
        for(int J=0;J<10;J++)K.Box(Zinc,A+FVector(-.38+J*.084,.038,0),{.009,.019,.266},Ink(Blue));
    }
    K.Rod(Zinc,Grill,Grill+Lift(.047),.43,.456,20,Ink(Chrome));
    K.Rod(Zinc,Grill,Grill+Lift(1.184),.019,.019,8,Ink(0xEEE9E3));
    K.Box(Zinc,Grill+FVector(0,-.207,1.104),{.17,.54,.104},Ink(Chrome));
    for(int I=0;I<21;I++){
        const double R=.162+I*.005+.013*FMath::Sin(I*2.7),Z=.102+I*.043;
        const FVector A(.012*FMath::Cos(1.46*I),.011*FMath::Sin(.73*I),Z);
        Spit.Rod(Canvas,A,A+Lift(.051),R,R+.014,13,Ink(I%4==0?0x97411E:I%4==1?0xCA7F3E:0xA94E23));
        for(int J=0;J<4;J++){
            const double Phi=J*1.57+I*.46;
            Spit.Blob(Canvas,A+FVector(R*FMath::Cos(Phi),R*FMath::Sin(Phi),.023),{.028,.026,.039},Ink(J==1?0x76361E:0xD1904C),6,3,.07);
        }
    }
    if(AtGarages){
        YardSpit=Emit(Spit,nullptr,YardPad+FVector(Grill.X*Narrow,Grill.Y,Grill.Z));
        YardSpit->SetCullDistance(5800.f);
    }else{
        Roast=Emit(Spit,nullptr,Grill);Roast->SetCullDistance(5800.f);
    }
    // Cabbage, herbs and tomatoes in real metal pans. A laminated price
    // strip, squeeze bottles, foil wraps, napkin holder and drink cooler.
    constexpr uint32 Filling[]={0xDCCB84,0x65893B,0xB33223,0xAF7544};
    for(int I=0;I<4;I++){
        const auto A=P+FVector(-.97+I*.291,1.22,1.166);
        K.Box(Zinc,A,{.274,.339,.115},Ink(Chrome));
        K.Box(Canvas,A+Lift(.06),{.24,.306,.02},Ink(Filling[I]));
        for(int J=0;J<9;J++)K.Blob(Canvas,A+FVector((J%3-1)*.063,(J/3-1)*.085,.079),{.038,.052,.022},Ink(Filling[I])*(.75f+.06f*(J%5)),5,3,.082);
    }
    for(int I=0;I<3;I++){
        const auto A=P+FVector(.161+I*.149,1.076,1.129);
        K.Rod(Canvas,A,A+Lift(.21),.056,.058,9,Ink(I==0?Linen:I==1?Red:0xE0B651));
        K.Rod(Canvas,A+Lift(.21),A+Lift(.252),.05,.019,9,Ink(Linen));
        K.Rod(Canvas,A+Lift(.25),A+Lift(.291),.012,.006,7,Ink(Red));
        const auto Wrap=P+FVector(.744+I*.117,1.225,1.159);
        K.Rod(Zinc,Wrap,Wrap+FVector(-.075,0,.18),.046,.058,10,Ink(Chrome));
        K.Rod(Paper,Wrap+FVector(-.075,0,.18),Wrap+FVector(-.106,0,.271),.059,.063,10,Ink(0xD7AC6C));
        K.Blob(Canvas,Wrap+FVector(-.105,0,.27),{.047,.048,.021},Ink(Filling[I]),7,4,.063);
    }
    Panel(Oxide,.57,1.213,1.161,.487,.21,.062,Blue);
    Panel(Paper,.55,1.226,1.246,.16,.135,.186,Linen);
    Panel(Oxide,1.903,.255,1.698,1.274,.842,1.21,Blue);
    for(int J=0;J<3;J++){
        Panel(Zinc,1.915,.784,1.196+.313*J,1.21,.38,.034,Linen);
        for(int I=0;I<7;I++){
            const auto A=P+FVector(1.405+.164*I,.831,1.213+.313*J);
            const auto Tint=Ink(J==1?0x268139:J?0x943642:0x6799B3);
            K.Rod(Glass,A,A+Lift(.172),.056,.051,9,Tint);
            K.Rod(Glass,A+Lift(.172),A+Lift(.212),.051,.022,9,Tint);
            K.Rod(Glass,A+Lift(.212),A+Lift(.248),.022,.022,8,Tint);
            K.Rod(Paper,A+Lift(.244),A+Lift(.27),.024,.024,8,Ink(Linen));
            K.Rod(Paper,A+Lift(.068),A+Lift(.131),.056,.056,9,Ink(J==1?0xE7CF74:Linen));
        }
    }
    Panel(Oxide,1.91,.944,2.231,1.255,.062,.186,0x205437);
    StreetType(K,TEXT("ТАРХУН"),P+FVector(1.91,.983,2.236),1.142,.129,1,Linen);
    Panel(Oxide,-1.935,1.341,.542,1.306,.064,.589,Blue);
    StreetType(K,TEXT("ГОРЯЧАЯ"),P+FVector(-1.931,1.382,.628),1.137,.162,1,Linen);
    StreetType(K,TEXT("ШАУРМА"),P+FVector(-1.931,1.382,.412),1.137,.162,1,0xFFDC94);
    // Hand-painted drinks panel, clipped menu and two lime decals.
    Panel(Oxide,.377,1.353,.539,2.833,.036,.562,0x243E36);
    StreetType(K,TEXT("ТАРХУН  МОРС"),P+FVector(.372,1.389,.538),2.585,.226,1,0xC6DC99);
    for(double X:{2.043,2.352}){
        const auto Lime=P+FVector(X,1.369,.564);
        K.Rod(Paper,Lime,Lime+FVector(0,.026,0),.142,.142,11,Ink(0xCEC452));
        K.Rod(Paper,Lime+FVector(0,.026,0),Lime+FVector(0,.038,0),.118,.118,11,Ink(0xDDE786));
        for(int I=0;I<6;I++)K.Rod(Paper,Lime+FVector(0,.045,0),Lime+FVector(.117*FMath::Cos(PI*I/3.),.045,.117*FMath::Sin(PI*I/3.)),.007,.007,4,Ink(0xFFFCDF));
    }
    Panel(Board,.321,-1.167,1.838,1.94,.081,.852,0x56362A);
    Panel(Paper,.321,-1.093,1.838,1.846,.071,.766,0x184232);
    StreetType(K,TEXT("МЕНЮ"),P+FVector(.339,-1.044,2.092),1.012,.161,1,0xFFE589);
    StreetType(K,TEXT("ШАУРМА"),P+FVector(.339,-1.044,1.847),1.245,.146,1,Linen);
    StreetType(K,TEXT("НАПИТКИ"),P+FVector(.339,-1.044,1.634),1.237,.142,1,Linen);
    for(int I=0;I<9;I++)for(int J=0;J<2;J++){
        Panel(Concrete,-3.22+I*.814,1.749+J*.776,.021,.801,.758,.052,(I+J)%3?0xADA699:0x9E7C69);
    }
    if(!AtGarages)Panel(Asphalt,15.46,6.732,.019,17.05,6.87,.046,0x787777);
    if(!AtGarages)for(int I=0;I<5;I++)Panel(Paper,8.5+I*3.906,6.719,.049,.107,5.057,.01,0xD2CAB7);
    for(double X:{-3.9,7.1}){
        if(AtGarages&&X>0)continue;
        const auto Bin=P+FVector(X,X<0?2.:2.3,0);
        K.Rod(Oxide,Bin,Bin+Lift(.826),.235,.285,10,Ink(0x285A55));
        K.Rod(Oxide,Bin+Lift(.826),Bin+Lift(.883),.303,.303,10,Ink(0x192224));
        for(int I=0;I<9;I++){
            const double A=PI*I/4.5;
            const auto Q=Bin+FVector(.267*FMath::Cos(A),.267*FMath::Sin(A),0);
            K.Rod(Zinc,Q+Lift(.08),Q+Lift(.767),.017,.017,5,Ink(0x30756B));
        }
    }
    // A counter-height service worker in an apron and cap.
    const auto Cook=P+FVector(-.197,.205,1.585);
    const auto Skin=Ink(0xD5A27A),White=Ink(Linen);
    K.Rod(Canvas,Cook-Lift(.731),Cook-Lift(.111),.186,.218,11,White);
    K.Blob(Canvas,Cook-Lift(.118),{.253,.161,.164},White,11,6,.03);
    K.Box(Canvas,Cook+FVector(0,.139,-.358),{.328,.045,.383},Ink(0x586F58));
    for(double S:{-1.,1.}){
        const auto Elbow=Cook+FVector(S*.251,.19,-.408);
        K.Rod(Canvas,Cook+FVector(S*.216,0,-.127),Elbow,.083,.061,9,White);
        K.Rod(Animal,Elbow,Elbow+FVector(S*-.083,.257,.067),.058,.039,8,Skin);
        K.Blob(Animal,Elbow+FVector(S*-.083,.284,.066),{.056,.069,.049},Skin,8,4,.017);
    }
    K.Blob(Animal,Cook+Lift(.087),{.131,.129,.174},Skin,11,7,.01);
    K.Blob(Canvas,Cook+Lift(.201),{.138,.134,.092},White,11,5,.02);
    K.Blob(Canvas,Cook+FVector(0,.125,.186),{.127,.106,.019},Ink(Red),10,4,.02);
    for(double S:{-1.,1.})K.Blob(Canvas,Cook+FVector(S*.052,.119,.113),{.012,.011,.01},Ink(Blue),6,3,.01);
    K.Blob(Canvas,Cook+FVector(0,.124,.045),{.058,.013,.012},Ink(0x583929),8,4,.015);
    auto* Shell=Emit(K);Shell->SetCullDistance(19700.f);
    auto* Letters=CityLightMesh(Heat,20500.f);
    if(AtGarages){
        for(auto* M:{Shell,Letters}){
            M->SetRelativeLocation(Unreal(YardPad)*100.);
            M->SetRelativeScale3D(FVector(1.,Narrow,1.));
        }
        YardCounterLight=TownInteriorLight(YardPad+FVector(0,1.81,2.043),20.f,440.f);
    }else KioskLight=TownInteriorLight(P+FVector(0,1.81,2.043),26.f,531.f);
}

// Parking rows use a lower-cost shell than the moving fleet. Yaw, body
// style, paint and the extent of the snow cap vary by bay.
void CourtyardCar(const FUrbanBlock& H,int Style){
    FBatch Car,Cap;
    const auto P=Foot(H.X,H.Y,.025);
    const double A=.037*(Style%5-2)+(H.Facing<0?PI:0.);
    const FVector R(FMath::Cos(A),FMath::Sin(A),0.),F(-R.Y,R.X,0.);
    auto At=[&](double X,double Y,double Z){return P+R*X+F*Y+Lift(Z);};
    constexpr uint32 Paints[]={0x6E2520,0x9AACA8,0x405069,0xD6CEAA,0x324642,0x494848};
    const auto Paint=Ink(Paints[Style%6]),Rubber=Ink(0x282728),Chrome=Ink(0xA7A498),Pane=Ink(0x334651);
    const bool EstateCar=Style%3==0;
    const double Back=EstateCar?1.77:1.04,Height=EstateCar?1.49:1.37;
    Car.Box(Zinc,At(0,0,.599),{1.689,4.087,.577},Paint,A);
    Car.Box(Rust,At(0,0,.291),{1.681,3.951,.119},Rubber,A);
    Car.Box(Zinc,At(0,(Back-.686)*.5,Height),{1.439,Back+.73,.114},Paint,A);
    for(double K:{-1.,1.}){
        const auto Front=At(.833*K,-1.147,.88),Rear=At(.833*K,Back+.227,.88);
        const auto A1=At(.693*K,-.686,Height),A2=At(.693*K,Back,Height);
        Car.Quad(Glass,Front,Rear,A2,A1,R*K,Pane);
        Car.Rod(Oxide,Front,A1,.069,.055,5,Paint);
        Car.Rod(Oxide,Rear,A2,.091,.069,5,Paint);
        Car.Rod(Rust,At(.831*K,.117,.876),At(.691*K,.169,Height),.053,.044,5,Rubber);
        Car.Rod(Zinc,Front,Rear,.02,.02,5,Chrome);
        Car.Box(Rust,At(.85*K,0,.502),{.024,4.,.059},Rubber,A);
        Car.Box(Zinc,At(.929*K,-.916,1.015),{.215,.137,.11},Paint,A);
        Car.Box(Oxide,At(0,K*2.038,.435),{1.738,.127,.144},Rubber,A);
        Car.Box(Paper,At(0,K*2.066,.633),{.51,.06,.114},Ink(0xC6C9C6),A);
        for(double J:{-1.,1.}){
            Car.Box(Zinc,At(.854*K,.53*J+.399,.782),{.033,.157,.041},Chrome,A);
            const double Y=J*1.345;
            Car.Rod(Rust,At(.631*K,Y,.33),At(.913*K,Y,.33),.326,.326,13,Rubber);
            Car.Rod(Zinc,At(.914*K,Y,.33),At(.933*K,Y,.33),.204,.198,11,Chrome);
            Car.Rod(Oxide,At(.934*K,Y,.33),At(.951*K,Y,.33),.096,.076,9,Rubber);
            Car.Box(Glass,At(J*.567,K*2.041,.741),{.41,.054,.181},Ink(K<0?0xC2BEB0:0xB23428),A);
        }
    }
    Car.Quad(Glass,At(-.82,-1.15,.88),At(.82,-1.15,.88),At(.69,-.686,Height),At(-.69,-.686,Height),-F,Pane);
    Car.Quad(Glass,At(-.82,Back+.227,.88),At(.82,Back+.227,.88),At(.69,Back,Height),At(-.69,Back,Height),F,Pane);
    Car.Box(Oxide,At(0,-2.047,.761),{.68,.03,.127},Rubber,A);
    Emit(Car)->SetCullDistance(21400.f);
    const auto Cold=Ink(0xD5DEDE);
    const double BuildUp=.094+.031*(Style%5);
    Cap.Blob(Ice,At(0,(Back-.671)*.5,Height+.052),{.836,Back*.5+.53,BuildUp},Cold,10,5,.048);
    Cap.Blob(Ice,At(0,-1.536,.866),{.904,.617,BuildUp},Cold,10,5,.051);
    if(!EstateCar)Cap.Blob(Ice,At(0,1.646,.855),{.911,.527,BuildUp},Cold,10,5,.042);
    if(Style%3!=1)Cap.Quad(Ice,At(-.81,-1.172,.908),At(.796,-1.172,.917),At(.671,-.701,Height+.04),At(-.695,-.701,Height+.05),-F,Cold);
    for(double D:{-1.,1.})Cap.Blob(Ice,At(-.828,1.338*D,.036),{.345,.529,BuildUp+.12},Cold,9,4,.09);
    auto* SnowMesh=Emit(Cap);SnowMesh->SetCullDistance(14600.f);VehicleSnow.Add(SnowMesh);
}
// Torn notices are close-only geometry. Don't put a text component on every flier.
void Notices(FBatch& B,FVector P,double Side){
    B.Box(Board,P,{.903,.058,.674},Ink(0x67513B));
    for(int I=0;I<6;I++){
        const auto Q=P+FVector(-.278+.277*(I%3),Side*(.034+.001*I),I>=3?.155:-.131);
        B.Box(Paper,Q,{.236,.008,.252},Ink(I%3?0xE2DABB:0x9EBFC1));
        for(int J=0;J<4;J++)B.Box(Paper,Q+FVector(-.018,Side*.007,.083-.041*J),{.169-.017*((I+J)%3),.006,J?.009:.021},Ink(0x5E5850));
        for(int J=0;J<6;J++)if((I+J)%4)B.Box(Paper,Q+FVector(-.087+.035*J,Side*.007,-.131),{.03,.007,.051},Ink(0xEDE3CB));
    }
}
void PosadFacade(const FUrbanBlock& H,int Number,FBatch (&Lights)[6]){
    const auto P=Foot(H.X,H.Y);
    const double W=H.W,D=H.D,S=H.Facing;
    const bool Flats=H.Type==TEXT("slab"),Brick=H.Type==TEXT("brick");
    const bool Clock=H.Type==TEXT("station")||H.Type==TEXT("council");
    const bool Arcade=H.Type==TEXT("market")||H.Type==TEXT("terminal");
    const bool Pharmacy=H.Type==TEXT("pharmacy"),Plant=H.Type==TEXT("boiler");
    const double Pitch=Flats?2.905:Brick?3.34:3.85,Roof=Pitch*H.Floors+.45;
    FBatch B,Details,Frost;
    constexpr uint32 Trim=0xE9DEC6,Weathered=0x8B877F;
    constexpr uint32 Panel[]={0xC9BFAC,0xACA99D,0xD7C8AC,0xB6B4A7};
    constexpr uint32 Reds[]={0xB7734D,0x9A5143,0xAD6748,0xB87661};
    const uint32 Body=Flats?Panel[Number%4]:Brick?Reds[Number%4]:Plant?0xA4684B:Clock?0xC9B38C:0xB7BBBB;
    const uint32 Accent=Pharmacy?0x20774C:Clock?0x924939:Brick?(Number%2?0x724436:0x285248):0x346281;
    auto Box=[&](int M,double X,double Y,double Z,double A,double L,double C,uint32 Colour){
        B.Box(M,P+FVector(X,Y,Z),{A,L,C},Ink(Colour));
    };
    auto Sheet=[&](FBatch& Batch,int M,FVector Q,double A,double C,double Facing,uint32 Colour){
        const FVector U(A*.5,0.,0.),V=Lift(C*.5);
        Batch.Quad(M,Q-U-V,Q+U-V,Q+U+V,Q-U+V,{0,Facing,0},Ink(Colour));
    };
    if(H.Lobby){
        // A continuous shaft and glazed landings, not a solid block on
        // top of the lobby. Centre and clearances match posad.tick.
        Box(Concrete,0,-3.48,Roof*.5-.19,W,3.04,Roof+.38,Body);
        for(double K:{-1.,1.}){
            Box(Concrete,K*(W*.5+1.52)*.5,-.805,1.181,W*.5-1.52,2.31,3.2,Body);
            Box(Concrete,K*(W*.5+1.52)*.5,1.52,(Roof+2.78)*.5,W*.5-1.52,6.96,Roof-2.78,Body);
        }
        TowerLift(P,H.X>360.?1:0);
        Box(Concrete,-(W*.5+7.2)*.5,2.675,1.181,W*.5-7.2,4.65,3.2,Body);
        Box(Concrete,(W*.5+1.52)*.5,2.675,1.181,W*.5-1.52,4.65,3.2,Body);
        Box(Concrete,-3.99,4.91,1.181,6.42,.18,3.2,Body);
        Box(Concrete,1.15,4.91,1.181,.74,.18,3.2,Body);
        Box(Concrete,0,4.91,2.542,1.62,.18,.561,Body);
        GuestFlat(Details,P,H.X<360.);
    }else{
        Box(Concrete,0,0,Roof*.5-.24,W,D,Roof+.48,Body);
        Box(Concrete,0,0,.136,W+.121,D+.124,1.,Flats?0x635F56:Weathered);
    }
    Box(Zinc,0,0,Roof+.121,W+.642,D+.69,.247,0x626765);
    Box(Concrete,0,0,Roof-.122,W+.277,D+.32,.334,Trim);
    const int Bays=int(W/(Arcade?3.56:2.99));
    const double Bay=W/Bays;
    for(double Face:{-1.,1.}){
        const double Y=Face*D*.5;
        for(int J=1;J<H.Floors;J++)
            Box(Concrete,0,Y+Face*.02,Pitch*J+.193,W+.14,.108,Flats?.088:.195,Flats?Weathered:Trim);
        for(int I=0;I<Bays;I++){
            const double X=(I+.5)*Bay-.5*W;
            if(Flats&&I&&!(H.Lobby&&Face>0.&&FMath::Abs(X-.5*Bay)<1.50))Sheet(B,Concrete,P+FVector(X-.5*Bay,Y+Face*.022,Roof*.5),.041,Roof-.17,Face,0x878478);
            for(int J=0;J<H.Floors;J++){
                const int Spec=(I*51+J*37+Number*23+(Face>0?5:0));
                if(Face==S&&J==0&&FMath::Abs(X)<2.64)continue;
                if(H.Lobby&&Face>0.&&FMath::Abs(X)<2.)continue;
                const double Z=J*Pitch+Pitch*.575;
                const double PaneWidth=Arcade?Bay-.121:Brick?1.47:1.763,PaneHeight=Arcade?2.88:Brick?1.948:1.531;
                const auto Q=P+FVector(X,Y,Z);
                const FVector Out(0.,Face,0.);
                Sheet(B,Concrete,Q+Out*.044,PaneWidth+.175,PaneHeight+.173,Face,Spec%3?Trim:0xAAA697);
                Sheet(B,Glass,Q+Out*.049,PaneWidth,PaneHeight,Face,Spec%4?0x3B4D55:0x25363D);
                if(Spec%5<3)Sheet(Lights[Spec%6],Glass,Q+Out*.055,PaneWidth,PaneHeight,Face,Spec%4?0xFFD9A2:0xECDDC2);
                Sheet(B,Zinc,Q+Out*.06+FVector(.169,0,0),.058,PaneHeight,Face,Trim);
                Sheet(B,Zinc,Q+Out*.061+Lift(PaneHeight*.235),PaneWidth,.058,Face,Trim);
                if(Flats&&J>0&&Spec%5<3&&Spec%4==1)Neighbour(Details,Q,Face,Spec);
                if(Flats&&J>0&&Spec%4==3){
                    const auto Drapes=Ink(Spec%3?0xB0A796:0xA48479);
                    for(double K:{-1.,1.}){
                        const auto Cross=Q+Out*.069+FVector(K*PaneWidth*.5,0.,0.);
                        Details.Quad(Canvas,Cross+Lift(.725),Cross-Lift(.725),
                            Cross+FVector(-K*.15,0,-.725),Cross+FVector(-K*.396,0,.725),Out,Drapes);
                    }
                }
                if((Flats||Brick)&&J<5&&((I+1)%4!=2||!J)){
                    const auto Sill=Q+Out*.132-Lift(PaneHeight*.5+.035);
                    Details.Box(Zinc,Sill,{PaneWidth+.203,.22,.059},Ink(0xA9A498));
                    Frost.Box(Ice,Sill+Lift(.067),{PaneWidth+.165,.207,.083},Ink(0xD7E5ED));
                    if(Spec%11==1&&J>0){
                        const auto AC=Q+Out*.263+FVector(-.294,0,-1.143);
                        Details.Box(Oxide,AC,{.851,.381,.489},Ink(Spec%3?0xB0B5A9:0xC7BFA8));
                        Details.Rod(Zinc,AC+Out*.182,AC+Out*.208,.208,.208,10,Ink(0x4C5357));
                        for(int K=-2;K<=2;K++)Details.Box(Zinc,AC+Out*.22+Lift(.07*K),{.431,.017,.021},Ink(0xAFAE9D));
                        Details.Rod(Zinc,AC,AC+FVector(.59,0,-.16)-Out*.229,.027,.027,5,Ink(0xC1BCAC));
                        Frost.Box(Ice,AC+Lift(.273),{.81,.386,.092},Ink(0xDCEDF5));
                    }
                }
                if(Brick){
                    Box(Concrete,X,Y+Face*.094,Z+1.142,1.978,.217,.138,Trim);
                    Box(Concrete,X,Y+Face*.084,Z-1.071,1.87,.211,.116,Trim);
                    if(!J)Box(Oxide,X,Y+Face*.42,Z+1.018,1.948,.864,.098,Accent);
                }
                if(!Flats||J==0||(I+1)%4!=2)continue;
                const double Bottom=Z-1.27;
                Box(Concrete,X,Y+Face*.558,Bottom,2.52,1.121,.158,Weathered);
                Box(Oxide,X,Y+Face*1.08,Bottom+.574,2.52,.083,1.071,Spec%4==0?0x925B44:Spec%3?0x627E7A:0xB4B2A6);
                for(double K:{-1.,1.})Box(Zinc,X+K*1.207,Y+Face*.56,Bottom+.574,.091,1.06,1.08,0x727D7F);
                if(Spec%3==0){
                    Box(Glass,X,Y+Face*1.078,Bottom+1.905,2.437,.042,1.62,0x486570);
                    for(int K=-2;K<=2;K++)Box(Zinc,X+.6*K,Y+Face*1.102,Bottom+1.921,.061,.092,1.782,Trim);
                    Box(Zinc,X,Y+Face*1.11,Bottom+2.775,2.56,.127,.087,Trim);
                }else if(Spec%3==2){
                    const auto Mat=P+FVector(X,Y+Face*1.144,Bottom+.649);
                    Sheet(Details,Canvas,Mat,1.57,1.027,Face,0x872F2F);
                    for(double K:{-1.,1.}){
                        Sheet(Details,Canvas,Mat+Out*.012+Lift(.392*K),1.505,.045,Face,0xCAA05E);
                        Sheet(Details,Canvas,Mat+Out*.012+FVector(K*.705,0,0),.051,.91,Face,0xCAA05E);
                    }
                    for(int K=-1;K<=1;K++){
                        const auto C=Mat+Out*.017+FVector(K*.426,0,0);
                        const auto U=FVector(.179,0,0),V=Lift(.292);
                        Details.Quad(Canvas,C-U,C+V,C+U,C-V,Out,Ink(0xDFBA7A));
                    }
                }
                if(Spec%3&&Spec%8==4){
                    // Two winter tyres and a tied-up pair of cross-country skis.
                    for(double K:{-.63,.61}){
                        const auto Ski=Q+Out*.886+FVector(K,0,-.63);
                        Details.Rod(Oxide,Ski,Ski+FVector(.15,0,1.78),.049,.042,4,Ink(0xB97534));
                        Details.Rod(Oxide,Ski+FVector(.15,0,1.78),Ski+FVector(.211,0,1.86),.042,.016,4,Ink(0xBC8948));
                        Details.Rod(Canvas,Ski+Out*.036+Lift(.677),Ski+Out*.188+Lift(.677),.316,.316,12,Ink(0x262727));
                        Details.Rod(Zinc,Ski+Out*.176+Lift(.677),Ski+Out*.194+Lift(.677),.167,.167,12,Ink(0x8D9393));
                    }
                }
                if(Spec%4==1){
                    const auto Dish=Q+Out*1.221+FVector(1.088,0,.052);
                    Details.Rod(Oxide,Dish,Dish+Out*.161+Lift(.112),.139,.374,11,Ink(0xE2DED0));
                    Details.Rod(Zinc,Dish-Lift(.211)+Out*.155,Dish+Out*.513,.021,.015,6,Ink(0x7B7973));
                    Details.Rod(Zinc,Dish+Out*.497,Dish+Out*.431+Lift(.105),.047,.058,6,Ink(0x45413E));
                }
            }
        }
        for(int I=0;I<int(W*.23);I++){
            const double X=(I+1)*(W/(int(W*.23)+1))-.5*W;
            const auto Q=P+FVector(X,Y+Face*.297,Roof+.053);
            for(int J=0;J<5;J++){
                const auto A=Q+FVector(.079*J,0,0);
                Frost.Rod(Ice,A,A-Lift(.139+.051*((J*3+I+Number)%7)),.032,.003,4,Ink(0xC1E1E9));
            }
        }
    }
    for(double K:{-1.,1.}){
        const double X=K*W*.5;
        Box(Concrete,X,0,Roof*.5,.115,D,Roof,Flats?0xAAA796:Body);
        Box(Oxide,X-K*.136,S*(D*.5+.111),Roof*.5,.116,.111,Roof,0x656765);
        for(int I=0;I<H.Floors;I++){
            Box(Concrete,X,0,Pitch*I+.473,.154,D+.06,.164,Trim);
            for(double J:{-1.,1.}){
                const double Z=I*Pitch+1.91,Y=J*D*.24;
                Box(Concrete,X+K*.083,Y,Z,.144,1.629,1.772,Trim);
                Box(Glass,X+K*.169,Y,Z,.061,1.433,1.563,0x344351);
                Box(Zinc,X+K*.208,Y,Z,.048,.062,1.563,Trim);
            }
        }
    }
    for(int I=0;I<3;I++){
        const double X=(I-1)*W*.33;
        Box(Concrete,X,-.943,Roof+.705,1.631,1.301,1.105,0x9F8E77);
        Box(Zinc,X,-.943,Roof+1.303,1.851,1.447,.134,0x525651);
    }
    const double Y=S*D*.5;
    Box(Concrete,0,Y+S*.607,.083,4.13,1.221,.199,Weathered);
    Box(Concrete,0,Y+S*.798,2.921,4.798,1.71,.205,Weathered);
    if(H.Lobby){
        for(double K:{-1.,1.})Box(Oxide,K*.774,Y+.038,1.168,.092,.149,2.342,Accent);
        Box(Oxide,0,Y+.038,2.446,1.666,.149,.281,Accent);
        // Open and parked against the right reveal. The left side leads
        // directly into the flat, so neither the leaf nor handle blocks it.
        SteelLeaf(Details,P+FVector(.813,4.971,.21),-double(PI)*.5,1.369,2.034,Accent);
        StreetType(Details,TEXT("ПОДЪЕЗД 1"),P+FVector(0,5.128,2.441),1.297,.14,1.,Trim);
    }else{
        SteelFrame(Details,P+FVector(0,Y+S*.201,.136),S,2.717,2.526);
        Box(Oxide,0,Y+S*.097,1.377,2.713,.214,2.576,Accent);
        Box(Zinc,0,Y+S*.225,1.379,.052,.041,2.451,0x202932);
        for(double K:{-1.,1.}){
            Box(Zinc,.674*K,Y+S*.226,.368,1.253,.034,.268,0x878F89);
            for(double Level:{.524,2.05})
                Details.Rod(Zinc,P+FVector(K*1.321,Y+S*.291,Level),
                    P+FVector(K*1.321,Y+S*.291,Level+.151),.027,.027,6,Ink(0x9EA6A3));
        }
        for(double K:{-1.,1.}){
            Box(Glass,K*.571,Y+S*.213,1.651,1.03,.054,Flats?.643:1.708,0x294147);
            Box(Zinc,K*.126,Y+S*.255,1.312,.067,.088,.522,Trim);
        }
    }
    Frost.Box(Ice,P+FVector(0,Y+S*.801,3.073),{4.727,1.651,.132},Ink(0xE2E9EC));
    Details.Box(Paper,P+FVector(0,Y+S*.659,2.783),{.741,.226,.083},Ink(0xFFE1A8));
    if(Flats){
        Box(Oxide,2.549,Y+S*.113,2.35,2.01,.115,.613,0x214C72);
        StreetType(Details,H.Title,P+FVector(2.549,Y+S*.185,2.35),1.814,.212,S,Trim);
        Box(Oxide,-1.655,Y+S*.114,1.432,.291,.133,.516,0x2F3935);
        for(int I=0;I<3;I++)for(int J=0;J<4;J++)
            Sheet(Details,Zinc,P+FVector(-1.715+I*.061,Y+S*.187,1.286+.055*J),.043,.044,S,Trim);
        Sheet(Details,Glass,P+FVector(-1.655,Y+S*.187,1.581),.195,.078,S,0x6FAC78);
        Notices(Details,P+FVector(-2.342,Y+S*.112,1.595),S);
        // Chips expose the brick course in different patterns on each block.
        for(int I=0;I<18;I++)for(int J=0;J<4;J++){
            const double X=(I*17+Number*29)%31-15.;
            if(FMath::Abs(X)<3.1||FMath::Abs(X)>W*.5-.6)continue;
            Sheet(Details,Concrete,P+FVector(X+J*.157,Y+S*.09,.53+.103*((J*7+I)%5)),.211,.092,S,J%3?0x9F6855:0xC5AC88);
        }
        const auto Tag=P+FVector(W*.38,Y+S*.13,.461);
        for(int I=0;I<6;I++){
            const auto A=Tag+FVector(.29*I,0.,0.);
            Details.Rod(Oxide,A,A+FVector(.111,0,.481),.031,.031,4,Ink(0xC5C6AE));
            Details.Rod(Oxide,A+FVector(.111,0,.481),A+FVector(.264,0,.079),.031,.031,4,Ink(0xC5C6AE));
        }
    }else{
        const double SignWidth=FMath::Min(W*.77,FMath::Max(4.2,1.01*H.Title.Len()));
        Box(Oxide,0,Y+S*.344,3.556,SignWidth,.344,1.077,Accent);
        StreetType(B,H.Title,P+FVector(0,Y+S*.532,3.554),SignWidth-.472,.697,S,Trim);
    }
    if(Pharmacy){
        FBatch Cross;
        const auto A=P+FVector(5.35,Y+S*.185,3.745);
        Cross.Box(Glass,A,{.586,.117,2.018},Ink(0x48F899));
        Cross.Box(Glass,A,{2.018,.117,.583},Ink(0x48F899));
        CityLightMesh(Cross,32200.f);
    }
    if(Clock){
        const auto Q=P+FVector(0,Y+S*.723,Roof+1.65);
        Box(Concrete,0,Y-S*1.161,Roof+1.6,5.4,3.527,3.749,Body);
        Box(Zinc,0,Y-S*1.161,Roof+3.478,5.84,4.058,.253,0x4C6362);
        B.Rod(Zinc,Q,Q+FVector(0,S*.09,0),1.535,1.518,24,Ink(0x384843));
        B.Rod(Paper,Q+FVector(0,S*.09,0),Q+FVector(0,S*.145,0),1.359,1.343,24,Ink(Trim));
        for(int I=0;I<12;I++){
            const auto R=FVector(FMath::Sin(I*PI/6.),0,FMath::Cos(I*PI/6.));
            B.Rod(Zinc,Q+FVector(0,S*.16,0)+R*1.061,Q+FVector(0,S*.16,0)+R*1.261,.047,.047,5,Ink(0x4E4C45));
        }
        AddClock(Q+FVector(0,S*.213,0));
        for(double K:{-5.31,-3.15,3.15,5.31}){
            const auto A=P+FVector(K,Y+S*1.449,0.);
            B.Rod(Concrete,A,A+Lift(Roof-.331),.381,.276,10,Ink(Trim));
            B.Rod(Concrete,A,A+Lift(.591),.522,.47,10,Ink(Weathered));
        }
        Box(Concrete,0,Y+S*1.078,Roof-.202,12.41,2.16,.517,Trim);
    }
    if(Plant){
        for(int J=0;J<8;J++)B.Rod(Concrete,P+Lift(Roof+J*2.51),P+Lift(Roof+(J+1)*2.51),
            1.821-J*.104,1.821-(J+1)*.104,14,Ink(J%2?0xB0563D:0xD9CBB5));
        for(int J=0;J<6;J++){
            FBatch Plume;
            Plume.Blob(Canvas,{0,0,0},{1.07,1.136,1.324},Ink(0xADB7B8),9,5,.125,J);
            BoilerSteam[J]=SkyMesh(Plume,.254f).Mesh;
            if(BoilerSteam[J])BoilerSteam[J]->SetCullDistance(76300.f);
        }
    }
    if(H.Type==TEXT("market"))SodaMachine(Details,P+FVector(2.21,Y+.431,.099));
    Emit(B)->SetCullDistance(Flats||Clock||Plant?84300.f:53400.f);
    if(!Details.Sections[Concrete].I.IsEmpty()||!Details.Sections[Canvas].I.IsEmpty()||!Details.Sections[Zinc].I.IsEmpty())
        Emit(Details)->SetCullDistance(11500.f);
    auto* Rim=Emit(Frost);Rim->SetCastShadow(false);Rim->SetCullDistance(10300.f);Icicles.Add(Rim);
}
void AddClock(FVector Pivot){
    for(int I=0;I<2;I++){
        FBatch Hand;
        Hand.Rod(Oxide,{0,0,-.17},{0,0,I?1.034:.696},I?.049:.072,.036,6,Ink(0x282E33));
        Hand.Rod(Zinc,{0,0,0},{0,.09,0},.123,.111,10,Ink(0x5C3731));
        auto* Arm=Emit(Hand,nullptr,Pivot+FVector(0,.044*I,0));Arm->SetCullDistance(33300.f);
        ClockHands.Add(Arm);
    }
}
void SodaMachine(FBatch& B,FVector P){
    B.Box(Oxide,P+Lift(1.015),{1.08,.842,2.03},Ink(0x902922));
    B.Box(Zinc,P+FVector(0,.427,1.14),{.931,.042,1.28},Ink(0xD6D4C1));
    B.Box(Glass,P+FVector(-.13,.46,1.084),{.417,.035,.561},Ink(0x263336));
    B.Box(Zinc,P+FVector(-.13,.543,.804),{.471,.221,.044},Ink(0xAAA896));
    B.Rod(Glass,P+FVector(-.13,.543,.825),P+FVector(-.13,.543,.946),.035,.056,10,Ink(0xA6CCD9));
    StreetType(B,TEXT("ВОДА"),P+FVector(0,.463,1.562),.757,.173,1,0x84261D);
    for(int J=0;J<3;J++)B.Rod(Oxide,P+FVector(.255,.449,.921+J*.138),P+FVector(.255,.512,.921+J*.138),
        .047,.047,8,Ink(J?0x5A8262:0x9E3524));
    for(int J=0;J<6;J++)B.Box(Oxide,P+FVector(0,.429,.169+.044*J),{.686,.021,.022},Ink(0x471E19));
}
void Substation(FBatch& B,FVector P){
    B.Box(Concrete,P+Lift(1.664),{3.4,4.3,3.477},Ink(0xBABBAC));
    B.Box(Zinc,P+Lift(3.43),{3.75,4.686,.213},Ink(0x686D72));
    for(double K:{-1.,1.}){
        B.Box(Oxide,P+FVector(.682*K,2.172,1.34),{1.318,.116,2.537},Ink(0x3B6267));
        for(int I=0;I<14;I++)B.Box(Oxide,P+FVector(.682*K,2.24,.354+I*.052),{.924,.047,.024},Ink(0x203539));
        const auto Q=P+FVector(.682*K,2.25,1.853);
        B.Face(Paper,Q+Lift(.288),Q-FVector(.251,0,.187),Q+FVector(.251,0,-.187),{0,1,0},Ink(0xE2B146));
        B.Face(Oxide,Q+FVector(.04,.019,.191),Q+FVector(-.067,.019,-.023),Q+FVector(.026,.019,.016),{0,1,0},Ink(0x292426));
        B.Face(Oxide,Q+FVector(-.044,.019,-.139),Q+FVector(.07,.019,.038),Q+FVector(-.016,.019,.015),{0,1,0},Ink(0x292426));
    }
    StreetType(B,TEXT("ТП  24"),P+FVector(0,2.173,2.895),1.241,.231,1,0x324C58);
}
void CivicSquare(){
    FBatch Plaza,Holiday,Garland;
    const auto Stone=Ink(0x877970),Iron=Ink(0x313D42);
    // Warm grey granite with a dark border and a crossing central band.
    for(int J=0;J<21;J++)for(int I=0;I<10;I++){
        const double X=260.+2.01*I,Y=-108.+2.01*J;
        const bool Edge=I==0||I==9||J%7==0;
        Plaza.Quad(Concrete,Foot(X,Y,.05),Foot(X+1.986,Y,.05),Foot(X+1.986,Y+1.986,.05),Foot(X,Y+1.986,.05),FVector::UpVector,
            Edge?Ink(0x8B6C5F):Ink((I*7+J*11)%4?0xB3ADA2:0xB9AA96));
    }
    const auto Memorial=Foot(270,-95);
    for(int I=0;I<4;I++)Plaza.Box(Rock,Memorial+Lift(.164+.311*I),{3.74-.534*I,3.74-.534*I,.321},Stone);
    Plaza.Box(Rock,Memorial+Lift(2.057),{1.809,1.813,1.718},Ink(0x6E5548));
    Plaza.Box(Oxide,Memorial+FVector(0,.932,2.12),{1.571,.08,.644},Iron);
    StreetType(Plaza,TEXT("1941  1945"),Memorial+FVector(0,.983,2.116),1.442,.151,1,0xD0B171);
    for(double K:{-1.,1.}){
        const auto A=Memorial+FVector(K*.451,0,2.91);
        Plaza.Rod(Rock,A,A+Lift(K>0?4.8:3.71),.557,.068,4,Ink(0xB8B1A2));
    }
    // Square lamps with enamel posts. A single shared light batch for the
    // glass, with point lights reserved for the kiosk and festival tree.
    FBatch Lanterns;
    for(double K:{-1.,1.})for(double Y:{-104.,-96.,-85.,-75.}){
        const auto P=Foot(270.+K*8.6,Y,.037);
        Plaza.Rod(Zinc,P,P+Lift(4.128),.086,.059,8,Iron);
        Plaza.Rod(Zinc,P,P+Lift(.646),.209,.126,8,Iron);
        for(double J:{-1.,1.}){
            const auto Q=P+FVector(.396*J,0,4.124);
            Plaza.Rod(Zinc,P+Lift(3.793),Q,.053,.041,6,Iron);
            Plaza.Rod(Zinc,Q,Q+Lift(.136),.112,.237,8,Iron);
            Lanterns.Rod(Glass,Q+Lift(.136),Q+Lift(.542),.232,.177,8,Ink(0xFFE2A9));
            Plaza.Rod(Zinc,Q+Lift(.532),Q+Lift(.733),.254,.025,8,Iron);
        }
    }
    CityLightMesh(Lanterns,25700.f);
    const auto Trunk=Foot(270,-77);
    Plaza.Rod(Concrete,Trunk,Trunk+Lift(.722),1.891,1.841,12,Stone);
    Plaza.Rod(Soil,Trunk+Lift(.723),Trunk+Lift(.757),1.743,1.743,12,Ink(0x574739));
    Holiday.Rod(Bark,Trunk+Lift(.721),Trunk+Lift(8.915),.273,.069,9,Ink(0x685039));
    constexpr uint32 Lamps[]={0xFBEBB1,0xBE3731,0x73CFC5,0xE49D3A};
    for(int I=0;I<7;I++){
        const double R=2.84-.35*I,Z=1.331+1.04*I;
        for(int J=0;J<15;J++){
            const double Phi=J*PI*2./15.+I*.387;
            auto Tip=[&](double A){return Trunk+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Z+.195*FMath::Cos(A*5.));};
            const auto A=Tip(Phi),C=Tip(Phi+.422),Top=Trunk+Lift(Z+2.106);
            Holiday.Face(Needles,A,C,Top,A-Trunk,Ink(J%3?0x24533D:0x325941));
            Holiday.Face(Needles,A,C,Trunk+Lift(Z-.208),-FVector::UpVector,Ink(0x214B39));
            const auto Q=A-Lift(.053);
            Garland.Blob(Glass,Q,{.098,.097,.113},Ink(Lamps[(I*7+J)%4]),7,4,.02);
            Holiday.Rod(Zinc,A,C,.013,.013,4,Ink(0xBFA473));
        }
    }
    const auto Star=Trunk+Lift(9.893);
    for(int J=0;J<10;J++){
        auto Ray=[&](int N){
            const double A=N*PI/5.,R=N%2?.286:.742;
            return Star+FVector(FMath::Sin(A)*R,0,FMath::Cos(A)*R);
        };
        for(double K:{-1.,1.})Garland.Face(Glass,Star+FVector(0,K*.216,0),Ray(J),Ray(J+1),{0,K,0},Ink(0xFF4229));
    }
    // Two angular ice swans sit on the planter rim, clear of the footway.
    for(double K:{-1.,1.}){
        const auto Q=Trunk+FVector(.893*K,1.072,.938);
        const auto Cold=Ink(0x9FDBE7);
        Holiday.Blob(Ice,Q,{.566,.313,.279},Cold,8,4,.066);
        Holiday.Rod(Ice,Q+FVector(.117*K,0,.153),Q+FVector(.326*K,.059,.605),.152,.081,6,Cold);
        Holiday.Rod(Ice,Q+FVector(.326*K,.059,.605),Q+FVector(.093*K,.132,.804),.081,.066,6,Cold);
        Holiday.Blob(Ice,Q+FVector(.062*K,.135,.77),{.156,.103,.119},Cold,8,4,.073);
        Holiday.Rod(Ice,Q+FVector(.04*K,.164,.762),Q+FVector(-.217*K,.215,.692),.101,.013,5,Cold);
    }
    Emit(Plaza)->SetCullDistance(49200.f);
    Festival=Emit(Holiday);Festival->SetCullDistance(46000.f);
    Baubles=CityLightMesh(Garland,46000.f);
    FestiveLight=TownInteriorLight(Trunk+Lift(4.2),142.f,972.f);
}
void BuildCity(){
    FBatch Lights[6];
    int Number=0;
    for(const auto& H:UrbanBlocks){
        if(H.Type==TEXT("parked"))CourtyardCar(H,Number);
        else PosadFacade(H,Number,Lights);
        ++Number;
    }
    for(const auto& Panes:Lights)if(!Panes.Sections[Glass].I.IsEmpty())WindowGlow.Add(CityLightMesh(Panes,53400.f));
    for(auto& Site:Crosswalks)BuildCrosswalk(Site);
    CivicSquare();CityUtilities();DistrictPlatforms();MarketLights();
    FBatch Service;
    Substation(Service,Foot(319,-90));
    Substation(Service,Foot(377,-90));
    // The west wash wall carries the gantry. The return wall has its own
    // glass, mullions and stripes but must not generate a second roof.
    const auto ReturnWall=Foot(-126,65);
    Service.Box(Glass,ReturnWall+Lift(1.916),{.24,10.,3.8},Ink(0x599297));
    for(int I=-2;I<=2;I++)Service.Box(Zinc,ReturnWall+FVector(0,2.45*I,1.926),{.33,.16,4.116},Ink(0xD8DEE0));
    for(double Z:{.94,1.42,3.8})Service.Box(Oxide,ReturnWall+Lift(Z),{.32,10.,.21},Ink(0x326277));
    Emit(Service)->SetCullDistance(22300.f);
}
void UpdateCity(const JPtr& State){
    const auto District=Obj(State,TEXT("town")),Avatar=Obj(State,TEXT("player"));
    const double X=Num(Avatar,TEXT("x")),Y=Num(Avatar,TEXT("z")),Time=Num(State,TEXT("elapsed"));
    auto Show=[](USceneComponent* Part,bool Visible){
        if(Part&&Part->IsVisible()!=Visible)Part->SetVisibility(Visible,true);
    };
    const bool Supply=!DistrictOutage(Time);
    Show(Monitor,Supply&&Flag(District,TEXT("pc")));Show(RadioDial,Flag(District,TEXT("radio")));
    for(auto* M:Icicles)Show(M,Winter);
    for(auto* M:VehicleSnow)Show(M,Winter);
    const bool Celebrating=Flag(Obj(State,TEXT("settings")),TEXT("newYear"));
    Show(Festival,Celebrating);Show(Baubles,Celebrating&&Supply);
    Show(FestiveLight,Celebrating&&Supply&&FMath::Square(X-270.)+FMath::Square(Y+77.)<40.*40.);
    const double ShopRange=FMath::Square(X-168.)+FMath::Square(Y+71.7);
    Show(KioskLight,Supply&&ShopRange<23.*23.);
    const double YardRange=FMath::Square(X+19.)+FMath::Square(Y-68.52);
    Show(YardCounterLight,Supply&&YardRange<23.*23.);
    if(YardSpit&&YardRange<39.*39.)YardSpit->SetRelativeRotation(FRotator(0,FMath::Fmod(Time*19.,360.),0));
    if(Roast&&ShopRange<39.*39.)Roast->SetRelativeRotation(FRotator(0,FMath::Fmod(Time*21.,360.),0));
    const auto& Phases=Array(District,TEXT("signals"));
    for(int I=0;I<Crosswalks.Num()&&I<Phases.Num();I++){
        const auto Q=Phases[I]->AsObject();
        const int Road=int(Num(Q,TEXT("color"))),Ped=Flag(Q,TEXT("walk"))?3:4;
        for(int J=0;J<5;J++)Show(Crosswalks[I].Bulbs[J],J==Road||J==Ped);
    }
    for(int I=0;I<2;I++){
        const int LampIndex=int(Num(District,I?TEXT("northLight"):TEXT("eastLight")));
        for(int J=0;J<3;J++)Show(JunctionLights[I][J],LampIndex==J);
    }
    const double Hour=Num(State,TEXT("hour"));
    for(int I=0;I<ClockHands.Num();I++)ClockHands[I]->SetRelativeRotation(FRotator(0,0,FMath::Fmod(Hour*(I%2?360.:30.),360.)));
    for(int I=0;I<6;I++)if(BoilerSteam[I]){
        const double T=FMath::Fmod(Time*.119+I/6.,1.);
        const auto Q=Foot(-49.,-132.,28.14)+FVector(6.6*T*T,1.14*FMath::Sin(4.6*T),16.7*T);
        BoilerSteam[I]->SetRelativeLocation(Unreal(Q)*100.);
        const double Size=(.85+1.88*T)*(1.-Ease(.78,1.,T));
        BoilerSteam[I]->SetRelativeScale3D(FVector(Size,Size,Size));
    }
}
void MarketLights(){
    // The local loop goes east and service 7 turns at this junction. The
    // renderer only reads the host's two protected vehicle phases.
    FBatch Poles;
    const auto Black=Ink(0x282E33),Grey=Ink(0x778387),White=Ink(0xECE2CE);
    for(int I=0;I<2;I++){
        FBatch Lamps[3];
        const FVector Longitudinal=I?FVector(0,1,0):FVector(1,0,0);
        const FVector Across=I?FVector(-1,0,0):FVector(0,1,0);
        auto At=[&](double A,double K,double Height){
            const double X=MarketJunction.X+Longitudinal.X*A+Across.X*K;
            const double Y=MarketJunction.Y+Longitudinal.Y*A+Across.Y*K;
            return Foot(X,Y,Height+RoadHeight(X,Y));
        };
        for(double K:{-1.,1.}){
            const auto A=At(-7.4*K,5.95*K,0.),Axis=Longitudinal*(-K);
            Poles.Rod(Concrete,A-Lift(.09),A+Lift(5.37),.117,.076,8,Grey);
            Poles.Rod(Zinc,A+Lift(4.31),A+Lift(5.42)-Across*(K*2.7),.051,.032,5,Black);
            Poles.Rod(Zinc,A+Lift(5.37),A+Lift(5.37)-Across*(K*3.86),.066,.051,7,Grey);
            for(double Offset:{0.,3.55}){
                const auto Q=A+Lift(Offset>0.?4.824:3.446)-Across*(K*Offset);
                Poles.Box(Oxide,Q,I?FVector(.431,.233,1.215):FVector(.233,.431,1.215),Black);
                constexpr uint32 On[]={0x43F69C,0xFFC52F,0xFE3521};
                for(int J=0;J<3;J++){
                    const auto P=Q+Lift((J-1)*.375);
                    Poles.Rod(Zinc,P+Axis*.113,P+Axis*.188,.166,.149,12,Black);
                    Poles.Rod(Glass,P+Axis*.188,P+Axis*.191,.119,.119,14,Ink(0x353934));
                    Poles.Box(Oxide,P+Axis*.212+Lift(.162),{.287,.297,.036},Black);
                    Lamps[J].Rod(Glass,P+Axis*.192,P+Axis*.204,.122,.119,14,Ink(On[J]));
                }
            }
            Poles.Quad(Paper,At(-8.57*K,0.,.019),At(-8.27*K,0.,.019),At(-8.27*K,4.14*K,.019),At(-8.57*K,4.14*K,.019),FVector::UpVector,White);
        }
        for(int J=0;J<3;J++)JunctionLights[I][J]=CityLightMesh(Lamps[J],27700.f);
    }
    Emit(Poles)->SetCullDistance(30700.f);
}

void CityUtilities(){
    // Put the lamp bulbs and power conductors into one batch per street.
    // The existing dusk and power-cut rules manage the actual lights.
    for(const auto& Line:PosadLines){
        FBatch Posts,Bulbs;
        for(int I=0;I<Line.Num();I++){
            const double X=Line[I].X,Y=Line[I].Y;
            const auto P=Foot(X,Y);
            const auto Pole=Ink(0x9E9B91),Steel=Ink(0x526162);
            Posts.Rod(Concrete,P-Lift(.181),P+Lift(7.441),.146,.092,7,Pole);
            Posts.Rod(Oxide,P,P+Lift(.924),.154,.152,7,Ink(0x485052));
            Posts.Rod(Zinc,P+FVector(0,-1.23,7.236),P+FVector(0,1.23,7.236),.074,.074,5,Steel);
            const double Facing=Y>0.?-1.:1.;
            const auto Shade=P+FVector(0,1.829*Facing,5.923);
            Posts.Rod(Zinc,P+Lift(5.18),Shade,.054,.047,6,Steel);
            Posts.Box(Zinc,Shade,{.321,.791,.189},Steel);
            Bulbs.Box(Glass,Shade-Lift(.108),{.254,.684,.074},Ink(0xFFC989));
            auto* Light=TownInteriorLight(Shade-Lift(.224),54.f,1270.f);
            StreetLamps.Add(Light);
            for(double Side:{-1.,0.,1.}){
                const auto Q=P+FVector(0,Side,7.274);
                Posts.Rod(Glass,Q,Q+Lift(.212),.091,.066,7,Ink(0xABB9B7));
                if(I==0)continue;
                const auto Prev=Foot(Line[I-1].X,Line[I-1].Y)+FVector(0,Side,7.486);
                auto Wire=[&](double T){return FMath::Lerp(Prev,Q+Lift(.212),T)-Lift(3.77*T*(1.-T));};
                for(int J=0;J<7;J++)
                    Posts.Rod(Zinc,Wire(J/7.),Wire((J+1)/7.),.016,.016,3,Ink(0x363739));
            }
        }
        if(!Line.IsEmpty()){
            Emit(Posts)->SetCullDistance(37000.f);
            CityLightMesh(Bulbs,31100.f);
        }
    }
    // Uneven shortcuts from the garage courtyards, station and old shops.
    FBatch Paths;
    auto Track=[&](FVector2D A,FVector2D D,double Width){
        const auto Step=(D-A).GetSafeNormal();
        const FVector2D V(-Step.Y,Step.X);
        auto Point=[&](int J,double K){
            const double T=J/13.;
            const auto Q=A+(D-A)*T+V*(K*Width*(1.+.139*FMath::Sin(3.53*J))+.281*FMath::Sin(T*6.28));
            return Foot(Q.X,Q.Y,.019);
        };
        for(int J=0;J<13;J++)for(double K:{-1.,1.})
            Paths.Quad(Trail,Point(J,0),Point(J,K),Point(J+1,K),Point(J+1,0),FVector::UpVector,Ink(J%3?0xA59677:0x9E876D));
    };
    Track({-153.,27.},{-128.,20.},.652);Track({-153.,-17.},{-133.,-14.},.618);
    Track({-155.,72.},{-134.,66.},.663);Track({-112.,61.},{-93.,74.},.482);
    for(double X:{333.,391.}){
        Track({X,-77.7},{X+9.,-91.},.632);
        Track({X+9.,-91.},{X+6.6,-107.},.554);
        Track({X,-83.},{X-8.,-92.5},.592);
        Track({X-8.,-92.5},{X-15.,-99.},.446);
    }
    Track({289.,-73.},{279.,-64.},.74);Track({255.,-75.},{265.,-64.},.762);
    Track({-388.,-426.},{-390.,-445.},.759);Track({-345.,-426.},{-344.,-445.},.759);
    auto* Worn=Emit(Paths);Worn->SetCullDistance(26500.f);Worn->SetCastShadow(false);
}

void DistrictPlatforms(){
    FBatch Rail,Terminal;
    const auto Cream=Ink(0xD6CEB6),Metal=Ink(0x53615F),Stripe=Ink(0xDEB650);
    const auto Platform=Foot(-367,-448);
    // A broad low platform with a visible safety stripe, timetable and
    // valance, parallel to the running train and clear of its envelope.
    Rail.Box(Concrete,Platform+Lift(.002),{58.,6.703,.158},Cream);
    Rail.Box(Paper,Platform+FVector(0,-2.671,.085),{57.961,.153,.009},Stripe);
    for(int I=0;I<56;I++)
        Rail.Box(Oxide,Platform+FVector(-27.5+I,-3.349,.081),{.975,.156,.036},Ink(I%2?0x6B6361:0xE2DAD1));
    for(double X:{-391.,-379.,-367.,-355.,-343.}){
        const auto P=Foot(X,-445.33);
        Rail.Rod(Zinc,P,P+Lift(3.816),.109,.079,7,Metal);
        Rail.Rod(Zinc,P+Lift(2.516),P+FVector(0,-2.459,3.664),.066,.056,6,Metal);
        Rail.Box(Zinc,P+FVector(0,-1.533,3.72),{11.951,4.534,.184},Metal);
        Rail.Box(Paper,P+FVector(0,-3.836,3.542),{11.918,.128,.241},Cream);
        Rail.Box(Glass,P+FVector(0,-1.789,3.597),{1.259,.234,.038},Ink(0xE8D9AA));
    }
    Rail.Box(Oxide,Platform+FVector(0,1.94,2.939),{5.597,.142,.791},Ink(0x1C466F));
    for(double K:{-1.,1.})StreetType(Rail,TEXT("ТРОИЦК"),Platform+FVector(0,1.94+K*.08,2.942),4.625,.538,K,0xEEE9DC);
    Rail.Box(Paper,Platform+FVector(-12.,2.573,1.57),{1.297,.213,1.122},Cream);
    for(int I=0;I<12;I++)Rail.Box(Oxide,Platform+FVector(-12.,2.459,1.139+I*.078),{1.114,.029,.031},Ink(I%2?0x3A545E:0x7B5142));
    Emit(Rail)->SetCullDistance(39400.f);
    for(double X:{329.5,349.5}){
        const auto Q=Foot(X,-28.9);
        Terminal.Box(Concrete,Q+FVector(0,1.019,.022),{12.18,4.03,.118},Cream);
        Terminal.Box(Zinc,Q+FVector(0,1.02,3.301),{12.262,3.924,.176},Metal);
        Terminal.Box(Oxide,Q+FVector(0,2.987,3.209),{12.279,.152,.381},Ink(0x2F6979));
        Terminal.Box(Oxide,Q+FVector(0,2.121,2.644),{3.563,.137,.784},Ink(0x215079));
        for(double K:{-1.,1.}){
            const auto A=Q+FVector(5.5*K,0,0);
            Terminal.Rod(Zinc,A,A+Lift(3.284),.098,.097,7,Metal);
            Terminal.Rod(Zinc,A+Lift(2.319),A+FVector(0,1.993,3.216),.062,.056,6,Metal);
            Terminal.Rod(Zinc,Q+FVector(1.113*K,2.114,3.23),Q+FVector(1.113*K,2.114,2.971),.027,.023,6,Metal);
            StreetType(Terminal,X<340.?TEXT("ПЕРОН  1"):TEXT("ПЕРОН  2"),Q+FVector(0,2.121+.08*K,2.653),2.921,.32,K,0xF5EFE1);
        }
    }
    const auto RoutePanel=Foot(329.5,-25.882,3.652);
    Terminal.Box(Oxide,RoutePanel,{5.411,.144,.664},Ink(0x2F6979));
    for(double K:{-1.,1.})StreetType(Terminal,TEXT("408   ЮЖНЫЙ"),RoutePanel+FVector(0,.085*K,0),5.039,.436,K,0xFFE9B7);
    Emit(Terminal)->SetCullDistance(31400.f);
}

void GuestFlat(FBatch& B,FVector P,bool West){
    const auto Cream=Ink(0xE2D9CA),Green=Ink(West?0x4D7B72:0x507889),WoodTone=Ink(0x866348);
    auto Part=[&](int M,double X,double Y,double Z,double W,double D,double H,FLinearColor Shade){
        B.Box(M,P+FVector(X,Y,Z),{W,D,H},Shade);
    };
    Part(Board,-4.36,2.61,.024,5.682,4.517,.069,Ink(0xAD906B));
    Part(Concrete,0,2.632,.028,2.931,4.79,.069,Ink(0x8B8E82));
    // The party wall stops either side of the door to the flat.
    Part(Concrete,-1.52,.89,1.403,.16,1.08,2.806,Cream);
    Part(Concrete,-1.52,4.06,1.403,.16,1.88,2.806,Cream);
    Part(Concrete,-1.52,2.27,2.548,.161,1.711,.512,Green);
    for(double Y:{1.412,3.141})Part(Board,-1.52,Y,1.181,.17,.091,2.364,WoodTone);
    Part(Oxide,1.502,2.505,.728,.043,4.484,1.461,Green);
    Part(Concrete,0,1.12,.031,2.84,.98,.061,Ink(0x787970));
    for(int I=0;I<5;I++)for(int J=0;J<3;J++){
        const double Y=1.928+.467*I,Z=1.192+.269*J;
        Part(Zinc,1.404,Y,Z,.197,.445,.255,Ink(West?0x709397:0x8A887B));
        Part(Rust,1.296,Y,Z+.052,.035,.317,.029,Ink(0x232B32));
        Part(Paper,1.291,Y,Z-.045,.044,.114,.075,Cream);
    }
    Part(Board,-5.22,1.01,.327,2.23,1.17,.51,WoodTone);
    Part(Canvas,-5.22,1.01,.628,2.229,1.154,.192,Green);
    Part(Canvas,-6.018,1.044,.781,.511,.917,.166,Cream);
    Part(Board,-6.57,3.09,.851,1.09,1.09,.063,WoodTone);
    for(double X:{-6.989,-6.161})for(double Y:{2.669,3.503})Part(Board,X,Y,.455,.079,.086,.79,WoodTone);
    for(double Y:{2.944,3.263}){
        const auto Cup=P+FVector(-6.31,Y,.884);
        B.Rod(Glass,Cup,Cup+Lift(.144),.049,.067,10,Cream);
        B.Rod(Glass,Cup+Lift(.144),Cup+Lift(.146),.061,.061,10,Ink(West?0x922D34:0x477938));
        B.Rod(Glass,Cup+FVector(-.419,0,0),Cup+FVector(-.419,0,.282),.078,.073,10,Ink(West?0x8A3142:0x24583D));
        B.Rod(Paper,Cup+FVector(-.419,0,.06),Cup+FVector(-.419,0,.172),.08,.08,10,Cream);
    }
    Part(Canvas,-3.11,4.22,.369,2.23,1.038,.551,Green);
    Part(Canvas,-3.11,4.603,.788,2.23,.243,.561,Green);
    for(int I=0;I<3;I++)Part(Canvas,-3.81+.7*I,4.065,.651,.68,.671,.107,Ink(West?0x728E84:0x6B859A));
    Part(Canvas,-3.809,2.53,.075,2.682,1.877,.026,Ink(West?0x923F31:0x8C6946));
    for(double K:{-1.,1.})Part(Canvas,-3.809,2.53+K*.774,.09,2.567,.051,.011,Cream);
    Part(Board,-4.071,.412,1.907,1.607,.096,.988,WoodTone);
    Part(Paper,-4.071,.469,1.907,1.488,.025,.883,Ink(0x668496));
    Part(Canvas,-4.071,.49,1.698,1.488,.022,.441,Ink(0x455944));
    Part(Glass,-4.131,2.688,2.716,.447,.444,.12,Cream);
    Part(Glass,0,2.581,2.72,.29,.208,.114,Cream);
    StreetLamps.Add(TownInteriorLight(P+FVector(-4.131,2.688,2.476),31.f,524.f));
}
