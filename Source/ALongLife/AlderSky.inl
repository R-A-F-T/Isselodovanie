// Inside FAlderScenery. The only animated data are transforms and colour.
// No per-frame edits to instance buffers, topology, materials or collision.
struct FSkyBank {
    UProceduralMeshComponent* Mesh=nullptr;
    UMaterialInstanceDynamic* Tint=nullptr;
};
FSkyBank Clouds[3], Stars, MoonDisk, Lightning;
UProceduralMeshComponent* Showers[3][8]={};
UMaterialInstanceDynamic* ShowerTints[3][8]={};
double SkyAge=0.;
#include "AlderFlurries.inl"
void ResetSky(){
    for(auto& Layer:Clouds)Layer=FSkyBank{};
    Stars=MoonDisk=Lightning=FSkyBank{};
    for(auto& Kind:Showers)for(auto& Part:Kind)Part=nullptr;
    for(auto& Kind:ShowerTints)for(auto& Part:Kind)Part=nullptr;
    ResetWeatherMarks();ResetFlurries();SkyAge=0.;
}
FSkyBank SkyMesh(const FBatch& B,float Opacity){
    UMaterialInterface* Mat=VapourMaterial();
    if(!IsValid(Mat))return {};
    // The parent of an MID must be the base material, not another MID.
    auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour"),nullptr,LOAD_NoWarn);
    if(!Parent)return {};
    auto* Tint=UMaterialInstanceDynamic::Create(Parent,Owner);
    if(!Tint)return {};
    Owner->RuntimeMaterials.Add(Tint);
    Tint->SetScalarParameterValue(TEXT("Opacity"),Opacity);
    auto* Mesh=Emit(B);
    Mesh->SetMaterial(Canvas,Tint);
    Mesh->SetCastShadow(false);
    return {Mesh,Tint};
}
void BuildSky(){
    BuildWeatherMarks();
    BuildFlurries();
    FRandomStream Random(Seed^0x38080);
    // Eight independently staggered curtains of short triangular streaks.
    // An entire curtain moves as one object. A third, more turbulent layer appears in blizzards.
    for(int K=0;K<3;++K)for(int L=0;L<8;++L){
        FBatch Field;
        for(int I=0;I<(K==2?148:K?106:24);++I){
            const double Phi=Random.FRandRange(-.35f,.35f)+L*PI*.25;
            const double R=Random.FRandRange(1.05f,K?16.8f:9.3f);
            const FVector P(R*FMath::Cos(Phi),R*FMath::Sin(Phi),Random.FRandRange(-3.2f,3.2f));
            const FLinearColor C=K?Ink(0xE2ECFA):Ink(0xBFD5E0);
            const bool Fine=K&&((L+I)%5<3);
            const double Flake=K?(Fine?Random.FRandRange(.007f,.014f):Random.FRandRange(.014f,.029f)):.006;
            const FVector Tip=K?FVector(-(K==2?3.7:.18)*Flake,0,(Fine?2.3:1.55)*Flake):FVector(-.032,0,Random.FRandRange(.115f,.245f));
            for(const FVector Side:{FVector(Flake,0,0),FVector(0,Flake,0)}){
                const auto N=FVector::CrossProduct(Tip,Side).GetSafeNormal();
                Field.Face(Canvas,P-Side,P+Side,P+Tip,N,C);
                Field.Face(Canvas,P+Side,P-Side,P+Tip,-N,C);
            }
        }
        const auto Sheet=SkyMesh(Field,K?.86f:.45f);
        auto* Mesh=Sheet.Mesh;
        ShowerTints[K][L]=Sheet.Tint;
        if(!Mesh)Mesh=Emit(Field);
        Mesh->SetCastShadow(false);Mesh->SetVisibility(false);
        Showers[K][L]=Mesh;
    }
    // Puffy lobes have denser bases, ragged edges and sun-tinted crowns.
    // Heights and azimuths differ by layer so the banks never move as a single dome.
    for(int K=0;K<3;++K){
        FBatch Bank;
        for(int I=0;I<12;++I){
            const double T=I*PI/6.+K*.68+Random.FRandRange(-.22f,.22f);
            const double R=Random.FRandRange(160.f,590.f);
            const FVector BasePoint(R*FMath::Cos(T),R*FMath::Sin(T),99.+K*60.+Random.FRandRange(-15.f,12.f));
            const double Scale=Random.FRandRange(.55f,1.4f);
            for(int J=-4;J<=4;++J){
                const double Core=1.-FMath::Abs(J)/5.;
                const double H=Random.FRandRange(9.f,25.f)*Core;
                const FVector Off=FVector(J*17.,Random.FRandRange(-11.f,11.f),H*.58)*Scale;
                const FVector Rad(22.+Core*15.,21.+Core*11.,H+4.);
                Bank.Blob(Canvas,BasePoint+Off,Rad*Scale,Ink(0xB0B9C9),10,5,.15,Random.FRandRange(0.f,6.f));
                if(Core>.45)Bank.Blob(Canvas,BasePoint+Off+Lift(H*Scale*.88),Rad*(Scale*.83),Ink(0xF9FAFC),10,5,.13);
            }
        }
        Clouds[K]=SkyMesh(Bank,.54f);
    }
    FBatch SkyDots,Lunar,Arc;
    for(int I=0;I<390;++I){
        const double Az=Random.FRandRange(0.f,6.28318f),Slope=Random.FRandRange(.10f,1.50f);
        const FVector Dir=FRotator(Slope*180./PI,Az*180./PI,0.).Vector();
        const FVector P=Dir*720.,U=FVector::CrossProduct(Dir,FVector::UpVector).GetSafeNormal();
        const FVector D=FVector::CrossProduct(U,Dir);
        const double S=Random.FRandRange(.24f,.83f);
        SkyDots.Quad(Canvas,P-U*S,P+D*S,P+U*S,P-D*S,-Dir,Ink(I%6?0xDDE6FA:0xFFDEAB));
    }
    Lunar.Blob(Canvas,FVector(0,0,0),FVector(9.,9.,9.),Ink(0xE4EAFF),20,10,0.);
    Stars=SkyMesh(SkyDots,.65f);MoonDisk=SkyMesh(Lunar,.92f);
    FVector P(175.,-110.,139.);
    for(int I=0;I<15;++I){
        const FVector Q=P+FVector(Random.FRandRange(-5.f,5.f),Random.FRandRange(-4.f,4.f),-8.);
        Arc.Rod(Canvas,P,Q,.36,.25,5,Ink(0xCCE2FE));P=Q;
    }
    Lightning=SkyMesh(Arc,.96f);
}
void SkyMotion(const JPtr& State,const FVector& Eye,float Dt){
    const double Hour=Num(State,TEXT("hour"),12.);
    SkyAge+=FMath::Clamp(double(Dt),0.,.2);
    const bool Storm=Weather==TEXT("storm");
    const bool Squall=Weather==TEXT("blizzard");
    const bool Overcast=Squall||Weather==TEXT("overcast")||Weather==TEXT("snow");
    const double Time=Num(State,TEXT("elapsed"));
    const double Day=Ease(-.13,.14,FMath::Cos(FMath::Clamp((Hour-12.)/(Winter?11.7:16.),-1.,1.)*PI));
    const float Horizon=1.f-float(Ease(.08,.38,FMath::Abs(FMath::Cos(FMath::Clamp((Hour-12.)/(Winter?11.7:16.),-1.,1.)*PI))));
    const double Flash=Storm?FMath::Fmod(Time+11.,26.):2.;
    const bool Spark=Flash<.11||(Flash>.23&&Flash<.29);
    const auto Colour=FMath::Lerp(Ink(0x263344),FMath::Lerp(Ink(0xF6F9FF),Ink(0xFFA97B),Horizon),float(Day))*WeatherLight;
    for(int I=0;I<3;++I){
        const FSkyBank& Layer=Clouds[I];if(!IsValid(Layer.Mesh)||!IsValid(Layer.Tint))continue;
        const double Ceiling=Overcast?-.43*(99.+60.*I):0.;
        Layer.Mesh->SetWorldLocationAndRotation(Eye+Lift(Ceiling*100.),FRotator(0.,SkyAge*(.22+.16*I)*(Storm||Squall?2.8:1.),0.));
        Layer.Tint->SetVectorParameterValue(TEXT("Color"),Spark?FLinearColor(1.6f,1.9f,2.4f):Colour);
        Layer.Tint->SetScalarParameterValue(TEXT("Opacity"),Storm||Squall?.96f:Overcast?.87f:Weather==TEXT("rain")?.84f:.44f+.09f*I);
    }
    const bool Night=Day<.45&&Weather==TEXT("clear");
    if(IsValid(Stars.Mesh)){Stars.Mesh->SetWorldLocation(Eye);Stars.Mesh->SetVisibility(Night);}
    if(IsValid(MoonDisk.Mesh)){
        MoonDisk.Mesh->SetWorldLocation(Eye+FRotator(29.,Hour*15.+115.,0).Vector()*65000.);
        MoonDisk.Mesh->SetVisibility(Night);
    }
    if(IsValid(Lightning.Mesh)){
        Lightning.Mesh->SetWorldLocation(Eye);Lightning.Mesh->SetVisibility(Spark);
    }
}
