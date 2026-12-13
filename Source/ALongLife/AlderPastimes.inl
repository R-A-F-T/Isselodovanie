// Included in FAlderScenery. All geometry is built once. A rally moves only the
// ball, two rackets and the opponent. The rules own contact and scoring.
struct FPastimeRig {
    struct FStamp {
        UProceduralMeshComponent* Shape=nullptr;
        double Expiry=0.;
    };
    struct FWalker {
        FString Id;
        double X=0.,Z=0.,Side=1.,Seen=-1.;
    };
    FVector Bath=FVector::ZeroVector, Court=FVector::ZeroVector;
    UProceduralMeshComponent *Ladle=nullptr,*Bucket=nullptr,*Shower=nullptr,*Pour=nullptr;
    UProceduralMeshComponent *Ball=nullptr,*BallShadow=nullptr,*NearBat=nullptr,*FarBat=nullptr;
    UProceduralMeshComponent *Opponent=nullptr,*BoardReturn=nullptr,*BotArm=nullptr;
    UProceduralMeshComponent *Door=nullptr,*Mercury=nullptr;
    UPointLightComponent *Stove=nullptr,*Lampshade=nullptr,*PorchLamp=nullptr;
    TArray<UProceduralMeshComponent*> Steam,DoorMist;
    TArray<FStamp> Stamps;
    FWalker Walkers[4];
    int NextStamp=0;
    double Open=0.,Release=-10.,LastStep=-1.,HoldUntil=-1.;
    bool bStored=false,bNearBath=false;
} Leisure;

void ResetPastimes(){ Leisure=FPastimeRig{}; }

