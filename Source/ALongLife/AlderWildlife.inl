// Five silhouettes share the same local skeletal layout. Leg roots are animated independently.
FBeast FAlderScenery::MakeBeast(const FString& Kind){
    const bool Bear=Kind==TEXT("bear"),Moose=Kind==TEXT("moose"),Deer=Kind==TEXT("deer"),Dog=Kind==TEXT("dog");
    const bool Hoof=Moose||Deer;
    const double Scale=Moose?1.54:Bear?1.37:Deer?1.02:Dog?.73:.90;
    const double Hip=Bear?.69:Hoof?.92:.61, Shoulder=Bear?.84:Hoof?.99:.67, Thorax=Bear?.48:Hoof?.35:.28;
    const FLinearColor Hide=Ink(Bear?0x4C403A:Moose?0x705D50:Deer?0x9E7858:Dog?0xAA7751:0x8B8D87);
    FBeast A;A.Root=Make<USceneComponent>();A.Root->SetRelativeScale3D(FVector(Scale));
    FBatch Body;
    Body.Blob(Animal,FVector(0,0,(Hip+Shoulder)*.51),FVector(Thorax,.66,Thorax*.83),Hide,12,6,.035);
    Body.Blob(Animal,FVector(0,-.39,Shoulder+.09),FVector(Thorax*.91,.38,Thorax*.83),Hide*.91,10,5,.035);
    const FVector Neck(0,-.52,Shoulder+.09), Head(0,Hoof?-.79:-.91,Shoulder+(Hoof?.58:Bear?.16:.23));
    Body.Rod(Animal,Neck,Head,Thorax*.82,Thorax*.44,9,Hide);
    Body.Blob(Animal,Head,FVector(Hoof?.17:.209,Hoof?.245:.25,.174),Hide,10,5,.025);
    const FVector Muzzle=Head+FVector(0,-.225,-.065);
    Body.Blob(Animal,Muzzle,FVector(Hoof?.113:.145,Moose?.231:.164,.09),Hide*.83,8,4,.02);
    Body.Blob(Animal,Muzzle+FVector(0,-(Moose?.19:.13),.012),FVector(.093,.059,.046),Ink(0x443832),7,3,.0);
    for(double Sign:{-1.,1.}){
        Body.Blob(Animal,Head+FVector(Sign*.150,-.069,.055),FVector(.033,.035,.027),Ink(0x191B19),6,3,.0);
        FVector E=Head+FVector(Sign*.122,.071,.11);
        if(Bear)Body.Blob(Animal,E+FVector(Sign*.035,0,.051),FVector(.082,.069,.083),Hide*.84,6,3,.02);
        else Body.Rod(Animal,E,E+FVector(Sign*(Hoof?.13:.052),.061,Dog?.15:.19),.084,.009,5,Hide*.89);
        if(Hoof){
            FVector T=Head+FVector(Sign*.104,.027,.161),End=T+FVector(Sign*(Moose?.43:.28),.16,Moose?.39:.43);
            Body.Rod(Bark,T,End,.046,.017,6,Hue(Bark,1.12));if(Moose)Body.Blob(Bark,End-FVector(0,0,.035),FVector(.127,.14,.12),Hue(Bark),7,3,.18);
            for(int J=1;J<=3;J++){FVector Q=FMath::Lerp(T,End,J/3.5);
                Body.Rod(Bark,Q,Q+FVector(Sign*.054,-.121-.021*J,.11+.045*J),.023,.004,5,Hue(Bark,1.10));}
        }
    }
    if(!Hoof&&!Bear){FVector Tail(0,.55,Hip+.05);Body.Rod(Animal,Tail,Tail+FVector(.065,.31,-.14),.12,.10,7,Hide);
        Body.Rod(Animal,Tail+FVector(.065,.31,-.14),Tail+FVector(.10,Dog?.62:.77,Dog?.02:-.30),.11,.025,7,Hide*.80);}
    else Body.Blob(Animal,FVector(0,.56,Hip+.06),FVector(.075,.12,.08),Hoof?Hue(Paper,.77):Hide,6,3,.05);
    A.Torso=Emit(Body,A.Root);
    for(int I=0;I<4;I++){
        FBatch Leg;const bool Back=I>=2;double Height=Back?Hip:Shoulder;
        FVector Knee(0,Back?.11:-.055,-Height*.52),Paw(0,Back?.041:.014,-Height+.028);
        double Girth=Bear?.141:Hoof?.075:.088;
        Leg.Rod(Animal,FVector::ZeroVector,Knee,Girth,Girth*.64,7,Hide);Leg.Rod(Animal,Knee,Paw,Girth*.64,Girth*.46,6,Hide*.82);
        Leg.Blob(Animal,Paw+FVector(0,-.035,.010),FVector(Girth*.72,Girth*1.12,Girth*.50),Ink(Hoof?0x544B43:0x5D5047),7,3,.02);
        A.Legs[I]=Emit(Leg,A.Root,FVector((I%2?1:-1)*Thorax*.58,Back?.42:-.42,Height));
    }return A;
}
void FAlderScenery::Wildlife(const JPtr& State,float Dt){
    for(const auto& V:Array(State,TEXT("animals"))){
        const auto J=V->AsObject();const FString Key=Str(J,TEXT("id"));
        FBeast* A=Beasts.Find(Key);if(!A){Beasts.Add(Key,MakeBeast(Str(J,TEXT("kind"))));A=Beasts.Find(Key);}
        const bool Visible=Flag(J,TEXT("active"));A->Root->SetHiddenInGame(!Visible,true);if(!Visible)continue;
        const double X=Num(J,TEXT("x")),Y=Num(J,TEXT("z")); const FVector Target=Unreal(FVector(X,Y,Ground(X,Y,Winter)))*100.;
        const FVector Old=A->Root->GetRelativeLocation();const FRotator Facing(0,FMath::RadiansToDegrees(Num(J,TEXT("heading"))),0);
        const float Alpha=1.f-FMath::Exp(-11.f*FMath::Max(.0f,Dt));
        const bool Warp=!A->Ready||FVector::DistSquared(Old,Target)>FMath::Square(750.);
        const FVector New=Warp?Target:FMath::Lerp(Old,Target,Alpha);
        const double Speed=Warp?0.:FVector::Dist(New,Old)/FMath::Max(.001f,Dt);
        A->Root->SetRelativeLocation(New);A->Root->SetRelativeRotation(Warp?Facing:FMath::RInterpTo(A->Root->GetRelativeRotation(),Facing,Dt,11.0f));
        A->Phase+=Dt*(Speed>15?6.6f:1.55f);A->Ready=true;
        const float Extent=FMath::Clamp(float(Speed*.16),1.2f,31.f);
        for(int I=0;I<4;I++)A->Legs[I]->SetRelativeRotation(FRotator(FMath::Sin(A->Phase+(I==1||I==2?PI:0))*Extent,0,0));
        A->Torso->SetRelativeLocation(FVector(0,0,1.3*FMath::Sin(A->Phase*2)*FMath::Clamp(Speed/60.,.12,1.0)));
    }
}
