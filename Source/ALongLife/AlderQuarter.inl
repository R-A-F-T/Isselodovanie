// Built to the same metre grid as Town.serviceAreas. No collision proxies
// across openings. Only nearby pools of light are enabled at runtime.
struct FQuarterProps {
    UProceduralMeshComponent *Shutter=nullptr,*Fire=nullptr,*Tuner=nullptr;
    UPointLightComponent *Workshop=nullptr,*Heater=nullptr,*LiftBay=nullptr,*Inn=nullptr;
    UPointLightComponent* Dining[2]={};
    UProceduralMeshComponent *Cover=nullptr,*LiftArms=nullptr,*Jack=nullptr,*Piston=nullptr,*Biryusa=nullptr,*Scan=nullptr;
    UProceduralMeshComponent *Tools[3]={},*Tapes[3]={},*Spare[2]={},*Furniture[3]={},*Program[3]={};
    UProceduralMeshComponent *Plates[6]={},*Digits[2][10]={};
    UPointLightComponent *BasinLight=nullptr,*TaskLamp=nullptr;
    UProceduralMeshComponent* TVCar=nullptr;
    double NextDecor=-1.;
    int Current=0,Number=17;
} QuarterProps;

static void BoothSeat(FBatch& B,FVector P,double Yaw,uint32 Fabric){
    const FVector U(FMath::Cos(Yaw),FMath::Sin(Yaw),0),V(-U.Y,U.X,0.);
    auto Cushion=[&](double X,double Y,double Z,double A,double L,double C,uint32 Colour){
        B.Box(Canvas,P+U*X+V*Y+Lift(Z),{A,L,C},Ink(Colour),Yaw);
    };
    B.Box(Board,P+Lift(.247),{2.437,.951,.318},Ink(0x56372B),Yaw);
    for(double K:{-1.,1.})Cushion(K*1.17,0,.626,.174,.992,.438,0x563F32);
    for(int I=-1;I<=1;I++){
        Cushion(I*.714,.067,.482,.693,.776,.154,Fabric);
        Cushion(I*.714,-.392,.76,.696,.214,.672,Fabric);
        Cushion(I*.714,-.278,.977,.664,.021,.029,0xA88960);
        for(double K:{-.15,.15})Cushion(I*.714+K,-.278,.726,.036,.027,.039,0x563B34);
    }
}

static void WorkshopWheel(FBatch& B,FVector P,bool Rim){
    const auto Black=Ink(0x292B2D);
    B.Rod(Oxide,P,P+Lift(.209),.339,.339,14,Black);
    for(double L:{.054,.129})B.Rod(Rust,P+Lift(L),P+Lift(L+.027),.346,.346,14,Ink(0x414345));
    B.Rod(Zinc,P+Lift(.202),P+Lift(.217),.213,.213,14,Ink(Rim?0x9D9F95:0x151619));
    if(Rim){
        B.Rod(Zinc,P+Lift(.216),P+Lift(.248),.081,.068,8,Ink(0x78766D));
        for(int I=0;I<8;I++){
            const double Phi=I*double(PI)*.25;
            const auto Vent=P+FVector(.151*FMath::Cos(Phi),.151*FMath::Sin(Phi),.216);
            B.Rod(Oxide,Vent,Vent+Lift(.005),.033,.033,6,Ink(0x202021));
        }
    }
}

#include "AlderMotorClub.inl"

