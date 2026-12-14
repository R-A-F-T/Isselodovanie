// Methods of FAlderScenery. Distances are authoring metres, as in tract.js.
// The valley retains its dense terrain. The outer steppe is rendered in
// independent, distance-culled tiles and short sections along the road.
#include "AlderTraffic.inl"
#include "AlderRail.inl"
#include "AlderPass.inl"
#include "AlderResidents.inl"
TArray<UPointLightComponent*> StreetLamps;
TArray<UProceduralMeshComponent*> WindowGlow;

void ResetTract(){
    CrownSpots.Reset();CrownPool[0].Reset();CrownPool[1].Reset();LastGroveView=FVector(1.e6,1.e6,0);
    Residents.Reset();Checkpoint=nullptr;
    ResetRail();ResetPass();
    RiverSheet[0]=RiverSheet[1]=nullptr;IceFringe.Reset();
    Vans.Reset();ActiveRoster=0;StreetLamps.Reset();
    WindowGlow.Reset();LastRain=-1000.;
    for(auto& Tier:WetVerge)Tier.Reset();
    ResetFarms();
}

void FarFields(){
    IndexRoads();
    for(int TX=-6;TX<=6;TX++)for(int TY=-6;TY<=6;TY++){
        if(TX==0&&TY==0)continue;
        FBatch Field;
        for(int I=0;I<24;I++)for(int J=0;J<24;J++){
            const double X=TX*288.-144.+I*12.,Y=TY*288.-144.+J*12.;
            const int N=FinePlot(X+6,Y+6)?2:1;
            const double Step=12./N;
            for(int U=0;U<N;U++)for(int V=0;V<N;V++){
                const double East=X+U*Step,South=Y+V*Step;
                const double Noise=Dune(East*.003,South*.003)*.64+.31*Dune(East*.0113+4.4,South*.0123);
                const FLinearColor Oats=Ink(0x918E4C),Grass=Ink(0x4F6F39);
                const FLinearColor Tone=FMath::Lerp(Grass,Oats,float(Ease(-.17,.54,Noise)));
                const FVector A=Foot(East,South),B=Foot(East+Step,South),C=Foot(East+Step,South+Step),D=Foot(East,South+Step);
                const double Radius=LakeRadius(East+Step*.5,South+Step*.5);
                const FLinearColor GrassTint=Tone*(.92+.19*Dune(East*.014,South*.019));
                const FLinearColor ShoreGrass=FMath::Lerp(Ink(0x6E8345),GrassTint,float(Ease(1.19,1.82,Radius)));
                const FLinearColor Beach=FMath::Lerp(Ink(0xB5A280),ShoreGrass,float(Ease(1.015,1.135,Radius)));
                const auto* Parcel=FarmAt(East+Step*.5,South+Step*.5);
                const FLinearColor Earth=Parcel?(Parcel->Crop==Stubble?Ink(0xAB8949):Ink(0x91703F)):Beach;
                Field.Quad(Soil,A,B,C,D,FVector::UpVector,Earth);
            }
        }
        auto* Mesh=Emit(Field);Mesh->SetCullDistance(150000.f);Mesh->SetCastShadow(false);
    }
    // A folded ridge beyond the playable square prevents an exposed map edge.
    FBatch Horizon;
    for(int Edge=0;Edge<4;++Edge)for(int K=-78;K<78;++K){
        auto Ridge=[&](int Row,int Column){
            const double Offset=1872.+Row*175.,U=Column*(Offset/78.);
            const double X=Edge%2?U:(Edge==0?Offset:-Offset);
            const double Y=Edge%2?(Edge==1?Offset:-Offset):U;
            return Foot(X,Y,Row*(56.+46.*Dune(X*.0031,Y*.0026)));
        };
        for(int Row=0;Row<3;Row++)
            Horizon.Quad(Rock,Ridge(Row,K),Ridge(Row,K+1),Ridge(Row+1,K+1),Ridge(Row+1,K),FVector::UpVector,Ink(0x7C8279));
    }
    Emit(Horizon)->SetCastShadow(false);
}
static FVector2D TractSide(const FRoad& R) {
    const FVector2D U=(R.B-R.A).GetSafeNormal();return FVector2D(-U.Y,U.X);
}
static FVector2D Miter(const FVector2D& A,const FVector2D& B){
    return (A+B)/FMath::Max(.25,1.+FVector2D::DotProduct(A,B));
}
#include "AlderTimber.inl"
void RoadEdge(FBatch& B,const FVector2D& Centre,const FVector2D& Side,int Index,FRandomStream& Random,double Extra){
    const FVector2D Axis(Side.Y,-Side.X);
    for(double Sign:{-1.,1.}){
        const FVector2D Stake=Centre+Side*(Sign*(5.58+Extra));
        if(CanGrow(Stake.X,Stake.Y,.2)){
            const FVector P=Foot(Stake.X,Stake.Y);
            B.Box(Concrete,P+Lift(.45),FVector(.12,.12,.95),Ink(0xE2DFD7));
            B.Box(Oxide,P+Lift(.70),FVector(.13,.13,.20),Ink(0x353639));
            B.Box(Paper,P+Lift(.72),FVector(.14,.14,.07),Ink(0xC54A2A));
            SolidTrees.Add(FVector(Stake.X,Stake.Y,.075));
        }
        // Break up a woodland edge into bays, scattered regeneration and
        // close stands. Keep a narrow clearing under telephone feeders.
        const double Mass=FMath::Sin(Index*.253+Sign*2.)+.56*FMath::Cos(Index*.57+Sign*.61);
        const bool Forest=Mass>-.28;
        const int Count=Forest?31:Mass<-.83?1:6;
        for(int J=0;J<Count;J++){
            const double Reach=Forest?7.34+Extra+FMath::Square(J*.223)+Random.FRandRange(-.3f,3.8f):Random.FRandRange(11.f,58.f);
            const double Shift=FMath::Fmod(J*13.72,36.)-18.+Random.FRandRange(-1.4f,1.4f);
            const FVector2D Q=Centre+Side*(Sign*Reach)+Axis*Shift;
            if((Sign>0.&&Reach<10.35)||!CanGrow(Q.X,Q.Y,1.19))continue;
            const double H=Random.FRandRange(6.6f,Forest?17.2f:12.3f);
            const bool SpruceStand=Random.FRand()<(Index/11%3==0?.23f:.72f);
            const FVector P=Foot(Q.X,Q.Y,-.16);
            if(Reach<11.6)WindbreakTree(B,P,H,Random,SpruceStand,true);
            else BackTree(B,P,H,Random.FRandRange(0.f,6.28f),SpruceStand);
            TreeTrunk(FVector(Q.X,Q.Y,.014*H));
        }
        if(Forest){
            const auto Place=Centre+Side*(Sign*9.1);
            Thicket(B,Foot(Place.X,Place.Y),Random,4);
        }
    }
    RoadGrass(B,Centre,Side,Random);
    if(Index%2)return;
    const FVector2D Pylon=Centre+Side*(7.9+Extra);
    if(!CanGrow(Pylon.X,Pylon.Y,1.))return;
    const FVector BasePoint=Foot(Pylon.X,Pylon.Y),Across=FVector(Side.X,Side.Y,0);
    B.Rod(Concrete,BasePoint,BasePoint+Lift(9),.18,.104,6,Ink(0xA29D8B));
    B.Box(Zinc,BasePoint+Lift(8.55),FVector(3.2,.15,.13),Ink(0x696B5F),FMath::Atan2(Side.Y,Side.X));
    for(double X:{-1.42,0.,1.42}){
        const auto Top=BasePoint+Across*X+Lift(8.6);
        B.Rod(Glass,Top,Top+Lift(.33),.105,.075,6,Ink(0xC6C9C1));
    }
    SolidTrees.Add(FVector(Pylon.X,Pylon.Y,.18));
    if(Index%18==2&&CanGrow(Pylon.X,Pylon.Y,2.1))Transformer(B,BasePoint,Across);
    if(!LastPylon.IsZero() && (LastPylon-BasePoint).SizeSquared()<FMath::Square(142.)){
        for(double X:{-1.42,0.,1.42}){
            auto Cable=[&](double T){
                return FMath::Lerp(LastPylon+LastCrossarm*X,BasePoint+Across*X,T)+Lift(8.93-5.8*T*(1.-T));
            };
            for(int K=0;K<6;K++)B.Rod(Zinc,Cable(K/6.),Cable((K+1)/6.),.022,.022,3,Ink(0x404141));
        }
    }
    LastPylon=BasePoint;LastCrossarm=Across;
}
FVector LastPylon=FVector::ZeroVector,LastCrossarm=FVector::ZeroVector;
#include "AlderCrossing.inl"
#include "AlderInfirmary.inl"
#include "AlderRoadbed.inl"
#include "AlderFarmland.inl"

