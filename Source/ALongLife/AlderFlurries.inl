// Fixed pools. The large cells wrap in world space, independently of camera
// yaw and driving speed. No collision, particle ticks or vertex uploads.
struct FSheddingSnow {
    FSkyBank Flakes;
    FVector Origin=FVector::ZeroVector;
    double Born=-12.,Duration=0.;
};
FSkyBank SquallCells[16],GroundSpindrift[6],LampSnow[2],MiddleSnow[3];
FSheddingSnow Shedding[3];
double LastWeatherScan=-1.,NextSnowSlide=0.,ExposureToWind=1.,ShelterAttenuation=0.;
int32 NextEave=0;
void ResetFlurries(){
    for(auto& K:SquallCells)K=FSkyBank{};
    for(auto& K:GroundSpindrift)K=FSkyBank{};
    for(auto& K:LampSnow)K=FSkyBank{};
    for(auto& K:MiddleSnow)K=FSkyBank{};
    for(auto& K:Shedding)K=FSheddingSnow{};
    LastWeatherScan=-1.;NextSnowSlide=0.;ExposureToWind=1.;ShelterAttenuation=0.;NextEave=0;
}
static void FlakeFold(FBatch& B,FVector P,double Width,FVector Trail,FLinearColor Col)
{
    // Crossing, double-sided facets read from both side windows too.
    for(FVector Step:{FVector(Width,0.,0.),FVector(0.,Width,0.)}){
        const auto N=FVector::CrossProduct(Step,Trail).GetSafeNormal();
        B.Face(Canvas,P-Step,P+Step,P+Trail,N,Col);
        B.Face(Canvas,P-Step,P+Step,P+Trail,-N,Col);
    }
}
void BuildFlurries()
{
    if(!IsValid(VapourMaterial()))return;
    FRandomStream R(Seed^0x57AE2);
    auto Install=[this](const FBatch& B){
        FSkyBank Layer=SkyMesh(B,0.f);
        if(IsValid(Layer.Mesh))Layer.Mesh->SetVisibility(false);
        return Layer;
    };
    for(auto& Cell:SquallCells){
        FBatch Field;
        for(int I=0;I<288;I++){
            const double W=R.FRandRange(.024f,.066f);
            const FVector P(R.FRandRange(-36.f,36.f),R.FRandRange(-36.f,36.f),R.FRandRange(-4.f,18.f));
            FlakeFold(Field,P,W,FVector(-W*3.1,-W*.49,W*1.76),Ink(I%4?0xDDE3EA:0x9EAEBD));
        }
        // Low-opacity snow curtains beyond the detailed flakes. The vapour
        // material fades at grazing angles, so no billboard edge is visible.
        for(int K=0;K<5;K++){
            const FVector C(R.FRandRange(-24.f,24.f),R.FRandRange(-27.f,27.f),R.FRandRange(.2f,4.6f));
            Field.Blob(Canvas,C,{17.,6.1,3.8},FLinearColor(.61f,.72f,.81f,.24f),8,5,.25f,K*.63f);
        }
        Cell=Install(Field);
    }
    for(int K=0;K<3;K++){
        FBatch Field;
        for(int I=0;I<388;I++){
            const double A=R.FRandRange(0.f,6.2832f),Radius=R.FRandRange(16.f,56.f);
            const double W=R.FRandRange(.018f,.043f);
            const FVector P(Radius*FMath::Cos(A),Radius*FMath::Sin(A),R.FRandRange(-3.9f,10.3f));
            FlakeFold(Field,P,W,FVector(-W*(.35+K*1.32),W*.21,W*(1.53+K*.12)),Ink(0xD6E4EC));
        }
        MiddleSnow[K]=Install(Field);
    }
    for(auto& Swirl:GroundSpindrift){
        FBatch Field;
        for(int I=0;I<64;I++){
            const double W=R.FRandRange(.009f,.023f);
            const FVector P(R.FRandRange(-3.7f,3.7f),R.FRandRange(-1.61f,1.61f),R.FRandRange(.045f,.28f));
            const FVector V(-R.FRandRange(.18f,.61f),-.021,.011);
            const FVector Up=Lift(W);
            for(double Side:{-1.,1.})Field.Face(Canvas,P-Up,P+Up,P+V,{0,Side,0},Ink(0xD7E4EA));
        }
        for(int J=0;J<6;J++)Field.Blob(Canvas,{J*.97-2.51,.59*FMath::Sin(J*1.6),.124},
            {1.87,.74,.15+.04*(J%3)},FLinearColor(.54f,.64f,.71f,.38f),9,4,.26f);
        Swirl=Install(Field);
    }
    for(auto& Beam:LampSnow){
        FBatch Flakes;
        for(int I=0;I<95;I++){
            const double Range=R.FRandRange(.8f,16.9f),W=R.FRandRange(.011f,.027f);
            const FVector P(R.FRandRange(-.1f,.1f)*Range,-Range,R.FRandRange(-.48f,.44f));
            FlakeFold(Flakes,P,W,{W*.61,0.,W*1.73},Ink(I%4?0xFFDFA9:0xEDF2FF));
        }
        Beam=Install(Flakes);
    }
    for(auto& Drop:Shedding){
        FBatch Flakes;
        for(int I=0;I<52;I++){
            const FVector P(R.FRandRange(-.31f,.31f),R.FRandRange(-.21f,.21f),R.FRandRange(-.22f,.28f));
            const double W=R.FRandRange(.014f,.073f);
            FlakeFold(Flakes,P,W,{W*.51,0.,W*1.83},Ink(I%3?0xDAE6ED:0xA8B6C5));
        }
        Drop.Flakes=Install(Flakes);
    }
}
static bool SnowOpacity(const FSkyBank& Layer,double Alpha)
{
    if(!IsValid(Layer.Mesh)||!IsValid(Layer.Tint))return false;
    const bool Visible=Alpha>.004;
    if(Layer.Mesh->IsVisible()!=Visible)Layer.Mesh->SetVisibility(Visible);
    if(Visible)Layer.Tint->SetScalarParameterValue(TEXT("Opacity"),float(Alpha));
    return Visible;
}
// Use the rotated local coordinates of the model placed by TractBuilding.
// The imported izba and the fallback timber cabin have different roof pitches.
FVector CottageRoofPoint(const FBuilding& House,bool bPipe,double Pulse)
{
    const auto Facing=StreetFacing(House);
    const bool Across=Facing.X!=0.;
    const double W=Across?House.D:House.W,D=Across?House.W:House.D;
    const bool Imported=W>=7.8&&D<8.5&&HouseMeshes[1];
    const double Side=Pulse<0.?-1.:1.;
    const auto Offset=bPipe?
        (Imported?FVector(W*.1413,0.,5.29):FVector(W*.24,-D*.23,House.H+1.25)):
        (Imported?FVector(W*(Pulse*.4),D*(Side>0?.718:-.602),2.85):FVector(Side*W*.55,D*Pulse*.35,House.H*.79));
    return Foot(House.X,House.Y)+FVector(Offset.X*Facing.Y+Offset.Y*Facing.X,
                                        Offset.Y*Facing.Y-Offset.X*Facing.X,Offset.Z);
}
// Reuse the indexes of nearby crowns populated by UpdateCrowns. Buildings
// are sampled at most twice a second. Dense woods soften surface winds.
void CheckSnowShelter(FVector Here,bool Whiteout)
{
    if(SkyAge-LastWeatherScan<.53)return;
    LastWeatherScan=SkyAge;
    int32 Branches=0;
    double Best=37.*37.;
    FVector Origin=FVector::ZeroVector;
    const bool Due=SkyAge>=NextSnowSlide;
    const double Pulse=FMath::Sin(SkyAge*3.1);
    for(const auto& Pool:CrownPool)for(const auto& Slot:Pool){
        if(Slot.Target<0||Slot.Target>=CrownSpots.Num())continue;
        const auto& Tree=CrownSpots[Slot.Target];
        const double D=FMath::Square(Tree.BasePoint.X-Here.X)+FMath::Square(Tree.BasePoint.Y-Here.Y);
        if(D<28.*28.)++Branches;
        if(!Due||D>=Best||D<3.)continue;
        Best=D;
        Origin=Tree.BasePoint+FVector(Tree.Height*.075,.36*Pulse,Tree.Height*(.52+.16*Pulse));
    }
    int32 Blocks=0;
    for(const auto& House:Buildings){
        if(House.H<2.8||House.H>24.||FMath::Abs(House.X-Here.X)>House.W*.5+42.||
            FMath::Abs(House.Y-Here.Y)>House.D*.5+42.)continue;
        const bool Cottage=House.Type==TEXT("cottage");
        if(!Cottage&&House.Type!=TEXT("panel")&&House.Type!=TEXT("garages"))continue;
        ++Blocks;
        if(!Due)continue;
        const auto Point=Cottage?CottageRoofPoint(House,false,Pulse):Foot(House.X,House.Y)+
            FVector((Here.X>House.X?1.:-1.)*(House.W*.5+.28),House.D*.35*Pulse,House.H+.17);
        const double D=FMath::Square(Point.X-Here.X)+FMath::Square(Point.Y-Here.Y);
        if(D>=Best||D<2.)continue;
        Best=D;Origin=Point;
    }
    ShelterAttenuation=FMath::Min(.73,Branches*.054+Blocks*.064);
    if(!Due)return;
    NextSnowSlide=SkyAge+(Whiteout?1.48:4.7)+.63*Pulse;
    if(Best>=37.*37.)return;
    auto& Slide=Shedding[NextEave];NextEave=(NextEave+1)%3;
    Slide.Born=SkyAge;Slide.Origin=Unreal(Origin)*100.;
    const double Height=Slide.Origin.Z-Owner->GroundAt(Slide.Origin.X,Slide.Origin.Y);
    Slide.Duration=FMath::Sqrt(FMath::Max(.0,Height/490.5));
}
void SnowDepthFX(const JPtr& State,const FVector& Eye,float Dt,bool Roof,bool Cabin)
{
    const bool Whiteout=Weather==TEXT("blizzard");
    const bool Snow=Whiteout||Weather==TEXT("snow");
    const double Time=Num(State,TEXT("elapsed"));
    const FVector Here(Eye.Y*.01,-Eye.X*.01,0.);
    if(Snow)CheckSnowShelter(Here,Whiteout);
    ExposureToWind+=((1.-ShelterAttenuation)-ExposureToWind)*FMath::Clamp(double(Dt)*1.48,0.,1.);
    const double Gale=.53+.31*FMath::Sin(Time*.47)+.16*FMath::Sin(Time*1.71+2.42);
    const double Day=Ease(.25,.84,FMath::Cos((Num(State,TEXT("hour"))-12.)*PI/12.));
    // A front can pass two observers at different times. Use world-space
    // phase, not camera yaw, so looking over a shoulder doesn't reset it.
    const double FrontStrength=Whiteout?Ease(.61,.96,FMath::Sin(Time*.224-Here.X*.016+Here.Y*.004)):0.;
    const double Visibility=(.52+.48*Day)*(Whiteout?.57+.43*Gale:.61)*ExposureToWind*(1.+.46*FrontStrength);
    // 72 m cells repeat every 288 m. Switch copies outside the fade radius.
    // The drift is driven by the host clock so guests see the same gusts.
    auto Wrap=[](double A,double Span){return A-Span*FMath::FloorToDouble(A/Span+.5);};
    for(int I=0;I<16;I++){
        auto& Cell=SquallCells[I];
        if(!Snow){SnowOpacity(Cell,0.);continue;}
        const double DX=Wrap((I%4)*72.+Time*(Whiteout?8.2:1.6)-Here.X,288.);
        const double DY=Wrap((I/4)*72.+Time*(Whiteout?.85:.22)-Here.Y,288.);
        const double RadiusSq=DX*DX+DY*DY;
        const double Fade=Ease(62.*62.,78.*78.,RadiusSq)*(1.-Ease(124.*124.,144.*144.,RadiusSq));
        const double Phase=FMath::Fmod(Time*(.21+.014*(I%3))+I*.397,1.);
        const double Pass=Ease(0.,.09,Phase)*(1.-Ease(.89,1.,Phase));
        if(!SnowOpacity(Cell,(Whiteout?.66:.31)*Visibility*Fade*Pass))continue;
        Cell.Mesh->SetWorldLocation(Unreal(Foot(Here.X+DX,Here.Y+DY,4.-7.7*Phase))*100.);
    }
    for(int K=0;K<3;K++){
        auto& Layer=MiddleSnow[K];
        const double Phase=FMath::Fmod(Time*(.19+.03*K)+K*.33,1.);
        const double Amount=Snow&&(K<2||Whiteout)?Visibility:0.;
        if(!SnowOpacity(Layer,.83*Amount*Ease(.0,.13,Phase)*(1.-Ease(.88,1.,Phase))))continue;
        Layer.Mesh->SetWorldLocation(Eye+FVector(-56.*FMath::Sin(Time+K),(Phase-.5)*(Whiteout?980.:396.),320.-660.*Phase));
    }
    for(int I=0;I<6;I++){
        auto& Swirl=GroundSpindrift[I];
        if(!Snow||Roof){SnowOpacity(Swirl,0.);continue;}
        const double Spiral=Time*(1.9+.3*(I%3))+I*2.35;
        const double Twist=(Whiteout?1.8:.37)*FMath::Cos(Spiral);
        const double DX=Wrap(Time*7.7-Here.X+I*6.79+Twist,37.);
        const double DZ=Wrap(Time*.46-Here.Y+I*11.37+1.23*FMath::Sin(Spiral),38.);
        // A gust wrapping to the other side of a moving car should be
        // invisible at both edges of the local patch.
        const double Fade=(1.-Ease(14.,18.5,FMath::Abs(DX)))*(1.-Ease(14.,19.,FMath::Abs(DZ)));
        const double Phase=FMath::Fmod(Time*(.35+(I%3)*.035)+I*.394,1.);
        const double Gust=FMath::Sin(PI*Phase);
        const double Alpha=Fade*Visibility*Gust*(Whiteout?.59:.093)*(.58+.42*Gale);
        if(!SnowOpacity(Swirl,Alpha))continue;
        const double X=Here.X+DX,Z=Here.Y+DZ;
        const double Height=Owner->GroundAt(-100.*Z,100.*X);
        Swirl.Mesh->SetWorldLocationAndRotation(FVector(-Z*100.,X*100.,Height+6.*Gale+16.*FrontStrength*Gust),
            FRotator(0.,2.+8.*FMath::Sin(Time*.43)+Twist*18.,0.));
    }
    for(auto& Slide:Shedding){
        const double Age=SkyAge-Slide.Born;
        const bool Airborne=Snow&&Slide.Duration>.02&&Age>=.0&&Age<Slide.Duration;
        if(!SnowOpacity(Slide.Flakes,Airborne?.88*(1.-Ease(Slide.Duration*.71,Slide.Duration,Age)):0.))continue;
        Slide.Flakes.Mesh->SetWorldLocation(Slide.Origin+FVector(11.*Age,(Whiteout?135.:34.)*Age,-490.5*Age*Age));
        const double Scale=.57+1.23*Age;
        Slide.Flakes.Mesh->SetWorldScale3D(FVector(Scale,Scale,Scale));
    }
    const FString Ride=Str(Obj(State,TEXT("drive")),TEXT("id"));
    bool LampsOn=false;
    if(Snow&&!Ride.IsEmpty())for(const auto& Entry:Array(State,TEXT("vehicles"))){
        const auto Car=Entry->AsObject();
        if(Str(Car,TEXT("id"))!=Ride||!Flag(Car,TEXT("lights")))continue;
        LampsOn=true;
        const auto Layout=CabinLayout(Str(Car,TEXT("model")));
        const double Heading=Num(Car,TEXT("heading")),Speed=FMath::Abs(Num(Car,TEXT("speed")));
        const FVector Axis(FMath::Cos(Heading),FMath::Sin(Heading),0.),Right(-Axis.Y,Axis.X,0.);
        const FVector Nose=Unreal(Foot(Num(Car,TEXT("x")),Num(Car,TEXT("z"))))*100.+Axis*(Layout.HalfLength+29.);
        for(int I=0;I<2;I++){
            const double Phase=FMath::Fmod(Time*1.26+I*.44,1.);
            auto& Beam=LampSnow[I];
            const bool Broken=Flag(Car,I?TEXT("brokenR"):TEXT("brokenL"));
            if(!SnowOpacity(Beam,Broken?0.:(Cabin?.71:.51)*(.7+.24*FMath::Sin(PI*Phase))))continue;
            const double Side=(I?1.:-1.)*Layout.HalfWidth*.69+(Phase-.5)*(Whiteout?76.:21.);
            const double H=107.-Phase*69.;
            Beam.Mesh->SetWorldLocationAndRotation(Nose+Right*Side+Lift(H),FRotator(-1.2,FMath::RadiansToDegrees(Heading),0.));
            Beam.Mesh->SetWorldScale3D(FVector(1.+FMath::Min(Speed*.004,.19),1.,1.));
        }
        break;
    }
    if(!LampsOn)for(auto& Beam:LampSnow)SnowOpacity(Beam,0.);
}