void WorkshopBays(){
    FBatch Shell,Trim,RoofSnow,MovingLift;
    const auto P=Foot(-109.,68.);
    auto Box=[&](int Mat,double X,double Y,double Z,double A,double L,double C,uint32 Tint){
        Shell.Box(Mat,P+FVector(X,Y,Z),{A,L,C},Ink(Tint));
    };
    auto Part=[&](int Mat,double X,double Y,double Z,double A,double L,double C,uint32 Tint){
        Trim.Box(Mat,P+FVector(X,Y,Z),{A,L,C},Ink(Tint));
    };
    for(int I=0;I<2;I++){
        const double X=I?12.:1.5,W=I?8.:9.;
        const uint32 Body=I?0x9E9D8F:0xAE6849,Paint=I?0x804437:0x3D605D;
        if(I)Box(Concrete,X,-4.5,-.206,W+.18,9.3,.532,0x777571);
        else MotorPit(Shell,Trim,P);
        Box(Concrete,X,-9,1.77,W,.23,4.14,Body);
        Box(Oxide,X,-8.873,.844,W-.11,.037,1.563,Paint);
        Box(Concrete,X,0,3.349,W,.23,.965,Body);
        for(double Side:{-1.,1.}){
            const double Gable=X+Side*W*.5;
            Box(Concrete,Gable,-4.5,1.77,.23,9.07,4.14,Body);
            Box(Oxide,Gable-Side*.127,-4.5,.844,.037,8.739,1.563,Paint);
            Box(Oxide,Gable+Side*.127,-4.5,.312,.037,9.019,.594,0x645A51);
            for(double Y:{-1.6,-4.5,-7.4}){
                Box(Zinc,Gable-Side*.163,Y,1.867,.085,.112,3.744,0x686B64);
                Box(Zinc,X,Y,3.652,W-.219,.119,.201,0x686B64);
                Part(Zinc,X-1.501*Side,Y,3.493,1.53,.272,.114,0x888C86);
                Part(Paper,X-1.501*Side,Y,3.421,1.433,.198,.071,0xE2E9DD);
            }
        }
        Box(Zinc,X,-4.44,3.918,W+.65,9.964,.199,0x515555);
        Box(Oxide,X,.416,3.857,W+.671,.107,.232,Paint);
        RoofSnow.Box(Ice,P+FVector(X,-4.395,4.072),{W+.63,9.847,.169},Ink(0xDAE3E4));
        for(int J=0;J<29;J++){
            const auto Edge=P+FVector(X+(J-14)*W*.034,.464,3.849);
            const double Len=.122+.29*FMath::Square(FMath::Sin(2.21*J));
            RoofSnow.Rod(Ice,Edge,Edge-Lift(Len),.034,.004,4,Ink(0xBCDBE5));
        }
        for(double K:{-1.,1.}){
            Box(Oxide,X+K*(W*.5-.091),.102,1.477,.229,.226,2.964,Paint);
            for(int J=0;J<3;J++)Part(Paper,X+K*(W*.5-.091),.224,.39+.32*J,.211,.024,.149,0xD2C78C);
        }
        Box(Oxide,X,.155,3.337,I?6.79:4.513,.135,.657,Paint);
        if(I)StreetType(Shell,TEXT("ШИНОМОНТАЖ"),P+FVector(X,.232,3.337),
            I?6.47:4.23,.416,1.,0xF5E9CE);
    }
    for(int I=0;I<8;I++)for(int J=0;J<3;J++){
        const double X=-2.76+I*2.514,Y=1.12+J*2.151;
        Box(Concrete,X,Y,.001,2.486,2.127,.074,(I*13+J*7)%5?0x77736C:0x827E74);
    }
    for(double X:{-1.819,1.819,10.22,13.78})for(int I=0;I<4;I++)
        Part(Paper,X,1.+I*1.361,.042,.083,.812,.011,0xCEBA7D);
    // Bay 17. Corrugated shutter, rails and the same push switch inside
    // and out, so another person cannot lock the occupant in.
    Box(Concrete,-2.5,0,1.4,1,.23,3.12,0xB9714C);
    Box(Concrete,4,0,1.4,4,.23,3.12,0xB9714C);
    for(int I=0;I<17;I++){
        Part(Concrete,4,.119,.171*I+.073,3.98,.02,.018,0x9B5E43);
        for(int J=0;J<7;J++)Part(Concrete,2.145+.548*J+.27*(I%2),.119,.171*I+.153,.014,.021,.152,0x995E43);
    }
    FBatch Slats;
    for(double K:{-1.,1.}){
        Box(Zinc,K*2.03,-.036,1.459,.114,.273,2.949,0x43484A);
        Part(Oxide,2.5,K*.17,1.325,.246,.117,.394,0x415254);
        const auto Key=P+FVector(2.5,K*.241,1.351);
        Trim.Rod(Oxide,Key,Key+FVector(0,K*.06,0),.084,.078,9,Ink(0xC6412A));
        StreetType(Trim,TEXT("ВОРОТА"),Key+FVector(0,K*.012,.322),.714,.104,K,0xFBE7C9);
    }
    Slats.Box(Oxide,{0,0,1.445},{3.99,.078,2.878},Ink(0x3A686B));
    for(int J=0;J<19;J++)Slats.Box(Zinc,{0,.056,J*.15+.063},{3.974,.058,.027},Ink(0x567B79));
    Slats.Box(Rust,{0,.01,.063},{4.024,.118,.115},Ink(0x283334));
    QuarterProps.Shutter=Emit(Slats,nullptr,P);QuarterProps.Shutter->SetCullDistance(24300.f);
    Box(Oxide,0,-.013,3.01,4.207,.49,.28,0x374846);
    WorkshopBench(Trim,P);GarageEvening(Trim,P);GarageProps(P);
    // Bench, reels, speaker grilles, tuner pointer and folding aerial.
    BoothSeat(Trim,P+FVector(5.2,-3.5,.064),double(PI)*.5,0x7F4136);
    Part(Board,5,-7,.526,1.223,.712,.901,0x7F5D43);
    for(int I=0;I<3;I++){
        Part(Board,5,-6.64,.261+I*.28,1.154,.037,.239,0x967253);
        Part(Zinc,5,-6.594,.265+I*.28,.184,.059,.042,0xB0AB83);
    }
    const auto RadioBase=P+FVector(5,-7,1.203);
    Trim.Box(Oxide,RadioBase,{.879,.331,.436},Ink(0x333A3E));
    for(double K:{-.28,.28}){
        const auto Driver=RadioBase+FVector(K,.162,-.028);
        Trim.Rod(Zinc,Driver,Driver+FVector(0,.026,0),.127,.127,12,Ink(0x9D9C93));
        Trim.Rod(Canvas,Driver+FVector(0,.027,0),Driver+FVector(0,.04,0),.111,.087,12,Ink(0x1B2227));
        const auto Reel=RadioBase+FVector(K*.181,.176,-.04);
        Trim.Rod(Paper,Reel,Reel+FVector(0,.016,0),.026,.026,7,Ink(0xC7BFA6));
    }
    Trim.Rod(Zinc,RadioBase+Lift(.202),RadioBase+FVector(-.632,0,.879),.009,.006,5,Ink(0xB6B9BB));
    FBatch Dial;
    Dial.Box(Glass,RadioBase+FVector(0,.178,.124),{.241,.022,.069},Ink(0xF7AB61));
    QuarterProps.Tuner=Emit(Dial);
    // Cast-iron heater. The final stack height is shared with the smoke.
    const auto Stove=P+FVector(0,-8,0);
    Box(Oxide,0,-8,.643,.881,.732,1.021,0x3D4241);
    Box(Rust,0,-8,1.18,.941,.818,.071,0x262625);
    Part(Zinc,0,-7.586,.694,.662,.126,.543,0x6E6860);
    Part(Oxide,0,-7.513,.694,.577,.069,.407,0x1D2321);
    FBatch Flames;
    for(int I=0;I<7;I++){
        const auto Base=Stove+FVector((I-3)*.07,.531,.523);
        Flames.Rod(Paper,Base,Base+FVector(.027,0,.187+.137*FMath::Square(FMath::Sin(I*1.654))),.036,.003,5,Ink(I%2?0xE5612D:0xF6A42F));
    }
    QuarterProps.Fire=Emit(Flames);
    Shell.Rod(Rust,Stove+Lift(1.206),Stove+Lift(4.703),.108,.099,9,Ink(0x4B423B));
    Shell.Rod(Zinc,Stove+Lift(4.571),Stove+Lift(4.646),.209,.09,9,Ink(0x686861));
    for(int I=0;I<4;I++)Part(Zinc,-.29+I*.187,-7.427,.682,.027,.028,.381,0x272D2A);
    // Two-post lift. The arms rest flat under the tyres, leaving 3.4 m
    // clear between columns. Cabinets and stacked wheels stay off the lane.
    for(double K:{-1.,1.}){
        const double X=12.+1.84*K;
        Box(Oxide,X,-4,1.712,.28,.46,3.43,0x315A78);
        Part(Zinc,X-.147*K,-4,1.727,.05,.145,3.211,0x899BA3);
        MovingLift.Box(Oxide,P+FVector(X-.216*K,-4,.516),{.191,.482,.827},Ink(0xC59A36));
        for(double Side:{-1.,1.}){
            const auto Arm=P+FVector(12.+.833*K,-4.+Side*1.19,.137);
            MovingLift.Rod(Oxide,P+FVector(X-.212*K,-4,.147),Arm,.083,.061,4,Ink(0xBD923B));
            MovingLift.Rod(Rust,Arm,Arm+Lift(.055),.122,.122,8,Ink(0x373432));
        }
        Part(Paper,X,-3.759,1.64,.199,.032,.279,0xE6DCC1);
        for(int I=0;I<2;I++)Part(Oxide,X,-3.723,1.591+.123*I,.076,.044,.063,I?0x84904E:0xAD392F);
        for(int J=0;J<4;J++)Part(Paper,X,-3.738,.568+J*.849,.29,.031,.173,0xD9B764);
    }
    Box(Oxide,12,-4,3.364,3.95,.447,.241,0x30516D);
    for(int I=0;I<5;I++)WorkshopWheel(Trim,P+FVector(9.,-7.9,.079+I*.217),I==4);
    Part(Oxide,15,-7.9,.735,1.466,1.02,1.332,0x953D32);
    for(int I=0;I<6;I++)Part(Zinc,15,-7.377,.246+I*.2,1.313,.061,.061,0xABADA6);
    Part(Zinc,15,-7.9,1.438,1.529,1.137,.091,0xCBC6A9);
    WorkshopWheel(Trim,P+FVector(15.,-7.92,1.48),true);
    QuarterProps.LiftArms=Emit(MovingLift);QuarterProps.LiftArms->SetCullDistance(3500.f);
    Emit(Shell)->SetCullDistance(31600.f);Emit(Trim)->SetCullDistance(8690.f);
    auto* Caps=Emit(RoofSnow);Caps->SetCastShadow(false);Caps->SetCullDistance(18200.f);Icicles.Add(Caps);
    QuarterProps.Workshop=TownInteriorLight(P+FVector(.991,-4.54,3.009),68.f,671.f);
    QuarterProps.TaskLamp=TownInteriorLight(P+FVector(2.6,-8.22,1.8),6.2f,157.f);
    QuarterProps.TaskLamp->SetLightColor(Ink(0xDBEEFF),false);
    QuarterProps.Heater=TownInteriorLight(Stove+FVector(0,.721,.763),13.f,281.f);
    QuarterProps.Heater->SetLightColor(Ink(0xFF803B),false);
    QuarterProps.LiftBay=TownInteriorLight(P+FVector(12,-5.22,2.989),63.f,741.f);
}