// Window surrounds, parapets and balcony rails are only emitted on buildings
// with façades facing a courtyard. Distant fields use simpler silhouettes.
void TractBuilding(const FBuilding& H,FBatch& Windows){
    FBatch B;
    const FVector P=Foot(H.X,H.Y);
    // Build cottages in their local street-facing frame. Swapping the two
    // spans before a quarter turn keeps the original collision footprint.
    const auto Facing=H.Type==TEXT("cottage")||H.Type==TEXT("garages")?
        StreetFacing(H):FVector2D(0.,1.);
    const bool Cottage=H.Type==TEXT("cottage"),Across=Cottage&&Facing.X!=0.;
    const double W=Across?H.D:H.W,D=Across?H.W:H.D,Z=H.H;
    auto Turn=[&](FVector Q){
        return Cottage?FVector(Q.X*Facing.Y+Q.Y*Facing.X,Q.Y*Facing.Y-Q.X*Facing.X,Q.Z):Q;
    };
    auto Block=[&](int Mat,double X,double Y,double Height,double Width,double Depth,double Size,uint32 Colour){
        B.Box(Mat,P+FVector(X,Y,Height),FVector(Width,Depth,Size),Ink(Colour));
    };
    auto WarmPane=[&](double X,double Y,double Level,double Width,double Height,double Side){
        const FVector C=P+Turn({X,Y,Level}),U=Turn({Width*.5,0,0}),V=Lift(Height*.5);
        Windows.Quad(Glass,C-U-V,C+U-V,C+U+V,C-U+V,Turn({0,Side,0}),Ink(0xFFD19D));
    };
    auto Wall=[&](uint32 Tint){
        Block(Concrete,0,0,(Z-.6)*.5,W,D,Z+.6,Tint);
        Block(Concrete,0,0,.24,W+.1,D+.1,.48,0x645F59);
        Block(Zinc,0,0,Z+.06,W+.48,D+.56,.18,0x566367);
    };
    if(H.Type==TEXT("parkedSemi")){
        ParkedLorry(B,P);
    }else if(H.Type==TEXT("panel")){
        FBatch Details,Frost;
        const int Number=1+FMath::FloorToInt(FMath::Abs(H.X*5.+H.Y*13.))%74;
        HouseTrim(Details,Frost,P,W,D,Number);
        // Keep the characteristic flat-roofed series between pitched-roof
        // houses. Entrances of the imported model project beyond the wall.
        if(W>=27.&&PlaceHouse(false,P,Facing,W,D)){
            for(double Side:{-1.,1.})for(double X:{-.25,.25}){
                const auto Porch=P+FVector(X*W,Side*(D*.584+.042),0);
                B.Box(Concrete,Porch+Lift(1.397),{2.57,.087,2.77},Ink(0xB7A58B));
                PanelPorch(B,Details,Frost,Porch+FVector(0,Side*.045,0),Side,X*Side>0?2:1);
                const auto Bulb=Porch+FVector(0.,Side*.502,2.516);
                Windows.Box(Glass,Bulb,{.51,.19,.04},Ink(0xFFD8A0));
            }
            Emit(B)->SetCullDistance(33000.f);
            Emit(Details)->SetCullDistance(10100.f);
            auto* SnowCap=Emit(Frost);SnowCap->SetCastShadow(false);SnowCap->SetCullDistance(12300.f);
            Icicles.Add(SnowCap);return;
        }
        Wall(H.X<0?0xBEB6A9:0xCAC4B7);
        const int N=FMath::Max(4,FMath::FloorToInt(W/3.));
        for(double Side:{-1.,1.}){
            const double Y=Side*(D*.5+.03);
            for(int I=0;I<N;I++){
                const double X=W*((I+.5)/N-.5);
                Block(Concrete,X-.5*W/N,Y,Z*.5,.045,.045,Z,0x817F76);
                for(int Floor=0;Floor<5;Floor++){
                    const double Level=1.85+Floor*2.88;
                    const bool Landing=I%5==2;
                    if(!Floor&&Landing){
                        PanelPorch(B,Details,Frost,P+FVector(X,Y,0),Side,1+I/5);
                        continue;
                    }
                    const bool Balcony=!Landing && Floor && (I%5==1||I%5==3);
                    const bool Lit=(17*I+Floor*11+(Side>0?5:0))%7<2;
                    Block(Concrete,X,Y,Level,1.89,.12,1.61,0xE2D9CA);
                    Block(Glass,X,Y+Side*.071,Level,1.71,.045,1.47,Lit?0x686865:0x39464B);
                    if(Lit)WarmPane(X,Y+Side*.102,Level,1.67,1.44,Side);
                    Block(Concrete,X+.19,Y+Side*.10,Level,.054,.039,1.51,0xDFE0D5);
                    Block(Concrete,X,Y+Side*.10,Level+.36,1.74,.039,.045,0xDFE0D5);
                    if(Balcony){
                        Block(Concrete,X,Y+Side*.44,Level-.94,2.38,.95,.15,0x908C82);
                        Block(Oxide,X,Y+Side*.88,Level-.42,2.32,.08,.91,
                              (I+Floor)%3==0?0x699490:(I+Floor)%3==1?0xA9876C:0x8B99A1);
                        for(double End:{-1.11,1.11})Block(Zinc,X+End,Y+Side*.48,Level-.42,.06,.84,.91,0x737771);
                        Block(Zinc,X,Y+Side*.89,Level+.12,2.4,.09,.07,0x2F393D);
                    }
                }
            }
            for(int Floor=1;Floor<5;Floor++)
                Block(Concrete,0,Y,Floor*2.88+.46,W,.043,.045,0x827F77);
        }
        for(double X=-W*.36;X<W*.4;X+=6.1)Block(Concrete,X,.4,Z+.63,1.65,1.14,1.38,0x938C80);
        B.Rod(Zinc,P+Lift(Z),P+Lift(Z+3.1),.05,.035,5,Ink(0x374443));
        for(int I=0;I<5;I++)Block(Zinc,0,0,Z+1.9+I*.25,1.52-I*.16,.033,.036,0x41494D);
        Emit(Details)->SetCullDistance(10000.f);
        auto* SnowCap=Emit(Frost);SnowCap->SetCastShadow(false);SnowCap->SetCullDistance(11600.f);
        Icicles.Add(SnowCap);
    }else if(H.Type==TEXT("garages")){
        Wall(0xAC7561);
        const int Count=FMath::Max(1,FMath::FloorToInt(W/3.33));
        const double Span=W/Count;
        const double Sign=Facing.Y;
        for(int I=0;I<Count;I++){
            const double X=Span*(I+.5)-W*.5,Y=Sign*(D*.5+.076);
            const uint32 C=(I%3==0)?0x47756D:(I%3==1)?0x765049:0x597E91;
            Block(Zinc,X,Y,1.31,Span-.28,.13,2.64,C);
            Block(Zinc,X,Y+Sign*.08,1.35,.043,.04,2.57,0x373D3F);
            for(double Edge:{-.45,.45})for(double YawLevel:{.42,2.21})
                Block(Rust,X+Edge*(Span-.28),Y+Sign*.08,YawLevel,.19,.085,.081,0x323A38);
            Block(Rust,X+.22,Y+Sign*.11,1.15,.22,.07,.17,0x57534C);
            Inscription(FString::FromInt(31+I),P+FVector(X+.84,Y+Sign*.10,2.25),FRotator(0,Sign>0?180:0,0),18);
        }
    }else if(H.Type==TEXT("tower")){
        // A red-brick, octagonal water tower and a pitched metal crown.
        B.Rod(Concrete,P-Lift(.45),P+Lift(1.42),2.55,2.55,8,Ink(0x975C4F));
        B.Rod(Concrete,P+Lift(1.4),P+Lift(13.45),2.31,1.97,8,Ink(0xA35941));
        B.Rod(Concrete,P+Lift(13.45),P+Lift(14.55),2.05,3.04,8,Ink(0xBC8564));
        B.Rod(Concrete,P+Lift(14.55),P+Lift(18.45),3.02,3.02,8,Ink(0xA44E3A));
        B.Rod(Zinc,P+Lift(18.45),P+Lift(21.3),3.44,.32,8,Ink(0x376763));
        B.Rod(Zinc,P+Lift(21.26),P+Lift(22.7),.12,.045,8,Ink(0x4D595D));
        for(double Level:{1.42,5.63,12.99,14.57,18.42}){
            const double R=Level>=14.?3.23:Level>10.?2.2:2.47;
            B.Rod(Concrete,P+Lift(Level-.12),P+Lift(Level+.12),R,R,8,Ink(0xDEC6A2));
        }
        for(int I=0;I<8;I++){
            const double T=PI/8.+I*PI/4.;
            const FVector Normal(FMath::Cos(T),FMath::Sin(T),0);
            B.Box(Concrete,P+Normal*2.8+Lift(16.55),FVector(.15,1.25,2.37),Ink(0xEEE2C5),T);
            B.Box(Glass,P+Normal*2.9+Lift(16.55),FVector(.09,.87,2.05),Ink(0x2C3D41),T);
            B.Box(Concrete,P+Normal*2.96+Lift(16.83),FVector(.08,.89,.09),Ink(0xE0CBAB),T);
            B.Box(Glass,P+Normal*2.02+Lift(9),FVector(.1,.45,1.41),Ink(0x27323B),T);
        }
    }else if(H.Type==TEXT("arcade")){
        Wall(0xB5694B);
        const int Sections=FMath::FloorToInt(W/3.3);
        for(double Side:{-1.,1.}){
            const double Y=Side*(D*.50+.12);
            for(double Level:{.42,4.35,7.44})Block(Concrete,0,Y,Level,W+.38,.42,.29,0xEAD3AB);
            for(int I=0;I<Sections;I++){
                const double X=W*((I+.5)/Sections-.5);
                Block(Concrete,X-W/(2.*Sections),Y,3.96,.29,.45,7.64,0xECD8B2);
                Block(Glass,X,Y,1.69,2.24,.15,2.78,0x293941);
                Block(Glass,X,Y,5.81,1.54,.15,1.94,0x48535A);
                if(I%3==0)WarmPane(X,Y+Side*.087,5.81,1.51,1.89,Side);
                Block(Concrete,X,Y+Side*.10,5.81,.085,.12,2.07,0xF4E7CE);
                Block(Concrete,X,Y,4.84,1.78,.26,.14,0xFAE5BD);
                for(int J=0;J<10;J++){
                    auto Arch=[&](int K,double Radius){
                        const double T=K*PI/10.;
                        return P+FVector(X+FMath::Cos(T)*Radius,Y+Side*.18,2.66+FMath::Sin(T)*Radius);
                    };
                    B.Quad(Concrete,Arch(J,1.13),Arch(J+1,1.13),Arch(J+1,1.41),Arch(J,1.41),
                        FVector(0,Side,0),Ink(0xEFD9B9));
                    B.Face(Glass,Arch(J,1.13),Arch(J+1,1.13),P+FVector(X,Y+Side*.16,2.66),
                        FVector(0,Side,0),Ink(0x293941));
                }
            }
            Block(Oxide,0,Y+Side*.44,4.36,5.73,.11,.73,0x744533);
            Inscription(TEXT("ТОРГОВЫЕ РЯДЫ"),P+FVector(0,Y+Side*.52,4.36),FRotator(0,Side>0?180:0,0),25);
        }
    }else if(Cottage&&W>=7.8&&D<8.5&&PlaceHouse(true,P,Facing,W,D)){
        Block(Concrete,0,0,-.179,W+.08,D+.011,.547,0x776D5E);
        const double X=.248*W,Y=.513*D;
        // Front and back dimensions follow the timber walls in Izba.glb.
        Block(Board,X,Y+.35,2.486,1.719,.986,.142,0x644B35);
        Block(Zinc,X,Y+.35,2.593,1.791,1.094,.082,0x555D59);
        for(double K:{-.711,.711}){
            Block(Board,X+K,Y+.75,1.217,.104,.104,2.489,0x65523D);
            B.Rod(Board,P+FVector(X+K,Y+.749,1.974),P+FVector(X+K,Y+.319,2.429),.057,.057,4,Ink(0x644C32));
        }
        Block(Oxide,X+.311,Y+.127,1.11,.083,.074,.185,0x534533);
        Block(Zinc,X+.241,Y+.184,1.134,.226,.051,.035,0x9B957D);
        FBatch Frost;
        Frost.Box(Ice,P+Turn({X,Y+.365,2.662}),{Facing.X?1.:1.73,Facing.X?1.73:1.,.092},Ink(0xD5DFE6));
        for(double Sign:{-1.,1.})for(int I=0;I<12;I++){
            const double Gap=FMath::Sin((I*2.7+H.X)*1.31);
            const auto Eave=P+Turn({W*(I-5.5)*.084,D*Sign*.599,2.85});
            Frost.Rod(Ice,Eave,Eave-Lift(.137+.28*Gap*Gap),.039,.005,4,Ink(0xC6D9E5));
        }
        auto* Fringe=Emit(Frost);Fringe->SetCastShadow(false);Fringe->SetCullDistance(8900.f);IceFringe.Add(Fringe);
    }else if(Cottage){
        Cabin(B,P,W,D,Z,false,false);
        FBatch Frost;
        for(double Side:{-1.,1.})for(double Y:{-.34,.06,.36})for(int I=0;I<6;++I){
            const double Fall=.12+.34*FMath::Square(FMath::Sin((H.X+Y+Side)*2.71+I*1.04));
            const auto Eave=P+Turn({Side*W*.55,Y*D+.113*I,Z*.79-.08});
            Frost.Rod(Ice,Eave,Eave-Lift(Fall),.047,.005,5,Ink(I%2?0xB3C9D2:0xDBE9EF));
        }
        auto* Fringe=Emit(Frost);Fringe->SetVisibility(Winter);
        Fringe->SetCastShadow(false);Fringe->SetCullDistance(9200.f);IceFringe.Add(Fringe);
        Block(Concrete,0,0,-.17,W+.13,D+.13,.59,0x7F7563);
        constexpr uint32 Colours[]={0x68AEA1,0x9CC8D4,0x7D9476,0xEBDEB4,0xC48B74};
        const int Variant=FMath::FloorToInt(FMath::Abs(H.X)+FMath::Abs(H.Y)*.13)%5;
        const uint32 Trim=Colours[Variant];
        // Whitewashed gateposts, a pane in the attic, painted eaves and a
        // small lean-to awning over the porch upstage the bare timber shell.
        for(double Side:{-1.,1.}){
            Block(Board,Side*(W*.5-.09),D*.5+.047,Z*.39,.18,.1,Z*.79,Trim);
            Block(Zinc,Side*(W*.527),D*.5-.12,Z*.35,.105,.11,Z*.77,0x536A6E);
            Block(Board,0,Side*(D*.5+.051),Z*.775,W+.12,.14,.14,Trim);
            Block(Glass,0,Side*(D*.52+.039),Z*.88,.47,.084,.45,0x3E535B);
            Block(Board,0,Side*(D*.52+.082),Z*.88,.039,.037,.48,Trim);
            B.Rod(Board,P+FVector(Side*W*.55,D*.55,Z*.79),P+FVector(0,D*.55,Z+.16),.075,.075,4,Ink(Trim));
        }
        const double DoorX=-W*.25,DoorY=.5*D+.11;
        for(double K:{-.584,.584}){
            Block(Board,DoorX+K,DoorY,1.079,.126,.123,2.158,Trim);
            for(double Level:{.378,1.782})Block(Zinc,DoorX+K*.907,DoorY+.031,Level,.043,.058,.158,0x3E4541);
        }
        Block(Board,DoorX,DoorY,2.131,1.381,.124,.141,Trim);
        Block(Zinc,DoorX+.403,DoorY+.043,.941,.073,.042,.183,0x525552);
        Block(Zinc,DoorX+.336,DoorY+.084,1.011,.168,.044,.036,0xBDB698);
        Block(Oxide,-W*.25,D*.5+.47,2.52,1.81,1.06,.08,0x57727B);
        for(double S:{-1.,1.})Block(Board,-W*.25+S*.77,D*.5+.93,1.23,.09,.09,2.48,Trim);
        if(Variant<2){
            const auto Bracket=P+FVector(W*.31,D*.5+.46,Z*.65);
            B.Rod(Zinc,Bracket-FVector(0,.51,0),Bracket,.042,.042,4,Ink(0x5D6972));
            B.Blob(Zinc,Bracket,FVector(.41,.084,.37),Ink(0xCAD1CD),8,4,.02);
            B.Rod(Zinc,Bracket-Lift(.26),Bracket+FVector(-.13,.37,-.04),.028,.034,4,Ink(0x495455));
        }
        for(double X:{.041*W,.324*W}){
            Block(Glass,X,D*.5+.1,1.65,1.27,.1,1.54,0x3D4D50);
            if(X<1.)WarmPane(X,D*.5+.161,1.65,1.25,1.52,1.);
            for(double Sign:{-1.,1.}){
                Block(Board,X+Sign*.68,D*.5+.19,1.65,.16,.1,1.82,Trim);
                Block(Board,X,D*.5+.19,1.65+Sign*.83,1.76,.10,.17,Trim);
            }
            Block(Board,X,D*.5+.20,1.65,.064,.125,1.57,0xF5E9CE);
            for(int J=-2;J<=2;J++)Block(Board,X+.3*J,D*.5+.19,2.65,.16,.13,.24-FMath::Abs(J)*.055,Trim);
        }
    }else if(H.Type==TEXT("fence")){
        const uint32 WoodTint=H.Y>0?0x609C9B:0x416A76;
        for(double K=-D*.5;K<=D*.5;K+=2.5)
            Block(Zinc,0,K,Z*.46,.16,.12,Z+.48,0x596656);
        for(double Y=-D*.5+.09;Y<D*.5;Y+=.19)
            Block(Board,0,Y,Z*.42,.068,.174,Z+.28,WoodTint);
        for(double Height:{.34,Z-.27})Block(Board,.047,0,Height,.064,D,.094,0x8B9978);
    }else if(H.Type==TEXT("bench")){
        for(double X:{-.96,.96}){
            Block(Oxide,X,.23,.39,.07,.07,.89,0x24574F);
            Block(Oxide,X,-.23,.20,.07,.07,.47,0x24574F);
            Block(Oxide,X,0,.37,.09,.63,.07,0x24574F);
        }
        for(int I=0;I<4;I++)Block(Board,0,-.24+.14*I,.44,W,.13,.06,0xB6743E);
        for(int I=0;I<2;I++)Block(Board,0,.24,.63+.15*I,W,.065,.127,0xBD804A);
    }else if(H.Type==TEXT("kiosk")){
        if(H.X==-19.&&H.Y==68.)return; // Built with the counter in AlderCity.
        Wall(0x356D70);
        for(double X=-1.98;X<=2.;X+=.18)Block(Oxide,X,D*.5+.025,1.49,.04,.05,2.95,0x376A67);
        Block(Glass,0,D*.5+.08,1.71,3.55,.09,1.02,0x597471);
        WarmPane(0,D*.5+.138,1.71,3.51,.96,1.);
        Block(Paper,0,D*.5+.15,1.71,.074,.08,1.06,0xD5D4C1);
        Block(Board,0,D*.5+.16,1.19,3.82,.33,.09,0xCCAE83);
        Block(Oxide,0,D*.5+.14,2.68,W+.08,.28,.66,0x963E32);
        Inscription(H.X==-30.?TEXT("СЛЕДОПЫТ"):TEXT("ШАУРМА"),P+FVector(0,D*.5+.30,2.69),FRotator(0,180,0),27);
    }else if(H.Type==TEXT("pipes")){
        for(double X:{-.20,.20}){
            B.Rod(Zinc,P+FVector(X,-D*.5,.92),P+FVector(X,D*.5,.92),.184,.184,9,Ink(0xA7A899));
            for(double Y=-D*.5;Y<D*.5;Y+=2.25)
                B.Rod(Rust,P+FVector(X,Y,.92),P+FVector(X,Y+.058,.92),.205,.205,9,Ink(0x875B46));
        }
        for(double Y=-D*.5+.5;Y<D*.5;Y+=5.)
            Block(Concrete,0,Y,.29,.86,.38,.97,0x848782);
    }else if(H.Type==TEXT("elevator")){
        for(int I=-2;I<=2;I++)for(double Side:{-1.,1.}){
            const FVector C=P+FVector(I*7.,Side*3.75,0);
            B.Rod(Concrete,C-Lift(1.2),C+Lift(16.),3.42,3.42,12,Ink(0xD6CEAF));
            B.Rod(Zinc,C+Lift(16.),C+Lift(18.2),3.56,1.02,12,Ink(0x7D8B88));
        }
        Block(Concrete,0,0,Z*.5,7,9,Z,0xBDB295);
        for(double I:{-3.75,3.75})Block(Zinc,0,I,18.44,36.,1.42,1.18,0x737879);
        Block(Oxide,0,0,21.32,7.22,9.12,2.11,0x567580);
        Inscription(TEXT("ЭЛЕВАТОР"),P+FVector(-3.71,0,21.34),FRotator(0,-90,0),69);
    }else if(H.Type==TEXT("stop")){
        Block(Oxide,0,-D*.41,1.35,W,.2,2.95,0x39818B);
        Block(Zinc,0,0,2.96,W+.31,D+.62,.22,0xBFB895);
        Block(Board,0,-.44,.52,W-.6,.51,.12,0x926545);
        for(double Side:{-1.,1.})Block(Oxide,Side*(W*.5-.1),0,1.35,.21,D,2.91,0x3C7C93);
        Inscription(H.X==-510?TEXT("ЛЕСНАЯ"):H.X==139?TEXT("ТРОИЦК"):H.Y>500?TEXT("НАГОРНЫЙ"):TEXT("ЕМАНЖЕЛИНСК"),P+FVector(0,-D*.41+.14,2.),FRotator(0,180,0),29);
    }else if(H.Type==TEXT("pump")){
        Block(Oxide,0,0,.83,1.3,1.2,1.91,0x3D7A72);
        Block(Glass,.66,0,1.32,.055,.86,.37,0x18272C);
        Block(Zinc,0,0,3.02,.52,.52,3.82,0xD4D3CC);
        Block(Oxide,2.,0,4.8,11.,16.1,.42,0xC74830);
        Block(Paper,2.,0,5.07,11.1,16.12,.16,0xEBEFE7);
        Inscription(TEXT("АИ-92"),P+FVector(.71,0,1.34),FRotator(0,90,0),16);
#include "AlderVillages.inl"
    }else if(H.Type==TEXT("garageCafe")){
        Wall(0xE3BF82);
        Block(Oxide,0,0,3.58,W+.14,D+.14,.77,0x99432E);
        for(double Y:{-5.3,-2.,1.4,4.75})Block(Glass,-W*.5-.1,Y,1.72,.13,2.91,2.26,0x628087);
        Block(Board,-W*.5-.16,0,1.05,.41,2.35,.105,0x916D51);
        Inscription(H.X==27.?TEXT("СТОЛОВАЯ   •   24 ЧАСА"):TEXT("КАФЕ   •   24 ЧАСА"),
            P+FVector(-W*.5-.12,0,3.6),FRotator(0,-90,0),32);
    }
    auto* Mesh=Emit(B);
    if(Cottage&&Facing.Y!=1.)Mesh->SetRelativeLocationAndRotation(Unreal(P-Turn(P))*100.,
        FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(-Facing.X,Facing.Y)),0));
    const bool Large=Z>4.5;
    Mesh->SetCullDistance(Large?84000.f:37500.f);
    Mesh->SetCastShadow(H.Type!=TEXT("fence")&&H.Type!=TEXT("glasshouse"));
}

