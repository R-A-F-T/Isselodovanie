#include "AlderHabitat.inl"
#include "AlderCity.inl"
#include "AlderPosad.inl"
#include "AlderQuarter.inl"
// Service 7, Мостовая 7 and the old market square. Building shells have
// genuine openings. Loose interior pieces share a short cull distance.
UProceduralMeshComponent *FlatScreen[2]={},*FlatDoor=nullptr,*TownBus=nullptr,*TownBusDoor=nullptr;
UProceduralMeshComponent *TownExpress=nullptr,*ExpressDoor=nullptr;
UProceduralMeshComponent *TownTractor=nullptr,*TownCattle[2]={},*TownBreakdown=nullptr;
UPointLightComponent *FlatLight=nullptr,*ShopLight=nullptr,*HallLight=nullptr,*KitchenLight=nullptr;
UProceduralMeshComponent *TownAxles[3][2]={},*TownHooves[2][4]={};
void ResetTown(){
    NewPosad=FNewPosad{};
    ClearCity();QuarterProps=FQuarterProps{};
    PorchDoor=nullptr;PorchBulb=nullptr;
    for(int I=0;I<2;I++){HouseMeshes[I]=nullptr;LookedUpHouse[I]=false;}
    FlatScreen[0]=FlatScreen[1]=FlatDoor=TownBus=TownBusDoor=nullptr;
    TownExpress=ExpressDoor=nullptr;
    TownTractor=TownCattle[0]=TownCattle[1]=TownBreakdown=nullptr;
    FlatLight=ShopLight=HallLight=KitchenLight=nullptr;
    for(auto& Vehicle:TownAxles)for(auto& Axle:Vehicle)Axle=nullptr;
    for(auto& AnimalLegs:TownHooves)for(auto& Leg:AnimalLegs)Leg=nullptr;
}
FVector2D StreetFacing(const FBuilding& House)const{
    const bool Garage=House.Type==TEXT("garages");
    // The starter row and the co-op face the enclosed yard. Ignore the
    // highway beyond the back fence and driveways at the end of a block.
    if(Garage&&House.Y==50.)return {0.,1.};
    if(Garage&&(House.Y==95.||House.Y==298.))return {0.,-1.};
    const FVector2D P(House.X,House.Y);
    FVector2D Face(0.,1.);
    double Best=42.*42.;
    for(int I:NearbyRoads(P.X,P.Y)){
        const auto& R=Roads[I];
        const auto V=R.B-R.A;
        const double U=FMath::Clamp(FVector2D::DotProduct(P-R.A,V)/FMath::Max(.01,V.SizeSquared()),0.,1.);
        const auto Delta=R.A+V*U-P;
        const bool Across=FMath::Abs(Delta.X)>FMath::Abs(Delta.Y);
        const double Score=Delta.SizeSquared()+(R.Ring?324.:0.);
        if(Score>=Best||(Garage&&Across))continue;
        Face=Across?FVector2D(Delta.X>0.?1.:-1.,0.):FVector2D(0.,Delta.Y>0.?1.:-1.);
        Best=Score;
    }
    return Face;
}
bool TownPaving(double X,double Y,double M)const{
    auto Blocked=[&](double A,double B,double W,double D){
        return FMath::Abs(X-A)<W*.5+M&&FMath::Abs(Y-B)<D*.5+M;
    };
    return Blocked(-102,66,23,17)||Blocked(27,345,14,18)||Blocked(1632,845,24,14)||
        Blocked(-421,1017,15,11)||Blocked(-404,1046,62,48)||Blocked(386,71,9,19)||
        Blocked(368,-39,278,206)||Blocked(-103,-60,125,200)||Blocked(-367,-425,108,58)||
        Blocked(190,40,90,25)||Blocked(168,-94,65,78)||Blocked(162,-52,65,11)||Blocked(23,61,64,5)||
        Blocked(-19,73,34,4)||Blocked(-14,62,31,5)||Blocked(79,43,82,9)||
        Blocked(-1589,269,8,216)||Blocked(-500,219,10,26)||Blocked(8,438,5,46)||
        Blocked(-360,990,36,26)||Blocked(-416,1010,98,12)||Blocked(216,-29,36,22);
}
UPointLightComponent* TownInteriorLight(FVector P,float Power=48.f,float Radius=650.f){
    auto* Light=Make<UPointLightComponent>();
    Light->SetRelativeLocation(Unreal(P)*100.);
    Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(Power);Light->SetAttenuationRadius(Radius);
    Light->SetCastShadows(false);Light->SetLightColor(Ink(0xFFE0A2),false);
    Light->SetVisibility(false);return Light;
}
void Apartment(FBatch& B,FBatch& Windows,FVector P){
    // Unlike the neighbouring blocks, the third floor and the stairwell
    // are not solid volumes. North is the stair landing, south is the yard.
    const uint32 Warm=0xBCB4A1,Paint=0x417F71,Trim=0xEAE5CE;
    auto Box=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        B.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    for(double S:{-1.,1.}){
        Box(Concrete,S*8.5,0,7.3,7,9,15.4,Warm);
        Box(Concrete,S*3.5,0,1.4,3,9,3.2,Warm);
        Box(Concrete,S*11.91,0,7.5,.28,9.21,15.,0x9E7764);
        for(double Level:{.42,3.32,6.18,9.13,12.08,14.95})
            if(S>0&&Level<1.){
                for(double K:{-1.,1.})Box(Concrete,K*6.49,4.52,Level,11.15,.064,.08,0x897F72);
            }else Box(Concrete,0,4.52*S,Level,24.15,.064,.08,0x897F72);
    }
    Box(Concrete,0,-2.16,1.37,4,4.68,3.44,Warm);
    Box(Concrete,0,0,4.53,10.,9.,3.12,Warm);
    Box(Concrete,0,0,11.96,10.,9.,6.08,Warm);
    Box(Concrete,0,-4.41,7.5,10,.18,2.88,0xDDCEAB);
    Box(Zinc,0,0,15.13,24.6,9.6,.24,0x676E6C);
    for(double X:{-9.,-3.,3.,9.}){
        Box(Concrete,X,-1.,15.66,1.53,1.11,1.15,0x887D71);
        Box(Zinc,X,-1.,16.22,1.72,1.31,.1,0x646A65);
    }
    for(double S:{-1.,1.})for(int I=0;I<8;I++){
        const double X=(I-3.5)*3.,Y=S*4.58;
        if(FMath::Abs(X)>5.)Box(Concrete,X-1.42,Y,7.45,.042,.08,15.,0x837C71);
        for(int J=0;J<5;J++){
            if((J==2&&FMath::Abs(X)<5.)||(J==0&&FMath::Abs(X)<2.))continue;
            const double Z=J*2.93+1.79;
            Box(Concrete,X,Y,Z,1.86,.13,1.67,Trim);
            Box(Glass,X,Y+S*.09,Z,1.73,.062,1.53,0x344D56);
            if((I+J*3+(S<0?2:0))%5<2){
                const auto C=P+FVector(X,Y+S*.126,Z);
                const FVector U(.84,0,0),V=Lift(.75);
                Windows.Quad(Glass,C-U-V,C+U-V,C+U+V,C-U+V,{0,S,0},Ink(0xFFD8A3));
            }
            Box(Zinc,X+.2,Y+S*.145,Z,.065,.044,1.56,Trim);
            Box(Zinc,X,Y+S*.145,Z+.39,1.74,.044,.061,Trim);
            if(!J||(I!=1&&I!=6))continue;
            Box(Concrete,X,Y+S*.42,Z-.98,2.45,1.08,.14,0x969282);
            Box(Oxide,X,Y+S*.94,Z-.43,2.43,.09,.94,(J+I)%3?0x5D8881:0x954E37);
            for(double K:{-1.2,1.2})Box(Oxide,X+K,Y+S*.48,Z-.45,.079,.92,.94,0x687D79);
            Box(Zinc,X,Y+S*.94,Z+.11,2.55,.09,.081,0x40403A);
        }
    }
    // Vestibule, canopy, key fob reader, numbered letter boxes and stairs.
    for(double K:{-1.,1.})Box(Concrete,1.406*K,4.43,1.49,1.188,.16,3.,0xD6CEB6);
    Box(Concrete,0,4.43,2.74,1.624,.16,.50,0xD6CEB6);
    Box(Concrete,0,5.04,2.75,4.12,1.53,.21,0x827F77);
    Box(Concrete,0,5.03,.026,2.956,1.209,.151,0x948E7F);
    SteelFrame(B,P+FVector(0,4.48,.117),1.,1.52,2.363);
    FBatch Steel;
    SteelLeaf(Steel,FVector::ZeroVector,0.,1.50,2.287,Paint);
    PorchDoor=Emit(Steel,nullptr,P+FVector(-.75,4.523,.169));
    PorchDoor->SetCullDistance(37800.f);
    for(double K:{-1.,1.}){
        const auto Brace=P+FVector(K*1.822,4.581,2.17);
        B.Rod(Oxide,Brace,Brace+FVector(0,1.101,.463),.049,.049,4,Ink(0x445456));
    }
    Box(Zinc,0,5.03,2.607,.719,.229,.087,0x4F5554);
    Box(Paper,0,5.03,2.544,.667,.185,.049,0xFFE2A4);
    PorchBulb=TownInteriorLight(P+FVector(0,5.041,2.377),18.f,415.f);
    Notices(B,P+FVector(-1.567,4.575,1.373),1.);
    Box(Oxide,-1.02,4.58,1.44,.27,.11,.44,0x313D42);
    for(int I=-1;I<=1;I++)for(int J=0;J<4;J++)
        Box(Zinc,-1.02+I*.061,4.641,1.34+.055*J,.046,.017,.041,Trim);
    Box(Glass,-1.02,4.647,1.586,.164,.017,.052,0x5FBC80);
    Box(Oxide,1.59,4.62,2.23,1.44,.11,.56,0x285783);
    StreetType(B,TEXT("МОСТОВАЯ  7"),P+FVector(1.59,4.69,2.23),1.31,.154,1.,Trim);
    Box(Concrete,0,2.25,.045,4.,4.5,.15,0x878478);
    for(double S:{-1.,1.})Box(Oxide,1.97*S,2.25,.82,.08,4.5,1.56,Paint);
    for(int I=0;I<4;I++)for(int J=0;J<3;J++){
        const double Y=1.96+.49*I,Z=1.08+.31*J;
        Box(Zinc,-1.84,Y,Z,.23,.47,.29,0x73999B);
        Box(Zinc,-1.713,Y,Z+.06,.032,.34,.036,0x22302F);
        Box(Paper,-1.71,Y,Z-.055,.03,.13,.09,Trim);
    }
    Inscription(TEXT("12"),P+FVector(-1.687,3.43,1.644),FRotator(0,90,0),7);
    for(int I=0;I<8;I++)Box(Concrete,.33,1.32-I*.255,.14+I*.161,2.3,.28,.24,0x89857C);
    B.Rod(Zinc,P+FVector(1.47,1.5,1.),P+FVector(1.47,-.5,2.25),.054,.054,7,Ink(0x50443C));
    // Open balcony. There is no pane or hidden collision across the doorway.
    constexpr double F=6.15;
    Box(Board,0,0,F-.075,10,9,.15,0xAC865C);
    Box(Board,-1.3,1.95,F+1.4,.15,5,2.8,0xD3CAB0);
    Box(Concrete,-1.56,4.4,F+1.4,6.88,.2,2.8,0xD8CFB2);
    Box(Concrete,4.155,4.4,F+1.4,1.69,.2,2.8,0xD8CFB2);
    Box(Concrete,2.6,4.4,F+2.56,1.44,.2,.48,0xD8CFB2);
    Box(Concrete,2.6,5.32,F-.093,3.54,1.93,.19,0x999D97);
    for(int I=0;I<18;I++)Box(Zinc,.89+I*.2,6.2,F+.54,.032,.043,1.08,Paint);
    Box(Zinc,2.6,6.2,F+1.10,3.58,.075,.078,0x413E39);
    for(double X:{.88,4.32}){
        Box(Oxide,X,5.3,F+.48,.074,1.82,.94,Paint);
        Box(Zinc,X,5.3,F+1.08,.081,1.82,.074,0x413E39);
    }
    Box(Wood,0,-4.28,F+1.04,1.05,.11,2.12,0x785337);
    Box(Zinc,-.39,-4.19,F+1.0,.17,.08,.04,0xD2BE8D);
    // The furniture and kitchen are culled separately from the facade.
    FBatch Room;
    auto Cabinet=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Room.Box(Mat,P+FVector(X,Y,F+Z),{W,D,H},Ink(Tint));
    };
    Cabinet(Board,-3.62,-3.22,.37,2.36,1.81,.68,0x6B4E39);
    Cabinet(Canvas,-3.62,-3.22,.74,2.38,1.80,.24,0x658692);
    Cabinet(Canvas,-4.36,-3.22,.91,.64,1.17,.16,Trim);
    Cabinet(Canvas,1.41,1.51,.018,2.32,2.73,.036,0xA04431);
    for(double K:{-1.,1.})Cabinet(Canvas,1.41+K,1.51,.041,.046,2.63,.011,0xDBA961);
    Cabinet(Canvas,-.63,1.46,.27,.94,2.53,.46,0x725947);
    Cabinet(Canvas,-.98,1.46,.65,.25,2.54,.81,0x907554);
    for(int I=0;I<3;I++)Cabinet(Canvas,-.53,.68+I*.78,.53,.73,.75,.22,0xAD8356);
    Cabinet(Board,4.48,1.4,.33,.72,1.69,.56,0x71503A);
    Cabinet(Canvas,4.45,1.4,1.04,.55,1.28,.85,0x303133);
    Cabinet(Glass,4.16,1.4,1.04,.04,1.12,.68,0x192423);
    // Scuffed desk and a working CRT. Coordinates match the two separate
    // use zones so toggling the radio never powers the computer.
    Cabinet(Board,2.7,-3.912,.768,3.719,.761,.076,0x76513A);
    for(double X:{.908,2.503,4.479})Cabinet(Board,X,-3.928,.376,.071,.73,.752,0x6B4E39);
    Cabinet(Oxide,3.46,-3.984,.856,.369,.283,.106,0xB9BDB0);
    Cabinet(Oxide,3.46,-4.,1.126,.598,.506,.502,0xCCC8B7);
    Cabinet(Zinc,3.46,-3.746,1.136,.536,.059,.399,0x85857C);
    Cabinet(Glass,3.46,-3.713,1.136,.491,.024,.366,0x21343B);
    Cabinet(Oxide,4.167,-3.989,1.111,.271,.511,.612,0xC5C6B9);
    for(int I=0;I<3;I++)Cabinet(Rust,4.167,-3.724,1.354-I*.065,.224,.017,.024,0x4B504D);
    for(int I=0;I<8;I++)Cabinet(Zinc,4.167,-3.724,.877+I*.026,.209,.017,.014,0x868B81);
    Cabinet(Zinc,3.457,-3.572,.827,.579,.157,.046,0xC7BFA6);
    for(int I=0;I<14;I++)for(int J=0;J<4;J++)
        Cabinet(Paper,3.201+.039*I,-3.62+.034*J,.857,.032,.029,.012,I==0||I==13?0x787570:Trim);
    Room.Blob(Zinc,P+FVector(3.877,-3.59,F+.835),{.049,.081,.041},Ink(Trim),9,5,.013);
    FBatch Desktop;
    Desktop.Box(Glass,P+FVector(3.46,-3.694,F+1.136),{.479,.012,.357},Ink(0x235679));
    Desktop.Box(Glass,P+FVector(3.489,-3.682,F+1.152),{.299,.009,.205},Ink(0x163850));
    Desktop.Box(Glass,P+FVector(3.489,-3.675,F+1.239),{.291,.008,.021},Ink(0x73949F));
    for(int J=0;J<5;J++){
        Desktop.Box(Glass,P+FVector(3.375,-3.674,F+1.208-.024*J),{.04,.008,.008},Ink(0x76CE96));
        Desktop.Box(Glass,P+FVector(3.457,-3.674,F+1.208-.024*J),{.1-.018*(J%3),.008,.008},Ink(0xEBECBE));
    }
    Desktop.Box(Glass,P+FVector(3.46,-3.684,F+.981),{.479,.012,.029},Ink(0xABC3BD));
    Desktop.Box(Glass,P+FVector(4.229,-3.716,F+1.092),{.026,.018,.02},Ink(0x6DE774));
    Monitor=CityLightMesh(Desktop,5100.f);
    Cabinet(Oxide,1.409,-4.,1.024,.916,.317,.428,0x383B3C);
    for(double X:{1.118,1.695}){
        const auto Speaker=P+FVector(X,-3.839,F+.993);
        Room.Rod(Oxide,Speaker,Speaker+FVector(0,.026,0),.137,.132,14,Ink(0x898A7D));
        Room.Rod(Canvas,Speaker+FVector(0,.027,0),Speaker+FVector(0,.042,0),.108,.099,13,Ink(0x181B20));
        Room.Rod(Zinc,Speaker+FVector(0,.04,0),Speaker+FVector(0,.057,0),.041,.033,10,Ink(0x717875));
    }
    Cabinet(Glass,1.408,-3.836,.973,.278,.043,.168,0x151E20);
    for(double X:{1.342,1.474})Room.Rod(Zinc,P+FVector(X,-3.807,F+.975),P+FVector(X,-3.791,F+.975),.04,.04,9,Ink(Trim));
    Cabinet(Glass,1.408,-3.835,1.167,.652,.044,.061,0x322B23);
    Room.Rod(Zinc,P+FVector(1.799,-4.009,F+1.235),P+FVector(2.31,-4.103,F+1.698),.007,.004,6,Ink(Trim));
    for(int J=0;J<6;J++)Cabinet(Zinc,1.29+.048*J,-3.859,1.248,.041,.067,.03,0xC5C5C0);
    FBatch Dial;
    Dial.Box(Glass,P+FVector(1.408,-3.81,F+1.167),{.611,.012,.045},Ink(0xDFA348));
    for(int J=0;J<24;J++)Dial.Box(Glass,P+FVector(1.126+.024*J,-3.795,F+1.172),{.005,.009,J%3?.014:.029},Ink(Trim));
    RadioDial=CityLightMesh(Dial,4400.f);
    // Carpet hung on the partition over the sofa, with individually cut
    // diamonds, contrasting borders and a row of short cotton tassels.
    Cabinet(Canvas,-1.207,1.713,1.77,.034,3.309,1.402,0x833732);
    for(double K:{-1.,1.}){
        Cabinet(Canvas,-1.176,1.713,1.77+.582*K,.018,3.181,.05,0xD5AD72);
        Cabinet(Canvas,-1.176,1.713+1.537*K,1.77,.018,.05,1.361,0xD5AD72);
    }
    for(int I=-2;I<=2;I++)for(int J=0;J<3;J++){
        const auto Q=P+FVector(-1.154+J*.007,1.713+I*.584,F+1.77);
        const auto A=FVector(0,.272-J*.077,0),V=Lift(.516-J*.133);
        Room.Quad(Canvas,Q-A,Q+V,Q+A,Q-V,{1,0,0},Ink(J==0?0xBD8A4F:J==1?0x2F484D:0xEFCA91));
    }
    for(int I=0;I<32;I++)Cabinet(Canvas,-1.188,.143+.1*I,1.039,.018,.023,.091,Trim);
    Cabinet(Paper,.777,-4.267,1.347,.151,.046,.16,Trim);
    Cabinet(Oxide,.777,-4.236,1.348,.092,.029,.107,0xB8B8A7);
    Notices(Room,P+FVector(-1.665,4.63,1.876),1.);
    for(int J=0;J<2;J++){
        FBatch Picture;
        auto Pixel=[&](double X,double Y,double Z,double W,double H,uint32 Tint){
            Picture.Box(Canvas,P+FVector(X,Y,F+Z),{.009,W,H},Ink(Tint));
        };
        if(J){
            constexpr uint32 Bars[]={0xFBF6D6,0xEFC831,0x56CBD0,0x55AA66,0xB561B3,0xBC3526,0x3344B6};
            for(int K=0;K<7;K++)Pixel(4.127,.95+K*.15,1.04,.152,.625,Bars[K]);
        }else{
            Pixel(4.127,1.4,1.04,1.05,.626,0x32669D);
            Pixel(4.11,1.4,.806,1.05,.119,0xBD5036);
            for(int K=0;K<3;K++)Pixel(4.094,1.2,1.06+K*.084,.45-.1*K,.029,Trim);
            Picture.Blob(Paper,P+FVector(4.107,1.68,F+1.13),{.019,.113,.113},Ink(0xF9BA33),14,7,.01);
        }
        FlatScreen[J]=Emit(Picture);FlatScreen[J]->SetCastShadow(false);
        FlatScreen[J]->SetVisibility(false);
    }
    Cabinet(Concrete,-4.54,2.43,.47,.78,2.67,.9,0x648F7E);
    Cabinet(Board,-4.54,2.43,.947,.83,2.73,.068,Trim);
    for(int J=0;J<3;J++){
        Cabinet(Board,-4.60,1.55+J*.89,1.99,.64,.85,.7,0xAAC0A2);
        Cabinet(Zinc,-4.254,1.85+J*.89,1.91,.039,.037,.24,0x5A5E56);
    }
    for(double X:{-4.69,-4.36})for(double Y:{2.31,2.68})
        Room.Rod(Zinc,P+FVector(X,Y,F+.98),P+FVector(X,Y,F+1.),.13,.13,10,Ink(0x484740));
    Room.Rod(Oxide,P+FVector(-4.42,2.38,F+1.),P+FVector(-4.42,2.38,F+1.19),.14,.16,12,Ink(0xAE4238));
    Cabinet(Zinc,-4.69,.22,.93,.41,.87,1.84,0xDFE0D3);
    for(double S:{-.41,.41})Cabinet(Zinc,-4.37,.22+S,.94,.71,.059,1.83,Trim);
    for(int I=0;I<5;I++){
        Cabinet(Glass,-4.36,.22,.12+I*.375,.61,.8,.034,0xC7DEDA);
        if(I==4)continue;
        if(I==0||I==3){
            const auto Tub=P+FVector(-4.295,.24,F+.152+I*.375);
            Room.Box(Oxide,Tub+Lift(.079),{.477,.67,.15},Ink(I?0x71899B:0xA26645));
            Room.Box(Oxide,Tub+Lift(.16),{.495,.695,.031},Ink(0xE0D9C6));
            Room.Box(Paper,Tub+FVector(.244,0,.082),{.018,.454,.091},Ink(Trim));
            StreetType(Room,I?TEXT("ПЕЛЬМЕНИ"):TEXT("КОТЛЕТЫ"),Tub+FVector(.259,0,.082),.427,.057,-1.,0x473431,Paper,true);
            continue;
        }
        for(double Y:{.02,.37}){
            const auto Q=P+FVector(-4.21,Y,F+.14+I*.375);
            Room.Rod(Glass,Q,Q+Lift(.24),.076,.071,9,Ink(Y<.2?0x699DAB:0x912E47));
            Room.Rod(Paper,Q+Lift(.063),Q+Lift(.146),.078,.078,9,Ink(Trim));
        }
    }
    FBatch Door;
    Door.Box(Oxide,{0,.445,.94},{.094,.89,1.85},Ink(0xD4DDD5));
    Door.Box(Zinc,{.071,.79,1.15},{.05,.048,.42},Ink(0x8B8E8B));
    Door.Box(Zinc,{.05,.446,1.46},{.02,.882,.029},Ink(0x838981));
    FlatDoor=Emit(Door,nullptr,P+FVector(-3.98,-.225,F));
    auto Lampshade=[&](FVector Q,double R){
        Room.Rod(Zinc,P+Q,P+Q-Lift(.056),R,R,14,Ink(0x655A4D));
        Room.Blob(Glass,P+Q-Lift(.076),{R*.91,R*.91,.081},Ink(0xFFEBBC),12,5,.02);
    };
    Lampshade({.06,.17,F+2.773},.26);
    Lampshade({-3.05,1.58,F+2.773},.179);
    Lampshade({-.35,2.44,2.955},.146);
    FlatLight=TownInteriorLight(P+FVector(.06,.17,F+2.51));
    KitchenLight=TownInteriorLight(P+FVector(-3.05,1.58,F+2.47),19.f,335.f);
    HallLight=TownInteriorLight(P+FVector(-.35,2.44,2.64),21.f,315.f);
    auto* Interior=Emit(Room);Interior->SetCullDistance(6700.f);
}