// At the truck stop, the west façade is open through the entrance and
// glazed only at the edges. Keep long sightlines from tables to the road.
void RoadsideDiner(){
    FBatch Shell,Small,Sign,Drift;
    const auto P=Foot(27,345);
    constexpr uint32 Red=0x9B4031,Cream=0xE2D6AF,Paint=0x456C63,Metal=0x69716D;
    auto Box=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Shell.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    auto Part=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Small.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    Box(Concrete,0,0,-.179,12.25,16.3,.461,0x948979);
    Box(Concrete,6,0,1.56,.23,16.2,3.187,Cream);
    for(double K:{-1.,1.}){
        Box(Concrete,0,K*8.,1.56,12.,.23,3.187,Cream);
        Box(Oxide,0,K*7.878,.706,11.86,.043,1.29,Paint);
        Box(Board,0,K*7.856,1.397,11.86,.045,.112,0x715748);
        Box(Glass,-1.4,K*7.851,1.947,3.776,.047,1.646,0x435A68);
        for(int I=-2;I<=2;I++){
            Part(Board,-1.4+.939*I,K*7.799,1.947,.064,.107,1.686,Cream);
            Part(Canvas,-1.4+I*.93,K*7.739,2.428,.941,.042,.671,I%2?0xB49B7F:0xC2A482);
        }
        for(double Level:{1.101,2.801})Part(Board,-1.4,K*7.793,Level,4.027,.149,.112,Cream);
        const double Y=K<0?-4.55:5.05,Span=K<0?6.90:5.90;
        Box(Concrete,-6,Y,.514,.237,Span,1.136,Paint);
        Box(Concrete,-6,Y,2.881,.237,Span,.533,Cream);
        for(int I=-2;I<=2;I++){
            const double Frame=Y+Span*.249*I;
            Box(Zinc,-6,Frame,1.841,.237,.083,1.589,0xE0D3AB);
            if(I<2)Box(Glass,-5.984,Frame+.124*Span,2.398,.046,Span*.248,.394,0x76878A);
            Part(Board,-6.041,Frame,1.917,.246,.035,1.579,0xBBB19B);
        }
        Box(Board,-6,Y,2.189,.216,Span,.064,0xF5E9CE);
        Box(Board,-6.07,Y,1.083,.483,Span,.093,0x705238);
        Box(Oxide,-6.442,Y,2.818,1.134,Span,.141,Red);
        for(int I=-3;I<=3;I++)Part(Paper,-7.021,Y+I*.792,2.787,.054,.394,.174,Cream);
        // Long, stitched vinyl seats and chrome pedestal tables.
        BoothSeat(Small,P+FVector(-1.4,7*K,.071),K>0?double(PI):0.,0x894637);
        Part(Board,-1.4,K*5.73,.812,2.03,.82,.078,0x845441);
        Part(Paper,-1.4,K*5.73,.861,1.969,.79,.023,0xF4DEC0);
        for(double Side:{-1.,1.}){
            const auto Leg=P+FVector(-1.4+Side*.677,5.73*K,.087);
            Small.Rod(Zinc,Leg,Leg+Lift(.68),.065,.047,7,Ink(Metal));
            Small.Rod(Zinc,Leg,Leg+Lift(.047),.261,.219,9,Ink(Metal));
            Small.Rod(Paper,Leg+Lift(.791),Leg+Lift(.817),.109,.141,12,Ink(0xE1E9E3));
            Small.Rod(Glass,Leg+FVector(.213,0,.787),Leg+FVector(.213,0,.941),.042,.052,9,Ink(0x894940));
        }
        for(int I=0;I<3;I++)
            Part(Oxide,-1.4+.062*I-.062,K*5.697,.923,.048,.077,.113,I==1?Red:Cream);
        for(double X:{-2.,2.}){
            const auto Light=P+FVector(X,K*4.631,0);
            Small.Rod(Zinc,Light+Lift(2.671),Light+Lift(3.127),.017,.017,4,Ink(0x3E4541));
            Small.Rod(Oxide,Light+Lift(2.55),Light+Lift(2.761),.273,.094,10,Ink(Red));
            Sign.Rod(Glass,Light+Lift(2.509),Light+Lift(2.543),.181,.213,10,Ink(0xFFD8A3));
        }
        QuarterProps.Dining[K>0?1:0]=TownInteriorLight(P+FVector(-.63,3.671*K,2.349),69.f,895.f);
    }
    Box(Concrete,-6,.5,2.893,.232,3.21,.554,Cream);
    for(double Y:{-1.08,2.08})Box(Oxide,-6,Y,1.347,.241,.172,2.691,Red);
    Box(Concrete,-7.066,0.,-.039,2.12,16.366,.152,0x84806E);
    Box(Concrete,-6.561,.51,.019,1.273,3.241,.129,0x918E7B);
    Box(Oxide,-6.656,.51,2.82,1.531,3.391,.163,Red);
    SteelLeaf(Small,P+FVector(-6,-1.061,.132),0.,1.39,2.453,Paint);
    Box(Zinc,0,0,3.212,12.62,16.43,.197,0x656861);
    Drift.Box(Ice,P+Lift(3.358),{12.55,16.362,.143},Ink(0xD6E4E7));
    Box(Oxide,-6.229,0,3.671,.253,12.754,1.013,Red);
    StreetType(Sign,TEXT("СТОЛОВАЯ   24 ЧАСА"),P+FVector(-6.369,0,3.669),12.267,.677,1.,0xFFE7B7,Glass,true);
    // Enamel trays and steam table.
    Box(Oxide,2.8,0,.584,1.15,7.56,1.071,Paint);
    Part(Zinc,2.8,0,1.139,1.213,7.62,.091,0xA8A79B);
    for(int I=-3;I<=3;I++){
        const auto Tray=P+FVector(2.736,I*.969,1.183);
        Small.Box(Zinc,Tray,{.672,.794,.043},Ink(0xCDC7B9));
        Small.Box(Oxide,Tray+Lift(.027),{.599,.723,.026},Ink(0x665B48));
        for(int J=0;J<6;J++){
            const auto Food=Tray+FVector((J%2-.5)*.291,(J/2-1)*.215,.063);
            Small.Blob(Canvas,Food,{.125,.079,.047},Ink(I%2?0xA9643D:0xE2C48B),7,3,.109);
        }
    }
    for(double Y:{-3.682,0.,3.682})Part(Zinc,2.496,Y,1.469,.062,.066,.671,Metal);
    Part(Zinc,2.633,0,1.85,.674,7.579,.1,Metal);
    Part(Board,5.39,0,.579,1.13,13.07,1.086,0x7C5843);
    Part(Paper,5.39,0,1.135,1.16,13.132,.13,Cream);
    for(int I=-4;I<=4;I++){
        const auto Pot=P+FVector(5.28,1.37*I,1.196);
        Small.Rod(Zinc,Pot,Pot+Lift(.29),.215,.231,11,Ink(0xA9A89F));
        Small.Rod(Zinc,Pot+Lift(.29),Pot+Lift(.361),.243,.079,11,Ink(0xBEBEB1));
        Small.Rod(Oxide,Pot+Lift(.361),Pot+Lift(.397),.046,.044,7,Ink(0x282E2B));
    }
    Part(Oxide,5.831,0,2.179,.132,6.439,1.304,0x26433B);
    StreetType(Small,TEXT("МЕНЮ   УХА   ПЕЛЬМЕНИ"),P+FVector(5.741,0,2.419),6.046,.326,1.,Cream,Paper,true);
    StreetType(Small,TEXT("КОТЛЕТЫ   МОРС"),P+FVector(5.741,0,1.931),6.01,.285,1.,Cream,Paper,true);
    Part(Board,.98,-4,.516,.93,.641,.916,0x74513C);
    Part(Oxide,.98,-4,1.173,.822,.368,.379,0x4C4640);
    Part(Zinc,.98,-3.797,1.16,.684,.037,.164,0xCEBA8A);
    // Charcoal trough and extractor directly below the outdoor smoke.
    const auto Grill=P+FVector(-4,4,0);
    Box(Concrete,-4,4,.555,1.74,1.1,1.071,0x8B523C);
    Part(Oxide,-4,4,1.135,1.69,1.01,.231,0x373735);
    Part(Rust,-4,4,1.259,1.589,.956,.038,0x6B3424);
    for(int I=-3;I<=3;I++){
        const auto Skewer=Grill+FVector(I*.217,0,1.396);
        Small.Rod(Zinc,Skewer-FVector(0,.667,0),Skewer+FVector(0,.521,0),.014,.014,5,Ink(0xCFD2CC));
        Small.Box(Board,Skewer-FVector(0,.627,0),{.057,.179,.059},Ink(0x745236));
        for(int J=-2;J<=2;J++){
            Small.Blob(Canvas,Skewer+FVector(0,.15*J,0),{.095,.079,.073},Ink((I+J)%2?0xB0613A:0x773D2B),7,3,.17);
            Sign.Box(Glass,Skewer+FVector(.082,.153*J,-.099),{.037,.091,.028},Ink(0xF56F2B),J*.43);
        }
    }
    Shell.Rod(Rust,Grill+Lift(2.169),Grill+Lift(2.774),1.019,.238,6,Ink(0x464B49));
    Shell.Rod(Zinc,Grill+Lift(2.732),Grill+Lift(3.556),.213,.199,10,Ink(0x6C6C62));
    Emit(Shell)->SetCullDistance(39200.f);Emit(Small)->SetCullDistance(9360.f);
    CityLightMesh(Sign,32800.f);
    auto* SnowLayer=Emit(Drift);SnowLayer->SetCastShadow(false);SnowLayer->SetCullDistance(16200.f);Icicles.Add(SnowLayer);
}

