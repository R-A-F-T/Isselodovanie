// Included inside FAlderScenery. The body, forelegs, lower legs, feet, tail and
// neck have their own transforms. All animal modelling dimensions are metres.
struct FFaunaParts {
    UProceduralMeshComponent *Head=nullptr,*Tail=nullptr;
    UProceduralMeshComponent *Shin[4]={},*Paw[4]={};
    FVector Hip[4],Pivot,Rear;
    double Length=0,Width=0,Height=0,Depth=0,Offset=0;
    bool Rabbit=false,Hoof=false,Dog=false,Cat=false;
};
TMap<USceneComponent*,FFaunaParts> FaunaParts;
struct FFishingRig {
    UProceduralMeshComponent *Rod=nullptr,*Line=nullptr,*Float=nullptr,*Ripple=nullptr,*Catch=nullptr;
};
FFishingRig FishingRigs[4];
TMap<FString,UProceduralMeshComponent*> ForestFinds;
UProceduralMeshComponent* TrailMarks[16]={};
void ResetNature(){
    FaunaParts.Reset();
    ForestFinds.Reset();
    for(auto& Rig:FishingRigs)Rig=FFishingRig{};
    for(auto& Stamp:TrailMarks)Stamp=nullptr;
}

static FLinearColor FurBlend(FLinearColor A,FLinearColor B,double Amount){
    return FMath::Lerp(A,B,float(FMath::Clamp(Amount,0.,1.)));
}
// Elliptical sections with oblique backs and discrete coat markings. A single
// skin joins the rump to the ribcage and shoulders, including the boar's hump.
struct FHideRing {double Y,Height,HalfWidth,Rise;};
static void ShapeHide(FBatch& B,const FHideRing* Rows,int Count,FLinearColor Side,
                      FLinearColor Back,FLinearColor Belly,bool Saddle){
    constexpr int N=14;
    auto Point=[](const FHideRing& Row,int Index){
        const double Angle=2.*PI*Index/N;
        return FVector(Row.HalfWidth*FMath::Cos(Angle),Row.Y,Row.Height+Row.Rise*FMath::Sin(Angle));
    };
    auto Normal=[](const FHideRing& Row,int Index){
        const double Angle=2.*PI*Index/N;
        return FVector(FMath::Cos(Angle)/Row.HalfWidth,0,FMath::Sin(Angle)/Row.Rise).GetSafeNormal();
    };
    for(int R=1;R<Count;R++){
        const auto& A=Rows[R-1];const auto& D=Rows[R];
        for(int I=0;I<N;I++){
            const double Height=FMath::Sin(2.*PI*(I+.5)/N);
            const double Mask=Saddle?(R<3||R>Count-3?.68:.05):.32;
            const auto Shade=Height>Mask?FurBlend(Side,Back,.4+.6*Height):
                Height<-.52?FurBlend(Side,Belly,.52-Height*.35):Side;
            const FVector P=Point(A,I),Q=Point(A,I+1),U=Point(D,I+1),V=Point(D,I);
            const FVector NP=Normal(A,I),NQ=Normal(A,I+1),NU=Normal(D,I+1),NV=Normal(D,I);
            const FVector Out=NP+NU;
            B.Face(Canvas,P,Q,U,Out,Shade,NP,NQ,NU);
            B.Face(Canvas,P,U,V,Out,Shade,NP,NU,NV);
            if(R==1)B.Face(Canvas,P,Q,{0,A.Y,A.Height},{0,1,0},Side);
            if(R==Count-1)B.Face(Canvas,V,U,{0,D.Y,D.Height},{0,-1,0},Side);
        }
    }
}

