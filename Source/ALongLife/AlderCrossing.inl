// Каменка. Matched to Upland(), the abutments in tract.js and the two
// height probes for the deck in AlderRoadbed. Dimensions are in metres.
UProceduralMeshComponent* RiverSheet[2]={};
TArray<UProceduralMeshComponent*> IceFringe;

void Kamenka(){
    FBatch River,Glaze,Span;
    FRandomStream Stream(Seed^0x41117);
    auto StreamPoint=[](double X,double Offset){
        const double Bend=804.+5.*FMath::Sin((X+520.)*.042);
        const double Width=(16.6+1.9*FMath::Cos(X*.242))*Ease(-691.,-668.,X)*Ease(-448.,-470.,X);
        return FVector(X,Bend+Width*Offset,KamenkaDeck-2.15);
    };
    for(int K=-689;K< -448;K+=4){
        const auto A=StreamPoint(K,-1.),B=StreamPoint(K+4.,-1.),C=StreamPoint(K+4.,1.),D=StreamPoint(K,1.);
        River.Quad(Water,A,B,C,D,FVector::UpVector,Ink(0x38595C));
        Glaze.Quad(Ice,A,B,C,D,FVector::UpVector,Ink(0xA1B3B7));
        const double X=K+Stream.FRandRange(0.f,3.8f);
        if(K< -669||K> -471||FMath::Abs(X+520.)<6.)continue;
        const double Sign=Stream.FRand()<.5f?-1.:1.;
        const auto Edge=StreamPoint(X,Sign*.83);
        if(K%3==0){
            Span.Blob(Rock,Foot(Edge.X,Edge.Y),FVector(1.13,.77,.59),Ink(0x797367),7,4,.09);
            continue;
        }
        for(int J=0;J<10;J++){
            const double Phi=J*2.39;
            const auto P=Foot(X+J*.27,Edge.Y+1.32*FMath::Sin(Phi));
            const auto Tip=P+FVector(.27*FMath::Cos(Phi),.21*FMath::Sin(Phi),Stream.FRandRange(.86f,1.81f));
            Span.Rod(Reeds,P,Tip,.026,.008,4,Ink(0x9E945F));
            if(J%3==0)Span.Rod(Bark,Tip-Lift(.25),Tip-Lift(.06),.039,.038,5,Ink(0x6E4528));
        }
    }
    RiverSheet[0]=Emit(River);RiverSheet[1]=Emit(Glaze);
    for(auto* Cover:RiverSheet){Cover->SetCastShadow(false);Cover->SetCullDistance(67000.f);}
    RiverSheet[1]->SetVisibility(false);
    Span.Box(Concrete,{-520.,804.,KamenkaDeck-.37},{8.69,51.4,.61},Ink(0x737870));
    for(double Sign:{-1.,1.}){
        Span.Box(Concrete,{-520.,804.+Sign*24.4,KamenkaDeck-1.69},{8.79,1.72,3.32},Ink(0x686966));
        Span.Box(Concrete,{-520.,804.+Sign*8.15,KamenkaDeck-.81},{8.51,.94,.46},Ink(0x837F72));
        for(double X:{-522.7,-517.3}){
            const auto BasePoint=FVector(X,804.+Sign*8.15,KamenkaDeck-4.04);
            Span.Rod(Concrete,BasePoint,BasePoint+Lift(3.2),.53,.39,9,Ink(0x807E76));
            Span.Rod(Concrete,BasePoint,BasePoint+Lift(2.07),.548,.45,9,Ink(0x4C5450));
        }
        const double X=-520.+Sign*4.08;
        Span.Box(Concrete,{X,804.,KamenkaDeck+.08},{.61,51.4,.44},Ink(0xACAB9B));
        for(int J=0;J<=36;J++){
            const double Y=804.+(J-18)*1.42;
            Span.Box(Zinc,{X,Y,KamenkaDeck+.71},{.081,.089,1.03},Ink(0x527178));
            if(J%4==0)Span.Box(Paper,{X,Y,KamenkaDeck+.73},{.115,.11,.21},Ink(0xD66335));
            if(J==36)continue;
            Span.Box(Concrete,{X-Sign*.311,Y+.71,KamenkaDeck+.18},{.026,1.418,.24},Ink(J%2?0x363839:0xE2DFD7));
            Span.Rod(Zinc,{X,Y,KamenkaDeck+.98},{X,Y+1.42,KamenkaDeck+.58},.023,.023,4,Ink(0x426B74));
        }
        for(double Z:{KamenkaDeck+.54,KamenkaDeck+1.17})Span.Box(Zinc,{X,804.,Z},{.084,51.4,.078},Ink(0x59818E));
        Span.Box(Zinc,{X+Sign*.24,804.,KamenkaDeck-.45},{.11,51.4,.41},Ink(0x3B4E54));
        const FVector Post=Foot(-520.+Sign*5.2,804.+Sign*31.);
        Span.Rod(Zinc,Post,Post+Lift(2.18),.054,.046,7,Ink(0x817E77));
        Span.Box(Paper,Post+Lift(2.17),{2.52,.11,.64},Ink(0xF5E9DB));
        Span.Box(Oxide,Post+Lift(2.17),{2.43,.123,.55},Ink(0x154486));
        Inscription(TEXT("р. КАМЕНКА"),Post+FVector(0,Sign*.08,2.17),FRotator(0.,Sign>0.?180.:0.,0.),21);
    }
    Emit(Span)->SetCullDistance(64000.f);
}