void SouthernInn(){
    // Two guest rooms open off the ground floor lobby.
    const auto P=Foot(1632,845);
    FBatch Shell,Rooms,Lit,Snow;
    constexpr uint32 Brick=0x9F583F,BirchPaint=0xE2D9B6,Teal=0x406462;
    auto Box=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Shell.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    auto Part=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 Tint){
        Rooms.Box(Mat,P+FVector(X,Y,Z),{W,D,H},Ink(Tint));
    };
    Box(Concrete,0,0,-.153,21.29,11.284,.451,0x777268);
    Box(Concrete,0,0,4.889,21.,11.,3.599,Brick);
    Box(Concrete,0,-5.5,1.53,21.,.22,3.291,BirchPaint);
    Box(Concrete,0,5.5,2.822,2.358,.22,.587,Brick);
    Box(Concrete,0,5.53,3.251,21.62,.426,.227,0xE3D8B9);
    Box(Zinc,0,0,6.712,21.74,11.83,.218,0x4F5654);
    Snow.Box(Ice,P+Lift(6.875),{21.64,11.772,.161},Ink(0xD5DFE3));
    Box(Oxide,0,5.663,6.965,10.81,.272,.939,0x853929);
    StreetType(Shell,TEXT("МОТЕЛЬ   ЮЖНЫЙ"),P+FVector(0,5.824,6.961),10.242,.637,1.,0xFFE7C1);
    Box(Oxide,0,6.457,2.863,4.737,2.282,.192,Teal);
    Snow.Box(Ice,P+FVector(0,6.441,3.011),{4.612,2.19,.126},Ink(0xDCE4E9));
    const auto StopPole=Foot(1638.9,859.5);
    Shell.Rod(Zinc,StopPole,StopPole+Lift(3.342),.079,.057,7,Ink(0x5D6768));
    Shell.Box(Oxide,StopPole+Lift(2.943),{1.312,.187,.873},Ink(0x295378));
    for(double K:{-1.,1.}){
        StreetType(Shell,TEXT("408"),StopPole+FVector(0,.098*K,3.092),1.09,.348,K,0xF6EDD1);
        StreetType(Shell,TEXT("АВТОВОКЗАЛ"),StopPole+FVector(0,.098*K,2.699),1.213,.153,K,0xF6EDD1);
    }
    Box(Asphalt,0,11.876,-.034,22.07,9.713,.123,0x77766F);
    for(double K:{-1.,1.})for(int I=0;I<4;I++){
        Part(Paper,K*(2.61+I*2.732),10.291,.035,.125,4.78,.013,0xD4D5C9);
    }
    Box(Concrete,0,6.428,.03,4.612,2.179,.122,0x8B8173);
    SteelFrame(Shell,P+FVector(0,5.524,.092),1.,2.22,2.394);
    for(double K:{-1.,1.}){
        SteelLeaf(Rooms,P+FVector(K*1.117,5.449,.145),-double(PI)*.5,1.091,2.326,Teal);
        Box(Concrete,K*10.5,0,1.561,.22,11.,3.211,BirchPaint);
        Box(Concrete,K*5.83,5.5,1.561,9.34,.22,3.211,Brick);
        Box(Concrete,K*5.,-2.07,1.561,.18,6.86,3.211,BirchPaint);
        Box(Concrete,K*5.,4.33,1.561,.18,2.34,3.211,BirchPaint);
        Box(Concrete,K*5.,2.26,2.752,.18,1.803,.723,BirchPaint);
        for(double Y:{1.393,3.127})Part(Board,K*5.,Y,1.24,.269,.117,2.419,0x654638);
        Part(Board,K*5.,2.26,2.454,.257,1.871,.146,0x654638);
        SteelLeaf(Rooms,P+FVector(K*5.152,1.417,.12),K<0?double(PI):0.,1.544,2.261,0x70483B);
        Part(Oxide,K*4.867,2.26,2.741,.121,.46,.353,Teal);
        StreetType(Rooms,K>0?TEXT("02"):TEXT("01"),P+FVector(K*4.79,2.26,2.741),.397,.208,K,0xF5E9CE,Paper,true);
        const uint32 Linen=K>0?0x466B69:0x904933;
        Part(Board,K*8.13,0,.331,1.78,2.73,.417,0x6C4A34);
        Part(Board,K*8.13,-1.34,.636,1.873,.14,1.061,0x76513B);
        Part(Canvas,K*8.13,0,.609,1.727,2.617,.199,0xE8DABB);
        Part(Canvas,K*8.13,.478,.726,1.801,1.733,.138,Linen);
        for(int I=0;I<5;I++)Part(Canvas,K*8.13,.641+.139*I,.801,1.801,.049,.015,0xCDB281);
        for(double Side:{-.41,.41})
            Rooms.Blob(Canvas,P+FVector(K*8.13+Side,-.856,.791),{.431,.273,.137},Ink(0xE5DFC6),9,4,.02);
        Part(Board,K*8.87,-3.97,.663,1.619,1.041,1.173,0x795B43);
        for(int J=0;J<3;J++){
            Part(Board,K*8.87,-3.421,.312+.348*J,1.522,.046,.319,0x926D51);
            Part(Zinc,K*8.87,-3.373,.337+.348*J,.217,.078,.051,0xBFAB7B);
        }
        // Bathroom mirrors, reading light and halved runner below each bed.
        Part(Glass,K*8.87,-5.352,1.97,1.47,.112,1.223,0x829392);
        Part(Canvas,K*7.219,.762,.084,3.623,4.36,.017,Linen);
        for(int I=0;I<7;I++)Part(Canvas,K*(5.6+I*.502),.762,.096,.092,4.25,.011,0xCCAE83);
        Part(Oxide,K*8.87,-3.97,1.287,.343,.337,.092,Teal);
        const auto LampBase=P+FVector(K*8.87,-3.97,1.314);
        Rooms.Rod(Zinc,LampBase,LampBase+Lift(.451),.037,.031,7,Ink(0x997045));
        Lit.Rod(Glass,LampBase+Lift(.347),LampBase+Lift(.659),.241,.14,9,Ink(0xFFD59C));
        for(double End:{-1.,1.})for(int I=0;I<4;I++)for(int J=0;J<2;J++){
            if(!J&&!I)continue;
            const double X=K*(1.281+2.629*I),Z=1.712+3.19*J;
            Box(Concrete,X,End*5.621,Z,2.176,.189,1.861,BirchPaint);
            Box(Glass,X,End*5.734,Z,2.031,.066,1.703,0x34404A);
            if((I+J+(End>0?1:0))%3==0)
                Lit.Box(Glass,P+FVector(X,End*5.777,Z),{1.963,.021,1.671},Ink(0xEAAE76));
            Box(Board,X,End*5.791,Z,.082,.041,1.734,BirchPaint);
            Box(Board,X,End*5.789,Z+.477,2.084,.062,.071,BirchPaint);
            Snow.Box(Ice,P+FVector(X,End*5.758,Z-.842),{2.193,.379,.114},Ink(0xD4E1E9));
        }
    }
    Part(Board,0,-4.89,1.142,7.73,1.01,2.21,0x6B4E3D);
    for(int I=-4;I<=4;I++)for(int J=0;J<4;J++){
        Part(Board,.839*I,-4.367,.412+J*.503,.785,.058,.452,0x8C6C54);
        Part(Zinc,.839*I,-4.31,.412+J*.503,.236,.036,.096,0xB49E73);
    }
    Part(Board,3.44,2,.491,1.15,3.54,.95,0x7C4F35);
    Part(Board,3.44,2,1.028,1.294,3.637,.113,0xB98F65);
    Part(Paper,3.2,2.481,1.109,.38,.554,.044,0xE2DABF);
    const auto Bell=P+FVector(3.128,1.796,1.083);
    Rooms.Rod(Zinc,Bell,Bell+Lift(.106),.103,.054,8,Ink(0xAE9F75));
    Rooms.Rod(Zinc,Bell+Lift(.103),Bell+Lift(.144),.018,.032,7,Ink(0x65594D));
    Part(Oxide,0,-4.219,2.578,5.451,.074,.422,Teal);
    StreetType(Rooms,TEXT("ДЕЖУРНАЯ  24 ЧАСА"),P+FVector(0,-4.16,2.578),5.231,.231,1.,0xEEE3C5);
    Emit(Shell)->SetCullDistance(52300.f);Emit(Rooms)->SetCullDistance(8530.f);
    WindowGlow.Add(CityLightMesh(Lit,36000.f));
    auto* Caps=Emit(Snow);Caps->SetCastShadow(false);Caps->SetCullDistance(16700.f);Icicles.Add(Caps);
    QuarterProps.Inn=TownInteriorLight(P+FVector(0.,1.857,2.761),112.f,920.f);
}

