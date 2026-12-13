// Included inside FAlderScenery. The simulation owns cone IDs, placement,
// tipping and impacts. Clients only smooth the replicated poses.
TMap<FString,UProceduralMeshComponent*> YardCones;
UProceduralMeshComponent* YardLines=nullptr;

void ResetYard(){
    YardCones.Reset();
    YardLines=nullptr;
}

void BuildYard(){
    FBatch Markings;
    const auto Asphalt=Ink(0x696B69),Paint=Ink(0xE2DFCB);
    const FVector Origin=Foot(45.3,-83.);
    Markings.Box(Concrete,Origin+Lift(.001),FVector(8.15,7.36,.018),Asphalt);
    // Two bays, with broken paint and short ends on the open side.
    for(const double Offset:{-3.3,0.,3.3}){
        for(int I=0;I<5;I++){
            const double Width=I%2?.084:.105;
            Markings.Box(Paper,Origin+FVector(Offset,I*1.21-2.43,.017),FVector(Width,1.16,.009),Paint);
        }
    }
    for(const double Offset:{-1.65,1.65}){
        Markings.Box(Paper,Origin+FVector(Offset,-3.,.017),FVector(3.21,.11,.009),Paint);
        for(double Side:{-1.,1.}){
            Markings.Box(Paper,Origin+FVector(Offset+Side*1.37,3.,.017),FVector(.47,.1,.009),Paint);
            Markings.Box(Concrete,Origin+FVector(Offset+Side*.76,.35,.015),FVector(.15,4.,.005),Ink(0x515352));
        }
    }
    YardLines=Emit(Markings);
    YardLines->SetCullDistance(23000.f);
    YardLines->SetCastShadow(false);
}

UProceduralMeshComponent* MakeYardCone(){
    FBatch Cone;
    const auto Rubber=Ink(0x222326),Orange=Ink(0xF5681A),Reflector=Ink(0xFFF0D7);
    Cone.Box(Rust,Lift(.022),FVector(.39,.39,.044),Rubber);
    Cone.Box(Oxide,Lift(.048),FVector(.345,.345,.015),Ink(0xCF4F16));
    const double Rows[]={.054,.185,.266,.365,.442,.565};
    for(int I=0;I<5;I++){
        const double A=Rows[I],B=Rows[I+1];
        Cone.Rod(I%2?Paper:Oxide,Lift(A),Lift(B),.164-A*.228,.164-B*.228,14,I%2?Reflector:Orange);
    }
    Cone.Rod(Rust,Lift(.565),Lift(.568),.021,.021,12,Rubber);
    auto* Component=Emit(Cone);
    Component->SetCullDistance(18000.f);
    Component->SetCastShadow(false);
    return Component;
}

void UpdateYard(const JPtr& State,float Dt){
    if(!YardLines)BuildYard();
    for(const auto& V:Array(State,TEXT("cones"))){
        const JPtr Data=V->AsObject();
        if(!Data)continue;
        const FString Id=Str(Data,TEXT("id"));
        auto*& Piece=YardCones.FindOrAdd(Id);
        const bool bNew=!Piece;
        if(!Piece)Piece=MakeYardCone();
        const double X=Num(Data,TEXT("x")),Z=Num(Data,TEXT("z"));
        const double Tip=Num(Data,TEXT("tip")),Heading=Num(Data,TEXT("heading"));
        const double Height=Num(Data,TEXT("h"))+.012+.195*FMath::Abs(FMath::Sin(Tip));
        const FVector Target(-Z*100.,X*100.,Owner->GroundAt(-Z*100.,X*100.)+Height*100.);
        const FRotator Rotation(-FMath::RadiansToDegrees(Tip),FMath::RadiansToDegrees(Heading),0.);
        const FVector Current=Piece->GetRelativeLocation();
        const bool bSnap=bNew||Dt<=0.f||FVector::DistSquared(Current,Target)>250.*250.;
        const FVector Position=bSnap?Target:FMath::VInterpTo(Current,Target,Dt,30.f);
        const FRotator Facing=bSnap?Rotation:FMath::RInterpTo(Piece->GetRelativeRotation(),Rotation,Dt,31.f);
        Piece->SetRelativeLocationAndRotation(Position,Facing);
    }
}
