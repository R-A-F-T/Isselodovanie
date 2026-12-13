// Garden additions use absolute map coordinates in metres (east, south, height).
// The owner's surface is level under the whole garden. Moving parts share the
// host's clock, including after a late join. No dynamic meshes are rebuilt.
struct FEstateRig {
    UProceduralMeshComponent *Gate=nullptr,*Door=nullptr,*Fire=nullptr,*Spark=nullptr,*FoamRing=nullptr;
    UProceduralMeshComponent *Spray=nullptr,*Shower=nullptr,*Glints=nullptr,*Lights=nullptr;
    UProceduralMeshComponent *Food[4]={};
    UProceduralMeshComponent *Smoke[6]={};
    UPointLightComponent *Lounge=nullptr,*Hearth=nullptr,*Patio=nullptr;
    double GroundZ=0.,GateOffset=0.,Swing=0.;
    bool bReady=false,bNear=false;
} Garden;
#include "AlderTV.inl"
void ResetEstate(){ResetTelevision();Garden=FEstateRig{};}

void BuildEstate(const FVector& Origin,FBatch& Static)
{
    auto& G=Garden;
    G.GroundZ=Origin.Z;
    auto At=[&](double X,double Y,double Z){return FVector(X,Y,Origin.Z+Z);};
    FBatch Trim,Bulbs;
    auto Box=[&](int Material,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        Static.Box(Material,At(X,Y,Z),FVector(W,D,H),Ink(RGB));
    };
    auto Detail=[&](int Material,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        Trim.Box(Material,At(X,Y,Z),FVector(W,D,H),Ink(RGB));
    };
    auto Moving=[&](const FBatch& Part,FVector Position){
        auto* M=Emit(Part,nullptr,Position);
        M->SetHiddenInGame(true);M->SetCastShadow(false);M->SetCullDistance(14000.f);return M;
    };
    auto LampAt=[&](FVector Position,float Radius,uint32 Tint,float Power){
        auto* L=Make<UPointLightComponent>();
        L->SetRelativeLocation(Unreal(Position)*100.);
        L->SetCastShadows(false);L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetLightColor(Ink(Tint));L->SetAttenuationRadius(Radius);
        L->SetIntensity(Power);L->SetVisibility(false);return L;
    };
    auto Roof=[&](double X,double Z,double HalfW,double HalfD,double BaseH,double RidgeH){
        for(double K:{-1.,1.}){
            const FVector A=At(X+HalfW*K,Z-HalfD,BaseH),B=At(X+HalfW*K,Z+HalfD,BaseH);
            const FVector C=At(X,Z+HalfD,RidgeH),D=At(X,Z-HalfD,RidgeH);
            Static.Quad(Zinc,A,B,C,D,FVector(K,0,1),Ink(0x374D4F));
            Static.Quad(Board,A,B,C,D,FVector(-K,0,-1),Ink(0x694633));
            Static.Face(Board,A,D,At(X,Z-HalfD,BaseH),FVector(0,-1,0),Ink(0x966948));
            Static.Face(Board,B,C,At(X,Z+HalfD,BaseH),FVector(0,1,0),Ink(0x9E714E));
            for(int I=0;I<=15;++I){
                const FVector Shift=FVector(0,2.*HalfD*I/15.,.011);
                Trim.Rod(Zinc,A+Shift,D+Shift,.018,.018,5,Ink(0x233F44));
            }
            Static.Rod(Zinc,A,B,.061,.061,7,Ink(0x26373C));
            Static.Rod(Board,A,D,.071,.071,6,Ink(0xD6B389));
            Static.Rod(Board,B,C,.071,.071,6,Ink(0xD6B389));
        }
        Static.Rod(Zinc,At(X,Z-HalfD,RidgeH),At(X,Z+HalfD,RidgeH),.075,.075,8,Ink(0x2F454D));
    };
    // Two storeys, an open stair and north-facing balcony. The rear chimney
    // runs behind the north wall so it does not intersect either games table.
    Box(Board,105.1,-98.57,2.658,10.36,4.78,.11,0x765435);
    for(int I=0;I<50;I++)Detail(Board,100.198+I*.2,-98.57,2.713,.196,4.44,.014,I%4?0xB28F68:0xA3805B);
    Box(Wood,105.1,-98.57,5.25,10.29,4.82,.15,0x755137);
    for(double X:{100.2,110.0}){
        Box(Wood,X,-98.57,3.98,.16,4.62,2.52,0x885B38);
        for(double Y:{-100.82,-96.33})Box(Board,X,Y,3.99,.23,.23,2.56,0x553826);
    }
    for(double Y:{-100.8,-96.35}){
        const bool North=Y< -98.;
        const double Access=North?108.:109.,Left=Access-.74,Right=Access+.74;
        Box(Wood,(100.19+Left)*.5,Y,3.99,Left-100.19,.16,2.54,0xA57951);
        Box(Wood,(110.+Right)*.5,Y,3.99,110.-Right,.16,2.54,0xA57951);
        Box(Wood,Access,Y,5.08,1.49,.16,.36,0x795739);
        for(double K:{-1.,1.})Box(Board,Access+.74*K,Y,3.82,.09,.21,2.20,0x4F3929);
        for(int I=0;I<11;I++){
            const double Height=2.92+I*.204;
            for(double Side:{-.081,.081})
                Detail(Wood,(100.19+Left)*.5,Y+Side,Height,Left-100.19,.007,.013,0x6B432D);
        }
        for(double WX:{101.62,103.93,106.10}){
            for(double Side:{-.092,.092}){
                const double FaceY=Y+Side;
                Detail(Glass,WX,FaceY,4.064,1.536,.027,1.195,0x29474F);
                if((Side<0)==North)Bulbs.Box(Glass,At(WX,FaceY+Side*.19,4.07),FVector(1.477,.016,1.136),Ink(0xFFC383));
                for(double J:{-.766,.0,.766})Detail(Board,WX+J,FaceY,4.07,.064,.108,1.29,0xE2C497);
                for(double J:{-.61,.24,.61})Detail(Board,WX,FaceY,4.07+J,1.612,.11,.056,0xE2C497);
                Detail(Board,WX,FaceY,3.415,1.71,.275,.093,0x654128);
            }
        }
    }
    Roof(105.1,-98.57,5.38,2.66,5.3,6.53);
    for(int I=0;I<16;I++){
        const double Top=.17*(I+1),Y=-92.6-(I+.5)*.24;
        Box(Board,109,Y,Top-.043,1.54,.244,.086,I%2?0x9F7C58:0xAA8663);
        Box(Wood,109,Y-.10,Top-.086,1.41,.054,.172,0x815837);
        if(I%3==0)for(double X:{108.29,109.71})Detail(Wood,X,Y,Top+.425,.065,.065,.85,0x503B2C);
    }
    for(double X:{108.29,109.71}){
        Static.Rod(Board,At(X,-92.48,.897),At(X,-96.35,3.62),.053,.053,7,Ink(0xBB996F));
        Static.Rod(Wood,At(X,-92.6,.01),At(X,-96.35,2.6),.089,.089,6,Ink(0x563A27));
    }
    Inscription(TEXT("БИЛЬЯРД"),At(109,-96.244,5.065),FRotator(0,180,0),16);
    Box(Board,108,-101.67,2.65,3.09,1.85,.14,0xA27E58);
    for(double K:{-1.,1.}){
        Box(Wood,108+K*1.48,-101.67,3.68,.084,1.85,.085,0x61422B);
        for(int I=0;I<7;I++)Detail(Board,108+K*1.48,-100.84-I*.28,3.20,.057,.06,.96,0xD7B286);
        Box(Wood,108+K*1.09,-102.56,3.68,.83,.08,.08,0x61422B);
        for(int I=0;I<4;I++)Detail(Board,108+K*(.7+I*.26),-102.56,3.20,.051,.056,.96,0xD7B286);
    }
    Box(Canvas,100.83,-98.65,2.96,.81,2.77,.44,0x284B49);
    Box(Canvas,100.48,-98.65,3.36,.24,2.77,.78,0x38625D);
    for(int I=-1;I<=1;I++){
        Detail(Canvas,100.94,-98.65+I*.81,3.165,.68,.77,.128,I?0x48716B:0x517771);
        Detail(Canvas,100.608,-98.65+I*.81,3.466,.235,.78,.508,0x416D64);
    }
    for(double K:{-1.,1.})Detail(Canvas,100.87,-98.65+1.285*K,3.275,.78,.218,.36,0x2E5854);
    // A broad billiard shade, a worn rug, a tube TV, tuner and speakers.
    Detail(Canvas,105,-98.7,2.727,3.84,2.525,.011,0x763B30);
    for(double K:{-1.,1.}){
        Detail(Canvas,105,-98.7+K*1.18,2.736,3.74,.061,.008,0xCEAC79);
        Detail(Canvas,105+K*1.797,-98.7,2.736,.063,2.39,.008,0xCEAC79);
        for(int I=-7;I<=7;I++)Trim.Box(Canvas,At(105+I*.217,-98.7+K*1.029,2.738),FVector(.114,.114,.011),Ink(0xEAC285),PI*.25);
    }
    for(double X:{104.3,105.,105.7}){
        Trim.Rod(Oxide,At(X,-98.72,4.78),At(X,-98.72,5.21),.014,.014,5,Ink(0x373D3C));
        Trim.Rod(Oxide,At(X,-98.72,4.57),At(X,-98.72,4.81),.271,.052,12,Ink(0x286251));
        Bulbs.Rod(Glass,At(X,-98.72,4.55),At(X,-98.72,4.568),.219,.218,12,Ink(0xFFF0CB));
    }
    G.Lounge=LampAt(At(105,-98.72,4.42),575.f,0xFFD59E,45.f);
    Detail(Wood,109.82,-98.72,3.908,.28,1.98,.076,0x5D4029);
    Detail(Oxide,109.846,-98.72,4.334,.281,1.114,.72,0x242B30);
    Detail(Glass,109.687,-98.72,4.334,.052,.947,.581,0x456169);
    for(double K:{-.768,.768}){
        Detail(Wood,109.84,-98.72+K,4.224,.229,.323,.552,0x422C21);
        for(double Z:{4.10,4.34})Trim.Rod(Oxide,At(109.69,-98.72+K,Z),At(109.75,-98.72+K,Z),.109,.108,12,Ink(0x171C1D));
    }
    BuildTelevision(Origin.Z);
    // Remote on the arm of the sofa.
    Detail(Oxide,100.88,-97.365,3.478,.182,.059,.034,0x141E22);
    Detail(Rust,100.948,-97.365,3.499,.022,.021,.012,0xBF3C25);
    for(int I=0;I<4;I++)Detail(Paper,100.818+.029*I,-97.365,3.499,.017,.041,.009,0xD5D5C9);
    // Fridge pivots around the jamb. Bottles sit on actual shelves.
    Box(Paper,100.616,-97.42,.854,.45,1.08,1.69,0xB3B7A9);
    for(double K:{-.502,.502})Detail(Paper,100.98,-97.42+K,.854,.52,.072,1.69,0xD7DBCC);
    for(int I=0;I<4;I++){
        const double Height=.11+.392*I;
        Detail(Zinc,101.015,-97.42,Height,.442,.943,.037,0xC6C8BB);
        for(int J=0;J<5;++J){
            const FVector A=At(101.052,-97.42+(J-2)*.164,Height+.02);
            Trim.Rod(Glass,A,A+Lift(.207),.043,.044,8,Ink(I%2?0x466F62:0x9CBCC3));
            Trim.Rod(Paper,A+Lift(.044),A+Lift(.14),.044,.045,8,Ink(I%2?0xD3AF59:0xCFEBED));
            Trim.Rod(Glass,A+Lift(.20),A+Lift(.29),.045,.019,8,Ink(I%2?0x315A3B:0x78A6AA));
            Trim.Rod(Rust,A+Lift(.29),A+Lift(.31),.019,.019,8,Ink(0xC84733));
        }
    }
    FBatch Door;
    Door.Box(Paper,FVector(0,.542,.86),FVector(.067,1.084,1.68),Ink(0xD7DBCE));
    Door.Box(Glass,FVector(.041,.544,1.31),FVector(.029,1.053,.046),Ink(0x417B76));
    Door.Box(Zinc,FVector(.073,.986,.984),FVector(.07,.049,.46),Ink(0x747B73));
    G.Door=Moving(Door,At(101.264,-97.957,0));
    // The pool is raised above terrain. The first 4.4 metres are indoors;
    // a clear passage under the balcony connects the indoor and outdoor water.
    Box(Concrete,108,-102.6,.453,4.17,12.58,.906,0x9BB1B3);
    for(double X:{105.975,110.025})Box(Paper,X,-102.60,1.001,.175,12.61,.162,0xD6DED5);
    for(double Y:{-108.79,-96.414})Box(Paper,108,Y,1.001,4.01,.176,.162,0xD6DED5);
    Box(Water,108,-102.60,.939,3.884,12.199,.071,0x31B4BD);
    Box(Wood,110.,-98.57,1.82,.154,4.47,1.64,0x927357);
    Box(Wood,108,-96.35,1.82,4.17,.148,1.64,0x916547);
    Box(Wood,108,-100.8,2.42,4.17,.18,.44,0x77543A);
    for(int I=0;I<4;I++){
        Detail(Glass,106.59+I*.91,-96.24,1.8,.803,.077,.947,0x476879);
        Bulbs.Box(Glass,At(106.59+I*.91,-96.198,1.8),FVector(.759,.04,.884),Ink(0x88E4EA));
    }
    for(double X:{106.06,109.94})for(int I=0;I<22;++I)Detail(Zinc,X,-108.53+I*.55,1.088,.14,.012,.006,0x738685);
    FBatch Ripples;
    for(int I=0;I<57;I++){
        const double X=1.62*FMath::Sin(I*1.971),Y=5.84*FMath::Cos(I*3.577);
        Ripples.Rod(Foam,FVector(X-.082,Y,.0),FVector(X+.071,Y+.032,.0),.007,.002,5,Ink(0xC3EBE7));
    }
    G.Glints=Moving(Ripples,At(108,-102.6,.981));
    for(double X:{107.59,108.21}){
        Trim.Rod(Zinc,At(X,-109.09,.06),At(X,-109.09,1.465),.038,.038,9,Ink(0xB2B4AA));
        Trim.Rod(Zinc,At(X,-109.09,1.465),At(X,-108.59,1.465),.038,.038,9,Ink(0xB2B4AA));
        Trim.Rod(Zinc,At(X,-108.59,1.465),At(X,-108.59,.938),.038,.038,9,Ink(0xB2B4AA));
    }
    for(double H:{.24,.49,.74,.99})Detail(Zinc,107.9,-109.082,H,.626,.142,.042,0xAEBCB9);
    FBatch Ring,Spray;
    for(int I=0;I<21;I++){
        const double A=2.*PI*I/21.,B=2.*PI*(I+1)/21.;
        const FVector V(FMath::Cos(A),FMath::Sin(A),0);
        Ring.Rod(Foam,V,FVector(FMath::Cos(B),FMath::Sin(B),0),.013,.018,4,Ink(0xE9FEFB));
        Spray.Rod(Foam,V*.28,V*.81+Lift(.23+.14*(I%5)),.023,.008,5,Ink(0xD3F9F4));
    }
    G.FoamRing=Moving(Ring,At(108,-104,.99));G.Spray=Moving(Spray,At(108,-104,.99));
    // Timber fence, a sliding gate on steel rollers and a lit footpath.
    auto Fence=[&](double X,double Y,double Length,bool Along){
        const int Panels=int(Length/2.5)+1;
        auto Point=[&](double U,double H){return At(X+(Along?0.:U),Y+(Along?U:0.),H);};
        const FVector Size=Along?FVector(.114,Length,1.66):FVector(Length,.114,1.66);
        Static.Box(Wood,Point(Length*.5,.92),Size,Ink(0x865F42));
        for(int I=0;I<=Panels;I++){
            const double T=Length*I/Panels;
            Static.Box(Board,Point(T,.975),FVector(.168,.168,1.95),Ink(0x49392A));
            Static.Box(Zinc,Point(T,1.952),FVector(.211,.211,.052),Ink(0x37534D));
        }
        for(double T=.19;T<Length;T+=.21)
            Trim.Box(Board,Point(T,.92),Along?FVector(.123,.025,1.66):FVector(.025,.123,1.66),Ink(0x66442C));
        Static.Box(Board,Point(Length*.5,1.76),Along?FVector(.174,Length,.086):FVector(Length,.174,.086),Ink(0x5E432A));
    };
    Fence(90,-112,22,true);Fence(115,-112,22,true);
    Fence(90,-112,25,false);Fence(90,-90,10.4,false);Fence(105.6,-90,9.4,false);
    FBatch Gate;
    Gate.Box(Oxide,FVector(0,0,.99),FVector(5.27,.091,1.76),Ink(0x29544E));
    for(int I=-24;I<=24;I++)Gate.Box(Oxide,FVector(I*.108,0,.99),FVector(.034,.12,1.76),Ink(0x426F67));
    for(double K:{-1.,1.}){
        Gate.Box(Zinc,FVector(0,0,.99+.843*K),FVector(5.31,.154,.073),Ink(0x364845));
        Gate.Rod(Zinc,FVector(K*2.59,-.083,1.8),FVector(0,-.083,.165),.036,.036,5,Ink(0x263936));
        Box(Wood,103.+K*2.60,-90,1.12,.244,.25,2.24,0x423429);
        Bulbs.Rod(Glass,At(103.+K*2.6,-90,2.24),At(103.+K*2.6,-90,2.52),.106,.102,9,Ink(0xFFD59B));
        Static.Rod(Oxide,At(103.+K*2.60,-90,2.49),At(103.+K*2.60,-90,2.62),.207,.035,9,Ink(0x354A4D));
    }
    G.Gate=Moving(Gate,At(103,-90.18,0));
    Box(Wood,98.33,-89.88,1.34,2.647,.11,.625,0x513F2D);
    Inscription(TEXT("БАНЯ  •  ДВОР"),At(98.33,-89.815,1.345),FRotator(0,180,0),17);
    for(int I=0;I<9;I++)
        Detail(Concrete,103,-90.53-I*.527,.012,1.72,.498,.044,I%3?0xA79B85:0x9F937A);
    // String lights sag under their own weight, a single emissive layer.
    auto StringLights=[&](FVector Start,FVector End,int Count,double Sag){
        FVector Last=Start;
        for(int I=1;I<=Count;++I){
            const double T=double(I)/Count;
            const FVector U=FMath::Lerp(Start,End,T)-Lift(4.*Sag*T*(1.-T));
            Trim.Rod(Oxide,Last,U,.008,.008,4,Ink(0x2C342C));
            Trim.Rod(Oxide,U-Lift(.079),U,.02,.02,6,Ink(0x213B35));
            Bulbs.Blob(Glass,U-Lift(.117),FVector(.043,.043,.063),Ink(I%4?0xFFCA78:0xFFF0CB),7,4,0.);
            Last=U;
        }
    };
    StringLights(At(100.38,-90,2.24),At(100.2,-96.33,4.27),12,.48);
    StringLights(At(100.2,-96.33,4.27),At(96.7,-103.19,2.55),15,.64);
    StringLights(At(96.7,-103.19,2.55),At(91.30,-103.19,2.55),10,.31);
    // Covered dining pavilion.
    Roof(94,-105.45,3.01,2.61,2.6,3.68);
    for(double K:{-1.,1.}){
        for(double J:{-1.,1.}){
            const FVector Post=At(94+K*2.7,-105.45+J*2.26,0);
            Static.Box(Wood,Post+Lift(1.3),FVector(.166,.166,2.6),Ink(0x745138));
            Trim.Rod(Board,Post+Lift(1.92),Post+FVector(-.71*K,0,2.57),.068,.068,5,Ink(0x926D4E));
            Trim.Rod(Board,Post+Lift(1.92),Post+FVector(0,-.71*J,2.57),.068,.068,5,Ink(0x926D4E));
        }
        Box(Board,94,-105.45+K*1.1,.425,3.05,.44,.087,0xBC9863);
        for(double X:{92.84,95.16}){
            Box(Wood,X,-105.45+K*1.10,.202,.16,.297,.404,0x784F32);
            Box(Wood,X,-105.45+K*.32,.391,.12,.12,.782,0x654730);
        }
        Box(Board,94,-105.45+K*2.26,2.53,5.51,.173,.178,0x64482E);
    }
    for(int I=0;I<24;I++)Detail(Board,94,-107.67+I*.193,.018,5.47,.182,.047,I%2?0xAC8967:0x997552);
    for(int I=0;I<5;I++)Box(Board,94,-105.864+I*.207,.78,3.07,.197,.082,0xA77B4C);
    for(double X:{92.974,94.,95.026})for(double Y:{-105.742,-105.158}){
        const FVector Plate=At(X,Y,.823);
        Trim.Rod(Paper,Plate,Plate+Lift(.026),.089,.14,14,Ink(0xF5EFE1));
        Trim.Rod(Paper,Plate+Lift(.026),Plate+Lift(.028),.132,.132,14,Ink(0x558687));
        Trim.Rod(Paper,Plate+Lift(.028),Plate+Lift(.029),.121,.121,14,Ink(0xF5EFE1));
        Trim.Rod(Glass,Plate+FVector(.244,0,0),Plate+FVector(.244,0,.116),.038,.047,10,Ink(0xC4CDCB));
    }
    G.Patio=LampAt(At(94,-105.42,2.18),486.f,0xFFBB70,27.f);
    // Brazier with individual handles, coals and a rotating frame for fish.
    Box(Oxide,97.8,-104,.693,1.34,.66,.073,0x323331);
    for(double K:{-1.,1.}){
        Box(Oxide,97.8,-104.+K*.308,.809,1.34,.047,.208,0x383633);
        Box(Oxide,97.8+K*.65,-104,.809,.047,.66,.208,0x43403B);
        for(double J:{-1.,1.})Box(Zinc,97.8+K*.597,-104.+J*.273,.363,.056,.056,.725,0x3E3F3C);
        for(int I=-5;I<=5;I++)Detail(Rust,97.8+I*.101,-104.+K*.332,.789,.045,.009,.043,0xCC5324);
    }
    for(int I=0;I<30;I++)Trim.Blob(Rock,At(97.24+.124*(I%10),-104.16+.16*(I/10),.764),
        FVector(.076,.097,.083),Ink(I%5?0x453A37:0xE27234),6,3,.18);
    for(int I=0;I<4;I++){
        FBatch Food;
        const bool Fish=I>=2;
        for(int J=0;J<6;J++){
            const double X=(J-2.5)*.181;
            Food.Rod(Zinc,FVector(X,-.39,0),FVector(X,.44,0),.009,.009,6,Ink(0x9A9890));
            Food.Rod(Board,FVector(X,.344,0),FVector(X,.53,0),.023,.018,7,Ink(0xA05E2A));
            if(!Fish){
                for(int N=-2;N<=2;N++){
                    const double Y=N*.106;
                    Food.Blob(Animal,FVector(X,Y,.011),FVector(.065,.064,.061),Ink(I?0x94441C:0xC15A46),8,4,.23f,J+N);
                    if(N%2==0)Food.Rod(Paper,FVector(X,Y+.039,.011),FVector(X,Y+.063,.011),.062,.056,8,Ink(I?0xCF9242:0xE5C5A2));
                }
            }else if(J%2==0){
                Food.Blob(Animal,FVector(X+.083,0,.052),FVector(.099,.206,.068),Ink(I==2?0x809B9A:0xAD652C),12,5,0.);
                Food.Rod(Canvas,FVector(X+.083,.153,.054),FVector(X+.083,.267,.053),.019,.067,4,Ink(0xBB8354));
            }
        }
        G.Food[I]=Moving(Food,At(97.8,-104,.936));
    }
    // Fire pit and log seats.
    for(double Y:{-96.26,-92.74})for(double K:{-.09,.09})
        Static.Rod(Bark,At(93.95,Y+K,.266),At(96.05,Y+K,.266),.19,.18,12,Ink(0x664129));
    FBatch Flame;
    for(int I=0;I<12;I++){
        const double A=2.*PI*I/12.,X=.647*FMath::Cos(A),Y=.647*FMath::Sin(A);
        Trim.Blob(Rock,At(95+X,-94.5+Y,.12),FVector(.18,.19,.148),Ink(I%2?0x776E5A:0x615B52),7,4,.16,I);
        if(I%2==0)Trim.Rod(Bark,At(95+X*.91,-94.5+Y*.91,.13),At(95-X*.58,-94.5-Y*.58,.32),.077,.091,7,Ink(0x342820));
        Flame.Rod(Glass,FVector(.43*X,.43*Y,0),FVector(.24*X,.24*Y,.29+.154*(I%4)),.123,.001,5,Ink(I%2?0xFF8038:0xFFD972));
    }
    G.Fire=Moving(Flame,At(95,-94.5,.182));
    G.Hearth=LampAt(At(95,-94.5,.63),415.f,0xFF9341,19.f);
    FBatch Coals;
    for(int I=0;I<16;I++)Coals.Blob(Glass,FVector(.536*FMath::Sin(2.6*I),.219*FMath::Cos(1.53*I),0),FVector(.054,.045,.02),Ink(0xFF5616),6,3,.13f);
    G.Spark=Moving(Coals,At(97.8,-104,.821));
    // Shower on a slatted deck.
    for(int I=0;I<9;I++){
        Box(Board,112.85,-99.85,.137+I*.254,1.68,.145,.243,0x98724E);
        Box(Board,113.62,-99.1,.137+I*.254,.142,1.56,.243,0xA47E59);
        Detail(Board,112.128+I*.178,-99.1,.034,.165,1.48,.055,0xAA8D6E);
    }
    Trim.Rod(Zinc,At(112.85,-99.718,.17),At(112.85,-99.718,2.173),.026,.026,7,Ink(0xB1AA9F));
    Trim.Rod(Zinc,At(112.85,-99.718,2.173),At(112.85,-99.1,2.173),.026,.026,7,Ink(0xB1AA9F));
    Trim.Rod(Zinc,At(112.85,-99.1,2.177),At(112.85,-99.1,2.116),.047,.149,14,Ink(0xAEAA99));
    FBatch Jet;
    for(int I=0;I<18;I++){
        const double T=2.*PI*I/18.;
        const FVector V(FMath::Cos(T),FMath::Sin(T),0);
        Jet.Rod(Foam,V*.12,V*.39-Lift(1.95),.005,.002,4,Ink(0xB3E3ED));
    }
    G.Shower=Moving(Jet,At(112.85,-99.1,2.093));
    if(auto* Mist=VapourMaterial())for(int I=0;I<6;I++){
        FBatch Puff;
        Puff.Blob(Foam,FVector::ZeroVector,FVector(.284,.266,.254),Ink(I<3?0x8B8581:0xCCC5C1),8,5,.25f,I);
        G.Smoke[I]=Moving(Puff,Origin);G.Smoke[I]->SetMaterial(Foam,Mist);
    }
    auto* TrimMesh=Emit(Trim);
    TrimMesh->SetCullDistance(14600.f);
    G.Lights=Moving(Bulbs,FVector::ZeroVector);
    if(auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour"),nullptr,LOAD_NoWarn)){
        if(auto* Lit=UMaterialInstanceDynamic::Create(Shader,Owner)){
            Lit->SetScalarParameterValue(TEXT("Opacity"),1.f);
            Lit->SetVectorParameterValue(TEXT("Color"),FLinearColor(3.1f,2.2f,1.55f,1.f));
            for(auto* M:{G.Lights,G.Spark,G.Fire})M->SetMaterial(Glass,Lit);
        }
    }
}