void BreakersYard(){
    FBatch B;
    const auto P=Foot(-421.,1016.);
    B.Box(Board,P+Lift(.514),{4.42,1.18,1.207},Ink(0x754F39));
    B.Box(Zinc,P+Lift(1.151),{4.516,1.278,.121},Ink(0x929683));
    B.Box(Oxide,P+FVector(0,4.71,1.098),{7.55,.18,2.631},Ink(0x4E6561));
    for(int I=-14;I<15;I++)B.Box(Zinc,P+FVector(I*.263,4.61,1.098),{.051,.071,2.616},Ink(0x49605C));
    for(double Side:{-1.,1.}){
        const auto Q=P+FVector(5.*Side,1.67,.147);
        for(double K:{-1.,1.}){
            const auto Stake=P+FVector(Side*2.091,K*.456,0);
            B.Rod(Rust,Stake,Stake+Lift(3.347),.067,.067,5,Ink(0x494D49));
        }
        for(int J=-2;J<=2;J++)for(int I=0;I<2+(J+2)%3;I++)
            WorkshopWheel(B,Q+FVector(.615*Side,J*1.13,.217*I-.073+.037*J),I==1);
        // Stripped bodies rest on trestles. Hollow window apertures, rims
        // and rusted panels make them distinct from the intact road fleet.
        for(int I=0;I<2;I++){
            const auto R=Q+FVector(-.181*Side,-.441,I*1.31);
            const auto Body=Ink(I?0x784536:0x456071);
            B.Box(Rust,R+Lift(.341),{1.636,4.16,.403},Body);
            B.Box(Rust,R+FVector(0,.042,1.157),{1.351,2.012,.079},Body);
            for(double K:{-1.,1.}){
                B.Box(Concrete,R+FVector(0,1.378*K,.061),{1.412,.305,.392},Ink(0x706D60));
                for(double End:{-1.,1.}){
                    B.Rod(Rust,R+FVector(K*.773,1.403*End,.517),R+FVector(K*.643,End*.95,1.151),.067,.052,4,Body);
                    B.Box(Zinc,R+FVector(K*.682,End*2.078,.294),{.276,.116,.22},Ink(0x472F25));
                }
            }
        }
        WorkshopWheel(B,P+FVector(Side*1.446,.056,1.217),true);
    }
    B.Box(Rust,P+Lift(3.29),{5.112,2.036,.138},Ink(0x814537));
    B.Box(Oxide,P+FVector(0,-.86,2.929),{4.869,.117,.66},Ink(0x783E31));
    StreetType(B,TEXT("АВТОРАЗБОР"),P+FVector(0,-.931,2.924),4.617,.383,-1.,0xF0D8B0);
    for(int I=0;I<4;I++)B.Box(Board,P+FVector(.034*I,0.,1.245+.069*I),{1.618,.374,.062},Ink(I%2?0xAA845C:0x8C6943),.119*I);
    Emit(B)->SetCullDistance(24900.f);
}