void PastimeProp(const FSite& S, FBatch& Static)
{
    const FVector P(S.P.X,S.P.Y,SurfaceHeight(S.P.X,S.P.Y));
    auto& L=Leisure;
    FBatch Interior;
    FBatch* Target=&Static;
    auto Block=[&](int Mat,double X,double Y,double H,double W,double D,double Z,uint32 RGB){
        Target->Box(Mat,P+FVector(X,Y,H),FVector(W,D,Z),Ink(RGB));
    };
    auto Moving=[&](const FBatch& B){
        auto* Mesh=Emit(B,nullptr,P);Mesh->SetCastShadow(false);Mesh->SetHiddenInGame(true);
        return Mesh;
    };
    if(S.Kind==TEXT("tennis")){
        L.Court=P;
        // Slabs with narrow expansion joints and a recess under the steel frame.
        for(int I=-3;I<=3;I++)for(int J=-2;J<=2;J++)
            Block(Concrete,I*.815,J*.81,-.039,.807,.802,.10,(I+J)%2?0x91968F:0x898D84);
        Block(Canvas,0,0,.733,2.74,1.525,.054,0x195954);
        for(double K:{-1.,1.}){
            Block(Paper,K*1.35,0,.761,.02,1.525,.003,0xEEE9D9);
            Block(Paper,0,K*.748,.761,2.74,.02,.003,0xEEE9D9);
            Block(Oxide,0,K*.723,.672,2.70,.049,.071,0x183835);
            Block(Zinc,0,K*.758,.716,2.735,.015,.022,0x6C8078);
            Block(Zinc,0,K*.812,.821,.018,.018,.22,0x4C5357);
            Block(Zinc,0,K*.75,.694,.041,.19,.018,0x434746);
            for(double J:{-1.,1.}){
                const FVector Toe=P+FVector(1.065*K,J*.596,.081);
                const FVector Knee=P+FVector(1.065*K,J*.596,.64);
                Static.Rod(Oxide,Toe,Knee,.035,.035,10,Ink(0x293838));
                Static.Rod(Zinc,Toe+Lift(.18),Knee+FVector(-.41*K,0,0),.014,.014,7,Ink(0x788782));
                Static.Rod(Zinc,Knee-Lift(.38),Knee+FVector(0,-.29*J,0),.013,.013,7,Ink(0x516863));
                Static.Rod(Canvas,Toe-Lift(.07),Toe,.055,.041,10,Ink(0x222D2E));
                for(int I=0;I<5;I++)Static.Blob(Zinc,P+FVector((1.25-I*.25)*K,.75*J,.675),
                    FVector(.006,.005,.006),Ink(0xBAC3BC),6,4,0.);
            }
            Block(Oxide,K*1.065,0,.26,.048,1.22,.04,0x3D4844);
        }
        Block(Paper,0,0,.762,2.74,.005,.002,0xEEE9D9);
        // Keep the net transparent from a low camera and expose the tape.
        for(int I=-29;I<=29;++I)Block(Canvas,0,I*.028,.835,.005,.003,.15,0x252A28);
        for(int I=0;I<6;++I)Block(Canvas,0,0,.775+I*.024,.005,1.62,.003,0x252A28);
        Block(Canvas,0,0,.907,.011,1.65,.011,0xFAEED9);
        FBatch Ball;
        Ball.Blob(Paper,FVector::ZeroVector,FVector(.021,.021,.021),Ink(0xFFAF24),16,9,0);
        // Tiny manufacturer's marks on the two hemispheres make spin legible.
        for(double K:{-1.,1.}){
            Ball.Blob(Canvas,FVector(K*.020,0,.002),FVector(.0015,.005,.003),Ink(0x613618),8,4,0);
            Ball.Blob(Canvas,FVector(.002,.020*K,0),FVector(.004,.0015,.003),Ink(0x965227),8,4,0);
        }
        L.Ball=Moving(Ball);
        FBatch Shade;
        Shade.Blob(Canvas,FVector::ZeroVector,FVector(.027,.024,.001),Ink(0x102422),10,3,0);
        L.BallShadow=Moving(Shade);
        if(auto* Fade=VapourMaterial())L.BallShadow->SetMaterial(Canvas,Fade);
        auto Racket=[&](uint32 RGB){
            FBatch B;
            // Plywood rim, double-sided rubber, flared grip, inlaid stripe and cap.
            B.Rod(Board,FVector(0,0,-.069),FVector(0,0,.034),.016,.011,12,Ink(0xB68D61));
            B.Rod(Board,FVector(0,0,.034),FVector(0,0,.087),.011,.023,12,Ink(0xC19B66));
            B.Blob(Board,FVector(0,0,.14),FVector(.008,.081,.093),Ink(0xECD5A0),20,12,0);
            for(double K:{-1.,1.}){
                B.Blob(Canvas,FVector(K*.007,0,.14),FVector(.004,.079,.09),Ink(K>0.?RGB:0x242827),20,12,0);
                B.Box(Canvas,FVector(.014*K,0,-.017),FVector(.004,.008,.105),Ink(0x263244));
                B.Box(Paper,FVector(.016*K,0,-.021),FVector(.002,.002,.091),Ink(0xC5C6B9));
            }
            B.Rod(Canvas,FVector(0,0,-.072),FVector(0,0,-.069),.016,.016,12,Ink(0x282E33));
            return Moving(B);
        };
        L.NearBat=Racket(0xCE352E);L.FarBat=Racket(0xB4221D);
        FBatch Panel;
        Panel.Box(Board,FVector::ZeroVector,FVector(.05,2.16,.94),Ink(0x23474D));
        for(double K:{-.445,.445})Panel.Box(Paper,FVector(-.028,0,K),FVector(.008,2.16,.02),Ink(0xECE8D4));
        L.BoardReturn=Moving(Panel);
        L.BoardReturn->SetRelativeLocation(Unreal(P+FVector(1.405,0,1.24))*100.);
        // Lightweight training partner facing west with an articulated forearm.
        FBatch Bot;
        const FLinearColor Track=Ink(0x273342),Shirt=Ink(0x447F89),Skin=Ink(0xC28D69);
        for(double K:{-.16,.16}){
            Bot.Rod(Canvas,FVector(0,K,.11),FVector(-.11,K,.5),.05,.072,8,Track);
            Bot.Rod(Canvas,FVector(-.11,K,.5),FVector(.02,K*.59,.91),.072,.104,8,Track);
            Bot.Blob(Paper,FVector(-.065,K,.071),FVector(.136,.068,.064),Ink(0xD8D5C9));
        }
        Bot.Blob(Canvas,FVector(-.042,0,1.11),FVector(.154,.239,.36),Shirt);
        Bot.Rod(Paper,FVector(-.09,0,1.36),FVector(-.10,0,1.52),.08,.068,8,Skin);
        Bot.Blob(Paper,FVector(-.12,0,1.58),FVector(.114,.1,.132),Skin,10,7,.01);
        Bot.Blob(Canvas,FVector(-.12,0,1.675),FVector(.127,.109,.065),Track);
        Bot.Box(Canvas,FVector(-.25,0,1.65),FVector(.13,.176,.015),Track);
        for(double Y:{-.046,.046})Bot.Blob(Canvas,FVector(-.224,Y,1.59),FVector(.011,.009,.009),Track);
        Bot.Rod(Canvas,FVector(-.08,.175,1.33),FVector(.03,.31,1.05),.09,.064,8,Shirt);
        Bot.Rod(Paper,FVector(.03,.31,1.05),FVector(-.17,.23,.96),.052,.043,8,Skin);
        Bot.Rod(Canvas,FVector(-.08,-.175,1.33),FVector(-.25,-.22,1.13),.089,.066,8,Shirt);
        L.Opponent=Moving(Bot);
        FBatch Arm;
        Arm.Rod(Paper,FVector::ZeroVector,FVector(0,0,1),.055,.042,8,Skin);
        L.BotArm=Moving(Arm);
        return;
    }
    if(S.Kind!=TEXT("banya"))return;
    L.Bath=P;
    // The veranda opens to the south. The two aligned openings lead from
    // the changing room with a tipping bucket to the hot room.
    Block(Concrete,0,.43,-.11,5.87,4.59,.23,0x6B685F);
    for(int I=0;I<12;++I){
        const double H=.11+.22*I;
        const uint32 C=I%3?0xA77B51:0xAC8459;
        Block(Wood,0,-1.78,H,5.8,.18,.217,C);
        for(double K:{-1.,1.}){
            // The changing room adjoins the indoor end of the swimming lane.
            if(K<0.||I>=10)Block(Wood,K*2.81,.43,H,.18,4.42,.217,C);
            else{
                Block(Wood,2.81,-.44,H,.18,2.68,.217,C);
                Block(Wood,2.81,2.45,H,.18,.38,.217,C);
            }
            Block(Wood,K*1.80,2.64,H,2.20,.18,.217,C);
            Block(Board,K*1.80,.80,H,2.20,.12,.217,0xAB8159);
        }
    }
    for(double Y:{2.64,.8}){
        Block(Board,0,Y,2.41,1.41,.2,.46,0x845D3E);
        for(double K:{-.7,.7})Block(Board,K,Y,1.11,.075,.216,2.22,0x735336);
    }
    BuildEstate(P,Static);
    Block(Board,0,2.78,2.4,1.7,.09,.38,0x4E392B);
    Inscription(TEXT("БАНЯ"),P+FVector(0,2.835,2.40),FRotator(0,180,0),22);
    // A raised duckboard and a pair of white chevrons frame
    // the entrance even when a fallback font has no Cyrillic glyphs.
    for(int I=0;I<9;++I)Block(Board,0,2.84+.131*I,.015,1.54,.12,.028,I%2?0xA77847:0x98633D);
    for(double K:{-1.,1.}){
        const FVector Centre=P+FVector(K*1.12,2.75,1.51);
        for(double End:{-.11,.11})Static.Rod(Paper,Centre+FVector(.07*K,0,End),Centre-FVector(.08*K,0,0),.018,.018,6,Ink(0xEAE6C6));
        Block(Board,K*.76,2.76,1.07,.095,.086,2.12,0x2F5A4A);
    }
    Block(Zinc,.94,2.86,2.18,.06,.33,.06,0x393F36);
    Static.Rod(Glass,P+FVector(.94,2.99,1.96),P+FVector(.94,2.99,2.17),.069,.069,8,Ink(0xFFE7AF));
    Static.Rod(Oxide,P+FVector(.94,2.99,2.12),P+FVector(.94,2.99,2.22),.15,.048,10,Ink(0x354A40));
    Target=&Interior;
    for(int I=0;I<29;++I)
        Block(Board,-2.8+I*.2,.43,.018,.197,4.68,.026,I%3?0x967351:0x9E7C57);
    // Slides on the cooler side of the partition, clear of the stove shelf.
    Block(Oxide,.71,.99,2.24,2.99,.062,.047,0x393531);
    FBatch Door;
    for(int I=-4;I<=4;++I)
        Door.Box(Board,FVector(I*.158,0,1.09),FVector(.156,.063,2.09),Ink(I%2?0xA37444:0xB1814C));
    for(double Y:{-.038,.038}){
        for(double H:{.25,1.94})Door.Box(Board,FVector(0,Y,H),FVector(1.37,.032,.118),Ink(0x6E452A));
        for(double H:{.95,1.25})Door.Box(Wood,FVector(-.49,2.*Y,H),FVector(.044,.12,.044),Ink(0x613B23));
        Door.Rod(Board,FVector(-.49,3.*Y,.95),FVector(-.49,3.*Y,1.25),.025,.025,8,Ink(0xE3BF85));
    }
    for(double K:{-.46,.46}){
        Door.Box(Oxide,FVector(K,0,2.125),FVector(.065,.025,.22),Ink(0x433D2F));
        Door.Rod(Zinc,FVector(K,-.03,2.235),FVector(K,.03,2.235),.06,.06,10,Ink(0x646157));
    }
    L.Door=Moving(Door);
    L.Door->SetRelativeLocation(Unreal(P+FVector(0,.99,0))*100.);L.Door->SetHiddenInGame(false);
    // Red column and etched marks on a pale wood-backed thermometer.
    Block(Wood,.62,-1.642,1.55,.254,.067,.694,0x664127);
    Block(Paper,.62,-1.604,1.55,.211,.014,.657,0xE8D8B2);
    for(int I=0;I<=10;++I)Block(Oxide,.665,-1.594,1.32+.049*I,I%5?.046:.086,.009,.009,I>7?0xA34C36:0x4D392D);
    Block(Glass,.581,-1.59,1.55,.027,.014,.552,0x8B735B);
    Interior.Blob(Rust,P+FVector(.581,-1.568,1.288),FVector(.033,.019,.033),Ink(0xCA3425));
    FBatch Gauge;
    Gauge.Box(Rust,FVector(0,0,.255),FVector(.021,.012,.51),Ink(0xCA3425));
    L.Mercury=Moving(Gauge);
    L.Mercury->SetRelativeLocation(Unreal(P+FVector(.581,-1.574,1.29))*100.);
    L.Mercury->SetRelativeScale3D(FVector(1.,1.,.63));L.Mercury->SetHiddenInGame(false);
    // Slatted bench, pegs, hanging towels, birch whisk.
    auto Bench=[&](double X,double Y,double W,double Depth,double Height){
        for(int I=0;I<5;++I)Block(Board,X+W*(I-2)/5,Y,Height-.024,W/5-.009,Depth,.048,0xCEA878);
        for(double K:{-.38,.38}){
            Block(Board,X,Y+K*Depth,Height-.091,W,.072,.10,0x946943);
            for(double J:{-.35,.35})Block(Wood,X+J*W,Y+K*Depth,Height*.5-.025,.065,.065,Height-.05,0x815E3D);
        }
    };
    Bench(-2.31,-.42,.74,2.02,.56);
    // Enamel tea mugs and a battered metal flask on a shelf above the bench.
    Block(Board,-1.68,2.396,1.01,1.41,.295,.042,0xC89C67);
    for(int I=0;I<2;++I){
        const FVector Cup=P+FVector(-1.85+I*.34,2.36,1.033);
        const FLinearColor Enamel=Ink(I?0xC9D9CB:0xEBE1C5);
        Interior.Rod(Paper,Cup,Cup+Lift(.094),.047,.054,12,Enamel);
        Interior.Rod(Oxide,Cup+Lift(.094),Cup+Lift(.098),.056,.056,12,Ink(0x224650));
        Interior.Rod(Glass,Cup+Lift(.098),Cup+Lift(.101),.05,.05,12,Ink(0x5E311B));
        for(double H:{.027,.081})Interior.Rod(Paper,Cup+FVector(.045,0,H),Cup+FVector(.085,0,H),.006,.006,6,Enamel);
        Interior.Rod(Paper,Cup+FVector(.085,0,.027),Cup+FVector(.085,0,.081),.006,.006,6,Enamel);
    }
    const FVector Flask=P+FVector(-1.165,2.378,1.033);
    Interior.Rod(Zinc,Flask,Flask+Lift(.31),.068,.068,12,Ink(0xA7A49B));
    Interior.Rod(Oxide,Flask+Lift(.31),Flask+Lift(.387),.057,.054,12,Ink(0x456754));
    for(double K:{-2.22,-1.1})Block(Wood,K,2.483,.94,.06,.115,.118,0x7F522E);
    for(int I=0;I<4;++I)Block(Board,-2.67,-.42,.89+.18*I,.053,2.02,.149,0xBC945D);
    for(int I=0;I<3;++I){
        Block(Board,-.93-.29*I,1.02,1.84,.052,.23,.055,0xCCA172);
        if(I==0)Block(Canvas,-.93,1.071,1.39,.31,.053,.82,0x497B84);
    }
    for(int I=-3;I<=3;++I){
        Static.Rod(Bark,P+FVector(-1.41,1.06,1.81),P+FVector(-1.41+.043*I,1.12,1.44),.008,.005,5,Hue(Bark));
        Static.Blob(Needles,P+FVector(-1.41+.043*I,1.12,1.40),FVector(.06,.046,.105),Hue(Needles,.8f+.03f*I));
    }
    Block(Oxide,2.07,-.77,.495,1.02,1.16,.93,0x393631);
    Block(Rust,1.55,-.77,.44,.038,.64,.48,0x241D19);
    for(int I=-2;I<=2;++I)Block(Glass,1.525,-.77+.11*I,.41,.018,.078,.20+.05*(I%2),0xFE913D);
    for(int I=0;I<4;++I)for(int J=0;J<5;++J)
        Static.Blob(Rock,P+FVector(1.71+I*.23,-1.22+J*.22,.98),FVector(.15,.128,.09+.015*((I+J)%3)),Hue(Rock,.44f+.09f*((I+2*J)%3)));
    Static.Rod(Oxide,P+FVector(2.36,-1.,.94),P+FVector(2.36,-1.,2.25),.12,.12,12,Ink(0x393739));
    Static.Rod(Oxide,P+FVector(2.36,-1.,2.25),P+FVector(2.36,-2.41,2.25),.12,.12,12,Ink(0x393739));
    Static.Rod(Oxide,P+FVector(2.36,-2.41,2.15),P+FVector(2.36,-2.41,6.99),.12,.12,12,Ink(0x393739));
    Static.Rod(Zinc,P+FVector(2.36,-2.41,6.97),P+FVector(2.36,-2.41,7.10),.24,.035,12,Ink(0x736D61));
    Block(Board,1.89,.68,1.06,1.22,.27,.055,0xC59A61);
    Block(Glass,-.35,-1.63,2.03,.39,.14,.27,0xF5C579);
    for(int I=-2;I<=2;++I)Block(Board,-.35+.08*I,-1.535,2.03,.025,.038,.38,0x93643F);
    auto Light=[&](FVector Position,float Radius,uint32 Tint){
        auto* C=Make<UPointLightComponent>();C->SetRelativeLocation(Unreal(P+Position)*100.);
        C->SetAttenuationRadius(Radius);C->SetIntensityUnits(ELightUnits::Candelas);
        C->SetCastShadows(false);C->SetLightColor(Ink(Tint));C->SetVisibility(false);return C;
    };
    L.Stove=Light(FVector(1.32,-.77,.62),189.f,0xFF732D);
    L.Lampshade=Light(FVector(-.35,-1.33,2.00),420.f,0xFFD19A);
    L.Lampshade->SetIntensity(22.f);
    L.PorchLamp=Light(FVector(.94,3.,1.92),326.f,0xFFD080);
    L.PorchLamp->SetIntensity(10.f);
    FBatch Ladle;
    Ladle.Rod(Board,FVector::ZeroVector,FVector(0,0,.125),.083,.095,12,Ink(0xAC7849));
    Ladle.Rod(Water,FVector(0,0,.124),FVector(0,0,.127),.084,.084,12,Hue(Water));
    Ladle.Rod(Board,FVector(0,0,.10),FVector(-.42,0,.16),.024,.018,8,Ink(0xBE955A));
    L.Ladle=Moving(Ladle);L.Ladle->SetRelativeLocation(Unreal(P+FVector(1.94,.52,1.09))*100.);
    L.Ladle->SetHiddenInGame(false);
    FBatch Bucket;
    Bucket.Rod(Board,FVector(0,0,-.205),FVector(0,0,.19),.19,.233,14,Ink(0xAB7746));
    Bucket.Rod(Water,FVector(0,0,.19),FVector(0,0,.194),.217,.217,14,Hue(Water));
    for(double K:{-.135,.13})Bucket.Rod(Zinc,FVector(0,0,K),FVector(0,0,K+.022),.218+.11*K,.22+.11*K,14,Hue(Zinc,.74));
    L.Bucket=Moving(Bucket);
    L.Bucket->SetRelativeLocation(Unreal(P+FVector(1.85,1.70,2.30))*100.);L.Bucket->SetHiddenInGame(false);
    for(double K:{-.25,.25})Block(Wood,1.85+K,1.70,2.47,.05,.07,.45,0x785334);
    Static.Rod(Board,P+FVector(2.13,1.7,2.28),P+FVector(2.13,1.7,1.33),.011,.011,6,Ink(0xDDB97C));
    // The global weather palette adds snow to upward-facing surfaces. Inside
    // the heated room the original dry materials stay in place year-round.
    auto* Furniture=Emit(Interior);
    if(auto* DryWood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Timber.M_Alder_Timber"),nullptr,LOAD_NoWarn)){
        Furniture->SetMaterial(Wood,DryWood);Furniture->SetMaterial(Board,DryWood);
        L.Ladle->SetMaterial(Board,DryWood);L.Bucket->SetMaterial(Board,DryWood);
        L.Door->SetMaterial(Wood,DryWood);L.Door->SetMaterial(Board,DryWood);
    }
    if(auto* DrySteel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Steel.M_Alder_Steel"),nullptr,LOAD_NoWarn))
        Furniture->SetMaterial(Oxide,DrySteel);
    FBatch Waterfall,Stream;
    for(int I=0;I<18;++I){
        const double A=I*2.*PI/18;
        Waterfall.Rod(Foam,FVector(.15*FMath::Cos(A),.15*FMath::Sin(A),0),
            FVector(.32*FMath::Cos(A),.32*FMath::Sin(A),-.83-.055*(I%4)),.012,.006,5,Ink(0xAED3DD));
    }
    Stream.Rod(Water,FVector::ZeroVector,FVector(-.025,.01,-.36),.022,.013,6,Ink(0x9BB8BD));
    L.Shower=Moving(Waterfall);L.Pour=Moving(Stream);
    auto* Mist=VapourMaterial();
    for(int I=0;I<9;++I){
        FBatch Puff;
        if(Mist)Puff.Blob(Foam,FVector::ZeroVector,FVector(.48,.39,.35),FLinearColor(.97f,.92f,.86f,.85f),10,6,.16f,I*.8f);
        else Puff.Rod(Foam,FVector::ZeroVector,FVector(.05,.01,.14),.008,.002,5,Hue(Foam));
        auto* Mesh=Moving(Puff);
        if(Mist)Mesh->SetMaterial(Foam,Mist);
        if(I<6)L.Steam.Add(Mesh);else L.DoorMist.Add(Mesh);
    }
    // Small fixed pool, shared by everyone. No particle simulation or decals.
    FBatch Sole;
    Sole.Blob(Canvas,FVector(0,-.035,0),FVector(.053,.081,.002),Ink(0x32281C),8,3,0);
    Sole.Blob(Canvas,FVector(0,.081,0),FVector(.043,.047,.002),Ink(0x32281C),8,3,0);
    for(int I=0;I<18;++I){
        auto* Mark=Moving(Sole);
        if(Mist)Mark->SetMaterial(Canvas,Mist);
        L.Stamps.Add(FPastimeRig::FStamp{Mark,0.});
    }
}

void UpdateBathTraffic(const JPtr& State,double Time,double SteamAge)
{
    auto& L=Leisure;
    const double Dt=FMath::Clamp(Time-L.LastStep,0.,.25);
    L.LastStep=Time;
    bool AtDoor=false,InDoor=false;
    auto Visit=[&](const JPtr& Person){
        const auto PlayerData=Obj(Person,TEXT("player"));
        if(!PlayerData||Flag(PlayerData,TEXT("upstairs"))||Flag(PlayerData,TEXT("swimming"))||!Str(Obj(Person,TEXT("drive")),TEXT("id")).IsEmpty())return;
        const double X=Num(PlayerData,TEXT("x"))-L.Bath.X,Z=Num(PlayerData,TEXT("z"))-L.Bath.Y;
        const double Depth=FMath::Abs(Z-.99);
        AtDoor=AtDoor||(FMath::Abs(X)<1.07&&Depth<1.63);
        InDoor=InDoor||(FMath::Abs(X)<.76&&Depth<.48);
        const auto BathState=Obj(Person,TEXT("bath"));
        if(Num(BathState,TEXT("wetFeet"))<=0.||Flag(BathState,TEXT("seated"))||
           FMath::Abs(X)>2.57||Z< -1.55||Z>2.42)return;
        const FString Id=Str(PlayerData,TEXT("id"));
        auto* Walker=&L.Walkers[0];
        for(auto& Entry:L.Walkers){
            if(Entry.Id==Id){Walker=&Entry;break;}
            if(Entry.Seen<Walker->Seen)Walker=&Entry;
        }
        if(Walker->Id!=Id||Time-Walker->Seen>.7){
            Walker->Id=Id;Walker->X=X;Walker->Z=Z;Walker->Seen=Time;return;
        }
        Walker->Seen=Time;
        const double DX=X-Walker->X,DZ=Z-Walker->Z,Travel=FMath::Sqrt(DX*DX+DZ*DZ);
        if(Travel<.39)return;
        Walker->X=X;Walker->Z=Z;
        if(Travel>1.3)return;
        Walker->Side*=-1.;
        const double Shift=.103*Walker->Side/Travel;
        auto& Stamp=L.Stamps[L.NextStamp];
        L.NextStamp=(L.NextStamp+1)%L.Stamps.Num();
        Stamp.Expiry=Time+5.;
        Stamp.Shape->SetRelativeLocation(Unreal(L.Bath+FVector(X-DZ*Shift,Z+DX*Shift,.036))*100.);
        Stamp.Shape->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ)),0));
        Stamp.Shape->SetHiddenInGame(false);
    };
    Visit(State);
    for(const auto& FriendData:Array(State,TEXT("friends")))Visit(FriendData->AsObject());
    for(auto& Stamp:L.Stamps){
        if(Stamp.Expiry<=0.)continue;
        if(Time>=Stamp.Expiry){Stamp.Shape->SetHiddenInGame(true);Stamp.Expiry=0.;continue;}
        const double Size=Ease(0.,2.8,Stamp.Expiry-Time);
        Stamp.Shape->SetRelativeScale3D(FVector(Size,Size,1.));
    }
    // Everyone sees the same open passage. Never close it across a player
    // even if an arriving network snapshot skips a few animation frames.
    if(AtDoor)L.HoldUntil=Time+.45;
    if(Time<L.HoldUntil){
        if(L.Open<.01&&Time-L.Release>1.8)L.Release=Time;
        L.Open=InDoor?1.:FMath::Min(1.,L.Open+Dt*5.7);
    }else L.Open=FMath::Max(0.,L.Open-Dt*1.6);
    const double Slide=Ease(0.,1.,L.Open);
    L.Door->SetRelativeLocation(Unreal(L.Bath+FVector(1.48*Slide,.99,0))*100.);
    const double Heat=.63+.30*Ease(.0,.95,SteamAge)*(1.-Ease(1.,10.,SteamAge))-.09*Slide;
    L.Mercury->SetRelativeScale3D(FVector(1.,1.,Heat));
    for(int I=0;I<L.DoorMist.Num();++I){
        const double A=Time-L.Release-.13*I-.12;
        auto* Cloud=L.DoorMist[I];
        Cloud->SetHiddenInGame(A<0.||A>=1.94);
        if(A<0.||A>=1.94)continue;
        const double Radius=Heat*Ease(0.,.43,A)*(1.-Ease(.85,1.94,A));
        Cloud->SetRelativeScale3D(FVector(Radius*1.14,Radius,Radius*.76));
        Cloud->SetRelativeLocation(Unreal(L.Bath+FVector(-.35+.32*I,.89+.61*A,1.59+.35*A+.08*I))*100.);
    }
}