void UpdateEstate(const JPtr& State,float Dt)
{
    auto& G=Garden;
    const auto E=Obj(State,TEXT("estate")),P=Obj(State,TEXT("player"));
    if(!E||!P||!G.Gate)return;
    UpdateTelevision(State,E,P);
    const bool Near=FMath::Square(Num(P,TEXT("x"))-103.)+FMath::Square(Num(P,TEXT("z"))+99.)<96.*96.;
    if(G.bReady&&!Near&&!G.bNear)return;
    if(Near!=G.bNear){G.Lounge->SetVisibility(Near);G.Patio->SetVisibility(Near);}
    G.bNear=Near;
    G.Gate->SetHiddenInGame(false);G.Door->SetHiddenInGame(false);
    const double T=Num(State,TEXT("elapsed")),Hour=Num(State,TEXT("hour"));
    const bool Lit=Flag(E,TEXT("fire")),Dark=Hour<6.45||Hour>18.;
    G.Lights->SetHiddenInGame(!Dark);
    G.Hearth->SetVisibility(Near&&Lit);G.Patio->SetVisibility(Near&&Dark);
    G.Fire->SetHiddenInGame(!Lit);G.Spark->SetHiddenInGame(false);
    if(Lit&&Near){
        const double Pulse=.93+.19*FMath::Sin(T*11.)+.115*FMath::Cos(19.*T);
        G.Hearth->SetIntensity(float(24.*Pulse));
        G.Fire->SetRelativeScale3D(FVector(1.,1.,Pulse));
        G.Fire->SetRelativeRotation(FRotator(0,32.*T,0));
    }
    auto WorldPoint=[&](double X,double Y,double Z){return Unreal(FVector(X,Y,G.GroundZ+Z))*100.;};
    const double GateTarget=Flag(E,TEXT("open"))?-5.36:0.,DoorTarget=Flag(E,TEXT("fridge"))?-101.:0.;
    const double Alpha=G.bReady?1.-FMath::Exp(-5.4*Dt):1.;
    G.GateOffset=FMath::Lerp(G.GateOffset,GateTarget,Alpha);
    G.Swing=FMath::Lerp(G.Swing,DoorTarget,Alpha);
    G.Gate->SetRelativeLocation(WorldPoint(103.+G.GateOffset,-90.18,0));
    G.Door->SetRelativeRotation(FRotator(0,G.Swing,0));
    G.bReady=true;
    const FString Dish=Str(E,TEXT("dish"));
    const bool Flipped=Flag(E,TEXT("flipped"));
    const int32 Pick=Dish.IsEmpty()?-1:(Dish==TEXT("grilled_fish")?2:0)+(Flipped?1:0);
    for(int I=0;I<4;I++){
        G.Food[I]->SetHiddenInGame(I!=Pick);
        if(I==Pick&&Flipped){
            const double Age=T-Num(E,TEXT("since"));
            G.Food[I]->SetRelativeRotation(FRotator(0,0,180.*(1.-Ease(0.,.44,Age))));
            G.Food[I]->SetRelativeLocation(WorldPoint(97.8,-104,.936+.36*FMath::Sin(PI*Ease(0.,.44,Age))));
        }
    }
    for(int I=0;I<6;I++)if(auto* M=G.Smoke[I]){
        const bool Chimney=I<3;
        M->SetHiddenInGame(!Chimney&&Dish.IsEmpty());
        const double Age=FMath::Frac(.34*T+double(I)/3.);
        M->SetRelativeScale3D(FVector(.01+FMath::Sin(Age*PI)*(Chimney?1.86:1.04)));
        M->SetRelativeLocation(WorldPoint((Chimney?105.36:97.8)+.94*Age*Age,
            (Chimney?-101.41:-104.)+.1*FMath::Sin(T*2.4+I),(Chimney?7.04:.96)+Age*2.54));
    }
    G.Glints->SetHiddenInGame(false);
    G.Glints->SetRelativeLocation(WorldPoint(108.+.071*FMath::Cos(1.516*T),-102.6+.104*FMath::Sin(T*2.12),.984));
    const double Age=T-Num(E,TEXT("splash"),-10.);
    const FVector Centre=WorldPoint(Num(E,TEXT("splashX")),Num(E,TEXT("splashZ")),.991);
    G.FoamRing->SetHiddenInGame(Age<0.||Age>1.12);
    G.Spray->SetHiddenInGame(Age<0.||Age>.67);
    if(Age>=0.&&Age<=1.12){
        G.FoamRing->SetRelativeLocation(Centre);
        G.FoamRing->SetRelativeScale3D(FVector(.13+1.18*Age,.13+1.18*Age,1.));
        G.Spray->SetRelativeLocation(Centre);
        G.Spray->SetRelativeScale3D(FVector(.56+Age,.56+Age,FMath::Max(.01,1.26*FMath::Sin(Age*PI/.67))));
    }
    G.Shower->SetHiddenInGame(T-Num(E,TEXT("shower"),-10.)>3.9);
    G.Shower->SetRelativeRotation(FRotator(0,57.*T,0));
}
