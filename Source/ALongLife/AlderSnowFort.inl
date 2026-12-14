// Nearest 24 are shared by all players in one winter. Recycle the geometry
// of each slot even when the owner leaves or rebuilds in another district.
struct FFigures {
    UProceduralMeshComponent* Model[24][3]={};
    int Visible=0;
} SnowFigures;

void BuildFord(){
    FBatch B;
    for(int I=0;I<=8;++I)for(double Side:{-1.,1.}){
        const double X=-610.+Side*3.86,Y=786.+I*5.;
        const auto P=FVector(X,Y,Ground(X,Y,true));
        B.Rod(Bark,P-Lift(.53),P+Lift(1.48),.043,.032,7,Ink(0x5C4130));
        for(int Band=0;Band<4;++Band)
            B.Rod(Canvas,P+Lift(.68+.2*Band),P+Lift(.88+.2*Band),.048,.047,7,Ink(Band%2?0xB3432C:0xEFE8D8));
        if(I==0||I==8){
            B.Box(Zinc,P+Lift(1.65),{.72,.071,.51},Ink(0x173756));
            B.Box(Paper,P+Lift(1.66),{.56,.078,.047},Ink(0xE2E5E3));
            B.Box(Paper,P+Lift(1.66),{.043,.078,.38},Ink(0xE2E5E3));
            for(double D:{-1.,1.})B.Rod(Paper,P+FVector(-.17*D,0,1.52),P+FVector(.17*D,0,1.8),.025,.025,6,Ink(0xF5F8F9));
        }
    }
    auto* Posts=Emit(B);Posts->SetCullDistance(17800.f);
}
UProceduralMeshComponent* SculptModel(int Shape){
    FBatch B;
    const auto Snow=Ink(0xDDE6EE),Coal=Ink(0x242631),Saffron=Ink(0xC64923);
    if(Shape==0){
        B.Blob(Canvas,{0,0,.4},{.49,.46,.48},Snow,13,7,.035);
        B.Blob(Canvas,{0,0,1.01},{.37,.37,.365},Snow,13,7,.025);
        B.Blob(Canvas,{0,0,1.53},{.273,.276,.275},Snow,12,6,.034);
        B.Rod(Zinc,{0,0,1.73},{0,0,1.982},.232,.177,12,Ink(0x65768A));
        B.Rod(Zinc,{0,0,1.726},{0,0,1.751},.248,.248,12,Ink(0x393F49));
        B.Rod(Canvas,{0,0,1.218},{0,0,1.343},.293,.261,13,Ink(0x902E29));
        for(int I=0;I<7;++I)B.Box(Canvas,{.125,.336,1.186-.075*I},{.136,.069,.079},Ink(I%2?0x8B2F26:0xCD5C35));
        B.Rod(Canvas,{0,.239,1.535},{.025,.514,1.51},.062,.008,8,Saffron);
        for(double Side:{-1.,1.}){
            B.Blob(Rock,{Side*.109,.239,1.603},{.027,.023,.032},Coal,7,4);
            B.Rod(Bark,{Side*.291,0,1.083},{Side*.768,0,1.281},.036,.016,7,Ink(0x54392D));
            B.Rod(Bark,{Side*.627,0,1.21},{Side*.68,.03,1.398},.026,.009,6,Ink(0x54392D));
        }
        for(int I=-2;I<=2;++I)B.Blob(Rock,{.055*I,.253-.004*I*I,1.422+.009*I*I},{.017,.017,.017},Coal,6,3);
        for(int I=0;I<3;++I)B.Blob(Rock,{0,.347-.023*I*I,1.121-.142*I},{.036,.032,.031},Coal,7,4);
    }else if(Shape==1){
        // Stagger the joints so neighbouring sections read as a single fort.
        for(int J=0;J<5;++J)for(int I=0;I<4;++I){
            if(J==4&&I%2)continue;
            const auto P=FVector(-.66+.44*I+.054*(J%2),0,.105+J*.235);
            B.Box(Canvas,P,{.431,.566-.027*J,.232},Ink((I+J)%3?0xBCCCD8:0xA8BECD),.014*I-.02);
            if(J>=3)B.Blob(Canvas,P+Lift(.111),{.236,.238,.063},Snow,7,4,.09);
        }
    }else{
        FRandomStream R(6901);
        for(int I=0;I<24;++I){
            const double Width=R.FRandRange(.04f,.16f);
            B.Blob(Canvas,{R.FRandRange(-1.3f,1.3f),R.FRandRange(-.75f,.75f),R.FRandRange(.09f,.74f)},
                {Width,Width,Width},Snow,6,3,.18);
        }
    }
    auto* M=Emit(B);
    M->SetCullDistance(9600.f);M->SetCastShadow(false);
    return M;
}
void UpdateSculptures(const JPtr& State){
    const auto& Pieces=Array(Obj(State,TEXT("winterLife")),TEXT("figures"));
    const int Count=Winter?FMath::Min(24,Pieces.Num()):0;
    for(int I=0;I<FMath::Max(Count,SnowFigures.Visible);++I){
        const auto Part=I<Count?Pieces[I]->AsObject():JPtr{};
        const double HitAt=Num(Part,TEXT("hit"));
        const int Form=I>=Count?-1:HitAt>0.?2:Flag(Part,TEXT("wall"))?1:0;
        for(int K=0;K<3;++K){
            auto*& M=SnowFigures.Model[I][K];
            if(Form!=K){if(M&&M->IsVisible())M->SetVisibility(false);continue;}
            if(!M)M=SculptModel(K);
            const double Time=K==2?FMath::Clamp(Num(State,TEXT("elapsed"))-HitAt,0.,1.1):0.;
            const double Slide=Num(Part,TEXT("speed"))*Time*(1.-Time*.49);
            const double Angle=Num(Part,TEXT("direction"));
            const double X=Num(Part,TEXT("x"))+FMath::Sin(Angle)*Slide;
            const double Z=Num(Part,TEXT("z"))-FMath::Cos(Angle)*Slide;
            const double H=Owner->GroundAt(-100.*Z,100.*X)+100.*FMath::Max(0.,2.8*Time-4.9*Time*Time);
            M->SetVisibility(true);
            M->SetWorldLocationAndRotation(FVector(-Z*100.,X*100.,H),
                FRotator(0.,FMath::RadiansToDegrees(Num(Part,TEXT("heading"))),0.));
            if(K==2)M->SetWorldScale3D(FVector(1.+Time,1.+Time,FMath::Max(.07,1.-Time)));
        }
    }
    SnowFigures.Visible=Count;
}