void UpdatePastimes(const JPtr& State,float /*Dt*/)
{
    auto& L=Leisure;
    const auto PlayerState=Obj(State,TEXT("player"));
    const FVector2D Position(Num(PlayerState,TEXT("x")),Num(PlayerState,TEXT("z")));
    const bool NearBath=(Position-FVector2D(L.Bath.X,L.Bath.Y)).SizeSquared()<625.;
    if(L.Stove&&(NearBath||L.bNearBath)){
        const auto BathState=Obj(State,TEXT("bath"));
        const double Time=Num(State,TEXT("elapsed")),Age=NearBath?10.-Num(BathState,TEXT("steam")):10.;
        const double Cold=NearBath?2.-Num(BathState,TEXT("wet")):2.;
        if(NearBath!=L.bNearBath){
            L.Stove->SetVisibility(NearBath);L.Lampshade->SetVisibility(NearBath);L.PorchLamp->SetVisibility(NearBath);
            L.bNearBath=NearBath;
        }
        UpdateBathTraffic(State,Time,Age);
        if(NearBath)L.Stove->SetIntensity(7.f+1.6f*float(FMath::Sin(Time*13.)+.46*FMath::Cos(Time*17.)));
        const double Tip=FMath::Sin(PI*FMath::Clamp(Cold/.95,0.,1.));
        L.Bucket->SetRelativeRotation(FRotator(Tip*127.,0,0));
        L.Shower->SetHiddenInGame(Cold<.20||Cold>.95);
        if(Cold<=.95)L.Shower->SetRelativeLocation(Unreal(L.Bath+FVector(1.85,1.7,2.12-2.7*FMath::Max(0.,Cold-.38)))*100.);
        const double Raise=FMath::Sin(PI*FMath::Clamp(Age/1.05,0.,1.));
        L.Ladle->SetRelativeLocation(Unreal(L.Bath+FVector(1.94,.52-1.10*Raise,1.09+.36*Raise))*100.);
        L.Ladle->SetRelativeRotation(FRotator(0,0,106.*Raise));
        L.Pour->SetHiddenInGame(Age<.34||Age>.73);
        if(Age<=.73)L.Pour->SetRelativeLocation(Unreal(L.Bath+FVector(1.83,.52-1.1*Raise,1.42))*100.);
        for(int I=0;I<L.Steam.Num();++I){
            auto* Cloud=L.Steam[I];
            const double T=Age-.43-I*.19;
            Cloud->SetHiddenInGame(!NearBath||T<0||T>=8.);
            if(!NearBath||T<0||T>=8.)continue;
            const double Size=(1.-FMath::Exp(-T*2.4))*FMath::Clamp((8.-T)*.27,0.,1.);
            Cloud->SetRelativeScale3D(FVector(Size*(1.+.21*T),Size*(1.+.08*T),Size));
            Cloud->SetRelativeLocation(Unreal(L.Bath+FVector(1.97-.47*T+.23*FMath::Cos(I+.83*T),
                -.59+.45*FMath::Sin(I*1.9+T*.8),1.2+1.01*(1.-FMath::Exp(-T*1.61))))*100.);
        }
    }
    if(!L.Ball)return;
    const auto OwnMatch=Obj(State,TEXT("tennis"));
    const auto Game=Flag(OwnMatch,TEXT("active"))?OwnMatch:Obj(State,TEXT("spectate"));
    const bool Active=Flag(Game,TEXT("active"));
    if(!Active&&L.bStored)return;
    L.bStored=!Active;
    const FString Mode=Str(Game,TEXT("mode"));
    L.Opponent->SetHiddenInGame(!Active||Mode!=TEXT("bot"));
    L.BotArm->SetHiddenInGame(!Active||Mode!=TEXT("bot"));
    L.BoardReturn->SetHiddenInGame(!Active||Mode!=TEXT("wall"));
    L.NearBat->SetHiddenInGame(false);
    L.FarBat->SetHiddenInGame(Active&&Mode==TEXT("wall"));
    const auto Ball=Obj(Game,TEXT("ball"));
    const FString Phase=Str(Game,TEXT("phase"));
    const bool Hidden=Active&&Phase==TEXT("end");
    const FVector Centre=Active?FVector(Num(Ball,TEXT("x")),Num(Ball,TEXT("z")),Num(Ball,TEXT("h"))):FVector(-.82,.33,.788);
    L.Ball->SetHiddenInGame(Hidden);
    L.Ball->SetRelativeLocation(Unreal(L.Court+Centre)*100.);
    L.Ball->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Num(Ball,TEXT("roll"))),
        FMath::RadiansToDegrees(Num(Ball,TEXT("twist"))),0.));
    const bool bOverTable=FMath::Abs(Centre.X)<1.37&&FMath::Abs(Centre.Y)<.763;
    L.BallShadow->SetHiddenInGame(Hidden);
    L.BallShadow->SetRelativeLocation(Unreal(L.Court+FVector(Centre.X,Centre.Y,bOverTable?.766:.014))*100.);
    const double Spread=1.+.8*FMath::Max(0.,Centre.Z-.78);
    L.BallShadow->SetRelativeScale3D(FVector(Spread,Spread,1.));
    if(!Active){
        L.NearBat->SetRelativeLocation(Unreal(L.Court+FVector(-1.21,.51,.784))*100.);
        L.NearBat->SetRelativeRotation(FRotator(0,0,-90));
        L.FarBat->SetRelativeLocation(Unreal(L.Court+FVector(1.21,-.51,.784))*100.);
        L.FarBat->SetRelativeRotation(FRotator(0,0,90));
        return;
    }
    const double Home=Num(Game,TEXT("side")),Far=Num(Game,TEXT("far"));
    auto Bat=[&](UProceduralMeshComponent* Mesh,double K,double Y,double H,double Swing){
        const double Stroke=FMath::Sin(PI*FMath::Clamp(Swing/.33,0.,1.));
        const auto Wrist=Obj(Game,K<0?TEXT("left"):TEXT("right"));
        const double Offset=Num(Wrist,TEXT("dx")),LiftOffset=Num(Wrist,TEXT("dy"));
        const FVector Handle=L.Court+FVector(K*(1.53-.19*Stroke),Y-K*(.18-.08*Stroke)+Offset,H-.14+LiftOffset);
        Mesh->SetRelativeLocation(Unreal(Handle)*100.);
        const double Aim=Num(Game,K<0?TEXT("aim"):TEXT("awayAim"));
        Mesh->SetRelativeRotation(FRotator(Offset*40.,K*(14.-18.*Stroke-Aim*19.)-22.*Num(Wrist,TEXT("curve")),
            K*(9.-17.*Stroke+Num(Wrist,TEXT("top"))*24.)));
        return Handle;
    };
    Bat(L.NearBat,-1,Home,Num(Game,TEXT("height")),Num(Game,TEXT("swing")));
    const FVector End=Bat(L.FarBat,1,Far,Num(Game,TEXT("farHeight")),Num(Game,TEXT("counter")));
    if(Mode==TEXT("bot")){
        const FVector Torso=L.Court+FVector(1.91,Far,0),Elbow=Torso+FVector(-.25,-.22,1.13);
        L.Opponent->SetRelativeLocation(Unreal(Torso)*100.);
        L.BotArm->SetRelativeLocation(Unreal(Elbow)*100.);
        const FVector Direction=Unreal(End-Elbow);
        L.BotArm->SetRelativeRotation(FRotationMatrix::MakeFromZ(Direction).Rotator());
        L.BotArm->SetRelativeScale3D(FVector(1,1,Direction.Size()));
    }
}
