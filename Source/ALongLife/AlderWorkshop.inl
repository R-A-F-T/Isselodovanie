// Additional scene-owned components. Make()/Emit() and RuntimeMaterials keep
// the underlying UObjects alive. ResetFleet only forgets our non-owning views.
struct FWindscreen {
    // All components are registered with the actor. Only the nearby
    // windscreen receives vertex updates, never a topology/collision rebuild.
    UProceduralMeshComponent *Film=nullptr,*Bonnet=nullptr,*Roof=nullptr;
    UProceduralMeshComponent* Side[4]={};
    UProceduralMeshComponent *Arch[4]={},*Shed=nullptr,*SillSnow=nullptr,*Skirt=nullptr,*Avalanche=nullptr;
    UProceduralMeshComponent *Fissures=nullptr,*Polynya=nullptr;
    UMaterialInstanceDynamic *Frost=nullptr,*Flakes=nullptr;
    FPart Pane;
    TArray<FVector> Field;
    TArray<float> Noise;
    double Cached[10]={};
    // Inside surface. A moving fingertip wipes condensation, never the snow
    // outside. Each seat has a separate pen position for simultaneous strokes.
    FVector Finger[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool Pressing[2]={};
    double LastSample[2]={-100.,-100.};
    TArray<FVector2D> Stroke;
    double LastStroke=-100.,NextFade=-1.;
    bool TraceDirty=false;
    double DayTint=-1.,TopGlass=0.;
    double NextPaint=-1.;
};
#include "AlderRoadKit.inl"
struct FCoachExtras {
    UProceduralMeshComponent *Rack=nullptr,*Bands=nullptr,*DrivingLamps=nullptr,*LampFaces=nullptr,*WindscreenStrip=nullptr;
    USpotLightComponent* FogBeams[2]={};
    int MissingWheel=0;
    FCrashView Crash;
    FRecoveryCable Cable;
    FTreadView Treads;
    FWindscreen Glasswork;
    UProceduralMeshComponent* Mirrors[3]={};
    UProceduralMeshComponent* FrozenMirror[2]={};
    UTextRenderComponent* Plates[4]={};
    UMaterialInstanceDynamic *Paint=nullptr,*Dew=nullptr;
    TArray<UStaticMeshComponent*> Imported;
    FString Plate;
    int CoatVariant=-1;
    double ClearAt[7]={};
    double DetailAt=-1.;
    bool Coated=false,Hidden=false,LiveMirrors=false;
};
struct FMirrorPool {
    USceneCaptureComponent2D* Camera=nullptr;
    UTextureRenderTarget2D* Image[3]={};
    UMaterialInstanceDynamic* Screen[3]={};
    int Next=0;
    double Last=-1.;
    bool Tried=false;
} RearView;
TMap<FString,FCoachExtras> Workshops;
UMaterialInstanceDynamic *HeadGlow=nullptr,*AmberGlow=nullptr,*TailGlow=nullptr;
struct FTreadPool{
    UProceduralMeshComponent* Seg[34]={};
    double Born[34]={};
    int Next=0;
    FVector Last=FVector::ZeroVector;
    FString Source;
} TyrePrints;
void ResetFleet(){
    RearView=FMirrorPool{};Workshops.Reset();TyrePrints=FTreadPool{};
    HeadGlow=AmberGlow=TailGlow=nullptr;
}
UMaterialInstanceDynamic* VehicleMaterial(const TCHAR* Path){
    if(auto* Shader=LoadObject<UMaterialInterface>(nullptr,Path,nullptr,LOAD_NoWarn)){
        if(auto* Dyn=UMaterialInstanceDynamic::Create(Shader,Owner)){
            Owner->RuntimeMaterials.Add(Dyn);return Dyn;
        }
    }
    return nullptr;
}
UMaterialInstanceDynamic* LampGlass(UMaterialInstanceDynamic*& Slot,FLinearColor Luminance){
    if(!Slot){
        Slot=VehicleMaterial(TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour"));
        if(Slot){
            Slot->SetScalarParameterValue(TEXT("Opacity"),1.f);
            Slot->SetVectorParameterValue(TEXT("Color"),Luminance);
        }
    }
    return Slot;
}
void Showroom(FBatch& B,const FVector& P){
    const auto Blue=Ink(0x235378),Cream=Ink(0xD6D4C1),Orange=Ink(0xED6F28),Grey=Ink(0x626669);
    B.Box(Concrete,P+FVector(0,-6.,-.019),{24.,8.,.045},Grey);
    B.Box(Zinc,P+FVector(0,-10.,1.61),{24.,.18,3.22},Cream);
    B.Box(Zinc,P+FVector(0,-9.897,.64),{24.,.056,.42},Blue);
    B.Box(Zinc,P+FVector(0,-6.47,3.27),{24.5,7.47,.15},Grey);
    B.Box(Zinc,P+FVector(0,-2.83,3.25),{24.5,.25,.69},Blue);
    B.Box(Zinc,P+FVector(0,-2.695,3.01),{24.5,.02,.073},Orange);
    Inscription(TEXT("АВТОСАЛОН   •   ЮЖНЫЙ УРАЛ"),P+FVector(0,-2.68,3.29),FRotator(0,180,0),35.f);
    for(double X:{-8.25,12.}){
        for(double Y:{-9.6,-3.}){
            B.Box(Zinc,P+FVector(X,Y,1.58),{.2,.2,3.16},Blue);
            for(int I=0;I<3;I++)B.Box(Paper,P+FVector(X,Y,.42+.23*I),{.21,.21,.091},Orange);
        }
    }
    for(int I=0;I<8;I++){
        const double X=-11.55+I*3.3;
        B.Box(Paper,P+FVector(X,-6.,.009),{.071,5.62,.009},Cream);
        B.Box(Zinc,P+FVector(X,-6.,3.12),{.063,7.21,.19},Blue);
        if(I==7)break;
        B.Box(Glass,P+FVector(X+1.65,-9.884,2.4),{2.83,.061,.469},Blue);
        const TCHAR* Names[]={TEXT("2114"),TEXT("ПРИОРА"),TEXT("2109"),TEXT("ВОЛГА"),TEXT("525i"),TEXT("MARK II"),TEXT("КВАДРО")};
        Inscription(Names[I],P+FVector(X+1.65,-9.842,2.4),FRotator(0,180,0),22.f);
        B.Box(Rust,P+FVector(X+1.65,-8.4,.079),{1.7,.16,.15},Grey);
    }
    B.Box(Concrete,P+FVector(0,1.4,.49),{3.,.74,.98},Blue);
    B.Box(Board,P+FVector(0,1.4,.989),{3.08,.82,.055},Cream);
    B.Box(Rust,P+FVector(.79,1.4,1.22),{.46,.057,.31},Grey);
    B.Box(Paper,P+FVector(-.31,1.38,1.028),{.25,.31,.019},Cream,.2);
    for(int I=0;I<7;I++){
        B.Box(Rust,P+FVector(-1.3+I*.114,1.401,1.04),{.049,.079,.024},Grey);
        B.Box(Zinc,P+FVector(-1.3+I*.114,1.348,1.038),{.014,.055,.009},Cream);
    }
    Inscription(TEXT("ВЫДАЧА КЛЮЧЕЙ"),P+FVector(0,1.78,.57),FRotator(0,180,0),18.f);
}
void RearMirrors(FCoachExtras& Extra,FVehicleRig& Rig,double Clock,const JPtr& Car){
    if(!Extra.Mirrors[0]||!Extra.Mirrors[1]||!Extra.Mirrors[2])return;
    if(!RearView.Tried){
        RearView.Tried=true;
        for(int I=0;I<3;I++){
            auto* Dyn=VehicleMaterial(TEXT("/Game/Alder/Surfaces/M_Alder_Television.M_Alder_Television"));
            if(!Dyn)return;
            auto* Target=NewObject<UTextureRenderTarget2D>(Owner);
            Target->RenderTargetFormat=RTF_RGBA8;
            Target->InitAutoFormat(I?128:256,I?80:72);
            Target->UpdateResourceImmediate(true);
            Dyn->SetTextureParameterValue(TEXT("Programme"),Target);
            RearView.Screen[I]=Dyn;RearView.Image[I]=Target;
        }
        auto* Camera=Make<USceneCaptureComponent2D>();
        Camera->bCaptureEveryFrame=false;Camera->bCaptureOnMovement=false;
        Camera->MaxViewDistanceOverride=10500.f;Camera->LODDistanceFactor=2.8f;
        Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Camera->ShowFlags.SetMotionBlur(false);Camera->ShowFlags.SetDynamicShadows(false);
        Camera->ShowFlags.SetScreenSpaceReflections(false);Camera->ShowFlags.SetBloom(false);
        Camera->ShowFlags.SetAmbientOcclusion(false);
        RearView.Camera=Camera;
    }
    if(!RearView.Camera)return;
    if(!Extra.LiveMirrors){
        for(int I=0;I<3;I++)Extra.Mirrors[I]->SetMaterial(Glass,RearView.Screen[I]);
        Extra.LiveMirrors=true;
    }
    if(Clock-RearView.Last<.06&&Clock>=RearView.Last)return;
    RearView.Last=Clock;
    // A single low-resolution pass. Alternate centre/left/centre/right.
    const int Phase=(RearView.Next++)%4,I=Phase==1?1:Phase==3?2:0;
    const auto Layout=CabinLayout(Rig.Model);
    auto* Camera=RearView.Camera;
    const double Sign=I==1?-1.:I==2?1.:0.;
    const auto& Frame=Rig.Root->GetComponentTransform();
    const FVector Origin=Frame.TransformPosition({-Layout.HalfLength-12.,Sign*(Layout.HalfWidth+11.),Layout.Eye.Z});
    const double Shake=Num(Car,TEXT("winterShake"));
    const double AimX=I?FMath::RadiansToDegrees(Num(Car,TEXT("mirrorYaw"))):0.;
    const double AimY=I?FMath::RadiansToDegrees(Num(Car,TEXT("mirrorPitch"))):0.;
    Camera->SetWorldLocationAndRotation(Origin,Frame.GetRotation()*
        FRotator(-5.+AimY+Shake*.21,180.-Sign*23.+AimX,Shake*.14).Quaternion());
    Camera->FOVAngle=I?53.f:73.f;Camera->TextureTarget=RearView.Image[I];
    Camera->CaptureScene();
}
void TreadMarks(const JPtr& Car,FVehicleRig& Rig,double Clock){
    const FString Id=Str(Car,TEXT("id"));
    const auto& Frame=Rig.Root->GetComponentTransform();
    const auto Layout=CabinLayout(Rig.Model);
    const FVector Rear=Frame.TransformPosition({-.62*Layout.HalfLength,0.,0.});
    const double Step=(Rear-TyrePrints.Last).Size2D();
    const bool Skid=Flag(Car,TEXT("braking"))&&FMath::Abs(Num(Car,TEXT("speed")))>7.;
    const bool Soft=Str(Car,TEXT("surface"))!=TEXT("asphalt");
    if((!Soft&&!Skid&&Num(Car,TEXT("mud"))<.2)||Id!=TyrePrints.Source||Step>600.){
        TyrePrints.Source=Id;TyrePrints.Last=Rear;return;
    }
    if(Step<62.)return;
    const int Slot=TyrePrints.Next++%34;
    auto*& Mesh=TyrePrints.Seg[Slot];
    if(!Mesh){
        FBatch Track;
        for(double Side:{-1.,1.}){
            for(int K=-4;K<=4;K++){
                const double Y=K*.11;
                Track.Quad(Canvas,{Side-.096,Y-.04,0},{Side+.096,Y+.01,0},
                    {Side+.096,Y+.052,0},{Side-.096,Y+.006,0},FVector::UpVector,Ink(0x211910));
            }
        }
        Mesh=Emit(Track);Mesh->SetCastShadow(false);
        if(auto* Mist=VapourMaterial())Mesh->SetMaterial(Canvas,Mist);
    }
    FVector Spot=(TyrePrints.Last+Rear)*.5;
    Spot.Z=Owner->GroundAt(Spot.X,Spot.Y)+1.2;
    const FVector Axis=Rear-TyrePrints.Last;
    const double Direction=FMath::RadiansToDegrees(FMath::Atan2(Axis.Y,Axis.X));
    Mesh->SetWorldTransform(FTransform(FRotator(0.,Direction,0.).Quaternion(),Spot,FVector(.01*Step,.01*Layout.HalfWidth-.095,1.)));
    Mesh->SetVisibility(true);TyrePrints.Last=Rear;TyrePrints.Born[Slot]=Clock;
}
void Paintwork(FCoachExtras& Extra,const FVehicleRig& Rig,const JPtr& Car,double Clock){
    auto* Paint=Extra.Paint;if(!Paint)return;
    const auto& Frame=Rig.Root->GetComponentTransform();
    const auto Layout=CabinLayout(Rig.Model);
    const double Grime=Num(Car,TEXT("mud")),Wetness=Num(Car,TEXT("wetBody")),Wash=Num(Car,TEXT("washTime"));
    const int Tone=FMath::Clamp(int(Num(Car,TEXT("shopPaint"))),0,6);
    const bool Corroded=Flag(Car,TEXT("shopRust"));
    const bool Dirty=Grime>.001||Wetness>.001||Corroded||Tone!=0;
    const int Variant=Tone+(Corroded?8:0);
    if(Extra.CoatVariant!=Variant){
        Extra.CoatVariant=Variant;
        const uint32 Sprays[]={0x656861,0x235176,0x8B2030,0xE2D299,0x2F654E,0x592C54,0x515565};
        Paint->SetVectorParameterValue(TEXT("Lacquer"),Ink(Sprays[Tone]));
        Paint->SetScalarParameterValue(TEXT("Corrosion"),Corroded?1.f:0.f);
        Paint->SetScalarParameterValue(TEXT("Coat"),Tone?.94f:0.f);
    }
    if(Extra.Coated!=Dirty){
        for(auto* Part:Extra.Imported)Part->SetOverlayMaterial(Dirty?Paint:nullptr);
        Extra.Coated=Dirty;
        if(!Dirty){Paint->SetScalarParameterValue(TEXT("Wetness"),0.f);Paint->SetScalarParameterValue(TEXT("Grime"),0.f);}
    }
    if(!Dirty)return;
    auto Vector=[&](const TCHAR* Key,FVector V){Paint->SetVectorParameterValue(Key,FLinearColor(V.X,V.Y,V.Z,1.f));};
    Vector(TEXT("BodyOrigin"),Frame.TransformPosition(FVector::ZeroVector));
    Vector(TEXT("Ahead"),Frame.GetRotation().GetForwardVector());Vector(TEXT("RightAxis"),Frame.GetRotation().GetRightVector());
    Vector(TEXT("Size"),{Layout.HalfLength*.01,Layout.HalfWidth*.01,Layout.WindHeight*.011});
    Paint->SetScalarParameterValue(TEXT("Grime"),Grime);
    Paint->SetScalarParameterValue(TEXT("Wetness"),Wetness);
    Paint->SetScalarParameterValue(TEXT("Flow"),FMath::Frac(Clock*.26));
    Paint->SetScalarParameterValue(TEXT("FoamLevel"),Ease(.42,2.8,Wash));
}

#include "AlderModShop.inl"