void MarketHall(){
    FBatch B,Stock;
    const auto P=Foot(156,-77);
    auto Box=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        B.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    constexpr uint32 White=0xE5E2D2,Green=0x377963;
    Box(Concrete,0,0,-.07,12.1,10.1,.24,0xC2B49A);
    for(int I=-5;I<=5;I++)Box(Concrete,I,0,.052,.022,10.,.02,0x796E5B);
    for(int I=-4;I<=4;I++)Box(Concrete,0,I,.052,12.,.022,.02,0x796E5B);
    Box(Zinc,0,0,3.54,12.69,10.57,.19,0x97A7A0);
    for(double S:{-1.,1.}){
        Box(Concrete,S*6,0,1.75,.2,10.,3.55,0xD6B591);
        Box(Oxide,0,S*5,3.25,12.2,.36,.83,Green);
        Box(Zinc,0,S*5,2.73,3.5,1.29,.15,White);
        for(double K:{-1.,1.}){
            const double X=K*3.55;
            Box(Concrete,X,S*5.,.42,4.9,.2,.9,0xC9AB92);
            Box(Zinc,X,S*5.,1.71,.077,.22,2.35,White);
            for(double E:{-1.,1.})Box(Zinc,X+2.42*E,S*5.,1.45,.09,.22,2.94,White);
            Box(Zinc,X,S*5.,2.34,4.9,.2,.072,White);
            Box(Concrete,X,S*5.,.25,4.9,.26,.56,Green);
            Box(Paper,X,S*1.72,3.31,1.7,.32,.11,0xFDFFE6);
        }
        Inscription(TEXT("ПРОДУКТЫ   •   24"),P+FVector(0,5.2*S,3.26),FRotator(0,S>0?180:0,0),45);
    }
    for(int I=-1;I<=1;I++){
        const double X=I*5.43,W=I?.84:1.12;
        Box(Oxide,X,0,.81,.083,4.18,1.61,Green);
        for(double Y:{-2.05,2.05})Box(Zinc,X,Y,.91,W,.09,1.73,White);
        for(int J=0;J<5;J++){
            const double Z=.125+J*.385;
            Box(Zinc,X,0,Z,W,4.21,.059,White);
            for(double S:{-1.,1.}){
                if(S*I>0)continue;
                Box(Oxide,X+S*(W*.5-.019),0,Z,.051,4.2,.07,0x3E8466);
                if(J==4)continue;
                for(int K=-7;K<=7;K++){
                    const double Y=.26*K;
                    const auto Q=P+FVector(X+S*(W*.5-.14),Y,Z+.032);
                    constexpr uint32 Colours[]={0x4695A1,0xBC4834,0xC78E41,0x63855C,0xF5E0B6};
                    const auto Tint=Ink(Colours[((K+7)/3+J)%5]);
                    if(I<0){
                        Stock.Rod(Glass,Q,Q+Lift(.214),.083,.076,7,Tint);
                        Stock.Rod(Glass,Q+Lift(.214),Q+Lift(.275),.076,.042,7,Tint);
                        Stock.Rod(Paper,Q+Lift(.05),Q+Lift(.153),.084,.082,7,Ink(White));
                        Stock.Rod(Oxide,Q+Lift(.275),Q+Lift(.30),.042,.042,7,Tint);
                    }else{
                        Stock.Box(Paper,Q+Lift(.14),{.22,.216,.28},Tint);
                        Stock.Box(Paper,Q+FVector(.112*S,0,.171),{.009,.193,.058},Ink(White));
                        Stock.Box(Paper,Q+FVector(.112*S,0,.09),{.01,.12,.021},Ink(0x653F37));
                    }
                }
            }
        }
        Box(Oxide,X,0,2.47,2.05,.074,.41,Green);
        for(double K:{-.85,.85})Box(Zinc,X+K,0,2.96,.035,.038,.72,White);
        for(double S:{-1.,1.})Inscription(I<0?TEXT("НАПИТКИ"):I?TEXT("КУЛИНАРИЯ"):TEXT("ХОЗТОВАРЫ"),
            P+FVector(X,S*.05,2.47),FRotator(0,S>0?180:0,0),19);
    }
    MarketFridge(Stock,P);
    Emit(B)->SetCullDistance(46000.f);
    auto* Goods=Emit(Stock);Goods->SetCastShadow(false);Goods->SetCullDistance(9400.f);
    ShopLight=TownInteriorLight(P+Lift(3.21));
}
void BuildTown(){
    BuildCity();BuildPosad();NightStand();NightStand(true);HeatHatches();WorkshopBays();RoadsideDiner();
    SouthernInn();BreakersYard();CityLookout();
    MarketHall();
    // The market forecourt connects the crossing, bakery and arcade. Keep
    // furniture out of the doorway and off the shoppers' return routes.
    FRandomStream Local(Seed^0x416A594E);
    FBatch CourtyardMesh;
    constexpr double Trees[][2]={{146,-66},{148,-69},{163,-68},{181,-68},
        {165,-98},{182,-98},{185,-104},{147,-101},{144.8,-73},{188,-65}};
    for(const auto& Tree:Trees){
        const auto Root=Foot(Tree[0],Tree[1],-.072);
        PaperBirch(CourtyardMesh,Root,Local.FRandRange(5.3f,9.1f),Local,true);
        TreeTrunk(FVector(Tree[0],Tree[1],.154));
        CourtyardMesh.Rod(Concrete,Root,Root+Lift(.19),.716,.69,12,Ink(0xA79C83));
        CourtyardMesh.Rod(Soil,Root+Lift(.19),Root+Lift(.205),.62,.62,12,Ink(0x6B513C));
        for(int I=0;I<8;I++){
            const double Phi=I*PI/4.;
            const FVector BasePoint=Root+FVector(.44*FMath::Cos(Phi),.44*FMath::Sin(Phi),.18);
            GroundPlant(CourtyardMesh,BasePoint,Local,false);
            CourtyardMesh.Blob(Canvas,BasePoint+Lift(.191),{.085,.082,.054},Ink(I%2?0xA73D3E:0xE2B546),6,4,.13);
        }
    }
    auto* GardenMesh=Emit(CourtyardMesh);GardenMesh->SetCullDistance(27700.f);BirchGroves.Add(GardenMesh);
    // Sidewalk seams, chipped corners, curb stones, access ramps and crossings
    // are laid on the same height field as the street, even on the outer grid.
    FBatch PavingMesh;
    auto Sidewalk=[&](double X,double Y,double Length,bool Vertical,double Edge){
        auto At=[&](double A,double H,double Up){
            return Foot(X+(Vertical?H:A),Y+(Vertical?A:H),Up);
        };
        const int N=FMath::CeilToInt(Length/1.82);
        for(int I=0;I<N;I++){
            const double A=Length*I/N+.012,D=Length*(I+1)/N-.012;
            const double Sag=I%7==3?.027:.0;
            bool Ramp=false;
            for(const auto& Crossing:Crosswalks){
                if(Crossing.Horizontal==Vertical)continue;
                const double Along=Vertical?Crossing.Y-Y:Crossing.X-X;
                const double Away=Vertical?Crossing.X-X:Crossing.Y-Y;
                if(FMath::Abs(Away)<7.8&&Along>A-1.6&&Along<D+1.6){Ramp=true;break;}
            }
            const double H=Ramp?.039:.071-Sag,Chip=I%6==2?.18:.02;
            const auto Shade=Ink(I%3?0xA6A193:0x9E9B8B);
            PavingMesh.Quad(Concrete,At(A,-.98,H),At(D,-.98,H),At(D,.98-Chip,H),At(A,.98,H),FVector::UpVector,Shade);
            if(Ramp)continue;
            const auto C=At((D+A)*.5,Edge*1.01,.034+.011*(I%4));
            PavingMesh.Box(Concrete,C,Vertical?FVector(.17,D-A,.18):FVector(D-A,.17,.18),Ink(0xBCB4A4));
            if(I%5==1){
                const auto Q=At(A+.71,.17,H+.006);
                PavingMesh.Rod(Seam,At(A+.29,-.98,H+.006),Q,.013,.024,3,Ink(0x544E47));
                PavingMesh.Rod(Seam,Q,At(D-.44,.98,H+.006),.024,.012,3,Ink(0x544E47));
                PavingMesh.Rod(Seam,Q,At(A,.46,H+.006),.015,.009,3,Ink(0x544E47));
            }
        }
    };
    Sidewalk(-34,72.55,26,false,1);Sidewalk(10,61.5,48,false,-1);
    Sidewalk(10.8,62.5,16,true,-1);Sidewalk(24,47.78,43,false,-1);
    Sidewalk(143,-61.44,49,false,1);Sidewalk(142.5,-125.35,62.8,true,-1);
    Sidewalk(193.5,-125.35,62.8,true,1);Sidewalk(143,-126.5,49,false,-1);
    Sidewalk(155.9,-71.94,9.3,true,1);Sidewalk(143.8,-90.9,42.,false,-1);
    Sidewalk(172.9,-75.6,13.,true,1);Sidewalk(143.8,-103.7,37.,false,1);
    Sidewalk(144.7,-67.8,48.,false,-1);
    for(int I=0;I<10;I++)for(int K=0;K<4;K++){
        const double X=150.6+I*1.21,Y=-71.42+K*1.06;
        PavingMesh.Box(Concrete,Foot(X,Y,.036),{1.193,1.042,.059},Ink((I+K)%3?0xA89C89:0xAA7D69));
    }
    Sidewalk(208,-31,20,false,-1);
    Sidewalk(143,-50.32,49,false,-1);
    Sidewalk(205.13,-124,60,true,-1);
    for(double K:{-1.,1.}){
        Sidewalk(241.8,-56+K*6.37,55.,false,-K);
        Sidewalk(311.4,-56+K*6.37,43.72,false,-K);
        Sidewalk(368.1,-56+K*6.37,44.22,false,-K);
        Sidewalk(242.9,5+K*6.35,54.3,false,-K);
        Sidewalk(311.2,5+K*6.17,101.4,false,-K);
        Sidewalk(304+K*6.39,-124.9,61.7,true,-K);
        Sidewalk(304+K*6.39,-48.7,46.6,true,-K);
        Sidewalk(236+K*6.18,-48.7,46.6,true,-K);
        Sidewalk(124+K*6.35,-42.,40.2,true,-K);
        Sidewalk(124+K*6.35,19.,17.2,true,-K);
        Sidewalk(K*6.28,141.,32.,true,-K);
    }
    Sidewalk(154,49.94,74.9,false,1);
    Sidewalk(243,50.78,54.9,false,1);
    Sidewalk(245,-23,48.2,false,-1);
    Sidewalk(316,-25.1,41.1,false,-1);
    for(double X:{333.,391.}){
        Sidewalk(X-18.,-108.65,36.,false,-1);
        Sidewalk(X-18.,-82.91,36.,false,1);
    }
    Sidewalk(-407.,-426.56,69.1,false,1);
    Sidewalk(-392.,-447.78,49.9,false,-1);
    for(double X:{151.})for(int I=0;I<8;I++){
        const double Y=-58.99+I*.84;
        PavingMesh.Box(Paper,Foot(X,Y,RoadHeight(X,Y)+.021),{2.81,.42,.015},Ink(I%2?0xDFD8BC:0xE4C675));
    }
    auto BoardAt=[&](double X,double Y,double Face,const TCHAR* Caption,const TCHAR* Direction,bool Stop){
        const auto P=Foot(X,Y);
        const double W=Stop?2.16:4.7;
        PavingMesh.Rod(Zinc,P-Lift(.11),P+Lift(3.31),.064,.052,7,Ink(0x666E6C));
        PavingMesh.Box(Paper,P+Lift(2.68),{W,.138,1.15},Ink(0xEEEED9));
        PavingMesh.Box(Oxide,P+Lift(2.68),{W-.092,.155,1.06},Ink(Stop?0x285989:0x235C4E));
        Inscription(Caption,P+FVector(0,Face*.094,2.91),FRotator(0,Face>0?180:0,0),Stop?18:23);
        Inscription(Direction,P+FVector(0,Face*.094,2.45),FRotator(0,Face>0?180:0,0),Stop?15:21);
        if(!Stop)SolidTrees.Add(FVector(X,Y,.074));
    };
    BoardAt(158.8,-63,1,TEXT("А   7"),TEXT("РЫНОК"),true);
    BoardAt(144,-98.6,1,TEXT("А   7"),TEXT("БАННЫЙ ПЕР."),true);
    BoardAt(163,-125,-1,TEXT("А   7"),TEXT("АЭРОДРОМ"),true);
    BoardAt(192,-93.5,-1,TEXT("А   7"),TEXT("СТАРЫЙ ПОСАД"),true);
    BoardAt(6.7,56,1,TEXT("БАНЯ  •  ДК   ↑"),TEXT("ФУТБОЛ   →"),false);
    BoardAt(-9.5,65.8,1,TEXT("ПЛЯЖ   ←"),TEXT("РЫБАЛКА   ↑"),false);
    BoardAt(76,-87,1,TEXT("ТЕННИС   ↑"),TEXT("БИЛЬЯРД   →"),false);
    BoardAt(114,-66,1,TEXT("ЦЕНТР   →"),TEXT("АЭРОДРОМ   ↑"),false);
    BoardAt(134,-146,1,TEXT("ДРАГ   →"),TEXT("402 м"),false);
    auto* Mesh=Emit(PavingMesh);Mesh->SetCastShadow(false);Mesh->SetCullDistance(42000.f);
}