UProceduralMeshComponent* ForestPickup(const FString& Key){
    FBatch B;
    if(Key==TEXT("mushroom")){
        for(int I=0;I<5;I++){
            const double H=.11+.022*(I%3),R=.052+.014*(I%3);
            const FVector P(.127*FMath::Cos(I*2.35),.14*FMath::Sin(I*2.35),0);
            B.Rod(Canvas,P,P+FVector(.01,0,H),.027,.016,8,Ink(0xE2D9BE));
            B.Blob(Canvas,P+FVector(.01,0,H),{R,R,.026},Ink(0xD4BA8A),10,4,.02);
            B.Blob(Canvas,P+FVector(.01,0,H+.019),{R*1.04,R*1.04,.04},Ink(I%2?0x9E4D22:0xB96931),10,4,.06);
        }
    }else if(Key==TEXT("berries")){
        for(int I=0;I<7;I++){
            const double A=I*2.4,H=.37+.11*(I%3);
            FVector End(.26*FMath::Cos(A),.26*FMath::Sin(A),H);
            B.Rod(Bark,FVector::ZeroVector,End,.012,.004,5,Ink(0x635734));
            for(int J=1;J<5;J++){
                const FVector Leaf=End*(.18+J*.2)+FVector(J%2?.054:-.054,.02,0);
                B.Blob(Alder,Leaf,{.104,.094,.06},Ink((J+I)%2?0x40803C:0x6E9349),7,3,.18);
            }
            for(int J=0;J<5;J++){
                const FVector P=End+FVector(.055*FMath::Cos(J*2.4),.072*FMath::Sin(J*2.4),.062-.021*J);
                B.Blob(Canvas,P,{.022,.022,.023},Ink(J%2?0x9D2139:0xD8243D),7,4,.01);
            }
        }
    }else if(Key==TEXT("antler")){
        FVector Last(-.3,0,.03);
        for(int I=1;I<=6;I++){
            const FVector P(-.3+.11*I,.078*FMath::Sin(I*.92),.047);
            B.Rod(Canvas,Last,P,.036-.004*I,.032-.004*I,7,Ink(0xC5AC8F));
            if(I>1)B.Rod(Canvas,Last,Last+FVector(.067,.10+.017*I,.06+I*.012),.019,.001,6,Ink(0xDBC3A2));
            Last=P;
        }
    }else if(Key==TEXT("fur")){
        B.Rod(Bark,FVector(-.13,0,0),FVector(.16,.02,.29),.021,.009,6,Ink(0x615241));
        for(int I=0;I<7;I++)
            B.Blob(Canvas,{.064-.015*I,.024*FMath::Sin(I*2.),.19-I*.012},{.043,.044,.103},Ink(I%2?0xCEBCA4:0xA08A69),7,4,.23);
    }else{
        B.Rod(Canvas,{-.18,0,.02},{.15,0,.08},.006,.002,5,Ink(0xE3DBC7));
        for(int I=0;I<10;I++)for(double Side:{-1.,1.}){
            const FVector P(-.1+.024*I,0,.035+.0043*I);
            B.Rod(Canvas,P,P+FVector(.074,Side*.045*FMath::Sin((I+.45)*PI/10.),.015),.013,.002,4,Ink(I<6?0xEBE8D9:0x52636D));
        }
    }
    auto* Piece=Emit(B);Piece->SetCastShadow(false);return Piece;
}

void Forage(const JPtr& State){
    TSet<FString> Live;
    for(const auto& V:Array(State,TEXT("forage"))){
        const JPtr Data=V->AsObject();
        if(!Data)continue;
        const FString Id=Str(Data,TEXT("id"));
        Live.Add(Id);
        auto*& Piece=ForestFinds.FindOrAdd(Id);
        if(!Piece)Piece=ForestPickup(Str(Data,TEXT("key")));
        const double X=Num(Data,TEXT("x")),Z=Num(Data,TEXT("z"));
        Piece->SetRelativeLocation(Unreal(FVector(X,Z,Ground(X,Z,Winter)+.015))*100.);
        Piece->SetHiddenInGame(false);
    }
    for(auto& Pair:ForestFinds)if(!Live.Contains(Pair.Key))Pair.Value->SetHiddenInGame(true);
    int Used=0;
    for(const auto& V:Array(State,TEXT("tracks"))){
        const JPtr Data=V->AsObject();
        if(!Data||Used>=16)break;
        auto*& Stamp=TrailMarks[Used++];
        if(!Stamp){
            FBatch B;
            for(double Side:{-1.,1.}){
                const FVector Centre(.108*Side,.182*Side,.002);
                B.Blob(Soil,Centre,{.047,.063,.004},Ink(0x463C2D),7,3,.01);
                for(int T=-1;T<=1;T++)
                    B.Blob(Soil,Centre+FVector(.033*T,-.075,.001),{.014,.023,.004},Ink(0x594434),5,3,.01);
            }
            Stamp=Emit(B);Stamp->SetCastShadow(false);
        }
        const double X=Num(Data,TEXT("x")),Z=Num(Data,TEXT("z"));
        const double Life=Num(Data,TEXT("until"))-Num(State,TEXT("elapsed"));
        const double Size=(Winter?1.:.76)*FMath::Clamp(Life*.5,.02,1.);
        const FQuat Facing=FRotator(0,FMath::RadiansToDegrees(Num(Data,TEXT("heading"))),0).Quaternion();
        Stamp->SetHiddenInGame(false);
        Stamp->SetWorldTransform(FTransform(Facing,Unreal(FVector(X,Z,Ground(X,Z,Winter)+.024))*100.,FVector(Size,Size,1.)));
    }
    for(int I=Used;I<16;I++)if(TrailMarks[I])TrailMarks[I]->SetHiddenInGame(true);
}