void TownWeather(const FBatch (&Windows)[3]){
    // Group panes by building, floor and bay to vary lights without per-window draw calls.
    // Avoid a movable light, shadow or reflection capture per apartment.
    UMaterialInstanceDynamic* Glow=nullptr;
    const TCHAR* Path=TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour");
    if(auto* Shader=LoadObject<UMaterialInterface>(nullptr,Path,nullptr,LOAD_NoWarn)){
        Glow=UMaterialInstanceDynamic::Create(Shader,Owner);
        if(Glow){
            Glow->SetScalarParameterValue(TEXT("Opacity"),1.f);
            Glow->SetVectorParameterValue(TEXT("Color"),FLinearColor(1.7f,1.3f,.9f,1.f));
        }
    }
    if(Glow&&PassExtras[3])PassExtras[3]->SetMaterial(Glass,Glow);
    for(const FBatch& Area:Windows){
        if(Area.Sections[Glass].I.IsEmpty())continue;
        FBatch Rooms[6];
        const auto& Src=Area.Sections[Glass];
        for(int32 J=0;J+5<Src.P.Num();J+=6){
            const auto& P=Src.P[J];
            const int32 Slot=FMath::Abs(int32(P.X/250.)*11+int32(P.Y/305.)*7+int32(P.Z/175.)*13)%6;
            auto& Dst=Rooms[Slot].Sections[Glass];
            const int32 K=Dst.P.Num();
            for(int32 T=J;T<J+6;++T){
                Dst.P.Add(Src.P[T]);Dst.UV.Add(Src.UV[T]);Dst.N.Add(Src.N[T]);
                Dst.T.Add(Src.T[T]);Dst.C.Add(Src.C[T]);Dst.I.Add(K+Src.I[T]-J);
            }
        }
        for(const auto& Room:Rooms){
            if(Room.Sections[Glass].I.IsEmpty())continue;
            auto* Panes=Emit(Room);Panes->SetCastShadow(false);
            Panes->SetCullDistance(48000.f);
            if(Glow)Panes->SetMaterial(Glass,Glow);
            WindowGlow.Add(Panes);
        }
    }

    FBatch Wet;
    auto Pool=[&](double X,double Y,double Width,double Length){
        const FVector C(X,Y,SurfaceHeight(X,Y)+RoadHeight(X,Y)+.010);
        auto Rim=[&](int I){
            const double T=I*PI/8.;
            const double K=.5+.09*FMath::Sin(T*3.+X)+.05*FMath::Cos(T*5.+Y);
            return C+FVector(Width*K*FMath::Cos(T),Length*K*FMath::Sin(T),0);
        };
        for(int I=0;I<16;I++)Wet.Face(Water,C,Rim(I),Rim(I+1),FVector::UpVector,Ink(0x4B5B63));
    };
    Pool(-1.35,61.,.55,2.4);Pool(.75,76.,.87,1.95);Pool(3.1,74.,1.4,.46);
    Pool(121.35,0.,.56,2.6);Pool(126.9,-51.,.56,1.85);
    Pool(83.,-81.7,1.8,.65);Pool(108.,-91.5,2.2,.73);Pool(73.,-98.,1.53,.61);
    AddRoadWater(Wet,1);
}
void RoadsideLights(){
    // Only the few light sources within reach of the local camera are active.
    FBatch Poles;
    auto Lantern=[&](double X,double Y,double Direction){
        const FVector P=Foot(X,Y);
        const FVector Neck=P+FVector(Direction*1.52,0,5.62);
        Poles.Rod(Concrete,P-Lift(.1),P+Lift(5.15),.13,.085,6,Ink(0x9E9B91));
        Poles.Rod(Zinc,P+Lift(5.12),Neck,.054,.041,6,Ink(0x696B69));
        Poles.Box(Zinc,Neck,FVector(.69,.3,.2),Ink(0x5C6262));
        Poles.Box(Glass,Neck-Lift(.115),FVector(.59,.24,.055),Ink(0xFFD8A5));
        SolidTrees.Add(FVector(X,Y,.13));
        auto* Light=Make<UPointLightComponent>();
        Light->SetRelativeLocation(Unreal(Neck-Lift(.23))*100.);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetAttenuationRadius(1110);
        Light->SetCastShadows(false);
        Light->SetLightColor(Ink(0xFFD195),false);
        Light->SetIntensity(35.f);
        Light->SetVisibility(false);
        StreetLamps.Add(Light);
    };
    Lantern(-544.,-420.,1.);Lantern(1638.,857.,1.);Lantern(132.,-561.,1.);
    Lantern(-9.,56.,1.);Lantern(9.5,83.,-1.);Lantern(46.,97.,1.);
    Lantern(118.,22.,1.);Lantern(118.,-55.,1.);Lantern(99.,-72.,-1.);
    Lantern(64.,-75.,1.);Lantern(86.,-100.,-1.);Lantern(107.,-87.,-1.);
    Lantern(20.,364.,-1.);Lantern(-1581.,238.,-1.);Lantern(-460.,-1039.,-1.);
    Emit(Poles)->SetCastShadow(false);
    // Each board faces the approaching driver, including the decision points
    // where the town shortcut rejoins the long ring road.
    auto Sign=[&](double X,double Y,bool FacingSouth,const TCHAR* Top,const TCHAR* Bottom){
        const FVector P=Foot(X,Y);
        const double Side=FacingSouth?1.:-1.;
        FBatch BoardMesh;
        for(double Offset:{-1.3,1.3}){
            const FVector Heel=P+FVector(Offset,0,0);
            BoardMesh.Rod(Zinc,Heel-Lift(.18),Heel+Lift(3.1),.072,.061,6,Ink(0x8B9493));
            SolidTrees.Add(FVector(Heel.X,Heel.Y,.08));
        }
        BoardMesh.Box(Paper,P+Lift(2.84),FVector(4.98,.11,1.55),Ink(0xE2E6D8));
        BoardMesh.Box(Oxide,P+Lift(2.84),FVector(4.87,.13,1.44),Ink(0x1C4E8B));
        const FRotator Rotation(0,FacingSouth?180.:0.,0);
        Inscription(Top,P+FVector(0,Side*.08,3.14),Rotation,22);
        Inscription(Bottom,P+FVector(0,Side*.08,2.54),Rotation,21);
        Emit(BoardMesh)->SetCullDistance(23000.f);
    };
    Sign(-528.,-371.,true,TEXT("СТАНЦИЯ"),TEXT("ПЕРЕЕЗД   80 м"));
    Sign(-512.,-539.,false,TEXT("СТАНЦИЯ"),TEXT("ПЕРЕЕЗД   80 м"));
    Sign(-1561.,-171.,false,TEXT("СОСНОВЫЙ ПЛЁС"),TEXT("ПЛЯЖ   100 м"));
    Sign(-8.,101.,false,TEXT("А-310   ПРЯМО"),TEXT("ТРОИЦК   НАЛЕВО"));
    Sign(9.,254.,true,TEXT("ЧЕЛЯБИНСК"),TEXT("ГАРАЖИ   ПРЯМО"));
    Sign(-9.,232.,false,TEXT("АЗС   •   КАФЕ"),TEXT("100 м"));
    Sign(-1561.,459.,true,TEXT("ЕМАНЖЕЛИНСК"),TEXT("100 м"));
    Sign(115.,-372.,false,TEXT("ТРОИЦК"),TEXT("ЦЕНТР   300 м"));
    Sign(115.,-119.,false,TEXT("МАГАЗИН   •   БАНЯ"),TEXT("НАПРАВО"));
}
void UpdateTract(const JPtr& State){
    const auto Player=Obj(State,TEXT("player"));
    const FVector Position(Num(Player,TEXT("x")),Num(Player,TEXT("z")),0);
    const double Hour=Num(State,TEXT("hour"));
    const bool Lit=Hour<(Winter?7.8:6.)||Hour>(Winter?16.5:18.)||Weather==TEXT("snow")||Weather==TEXT("blizzard")||Weather==TEXT("fog")||Weather==TEXT("rain")||Weather==TEXT("storm");
    const bool Outage=DistrictOutage(Num(State,TEXT("elapsed")));
    if(IsValid(Lamp)&&Lamp->IsVisible()==Outage)Lamp->SetVisibility(!Outage);
    int32 Index=0;
    for(auto* Panes:WindowGlow){
        const int32 Bucket=(Index++*5+int32(Num(State,TEXT("day"))))%6;
        const double Rise=Hour>=12.?18.+.63*Bucket:5.1+.36*Bucket;
        const bool On=!Outage&&(Hour>=12.?Hour>Rise:Hour<Rise&&(Bucket<2||Hour>3.7+.23*Bucket||Hour<.47*Bucket));
        if(IsValid(Panes)&&Panes->IsVisible()!=On)Panes->SetVisibility(On);
    }
    const bool Wet=Weather==TEXT("rain")||Weather==TEXT("storm");
    for(int I=0;I<2;++I)if(IsValid(RiverSheet[I])&&RiverSheet[I]->IsVisible()!=(Winter==(I==1)))
        RiverSheet[I]->SetVisibility(Winter==(I==1));
    for(auto* Fringe:IceFringe)if(IsValid(Fringe)&&Fringe->IsVisible()!=Winter)Fringe->SetVisibility(Winter);
    RoadWater(Wet,Num(State,TEXT("elapsed")));
    FieldLife(Position,Num(State,TEXT("elapsed")),Hour,Wet);
    const double Flicker=FMath::Fmod(Num(State,TEXT("elapsed")),27.);
    int LampNumber=0;
    for(auto* Source:StreetLamps){
        if(!IsValid(Source))continue;
        const bool Dim=(LampNumber++%11==3)&&(Flicker<.09||(Flicker>.17&&Flicker<.27));
        const bool Show=Lit&&!Dim&&!Outage&&(Source->GetRelativeLocation()*.01-Unreal(Position)).SizeSquared()<FMath::Square(90.);
        if(Source->IsVisible()!=Show)Source->SetVisibility(Show);
    }
    UpdateCrowns(Position);
    RaceArch(State);
    TownLife(State,Position,Num(State,TEXT("elapsed")));
    UpdateRail(Num(State,TEXT("elapsed")),Position);
    UpdateTrafficFleet(State,Position,Lit);
    UpdatePass(State,Position,Lit&&!Outage);
}