void TownWheels(USceneComponent* Parent,bool Coach,bool Express=false){
    const auto Rubber=Ink(0x252A2D),Steel=Ink(0x9CA299);
    for(int Axle=0;Axle<2;Axle++){
        FBatch Wheel;
        const double R=Coach?.405:Axle?.77:.42;
        const double Y=Coach?(Axle?1.85:-1.82):(Axle?1.21:-1.39);
        const double Outer=Coach?1.19:1.05;
        for(double S:{-1.,1.}){
            Wheel.Rod(Rust,{S*(Coach?.81:.67),0,0},{S*Outer,0,0},R,R,18,Rubber);
            Wheel.Rod(Zinc,{S*Outer,0,0},{S*(Outer+.02),0,0},R*.65,R*.65,16,Steel);
            Wheel.Rod(Oxide,{S*(Outer+.02),0,0},{S*(Outer+.039),0,0},R*.35,R*.35,14,Ink(Coach?0x376B76:0xBD6839));
            for(int J=0;J<8;J++){
                const auto Q=FVector(S*(Outer+.018),.51*R*FMath::Cos(J*PI/4.),.51*R*FMath::Sin(J*PI/4.));
                Wheel.Rod(Zinc,Q,Q+FVector(S*.014,0,0),.029,.029,6,Rubber);
            }
            if(Coach){
                // Rounded shoulder, tyre bead and wheel nuts. Treads rotate
                // with the axle, at the same rolling radius as the bus.
                const double Z=S*(Outer+.007);
                Wheel.Rod(Rust,{Z,0,0},{Z+S*.012,0,0},R*.9,R*.85,20,Ink(0x33363A));
                Wheel.Rod(Zinc,{Z+S*.013,0,0},{Z+S*.027,0,0},R*.59,R*.57,18,Steel);
                for(int I=0;I<8;I++){
                    const auto Q=FVector(S*(Outer+.038),.27*R*FMath::Cos(I*PI/4.),.27*R*FMath::Sin(I*PI/4.));
                    Wheel.Rod(Zinc,Q,Q+FVector(S*.02,0,0),.017,.017,6,Steel);
                }
                for(int I=0;I<27;I++){
                    const double A=PI*2.*I/27.;
                    Wheel.Rod(Rust,{S*.89,(R-.011)*FMath::Cos(A),(R-.011)*FMath::Sin(A)},
                          {S*1.17,(R-.01)*FMath::Cos(A+.097),(R-.01)*FMath::Sin(A+.097)},.022,.022,4,Ink(0x343536));
                }
                continue;
            }
            for(int I=0;I<16;I++){
                const double Angle=PI*I/8;
                Wheel.Rod(Rust,{S*.694,R*FMath::Cos(Angle),R*FMath::Sin(Angle)},
                      {S*1.03,R*FMath::Cos(Angle+.121),R*FMath::Sin(Angle+.121)},.042,.042,4,Ink(0x333333));
            }
        }
        TownAxles[Express?2:Coach?0:1][Axle]=Emit(Wheel,Parent,{0,Y,R});
    }
}
UProceduralMeshComponent* ServiceBus(bool Express=false){
    // The local axes are the same as the cars' axes. A passenger sits within
    // this shell, looking out through actual window apertures on both sides.
    FBatch B,Door;
    const auto Cream=Ink(0xE5DCB9),Blue=Ink(Express?0x8B3F31:0x376B76),Rubber=Ink(0x222529);
    const auto Steel=Ink(0x949990),Fabric=Ink(0x76513F),Vinyl=Ink(0xC68C5C);
    B.Box(Zinc,{0,0,.49},{2.19,5.75,.41},Rubber);
    B.Box(Canvas,{0,0,.748},{2.11,5.61,.12},Ink(0x534E46));
    B.Box(Zinc,{0,0,2.77},{2.23,5.81,.16},Cream);
    B.Box(Zinc,{0,.45,2.92},{1.45,1.58,.18},Steel);
    for(double S:{-1.,1.}){
        const double X=S*1.065;
        B.Box(Zinc,{X,0,2.55},{.108,5.77,.35},Cream);
        B.Box(Zinc,{X,0,2.39},{.116,5.79,.085},Blue);
        auto Side=[&](double A,double D){
            B.Box(Zinc,{X,(A+D)*.5,.967},{.1,D-A,.93},Cream);
            B.Box(Zinc,{X,(A+D)*.5,.97},{.119,D-A,.23},Blue);
            B.Box(Rust,{X,(A+D)*.5,1.44},{.128,D-A,.075},Rubber);
            B.Box(Rust,{X,(A+D)*.5,2.14},{.073,D-A,.049},Rubber);
        };
        if(S<0)Side(-2.87,2.87);
        else{Side(-2.87,-2.36);Side(-1.32,2.87);}
        for(double K:{-2.8,-2.36,-1.32,-.02,1.31,2.8})B.Box(Zinc,{X,K,1.9},{.122,.096,1.02},Cream);
        B.Box(Zinc,{0,2.84*S,.94},{2.16,.14,.95},Cream);
        B.Box(Zinc,{0,2.84*S,2.55},{2.16,.15,.36},Cream);
        B.Box(Zinc,{0,2.885*S,.55},{2.23,.115,.22},Rubber);
        B.Box(Zinc,{0,2.84*S,1.85},{.078,.12,1.14},Rubber);
        B.Box(Glass,{S*.808,-2.921,.89},{.37,.047,.208},Ink(0xFFEAC1));
        B.Box(Glass,{S*.808,2.921,.94},{.18,.047,.32},Ink(0xC54432));
        B.Rod(Zinc,{X,-2.65,2.28},{S*1.37,-2.69,2.17},.028,.028,5,Rubber);
        B.Box(Glass,{S*1.37,-2.69,2.02},{.16,.067,.39},Steel);
        for(double Y:{.02,1.35,2.38}){
            B.Box(Zinc,{S*.68,Y,1.004},{.14,.24,.46},Steel);
            B.Box(Canvas,{S*.68,Y,1.204},{.65,.53,.15},Fabric);
            B.Box(Canvas,{S*.68,Y+.28,1.501},{.65,.13,.68},Vinyl);
            B.Box(Canvas,{S*.68,Y+.202,1.54},{.58,.05,.54},Fabric);
            B.Rod(Zinc,{S*.39,Y+.28,1.8},{S*.39,Y+.28,2.68},.023,.023,6,Ink(0xC3983E));
        }
        B.Rod(Zinc,{S*.405,-2.32,2.47},{S*.405,2.54,2.47},.027,.027,6,Steel);
        B.Box(Paper,{S*.5,.34,2.67},{.18,2.15,.048},Ink(0xFFEBBC));
    }
    for(int K=-4;K<=4;K++)B.Box(Rust,{K*.116,-2.918,.933},{.069,.037,.365},Rubber);
    B.Box(Canvas,{0,-2.936,2.55},{1.18,.037,.33},Rubber);
    if(Express){
        StreetType(B,TEXT("408  ЮЖНЫЙ"),{0,-2.969,2.553},1.112,.172,-1.,0xFFD579);
        for(double K:{-1.,1.}){
            B.Box(Oxide,{K*1.117,.19,.967},{.046,3.019,.474},Blue);
            StreetType(B,TEXT("408  АВТОВОКЗАЛ"),{K*1.145,.19,.967},2.848,.231,-K,0xF9DB91,Paper,true);
        }
    }else{
        // Yellow destination plate and a geometric numeral 7, legible at distance.
        B.Box(Paper,{-.43,-2.965,2.67},{.2,.018,.036},Ink(0xFCC454));
        B.Rod(Paper,{-.51,-2.965,2.68},{-.38,-2.965,2.43},.023,.02,5,Ink(0xFCC454));
        for(int K=0;K<3;K++)B.Box(Paper,{.128,-2.967,2.46+.085*K},{.72-K*.08,.024,.038},Cream);
    }
    B.Box(Zinc,{-.52,-2.44,1.27},{1.06,.65,.32},Rubber);
    B.Box(Canvas,{-.54,-1.52,1.27},{.69,.13,.94},Fabric);
    B.Blob(Canvas,{-.54,-1.83,1.56},{.244,.176,.318},Ink(0x455A69),9,5,.03);
    B.Blob(Canvas,{-.54,-1.86,1.99},{.144,.134,.172},Ink(0xBD8A69),9,6,.02);
    B.Blob(Canvas,{-.54,-1.84,2.085},{.15,.141,.112},Ink(0x504033),9,5,.04);
    for(double S:{-1.,1.})B.Rod(Canvas,{-.54+S*.186,-1.85,1.68},{-.54+S*.15,-2.17,1.55},.079,.069,7,Ink(0x455A69));
    Door.Box(Zinc,{0,0,.92},{.102,1.035,1.03},Blue);
    Door.Box(Zinc,{0,0,1.9},{.073,.056,.971},Rubber);
    for(double S:{-.494,.494})Door.Box(Zinc,{0,S,1.9},{.069,.042,.971},Rubber);
    auto* Bus=Emit(B);TownWheels(Bus,true,Express);
    auto*& DoorPart=Express?ExpressDoor:TownBusDoor;
    DoorPart=Emit(Door,Bus,{1.061,-1.84,0});
    return Bus;
}
UProceduralMeshComponent* TownEncounter(const FString& Kind,int AnimalIndex){
    FBatch B;
    const auto Tyre=Ink(0x252A2D),Steel=Ink(0x9CA299),Blue=Ink(0x477A96);
    if(Kind==TEXT("tractor")){
        B.Box(Zinc,{0,0,.76},{1.24,3.8,.46},Tyre);
        B.Box(Oxide,{0,-1.,1.28},{1.13,1.89,.83},Blue);
        B.Box(Zinc,{0,-1.95,1.38},{1.04,.086,.65},Tyre);
        for(int I=-4;I<=4;I++)B.Box(Zinc,{I*.106,-2.,1.38},{.039,.042,.58},Steel);
        B.Box(Oxide,{0,.91,1.47},{1.53,1.68,.74},Blue);
        B.Box(Glass,{0,.91,2.23},{1.39,1.55,1.12},Ink(0x405054));
        B.Box(Zinc,{0,.91,2.86},{1.78,1.83,.16},Ink(0xD6CEAA));
        B.Rod(Rust,{.42,-.45,1.51},{.42,-.45,2.61},.07,.059,8,Tyre);
        for(double S:{-1.,1.}){
            B.Box(Glass,{S*.43,-2.03,1.47},{.22,.079,.17},Ink(0xF5D79C));
            B.Box(Zinc,{S*.85,1.31,1.63},{.55,1.64,.11},Blue);
        }
        auto* Tractor=Emit(B);
        TownWheels(Tractor,false);
        return Tractor;
    }else if(Kind==TEXT("cow")){
        const auto Bone=Ink(0xE0CFB1),Hide=Ink(0x784D37);
        B.Blob(Canvas,{0,.11,.96},{.42,.84,.42},Bone,14,8,.03);
        B.Blob(Canvas,{.09,.49,1.02},{.347,.387,.374},Hide,11,6,.052);
        B.Blob(Canvas,{-.14,-.16,.984},{.306,.274,.32},Hide,11,6,.06);
        B.Blob(Canvas,{0,-.624,1.08},{.257,.345,.347},Hide,11,6,.05);
        B.Blob(Canvas,{0,-.89,1.16},{.21,.26,.26},Bone,10,6,.03);
        B.Blob(Canvas,{0,-1.079,1.023},{.179,.122,.125},Ink(0xA5725E),10,5,.034);
        for(double S:{-1.,1.}){
            B.Blob(Canvas,{S*.173,-1.016,1.213},{.025,.022,.028},Tyre,6,4,.02);
            B.Rod(Canvas,{S*.118,-.82,1.32},{S*.28,-.85,1.513},.051,.012,6,Bone);
            B.Blob(Canvas,{S*.211,-.81,1.276},{.119,.053,.041},Hide,7,4,.05);
        }
        B.Rod(Canvas,{0,.88,1.1},{.12,1.01,.446},.034,.017,6,Hide);
        B.Blob(Canvas,{.12,1.01,.429},{.051,.06,.12},Hide,6,4,.04);
        auto* Cow=Emit(B);
        for(int K=0;K<4;K++){
            FBatch Leg;
            const double Joint=K<2?.068:-.065;
            Leg.Rod(Canvas,{0,0,0},{0,Joint,-.51},.112,.067,7,Hide);
            Leg.Rod(Canvas,{0,Joint,-.50},{0,0,-.818},.068,.043,7,Bone);
            Leg.Box(Canvas,{0,-.01,-.832},{.13,.164,.118},Tyre);
            TownHooves[AnimalIndex][K]=Emit(Leg,Cow,{K%2?.237:-.237,K<2?-.42:.59,.89});
        }
        return Cow;
    }else{
        const auto Paint=Ink(0x8B4334);
        B.Box(Zinc,{0,0,.685},{1.81,4.27,.665},Paint);
        B.Box(Glass,{0,.32,1.26},{1.66,2.47,.62},Ink(0x374850));
        B.Box(Oxide,{0,.32,1.588},{1.7,2.51,.075},Paint);
        B.Box(Rust,{0,-1.57,1.018},{1.45,.89,.053},Tyre);
        B.Quad(Oxide,{-.905,-.97,1.01},{.905,-.97,1.01},{.905,-1.44,2.1},{-.905,-1.44,2.1},{0,1,1},Paint);
        for(double S:{-1.,1.}){
            B.Box(Rust,{0,S*2.15,.55},{1.91,.121,.19},Tyre);
            B.Box(Glass,{S*.672,-2.14,.86},{.391,.12,.19},Ink(0xE9D1A8));
            B.Box(Glass,{S*.661,2.14,.86},{.413,.12,.197},Ink(0xA53723));
            for(double Y:{-1.35,1.37}){
                B.Rod(Rust,{S*.74,Y,.313},{S*.964,Y,.313},.316,.316,14,Tyre);
                B.Rod(Zinc,{S*.964,Y,.313},{S*.977,Y,.313},.208,.208,11,Steel);
            }
        }
        for(double S:{-.35,.35})B.Rod(Oxide,{0,6.,.73},{S,6.,.127},.039,.039,4,Ink(0xEF4F26));
        B.Box(Oxide,{0,6.,.123},{.77,.069,.083},Ink(0xEF4F26));
    }
    return Emit(B);
}
void UpdateTown(const JPtr& State){
    const auto TownState=Obj(State,TEXT("town")),Avatar=Obj(State,TEXT("player"));
    const double X=Num(Avatar,TEXT("x")),Y=Num(Avatar,TEXT("z"));
    auto Near=[&](double A,double D,double Radius){return FMath::Square(X-A)+FMath::Square(Y-D)<FMath::Square(Radius);};
    auto Show=[](USceneComponent* Part,bool Visible){
        if(Part&&Part->IsVisible()!=Visible)Part->SetVisibility(Visible,true);
    };
    UpdateCity(State);UpdatePosad(State);
    const double Now=Num(State,TEXT("elapsed"));
    const bool Supply=!DistrictOutage(Now);
    if(QuarterProps.Shutter){
        // Roll the shutter into its housing rather than sending it through the roof.
        const bool Open=Flag(TownState,TEXT("garageOpen"));
        const double Motion=Ease(0.,.49,Now-Num(TownState,TEXT("gateChanged"),-10.));
        const double Height=.025+.975*(Open?1.-Motion:Motion);
        QuarterProps.Shutter->SetRelativeScale3D(FVector(1.,1.,Height));
        QuarterProps.Shutter->SetRelativeLocation(Unreal(Foot(-109.,68.,2.878*(1.-Height)))*100.);
    }
    const bool StoveOn=Flag(TownState,TEXT("garageHeat"));
    Show(QuarterProps.Fire,StoveOn&&Near(-109.,60.,54.));
    Show(QuarterProps.Heater,StoveOn&&Near(-109.,60.,18.));
    Show(QuarterProps.TaskLamp,Supply&&Near(-106.4,59.86,14.));
    Show(QuarterProps.Tuner,Flag(TownState,TEXT("garageRadio"))&&Near(-104.,61.,34.));
    if(Near(-106.,64.,101.))UpdateWorkshop(TownState,Now,Supply);
    Show(QuarterProps.Workshop,Supply&&Near(-107.,64.,22.));
    Show(QuarterProps.LiftBay,Supply&&Near(-97.,64.,22.));
    Show(QuarterProps.Inn,Supply&&Near(1632.,845.,27.));
    for(auto* Globe:QuarterProps.Dining)Show(Globe,Supply&&Near(27.,345.,26.));
    const bool Powered=Supply&&Flag(TownState,TEXT("light"));
    const double DoorTime=Num(TownState,TEXT("porchUntil"))-Now;
    if(PorchDoor)PorchDoor->SetRelativeRotation(FRotator(0,91.*Ease(0.,.61,DoorTime),0));
    const double Pulse=FMath::Fmod(Now,19.7);
    Show(PorchBulb,Supply&&Near(24.,59.,38.)&&!(Pulse<.06||(Pulse>.13&&Pulse<.22)));
    Show(FlatLight,Powered&&Near(24.,54.,19.));Show(ShopLight,Supply&&Near(156.,-77.,22.));
    const auto Interior=Str(Avatar,TEXT("flat"));
    Show(KitchenLight,Powered&&Interior==TEXT("room"));Show(HallLight,Supply&&Interior==TEXT("hall"));
    for(int J=0;J<2;J++)Show(FlatScreen[J],Supply&&Flag(TownState,TEXT("tv"))&&Num(TownState,TEXT("channel"))==J&&!(J==1&&Flag(Obj(State,TEXT("settings")),TEXT("newYear"))));
    if(FlatDoor)FlatDoor->SetRelativeRotation(FRotator(0,Flag(TownState,TEXT("fridge"))?-102:0,0));
    bool HasBus=false,HasExpress=false,HasTractor=false,HasCar=false;
    int Cattle=0;
    for(const auto& V:Array(TownState,TEXT("traffic"))){
        const auto J=V->AsObject();
        const double A=Num(J,TEXT("x")),D=Num(J,TEXT("z"));
        if(!Near(A,D,222.))continue;
        const auto Kind=Str(J,TEXT("model"));
        const bool Express=Kind==TEXT("coach"),Coach=Express||Kind==TEXT("bus");
        UProceduralMeshComponent** Slot=nullptr;
        if(Express){Slot=&TownExpress;HasExpress=true;}
        else if(Coach){Slot=&TownBus;HasBus=true;}
        else if(Kind==TEXT("tractor")){Slot=&TownTractor;HasTractor=true;}
        else if(Kind==TEXT("broken")){Slot=&TownBreakdown;HasCar=true;}
        else if(Kind==TEXT("cow")&&Cattle<2){Slot=&TownCattle[Cattle++];}
        if(!Slot)continue;
        if(!*Slot)*Slot=Coach?ServiceBus(Express):TownEncounter(Kind,Cattle-1);
        const double T=Num(J,TEXT("heading")),U=FMath::Sin(T),W=-FMath::Cos(T);
        const double Slope=(SurfaceHeight(A+U,D+W)-SurfaceHeight(A-U,D-W))*.5;
        const double Travel=Num(J,TEXT("travel"));
        const double Hop=Kind==TEXT("cow")?.013*FMath::Sin(Travel*9.4+Cattle):0.;
        if(Coach||Kind==TEXT("tractor")){
            for(int I=0;I<2;I++){
                const double Radius=Coach?.405:I?.77:.42;
                auto* Wheel=TownAxles[Express?2:Coach?0:1][I];
                Wheel->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(FMath::Fmod(Travel/Radius,2.*PI)),0,0));
            }
        }else if(Kind==TEXT("cow")){
            for(int I=0;I<4;I++){
                const double Phase=Travel*4.7+Cattle+(I==1||I==2?PI:0.);
                TownHooves[Cattle-1][I]->SetRelativeRotation(FRotator(14.5*FMath::Sin(Phase),0,0));
            }
        }
        (*Slot)->SetRelativeLocationAndRotation(Unreal(Foot(A,D,RoadHeight(A,D)+Hop))*100.,
            FRotator(FMath::RadiansToDegrees(FMath::Atan(Slope)),FMath::RadiansToDegrees(T),0));
        auto* DoorPart=Express?ExpressDoor:TownBusDoor;
        if(Coach&&DoorPart){
            const double Wait=Num(J,TEXT("wait"));
            const double Dwell=Express?12.:6.;
            const double Open=Ease(Dwell,Dwell-.39,Wait)*Ease(0.,.39,Wait);
            DoorPart->SetRelativeLocation(Unreal(FVector(1.061+.117*Open,-1.84+Open*1.08,0))*100.);
        }
    }
    Show(TownBus,HasBus);Show(TownExpress,HasExpress);Show(TownTractor,HasTractor);Show(TownBreakdown,HasCar);
    for(int J=0;J<2;J++)Show(TownCattle[J],J<Cattle);
}
