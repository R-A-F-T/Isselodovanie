// The glass, parabolic reflector, illuminated face, damage insert and
// light source all share the same centre. Geometry is in authoring metres.
{
    const bool DoubleRound=Site.Sub==TEXT("bmw")||Site.Sub==TEXT("e39")||Site.Sub==TEXT("vaz2106");
    const bool Round=DoubleRound||D.Niva||Site.Sub==TEXT("gaz24")||(D.Van&&Site.Sub!=TEXT("gazelle")&&Site.Sub!=TEXT("kamaz"));
    const bool Classic=Site.Sub==TEXT("lada"),Modern=Site.Sub==TEXT("priora")||Site.Sub==TEXT("mark2")||bSky||Site.Sub==TEXT("chaser")||Site.Sub==TEXT("audi100")||Site.Sub==TEXT("impreza");
    const auto* Socket=bImported?VehicleLenses(Site.Sub):nullptr;
    const double LampHeight=Socket?Socket->Height:Site.Sub==TEXT("uaz469")?.92:Site.Sub==TEXT("gazelle")?.855:Site.Sub==TEXT("kamaz")?.864:Site.Sub==TEXT("zil130")?1.03:D.Van?1.13:D.Niva?.79:Classic?.657:bSky?.639:Belt-.234;
    const double LampAxis=DoubleRound?.702:D.Van||D.Niva?.713:Classic?.721:.697;
    // Imported models already include reflectors, lens covers and bumpers.
    // The projected lens is 5 cm in front of this backing plane.
    const double Nose=Socket?Socket->Front-.046:L+(Site.Sub==TEXT("kamaz")?.159:bDealer?.046:.014);
    const double TailFace=Socket?Socket->Rear+.015:L+(D.CabRear>0.?.119:.048);
    auto* Hot=LampGlass(HeadGlow,FLinearColor(10.f,8.5f,6.45f,1.f));
    auto* SignalGlass=LampGlass(AmberGlow,FLinearColor(5.f,3.2f,1.3f,1.f));
    auto* TailGlass=LampGlass(TailGlow,FLinearColor(4.5f,1.8f,1.2f,1.f));
    FBatch Casings;
    for(double Side:{-1.,1.}){
        FBatch Lit,Shattered,Turn;
        const double X=Side*(Socket?Socket->Side:W*LampAxis);
        const FVector Centre(X,-Nose,LampHeight);
        const double Span=Socket&&Modern?.148:D.Niva||D.Van?.105:DoubleRound?.177:Modern?.203:.165;
        Casings.Box(Rust,Centre,{2*Span+.026,.036,.169},Tyre);
        for(int I=0;I<(DoubleRound?2:1);I++){
            const double Width=DoubleRound?.079:Round?.093:.071;
            const FVector Pivot=Centre+FVector(DoubleRound?(I?.089:-.089):0.,-.019,0.);
            const FVector End=Pivot-FVector(0,.026,0);
            Casings.Rod(Zinc,Pivot,End,Width+.008,Width+.004,20,Steel);
            Casings.Rod(Glass,End,End-FVector(0,.004,0),Width,Width,20,Ink(0xDBD4B5));
            if(Round){
                Lit.Rod(Glass,End,End-FVector(0,.007,0),Width*.88,Width*.91,20,Ink(0xFFF9E5));
                Shattered.Rod(Rust,End,End-FVector(0,.009,0),Width,Width,16,Trim);
            }else{
                auto Lens=[&](FBatch& Batch,int Material,double Offset,FLinearColor Colour){
                    auto P0=[&](double X0,double Z0){
                        return Centre+FVector(X0*Side*Span,-Offset,Z0*.067+(Modern?.032*X0:0));
                    };
                    Batch.Quad(Material,P0(-1,-1),P0(1,-1),P0(1,1),P0(-1,1),{0,-1,0},Colour);
                };
                Lens(Casings,Glass,.05,Ink(0xD5D6C7));Lens(Lit,Glass,.055,Ink(0xFFF5DD));
                Lens(Shattered,Rust,.058,Trim);
                for(int Line=-5;Line<=5;Line++){
                    const double K=Line/6.;
                    const FVector Start=Centre+FVector(Side*Span*K,-.052,(Modern?.032*K:0.)-.056);
                    Casings.Rod(Zinc,Start,Start+Lift(.11),.002,.002,4,Steel);
                }
            }
            for(int Crack=0;Crack<7;Crack++){
                const double Phi=Crack*2.*PI/7.;
                const FVector Hub=End-FVector(0,.018,0),Tip=Hub+FVector(.06*FMath::Cos(Phi),0,.058*FMath::Sin(Phi));
                Shattered.Rod(Glass,Hub,Tip,.001,.006,4,Crack%2?Steel:Tyre);
            }
        }
        const FVector Indicator(Side*W*.919,-Nose-.043,LampHeight+.015);
        Casings.Box(Glass,Indicator,{.067,.041,.134},Ink(0xB95E22));
        Turn.Box(Glass,Indicator-FVector(0,.026,0),{.064,.018,.126},Ink(0xFFA32C));
        Turn.Box(Glass,{Side*W*.827,TailFace+.004,Socket?Socket->Tail+.053:.677},{.155,.017,.057},Ink(0xFF9729));
        Turn.Box(Glass,{Side*(W+.008),-Front-.05,Belt-.107},{.029,.11,.047},Ink(0xFFAC36));
        // Instrument tell-tale arrows use the same switch state as the lenses.
        const FVector Arrow((D.Hub.Y+Side*11.7)*.01,-(D.Hub.X+8.)*.01,(D.Hub.Z+8.7)*.01);
        Turn.Face(Glass,Arrow+FVector(.009*Side,0,0),Arrow+FVector(-.006*Side,0,.006),
            Arrow+FVector(-.006*Side,0,-.006),{0,1,0},Ink(0x39FF65));
        const TCHAR* Suffix=Side<0.?TEXT("l"):TEXT("r");
        auto* BeamFace=PartAt(FString(TEXT("beam_"))+Suffix,Lit,FVector::ZeroVector);
        if(Hot)BeamFace->SetMaterial(Glass,Hot);
        PartAt(FString(TEXT("broken_"))+Suffix,Shattered,FVector::ZeroVector);
        auto* LightSignal=PartAt(FString(TEXT("turn_"))+Suffix,Turn,FVector::ZeroVector);
        if(SignalGlass)LightSignal->SetMaterial(Glass,SignalGlass);
        auto* Light=Make<USpotLightComponent>(Rig.Root);
        Light->SetRelativeLocation(Unreal(Centre-FVector(0,.067,0))*100.);
        Light->SetRelativeRotation(FRotator(Side<0.?-3.1:-2.7,Side<0.?-2.:4.,0.));
        Light->SetSourceRadius(5.8f);Light->SetAttenuationRadius(7400.f);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(11200.f);Light->SetInnerConeAngle(10.f);Light->SetOuterConeAngle(26.f);
        Light->SetLightColor(Modern?FLinearColor(.91f,.96f,1.f):FLinearColor(1.f,.88f,.65f));
        Light->SetCastShadows(false);Light->SetVisibility(false);Rig.Lamps.Add(Light);
        Lamps.Box(Glass,{W*Side*.805,TailFace,Socket?Socket->Tail:.612},{.17,.029,.067},Ink(0xFF3523));
    }
    if(!Socket)PartAt(TEXT("light_housings"),Casings,FVector::ZeroVector);
    auto* StopLights=PartAt(TEXT("brake_lamps"),Lamps,FVector::ZeroVector);
    if(TailGlass)StopLights->SetMaterial(Glass,TailGlass);
    // Each bumper owns its plate, including during separation after a crash.
    for(int End=0;End<2;End++){
        const double Side=End?1.:-1.;
        FBatch Bar;
#include "AlderApron.inl"
        // A 520 x 112 mm plate, a 7 mm frame, embossed border and two screws.
        // On the fallback coachwork only, offset from the solid bar's face.
        const double Face=bImported?0.:.076;
        auto PlatePoint=[&](double X,double Depth,double Z){return FVector(Side*X,Side*(Face+Depth),Z);};
        Bar.Box(Rust,PlatePoint(0,.004,0),{.534,.011,.126},Tyre);
        Bar.Box(Paper,PlatePoint(0,.011,0),{.52,.004,.112},Ink(0xECEADE));
        Bar.Box(Rust,PlatePoint(.152,.014,0),{.003,.002,.111},Tyre);
        for(double K:{-1.,1.}){
            Bar.Box(Rust,PlatePoint(0,.013,K*.053),{.512,.002,.003},Trim);
            Bar.Box(Rust,PlatePoint(K*.256,.013,0),{.003,.002,.106},Trim);
            Bar.Rod(Zinc,PlatePoint(K*.239,.013,.003),PlatePoint(K*.239,.017,.003),.005,.004,7,Steel);
        }
        for(int I=0;I<3;I++)Bar.Box(Canvas,PlatePoint(.205,.014,-.016-.008*I),{.052,.003,.008},
            Ink(I==0?0xFFFFFF:I==1?0x28549C:0xC3392F));
        const double PlateHeight=D.Van?61.:D.Niva?52.:39.;
        FVector Fixing=bImported?PlateMount(Site.Sub,End!=0,D.HalfLength,PlateHeight):
            FVector(-Side*(D.HalfLength+3.),0.,PlateHeight);
        // The 2107 source origin is not the midpoint of the two axles.
        if(bImported&&bLada)for(const auto& BodyPanel:Panels)if(BodyPanel.Id==TEXT("body")){
            const auto Bounds=BodyPanel.Asset->GetBoundingBox();
            Fixing.X=End?Bounds.Min.X:Bounds.Max.X;
            break;
        }
        auto* Fender=PartAt(End?TEXT("rear_bumper"):TEXT("bumper"),Bar,Fixing);
        for(int Region=0;Region<2;Region++){
            auto* Number=Make<UTextRenderComponent>(Fender);
            Number->SetHorizontalAlignment(EHTA_Center);Number->SetVerticalAlignment(EVRTA_TextCenter);
            Number->SetRelativeRotation(FRotator(0,End?180.:0.,0.));
            Number->SetRelativeLocation({-Side*(Face*100.+1.68),Side*(Region?20.5:-5.5),Region?2.16:.42});
            Number->SetWorldSize(Region?3.9f:8.1f);Number->SetTextRenderColor(FColor(16,19,23,255));Number->SetCastShadow(false);
            Number->SetCullDistance(Region?1700.f:4200.f);Extra.Plates[End+2*Region]=Number;
        }
    }
}