// Rod grip shared by the hands and the pole, including remote players.
FVector FishingHand(const JPtr& Person,bool RightHand)const{
    const JPtr P=Obj(Person,TEXT("player")),F=Obj(Person,TEXT("fishing"));
    const double X=-100.*Num(P,TEXT("z")),Y=100.*Num(P,TEXT("x"));
    const double Yaw=Num(F,TEXT("yaw")),C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
    const bool InBoat=!Str(P,TEXT("boat")).IsEmpty();
    const double H=InBoat?87.:Flag(Person,TEXT("crouched"))?67.:131.;
    const double BaseZ=InBoat?100.*(WaterLevel+Num(P,TEXT("lift"))):Owner->GroundAt(X,Y);
    const double Raise=Str(F,TEXT("phase"))==TEXT("cast")?15.*FMath::Sin(Num(F,TEXT("air"))*PI):0.;
    const double Along=RightHand?37.:31.,Side=RightHand?14.:6.;
    return FVector(X+Along*C-Side*S,Y+Along*S+Side*C,BaseZ+H+Raise-(RightHand?0.:6.));
}
void MakeFishingRig(FFishingRig& Rig){
    const auto Black=Ink(0x202B33),Cork=Ink(0xC9A164),Steel=Ink(0xB7BAB6);
    FBatch B;
    B.Rod(Canvas,{0,.28,0},{0,-.17,0},.023,.020,12,Cork);
    B.Rod(Zinc,{0,.29,0},{0,.25,0},.024,.024,12,Black);
    for(int I=0;I<4;I++){
        const double A=-.17-.52*I;
        B.Rod(Canvas,{0,A,0},{0,A-.52,0},.018-.0034*I,.0146-.0034*I,9,Black);
        B.Rod(Zinc,{0,A,0},{0,A-.045,0},.019-.0034*I,.0185-.0034*I,9,Ink(0xC14B24));
        B.Rod(Zinc,{0,A-.045,0},{0,A-.063,0},.0186-.0034*I,.0184-.0034*I,9,Steel);
        B.Rod(Zinc,{0,A-.47,0},{0,A-.47,-.034},.006,.006,5,Steel);
    }
    B.Rod(Zinc,{0,.061,-.018},{0,.061,-.093},.009,.013,8,Steel);
    B.Rod(Zinc,{0,.084,-.093},{0,.013,-.093},.041,.038,12,Black);
    B.Rod(Zinc,{0,.017,-.093},{0,-.021,-.093},.038,.033,12,Ink(0xD4A64A));
    B.Rod(Zinc,{0,.05,-.094},{-.064,.05,-.094},.008,.008,7,Steel);
    B.Rod(Zinc,{-.064,.05,-.094},{-.064,.05,-.043},.008,.008,7,Black);
    Rig.Rod=Emit(B);
    FBatch Line;
    Line.Rod(Canvas,FVector::ZeroVector,Lift(1.),.002,.002,4,Ink(0xCECBB3));
    Rig.Line=Emit(Line);
    FBatch FloatMesh;
    FloatMesh.Blob(Canvas,Lift(.018),{.048,.048,.095},Ink(0xF9EEE2),12,6,.01);
    FloatMesh.Blob(Canvas,Lift(.078),{.045,.045,.072},Ink(0xFF4716),12,5,.01);
    FloatMesh.Rod(Canvas,Lift(.10),Lift(.27),.011,.008,7,Ink(0xF83916));
    FloatMesh.Rod(Canvas,Lift(-.074),Lift(-.19),.012,.011,7,Black);
    Rig.Float=Emit(FloatMesh);
    FBatch Ripple;
    for(int I=0;I<22;I++){
        const double A=I*2.*PI/22.,D=(I+1.)*2.*PI/22.;
        if(I==7||I==18)continue;
        Ripple.Rod(Foam,{FMath::Cos(A),FMath::Sin(A),0},{FMath::Cos(D),FMath::Sin(D),0},
                   .013,.013,4,Ink(0xA9C6C1));
    }
    Rig.Ripple=Emit(Ripple);
    FBatch Fish;
    Fish.Blob(Canvas,FVector::ZeroVector,{.056,.168,.085},Ink(0xCCD4AB),12,6,.015);
    Fish.Blob(Canvas,Lift(.048),{.051,.15,.043},Ink(0x536D5F),10,5,.015);
    for(double Side:{-1.,1.}){
        Fish.Face(Canvas,{0,.095,0},{0,.235,.073},{0,.228,-.076},{Side,0,0},Ink(0xB1612C));
        Fish.Blob(Canvas,{Side*.039,-.102,.021},{.009,.013,.012},Ink(0x161C1D),7,4,.001);
        Fish.Rod(Canvas,{Side*.04,-.048,-.022},{Side*.078,.018,-.075},.016,.005,5,Ink(0xC67343));
    }
    Rig.Catch=Emit(Fish);
    for(auto* Part:{Rig.Ripple,Rig.Line,Rig.Float,Rig.Catch})Part->SetCastShadow(false);
}
void UpdateFishing(const JPtr& State){
    int Used=0;
    auto Draw=[&](const JPtr& Person){
        const JPtr F=Obj(Person,TEXT("fishing"));
        if(!Flag(F,TEXT("active"))||Used>=4||Flag(State,TEXT("preview")))return;
        FFishingRig& Rig=FishingRigs[Used++];
        if(!Rig.Rod)MakeFishingRig(Rig);
        const FVector Grip=FishingHand(Person,true);
        const FString Phase=Str(F,TEXT("phase"));
        const bool Aim=Phase==TEXT("aim"),Thrown=Phase==TEXT("cast"),Reel=Phase==TEXT("reel");
        const double Age=Num(F,TEXT("timer")),Air=Num(F,TEXT("air")),Tension=Num(F,TEXT("tension"));
        const double Yaw=FMath::RadiansToDegrees(Num(F,TEXT("yaw")));
        const double Sweep=Thrown?48.*FMath::Sin(PI*Air)*FMath::Cos(PI*Air):0.;
        const FQuat Angle=FRotator((Aim?16.:7.)+Sweep+12.*Tension,Yaw,0.).Quaternion();
        Rig.Rod->SetHiddenInGame(false);
        Rig.Rod->SetWorldLocationAndRotation(Grip,Angle);
        const FVector Tip=Grip+Angle.RotateVector(FVector(225.,0.,0.));
        const double Progress=Num(F,TEXT("progress"));
        const double Dip=Num(F,TEXT("dip"));
        const FVector Landing(-100.*Num(F,TEXT("z")),100.*Num(F,TEXT("x")),100.*WaterLevel);
        FVector FloatPos=Landing;
        if(Aim)FloatPos=Tip-FVector(0,0,37.);
        else if(Thrown)FloatPos=FMath::Lerp(Tip,Landing,Air)+FVector(0,0,190.*FMath::Sin(PI*Air));
        else if(Reel){
            // The final few centimetres are lifted above the jetty.
            const double Pull=Num(F,TEXT("pull"),.7);
            FloatPos=FMath::Lerp(Landing,FVector(Tip.X,Tip.Y,Landing.Z),Progress*Pull);
            FloatPos=FMath::Lerp(FloatPos,Tip-FVector(0,0,64.),Ease(.87,1.,Progress));
        }
        FloatPos.Z-=Dip*100.;
        Rig.Float->SetHiddenInGame(false);
        Rig.Float->SetWorldLocation(FloatPos);
        const FVector Line=FloatPos-Tip;
        Rig.Line->SetHiddenInGame(Line.Size()<.05);
        if(Line.Size()>.05)Rig.Line->SetWorldTransform(FTransform(
            FRotationMatrix::MakeFromZY(Line,Angle.GetRightVector()).ToQuat(),Tip,FVector(1.,1.,Line.Size()*.01)));
        const bool bRipple=!Thrown&&!Aim&&Progress<.87;
        Rig.Ripple->SetHiddenInGame(!bRipple);
        if(bRipple){
            const double Radius=.14+.67*FMath::Frac(Age*(Reel?1.8:.69));
            Rig.Ripple->SetWorldTransform(FTransform(FQuat::Identity,FVector(FloatPos.X,FloatPos.Y,Landing.Z+2.),
                                                     FVector(Radius,Radius,.5)));
        }
        Rig.Catch->SetHiddenInGame(!Reel);
        if(Reel){
            const double Flop=FMath::Sin(19.*Age);
            Rig.Catch->SetWorldLocationAndRotation(FloatPos-FVector(0,0,9.-12.*Flop),
                FRotator(26.*Flop-60.*Ease(.9,1.,Progress),Yaw+19.*Flop,22.*Flop).Quaternion());
        }
    };
    Draw(State);
    for(const auto& Friend:Array(State,TEXT("friends")))Draw(Friend->AsObject());
    for(int I=Used;I<4;I++){
        const auto& Rig=FishingRigs[I];if(!Rig.Rod)continue;
        for(auto* Part:{Rig.Rod,Rig.Float,Rig.Line,Rig.Ripple,Rig.Catch})Part->SetHiddenInGame(true);
    }
}