void CityLookout(){
    FBatch Frame;
    const auto Timber=Ink(0x735640),RailColour=Ink(0x49635D);
    auto StairPoint=[](double X,double T){
        return Foot(386.+X,79.-10.*T,.09+4.4*T);
    };
    for(int I=0;I<26;I++){
        const auto Top=StairPoint(0,(I+.5)/26.);
        Frame.Box(Board,Top-Lift(.094),{2.19,.392,.188},Ink(I%2?0x7F6349:0x7A5F45));
        Frame.Box(Zinc,Top+FVector(0,.181,-.017),{2.13,.034,.049},Ink(0x949481));
    }
    const auto Deck=Foot(386.,66.,4.49);
    for(int I=-12;I<=12;I++)Frame.Box(Board,Deck+FVector(I*.309,0,-.071),{.301,6.11,.142},Timber);
    auto Railing=[&](FVector A,FVector B,int Segments){
        for(int I=0;I<=Segments;I++){
            const auto Base=FMath::Lerp(A,B,I/double(Segments));
            Frame.Rod(Wood,Foot(Base.X,Base.Y,-.16),Base+Lift(1.163),.105,.073,5,Timber);
        }
        for(double Z:{-.217,.498,1.113})
            Frame.Rod(Board,A+Lift(Z),B+Lift(Z),.072,.072,4,RailColour);
    };
    for(double K:{-1.,1.}){
        const auto Post=Foot(386.+K*.744,79.18);
        Frame.Rod(Oxide,Post-Lift(.053),Post+Lift(.704),.083,.076,8,RailColour);
        Frame.Rod(Paper,Post+Lift(.526),Post+Lift(.617),.082,.08,8,Ink(0xD6CEAC));
        for(int I=0;I<5;I++)Railing(StairPoint(K*1.1,I*.2),StairPoint(K*1.1,(I+1)*.2),1);
        Railing(Deck+FVector(K*3.84,3,0),Deck+FVector(K*3.84,-3,0),4);
        Railing(Deck+FVector(K*3.84,3,0),Deck+FVector(K*1.1,3,0),2);
        for(double Y:{-2.9,2.9}){
            const auto Edge=Deck+FVector(K*3.84,Y,0);
            Frame.Rod(Board,Edge-Lift(.236),Edge+FVector(-K*3.831,0,-3.841),.111,.111,4,Timber);
        }
    }
    Railing(Deck+FVector(-3.84,-3,0),Deck+FVector(3.84,-3,0),5);
    const auto Plate=StairPoint(1.486,.07)+Lift(1.16);
    Frame.Rod(Wood,Foot(Plate.X,Plate.Y),Plate,.064,.064,5,Timber);
    Frame.Box(Oxide,Plate,{1.224,.134,.637},RailColour);
    StreetType(Frame,TEXT("ОБЗОР"),Plate+FVector(0,.079,0),1.069,.219,1.,0xEADDBB);
    Emit(Frame)->SetCullDistance(29800.f);
}
