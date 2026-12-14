#include "AlderCarEntry.h"
#include "AlderSnowMask.h"

// Imported pivots use UE centimetres. Procedural geometry uses world metres in FBatch.
void FAlderScenery::Monument(FBatch& B,const FVector& P)
{
    const FLinearColor Stone=Ink(0xB6AD91),Shadow=Ink(0x99917A);
    B.Rod(Concrete,P-Lift(.1),P+Lift(.3),5.2,5.2,48,Ink(0x9D9F92));
    B.Box(Concrete,P+Lift(.65),FVector(5.6,4.2,1.3),Shadow);
    const FVector Origin=P+Lift(1.3);
    // Pleated wind-blown robe, built as a continuous sculptural surface.
    for(int R=0;R<16;R++)for(int I=0;I<48;I++){
        auto Q=[&](int Row,int Col){const double T=Row/16.,A=2*PI*Col/48.;
            const double Width=2.2*(1-T)+.73*T+.11*FMath::Sin(9*A+T*3);
            return Origin+FVector(FMath::Cos(A)*Width+T*.28,FMath::Sin(A)*Width*.65+(.6-T)*.32,7.0*T);};
        const FVector A=Q(R,I),D=Q(R+1,I),C=Q(R+1,I+1),E=Q(R,I+1);
        B.Quad(Concrete,A,E,C,D,FVector(FMath::Cos(2*PI*I/48.),FMath::Sin(2*PI*I/48.),.15),Stone*(.90+.10*(I%3)));
    }
    B.Blob(Concrete,Origin+FVector(.2,0,8.35),FVector(1.02,.58,1.75),Stone,24,16,.015);
    B.Rod(Concrete,Origin+FVector(.15,0,9.5),Origin+FVector(.05,-.08,10.6),.42,.34,16,Stone);
    B.Blob(Concrete,Origin+FVector(.0,-.05,11.3),FVector(.61,.55,.88),Stone,24,16,.01);
    B.Blob(Concrete,Origin+FVector(.0,-.57,11.25),FVector(.15,.19,.24),Stone,12,8,0);
    for(int I=0;I<7;I++)B.Rod(Concrete,Origin+FVector(-.45+.14*I,.24,11.85),Origin+FVector(-1.3+.16*I,.7,10.5),.16,.06,9,Shadow);
    const FVector Shoulder=Origin+FVector(-.75,0,9.55),Elbow=Origin+FVector(-2.2,.03,11.3),Hand=Origin+FVector(-3.1,-.05,13.4);
    B.Rod(Concrete,Shoulder,Elbow,.48,.34,16,Stone);B.Rod(Concrete,Elbow,Hand,.34,.24,16,Stone);
    B.Blob(Concrete,Hand,FVector(.29,.25,.40),Stone,16,10,.01);
    const FVector Right=Origin+FVector(1.,0,9.55),Fore=Origin+FVector(2.6,-.05,9.4),Palm=Origin+FVector(4.45,-.15,8.9);
    B.Rod(Concrete,Right,Fore,.46,.29,16,Stone);B.Rod(Concrete,Fore,Palm,.29,.12,16,Stone);
    for(int I=0;I<4;I++)B.Rod(Concrete,Palm+FVector(0,I*.065-.1,0),Palm+FVector(.45,I*.08-.12,-.14),.045,.02,6,Stone);
    const FVector Tip=Hand+FVector(2.1,0,6.1),Guard=Hand+FVector(.12,0,.4);
    B.Rod(Zinc,Hand-FVector(.15,0,.5),Guard,.10,.10,10,Shadow);
    B.Rod(Zinc,Guard+FVector(-.5,0,.18),Guard+FVector(.5,0,-.18),.08,.06,8,Stone);
    B.Rod(Zinc,Guard,Tip,.20,.012,4,Ink(0xC5BEA4));
    // Draped fabric crossing the torso and flowing to the left behind the leg.
    for(int I=0;I<12;I++){const double T=I/12.,N=(I+1)/12.;
        const FVector A=Origin+FVector(-1.9+2.7*T,-.57,3.0+6.8*T),D=Origin+FVector(-1.9+2.7*N,-.57,3.0+6.8*N);
        B.Quad(Concrete,A,D,D+FVector(.36,-.05,.35),A+FVector(.36,-.05,.35),FVector(0,-1,0),Stone*1.08);}
    Inscription(TEXT("РОДИНА-МАТЬ"),P+FVector(0,2.13,.77),FRotator(0,180,0),29);
    Inscription(TEXT("ТРОИЦК — ЧЕЛЯБИНСК"),P+FVector(0,2.13,.31),FRotator(0,180,0),15);
}

FVector AAlderLandscape::SeatPosition(const FString& Model,bool Boot,bool Passenger) const
{
    const auto D=FAlderScenery::CabinLayout(Model);
    if(Boot)return {40.-D.HalfLength,0.,D.CargoHeight()+62.};
    return {D.Eye.X,Passenger?-D.Eye.Y:D.Eye.Y,D.Eye.Z-(Passenger&&Model==TEXT("izh")?26.:0.)};
}

bool FAlderScenery::ImportVehicle(const FSite& Site,const FVector& P)
{
    const FCabinLayout D=CabinLayout(Site.Sub);
    const bool bSky=Site.Sub==TEXT("skyline"),bLada=Site.Sub==TEXT("lada");
    auto& Extra=Workshops.FindOrAdd(Site.Id);
    FVehicleRig Rig;
    Rig.Model=Site.Sub;Rig.Root=Make<USceneComponent>();Rig.Root->SetRelativeLocation(Unreal(P)*100.);
    TArray<FImportedPanel> Panels;
    const bool bImported=ReadVehicleParts(Site.Sub,false,Panels);
    const bool bFreight=D.CabRear>0.||Site.Sub==TEXT("paz");
    const bool bDealer=!bImported&&!bLada&&!bSky&&Site.Sub!=TEXT("niva")&&Site.Sub!=TEXT("uaz")&&!bFreight;
    if(bImported){
        for(const auto& Panel:Panels){
            auto* Mesh=MountVehiclePart(Rig.Root,Panel);
            const FString& Id=Panel.Id;
            Rig.Parts.Add(Id,Mesh);Rig.Pivots.Add(Id,Panel.Pivot);
            if(Id==TEXT("body")||Id.StartsWith(TEXT("door_"))||Id==TEXT("trunk")||Id==TEXT("hood"))
                Extra.Imported.Add(Mesh);
        }
    }

    Extra.Paint=VehicleMaterial(bImported?
        TEXT("/Game/Alder/Surfaces/M_Alder_Mud.M_Alder_Mud"):TEXT("/Game/Alder/Surfaces/M_Alder_Enamel.M_Alder_Enamel"));
    auto PartAt=[&](const FString& Id,const FBatch& B,const FVector& Pivot){
        auto* Component=Emit(B,Rig.Root);
        Component->SetRelativeLocation(Pivot);Component->SetCastShadow(false);
        if(Id==TEXT("console")||Id==TEXT("pedal_gas")||Id==TEXT("pedal_brake")||
           Id==TEXT("pedal_clutch")||Id==TEXT("lever")||Id==TEXT("instruments")||Id==TEXT("glove")||
           Id==TEXT("tray")||Id==TEXT("rpm")||Id==TEXT("kmh")||Id.StartsWith(TEXT("beads_"))||
           Id.StartsWith(TEXT("stub_")))Component->SetCullDistance(2300.f);
        if(!bImported&&Extra.Paint&&(Id==TEXT("body")||Id.StartsWith(TEXT("door_"))||Id==TEXT("hood")||Id==TEXT("trunk"))){
            Component->SetMaterial(Zinc,Extra.Paint);
        }
        Rig.Parts.Add(Id,Component);Rig.Pivots.Add(Id,Pivot);return Component;
    };
    const FLinearColor Tyre=Ink(0x19191D),Trim=Ink(0x292D30),Steel=Ink(0x8B9392);
    const double L=D.HalfLength*.01,W=D.HalfWidth*.01,H=D.Roof*.01;
    const double Front=D.WindBase*.01,Belt=D.WindHeight*.01;
    const double DX=D.Eye.X*.01,DY=D.Eye.Y*.01;
    const bool bVan=D.Van;
#include "AlderSnowmobile.inl"
#include "AlderTwoWheels.inl"
#include "AlderSidecar.inl"
#include "AlderLorries.inl"
#include "AlderCars.inl"
    if(!bImported&&!bDealer&&!bFreight){
        // A hollow shell, with genuine door apertures and separate wheels. The van
        // has a taller, forward cab. Avoid opaque material across the driver's eyes.
        FBatch Shell,Windows,Bonnet,Rear;
        const FLinearColor Paint=Ink(bVan?0xD4C8A3:0x496E4E);
        const double Hinge=DX+.61,SeamX=Hinge-1.10,Floor=bVan?.58:.35;
        const double Sill=Belt-.06,RearX=-L+.12;
        Shell.Box(Rust,{0,0,Floor-.06},{2*W-.12,2*L-.13,.12},Trim);
        Shell.Box(Zinc,{0,(L-Front+.13)*.5,H-.04},{2*W-.10,L+Front-.14,.09},Paint);
        Shell.Box(Zinc,{0,-L+.055,(Floor+Sill)*.5},{2*W-.08,.11,Sill-Floor},Paint);
        Shell.Box(Rust,{0,-L-.009,Sill-.23},{W*.99,.03,.20},Tyre);
        for(int I=-4;I<=4;I++)Shell.Box(Zinc,{I*.086,-L-.027,Sill-.23},{.012,.014,.16},Steel);

        for(double Sign:{-1.,1.}){

            const double Side=Sign*(W-.05);
            const FVector A(Side,-Front,Sill),B(Side,-Front+D.WindRake*.01,H-.05);
            Shell.Rod(Zinc,A,B,.041,.045,7,Paint);
            Shell.Box(Zinc,{Side,-(L+Hinge)*.5,(Sill+Floor)*.5},{.085,L-Hinge,Sill-Floor},Paint);
            Shell.Box(Zinc,{Side,-(RearX+SeamX)*.5,(Sill+Floor)*.5},{.085,SeamX-RearX,Sill-Floor},Paint);
            Shell.Box(Zinc,{Side,0,Floor},{.085,L*2-.08,.12},Paint*.88f);
            for(double Edge:{RearX,SeamX,(SeamX+RearX)*.5})
                Shell.Box(Zinc,{Side,-Edge,(H+Sill)*.5},{.09,.095,H-Sill},Paint);
            Shell.Box(Rust,{Side,-(SeamX+RearX)*.5,Sill},{.105,SeamX-RearX,.06},Trim);
            Windows.Box(Glass,{Side,-(RearX+SeamX)*.5,(H+Sill)*.5},{.009,SeamX-RearX,H-Sill},Ink(0x9CC8D2));
            const FLinearColor LampColour=Ink(0xF5DFAB);
            Shell.Rod(Glass,{Side*.75,-L,Sill-.20},{Side*.75,-L-.05,Sill-.20},.103,.103,13,LampColour);
            Shell.Box(Oxide,{Side*.85,L-.005,Floor+.18},{.145,.052,.25},Ink(0xA52519));

            FBatch Door,Window;
            Door.Box(Zinc,{0,.55,(Sill-Floor)*.5},{.077,1.08,Sill-Floor},Paint);
            Door.Box(Rust,{Sign*.043,.55,Sill-Floor-.06},{.015,1.08,.045},Trim);
            Door.Box(Zinc,{Sign*.066,.89,Sill-Floor-.125},{.05,.14,.03},Steel);
            Window.Box(Glass,{0,.55,(Sill+H)*.5-Floor},{.009,1.04,H-Sill-.08},Ink(0x9CC8D2));
            const FVector Pivot(Hinge*100.,Side*100.,Floor*100.);
            PartAt(Sign<0?TEXT("door_fl"):TEXT("door_fr"),Door,Pivot);
            auto* Pane=PartAt(Sign<0?TEXT("window_fl"):TEXT("window_fr"),Window,Pivot);
            if(auto* Mist=VapourMaterial())Pane->SetMaterial(Glass,Mist);
            else Pane->SetVisibility(false);

            for(double Axle:{-1.,1.}){
                const double Radius=bVan?.36:.31;
                const double Centre=Axle*(bVan?1.16:1.10)+(bVan?.11:.0);
                FBatch WheelMesh;
                WheelMesh.Rod(Rust,{-.119,0,0},{.119,0,0},Radius,Radius,18,Tyre);
                WheelMesh.Rod(Zinc,{-.122,0,0},{.122,0,0},Radius*.58,Radius*.58,16,Steel);
                for(int I=0;I<6;I++){
                    const double Angle=PI*I/3.;
                    FVector Stud(Sign*.126,.11*FMath::Sin(Angle),.11*FMath::Cos(Angle));
                    WheelMesh.Rod(Rust,Stud,Stud+FVector(Sign*.008,0,0),.026,.026,6,Trim);
                }
                FString Id=Axle>0?TEXT("wheel_f"):TEXT("wheel_r");Id+=(Sign<0?TEXT("l"):TEXT("r"));
                PartAt(Id,WheelMesh,FVector(Centre*100,Sign*(W-.075)*100,Radius*100));
            }
            for(double SeatX:{DX,DX-.87}){
                const double SeatZ=D.Eye.Z*.01-.71;
                const double SeatY=Sign*FMath::Abs(DY);
                Shell.Box(Canvas,{SeatY,-SeatX,SeatZ},{.52,.46,.13},Trim);
                Shell.Box(Canvas,{SeatY,-SeatX+.235,SeatZ+.27},{.51,.115,.60},Trim*.9f);
                Shell.Blob(Canvas,{SeatY,-SeatX+.235,SeatZ+.66},{.16,.08,.105},Trim);
                for(double Stripe:{-.145,.145})
                    Shell.Box(Canvas,{SeatY+Stripe,-SeatX+.175,SeatZ+.28},{.028,.01,.46},Steel);
            }
        }
        Windows.Box(Glass,{0,L-.105,(H+Sill)*.5},{W*1.72,.012,H-Sill-.11},Ink(0xACC8D2));
        if(auto* Mist=VapourMaterial())Emit(Windows,Rig.Root)->SetMaterial(Glass,Mist);
        Bonnet.Box(Zinc,{0,-(L-Front)*.5,0},{W*1.84,L-Front,.06},Paint);
        PartAt(TEXT("hood"),Bonnet,{Front*100,0,Sill*100});
        Rear.Box(Zinc,{0,0,(Floor-Sill)*.5},{W*1.61,.065,Sill-Floor},Paint);
        Rear.Box(Zinc,{0,.035,-.1},{.2,.03,.034},Trim);
        PartAt(TEXT("trunk"),Rear,{(RearX-.03)*100,0,Sill*100});
        PartAt(TEXT("body"),Shell,FVector::ZeroVector);
    }
#include "AlderCoachTrim.inl"
    FBatch Mat;
    Mat.Box(Rust,{0,(D.HalfLength-39.)*.01,(D.CargoHeight()-1.)*.01},{1.34,.49,.02},Tyre);
    Emit(Mat,Rig.Root)->SetCastShadow(false);
    for(double Side:{-1.,0.,1.}){
        FBatch Pedal;
        Pedal.Box(Rust,{0,0,0},{.083,.112,.021},Tyre);
        for(int I=-2;I<=2;I++)Pedal.Box(Zinc,{0,.02*I,.011},{.074,.005,.003},Trim);
        Pedal.Rod(Zinc,{0,0,-.01},{0,-.11,-.04},.009,.009,7,Steel);
        PartAt(Side<0?TEXT("pedal_clutch"):Side>0?TEXT("pedal_gas"):TEXT("pedal_brake"),Pedal,
               {D.Eye.X+71.,D.Eye.Y+Side*13.8,D.FloorHeight()+8.});
    }
    FBatch Glove;
    Glove.Box(Rust,FVector(0,0,.065),FVector(.38,.035,.16),Ink(0x202126));
    Glove.Box(Zinc,{0,.021,.111},{.11,.018,.024},Steel);
    PartAt(TEXT("glove"),Glove,D.Hub+FVector(10,-2*D.Hub.Y,-13));
    // A speedometer, tachometer, gear lever and independently sweeping blades.
    // Imported models include a strip of steel above the windscreen. The
    // UAZ has a tall rain gutter. Keep blade travel below the upper seal.
    const double GlassHeader=bFreight?(Site.Sub==TEXT("paz")?25.:10.3):!bImported?0.:D.Van?21.:D.Niva||Site.Sub==TEXT("mark2")?8.:
        Site.Sub==TEXT("bmw")?2.:Site.Sub==TEXT("priora")||Site.Sub==TEXT("vaz2109")||Site.Sub==TEXT("vaz2114")?7.:0.;
    const double PaneRise=D.Roof-D.WindHeight;
    const double PaneLength=FMath::Sqrt(FMath::Square(PaneRise)+FMath::Square(D.WindRake));
    const double GlassSpan=PaneLength*(1.-GlassHeader/PaneRise)-4.;
    FBatch Panel,Lever,Lamps;
    const FVector Dial=D.Hub+FVector(10.,0.,4.);
    for(double Side:{-1.,1.}){
        const FVector C(Side*.058,0,0);
        Panel.Rod(Rust,C,C+FVector(0,.01,0),.055,.055,20,Tyre);
        auto MarkDial=[&](const FString& Text,double Y,double Z,float Size){
            auto* Label=Make<UTextRenderComponent>(Rig.Root);
            Label->SetRelativeLocation(Dial+FVector(-1.28,Side*5.8+Y,Z));
            Label->SetRelativeRotation(FRotator(0.,180.,0.));
            Label->SetWorldSize(Size);Label->SetHorizontalAlignment(EHTA_Center);
            Label->SetVerticalAlignment(EVRTA_TextCenter);Label->SetCastShadow(false);
            Label->SetTextRenderColor(FColor(241,237,211,255));Label->SetCullDistance(270.f);
            Label->SetText(FText::FromString(Text));
        };
        MarkDial(Side<0.?TEXT("x1000"):TEXT("km/h"),0.,-2.67,.88f);
        const int Ticks=Side<0.?16:22;
        for(int I=0;I<=Ticks;I++){
            const double T=-2.3+4.6*I/Ticks;
            if(I%4==0)MarkDial(FString::Printf(TEXT("%d"),Side<0.?I/2:I*10),3.29*FMath::Sin(T),3.29*FMath::Cos(T),1.11f);
            Panel.Box(Paper,C+FVector(.046*FMath::Sin(T),.012,.046*FMath::Cos(T)),{.003,.003,I%2?.003:.006},
                Ink(Side<0.&&I>=13?0xDA4628:0xF2EDE0));
        }
        FBatch Needle;
        Needle.Rod(Glass,{0,0,0},{0,0,.039},.003,.0015,5,Ink(0xFF6621));
        auto* Pointer=PartAt(Side<0?TEXT("rpm"):TEXT("kmh"),Needle,Dial+FVector(-1.56,Side*5.8,0));
        if(auto* Tint=LampGlass(TailGlow,FLinearColor(4.5f,1.8f,1.2f,1.f)))Pointer->SetMaterial(Glass,Tint);
        FBatch Blade;
        const double RubberEnd=AlderWiper::Reach(GlassSpan)*.01;
        const double Clip=(RubberEnd+.12)*.5;
        Blade.Rod(Rust,{0,0,0},{Clip,0,0},.007,.005,5,Trim);
        Blade.Box(Rust,{Clip,0,.006},{RubberEnd-.12,.013,.012},Tyre);
        Blade.Rod(Rust,{Clip,0,.01},{.16,0,.008},.006,.003,5,Trim);
        Blade.Rod(Rust,{Clip,0,.01},{RubberEnd-.04,0,.008},.006,.003,5,Trim);
        PartAt(Side<0?TEXT("wiper_l"):TEXT("wiper_r"),Blade,{D.WindBase-1,AlderWiper::Pivot(D.HalfWidth,Side),D.WindHeight+1.});
    }
#include "AlderLighting.inl"
    if(auto* Mist=VapourMaterial()){
        FBatch Shade;
        ContactPatch(Shade,W*1.14,L*1.02);
        PartAt(TEXT("shade"),Shade,{0,0,1.})->SetMaterial(Canvas,Mist);
        // Group beads by sweep angle. The six small batches are reused. The
        // area outside the blade arc remains wet throughout the downpour.
        const double Slant=FMath::Atan2(D.WindRake,D.Roof-D.WindHeight);
        const double Height=(D.Roof-D.WindHeight-5.)/FMath::Cos(Slant);
        for(int Sector=0;Sector<7;Sector++){
            FBatch Droplets;
            for(int I=0;I<34;I++){
                const double T=FMath::Frac((I+Sector)*.618034),U=FMath::Frac((I*7+Sector*3)*.21271);
                const double Angle=.03+(Sector+T)*1.66/6.;
                const double R=11.+U*48.;
                const double Across=Sector==6?(T-.5)*D.HalfWidth*1.54:
                    (I%2?1.:-1.)*D.HalfWidth*.4-26.+R*FMath::Cos(Angle);
                const double Up=Sector==6?Height*(.85+.14*U):R*FMath::Sin(Angle);
                if(Up>Height||FMath::Abs(Across)>D.HalfWidth*.78)continue;
                const double Bead=.0016+.0021*U;
                const FVector Centre(Across*.01,(4.1+Up*FMath::Sin(Slant))*.01,Up*FMath::Cos(Slant)*.01);
                Droplets.Blob(Glass,Centre,{Bead,.001,Bead*(1.+T)},Ink(0xD6E4E8),5,3,.07);
                if(U>.76)Droplets.Rod(Glass,Centre,Centre+FVector(.0004,.026*FMath::Sin(Slant),.026*FMath::Cos(Slant)),.0015,.0003,4,Ink(0xBBD8E0));
            }
            PartAt(FString::Printf(TEXT("beads_%d"),Sector),Droplets,
                   {D.WindBase,0,D.WindHeight})->SetMaterial(Glass,Mist);
        }
    }
#include "AlderCabin.inl"
#include "AlderWinterCar.inl"
    FBatch Ashtray;
    Ashtray.Rod(Rust,{0,0,0},{0,0,.026},.045,.049,12,Tyre);
    Ashtray.Rod(Zinc,{0,0,.026},{0,0,.029},.049,.049,12,Steel);
    Ashtray.Rod(Rust,{0,0,.029},{0,0,.030},.041,.041,12,Trim);
    const FVector TrayPos(D.Hub.X+7.,0.,D.Hub.Z-16.);
    PartAt(TEXT("tray"),Ashtray,TrayPos);
    for(int I=0;I<3;I++){
        FBatch Butt;
        Butt.Rod(Paper,{-.012,0,0},{.013,.003,.001},.004,.004,6,Ink(0xC8975B));
        Butt.Rod(Canvas,{.013,.003,.001},{.017,.003,.001},.004,.004,6,Ink(0x62615B));
        PartAt(FString::Printf(TEXT("stub_%d"),I),Butt,TrayPos+FVector((I-1)*1.1,(I-1)*.52,3.55));
    }
    PartAt(TEXT("instruments"),Panel,Dial);

    Lever.Rod(Zinc,{0,0,0},{0,.05,.22},.018,.013,8,Steel);
    Lever.Blob(Rust,{0,.05,.22},{.032,.032,.034},Tyre,12,8,.014);
    Lever.Rod(Zinc,{0,.05,.248},{0,.05,.253},.023,.022,14,Steel);
    Lever.Rod(Rust,{0,.05,.253},{0,.05,.254},.02,.02,14,Trim);
    for(double Slot:{-.011,0.,.011})
        Lever.Box(Paper,{Slot,.05,.255},{.002,.021,.001},Ink(0xE2E4DF));
    Lever.Box(Paper,{0,.05,.255},{.022,.002,.001},Ink(0xE2E4DF));
    PartAt(TEXT("lever"),Lever,{D.Eye.X+25.,0,D.Eye.Z-64.});
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}

void FAlderScenery::UpdateVehicles(const JPtr& State,float FrameDt)
{
    const double Clock=Num(State,TEXT("elapsed"));
    const bool Wet=Weather==TEXT("rain")||Weather==TEXT("storm");
    const FString Active=Str(Obj(State,TEXT("drive")),TEXT("id"));
    const auto Player=Obj(State,TEXT("player"));
    const double PX=Num(Player,TEXT("x")),PZ=Num(Player,TEXT("z"));
    if(Winter||Wet)TyrePrints.Source.Reset();
    for(int K=0;K<34;K++)if(TyrePrints.Seg[K]&&(Winter||Wet||Clock-TyrePrints.Born[K]>19.))TyrePrints.Seg[K]->SetVisibility(false);
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Car=V->AsObject();const FString VehicleId=Str(Car,TEXT("id"));
        const double X=Num(Car,TEXT("x")),Z=Num(Car,TEXT("z")),Yaw=FMath::RadiansToDegrees(Num(Car,TEXT("heading")));
        const double DistSq=FMath::Square(X-PX)+FMath::Square(Z-PZ);
        auto* Rig=Rigs.Find(VehicleId);
        // Only the simulation owns parking and collision. Distant assemblies
        // cost no render components until approached, even when resuming in a
        // vehicle or when a dealer transports it straight to the player.
        if(!Rig){
            if(DistSq>180.*180.&&Active!=VehicleId)continue;
            const FSite Arriving{VehicleId,TEXT("vehicle"),Str(Car,TEXT("model")),{X,Z}};
            ImportVehicle(Arriving,{X,Z,0.});
            Rig=Rigs.Find(VehicleId);
            if(!Rig)continue;
        }
        auto& Extra=Workshops.FindOrAdd(VehicleId);
        const bool Far=DistSq>FMath::Square(360.)&&Active!=VehicleId;
        if(Far!=Extra.Hidden){
            Rig->Root->SetVisibility(!Far,true);
            Extra.Hidden=Far;
            Extra.DetailAt=-1.;
        }
        if(Far)continue;
        const FRotator RotationBody(Num(Car,TEXT("pitch")),Yaw,Num(Car,TEXT("roll")));
        Rig->Root->SetRelativeLocationAndRotation(FVector(-Z*100,X*100,Owner->GroundAt(-Z*100,X*100)+(Str(Car,TEXT("bedRide")).IsEmpty()?0.:94.)+100*(Num(Car,TEXT("bounce"))+Num(Car,TEXT("shopLift"))+Num(Car,TEXT("partyLift")))),RotationBody);
        const bool bActive=Active==VehicleId;
        // Never throttle the world transform or physics. A parked rig at the
        // far end of the street only needs periodic updates to its interior,
        // tyre details, wipers and frost. Stagger them by world position.
        const double SinceDetail=Clock-Extra.DetailAt;
        if(!bActive&&DistSq>39.*39.&&Extra.DetailAt>=0.&&SinceDetail>=0.&&!Extra.LiveMirrors&&
           FMath::Abs(Num(Car,TEXT("speed")))<.06&&FMath::Abs(Num(Car,TEXT("slip")))<.06){
            const double Cadence=Wet||Flag(Car,TEXT("hazards"))?.11:.22+.12*FMath::Frac(FMath::Abs(X+Z)*.197);
            if(SinceDetail<Cadence)continue;
        }
        const float Dt=Extra.DetailAt<0.?FrameDt:FMath::Max(FrameDt,float(FMath::Clamp(SinceDetail,0.,.35)));
        Extra.DetailAt=Clock;
        const FCabinLayout D=CabinLayout(Rig->Model);
        const bool CabinView=bActive&&!Flag(State,TEXT("thirdPerson"));
        const double Steering=Num(Car,TEXT("steer"));
        if(Extra.Plates[0]){
            const FString Number=Str(Car,TEXT("plate"));
            if(Number!=Extra.Plate){
                Extra.Plate=Number;
                // Default UTextRender fonts may lack Cyrillic; the twelve
                // permitted letters all have visually identical Latin glyphs.
                const FString BodyCode=Number.Left(6)
                    .Replace(TEXT("А"),TEXT("A")).Replace(TEXT("В"),TEXT("B")).Replace(TEXT("Е"),TEXT("E"))
                    .Replace(TEXT("К"),TEXT("K")).Replace(TEXT("М"),TEXT("M")).Replace(TEXT("Н"),TEXT("H"))
                    .Replace(TEXT("О"),TEXT("O")).Replace(TEXT("Р"),TEXT("P")).Replace(TEXT("С"),TEXT("C"))
                    .Replace(TEXT("Т"),TEXT("T")).Replace(TEXT("У"),TEXT("Y")).Replace(TEXT("Х"),TEXT("X"));
                for(int I=0;I<4;I++)Extra.Plates[I]->SetText(FText::FromString(I<2?BodyCode:Number.Mid(6)));
            }
            const double Frozen=Winter?FMath::Clamp(Num(Car,TEXT("mirrorIce")),0.,1.):0.;
            for(int Side=0;Side<2;++Side)if(auto* FrostPanel=Extra.FrozenMirror[Side]){
                const bool FrostVisible=Frozen>.012&&DistSq<34.*34.;
                FrostPanel->SetVisibility(FrostVisible);
                if(FrostVisible)FrostPanel->SetRelativeScale3D({1.,1.,Frozen});
            }
            if(CabinView)RearMirrors(Extra,*Rig,Clock,Car);
            else if(Extra.LiveMirrors){
                for(auto* MirrorPanel:Extra.Mirrors)MirrorPanel->SetMaterial(Glass,Palette[Glass].M);
                Extra.LiveMirrors=false;
            }
        }
        if(bActive&&D.HalfWidth>=60.&&!Winter&&!Wet)TreadMarks(Car,*Rig,Clock);
        if(DistSq<100.*100.)Paintwork(Extra,*Rig,Car,Clock);
        if(DistSq<100.*100.||Extra.DrivingLamps)SyncTuning(Extra,*Rig,Car,DistSq);
        const int Wipers=int(Num(Car,TEXT("wipers")));
        const bool Wiping=Flag(Car,TEXT("ignition"))&&((Wet&&Wipers==0)||Wipers>1);
        const double Rate=Wipers==3||(Wipers==0&&Weather==TEXT("storm"))?8.2:Wipers==2?3.4:5.2;
        const auto IceState=Obj(Car,TEXT("glass"));
        const double Sweep=Winter&&IceState?Num(IceState,TEXT("arm")):Wiping?.5-.5*FMath::Cos(Clock*Rate):0.;
#include "AlderWinterCarUpdate.inl"
        const bool Flash=Flag(Car,TEXT("blink"));
        const bool Hazards=Flag(Car,TEXT("hazards"));
        const int Indicator=int(Num(Car,TEXT("signal")));
        const bool Tint=Flag(Car,TEXT("tint"))&&!Flag(Car,TEXT("windows"))&&!Flag(Car,TEXT("door_fl"))&&!Flag(Car,TEXT("door_fr"));
        const double DamageLevel=Num(Car,TEXT("damage"));
        const double FrontFold=Ease(3.,68.,Num(Car,TEXT("frontDamage")));
        const double RearFold=Ease(3.,68.,Num(Car,TEXT("rearDamage")));
        const double LeftFold=Ease(3.,53.,Num(Car,TEXT("leftDamage")));
        const double RightFold=Ease(3.,53.,Num(Car,TEXT("rightDamage")));
        const double ImpactSide=Num(Car,TEXT("impactSide"));
        const double Crank=Num(Car,TEXT("wheelAngle"));
        if(Extra.Plates[0]){
            FitTreads(Extra.Treads,*Rig,Car,DistSq<26.*26.);
            if(Winter||Extra.Treads.Slush)DirtySills(Extra.Treads,*Rig,Car,Dt,DistSq<29.*29.);
            if(DamageLevel>0.||Extra.Crash.Fold)
                ImpactView(Extra.Crash,Rig->Root,Car,Clock,D.HalfLength,D.HalfWidth,
                    FMath::Clamp(DamageLevel*.02,0.,1.),DistSq<70.*70.);
        }
        const int Unmounted=Flag(Car,TEXT("missingWheel"))?3:int(Num(Car,TEXT("shopMissing")));
        const int32 Stubs=bActive?int32(Num(Obj(State,TEXT("smoke")),TEXT("stubs"))):0;
        for(const auto& It:Rig->Parts){
            const FString& Id=It.Key;USceneComponent* Part=It.Value;FQuat Rotation=FQuat::Identity;
            FVector Location=Rig->Pivots.FindChecked(Id);
            if(Id==TEXT("snow_blade")||Id==TEXT("hydraulic")){
                const bool bLowered=Flag(Car,TEXT("plough"));
                const double LiftAngle=Id==TEXT("snow_blade")?(bLowered?0.:9.):(bLowered?-18.:10.);
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),FRotator(LiftAngle,0.,0.).Quaternion(),Dt,6.f);
            }else if(Id==TEXT("plough_beacon")){
                const bool bBeacon=Flag(Car,TEXT("ignition"))&&Flag(Car,TEXT("plough"));
                Part->SetVisibility(bBeacon);
                if(!bBeacon)continue;
                Rotation=FQuat(FVector::UpVector,Clock*9.6);
            }else if(Id==TEXT("left_crank")||Id==TEXT("right_crank")){
                const double Side=Id==TEXT("left_crank")?1.:-1.;
                Location.X+=15.*FMath::Cos(Crank)*Side;
                Location.Z+=15.*FMath::Sin(Crank)*Side;
            }else if(Id==TEXT("left_arm")||Id==TEXT("right_arm")){
                Rotation=FQuat(FVector::RightVector,-Crank);
            }else if(Id==TEXT("ski_l")||Id==TEXT("ski_r")){
                Rotation=FRotator(0.,Steering*28.,0.).Quaternion();
            }else if(Id==TEXT("handlebar")){
                Rotation=FQuat(FVector::UpVector,.44*Steering);
            }else if(Id==TEXT("key")){
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),FQuat(FVector::ForwardVector,Flag(Car,TEXT("ignition"))?.78:0.),Dt,14.f);
            }else if(Id==TEXT("bulb")){
                Part->SetVisibility(Flag(Car,TEXT("interior")));continue;
            }else if(Id==TEXT("fan")){
                Rotation=FQuat(FVector::ForwardVector,Flag(Car,TEXT("blower"))?1.1:-1.1);
            }else if(Id==TEXT("warning")){
                Part->SetVisibility(Hazards&&Flash);continue;
            }else if(Id.StartsWith(TEXT("turn_"))){
                Part->SetVisibility(Flash&&(Hazards||Indicator==(Id.EndsWith(TEXT("l"))?-1:1)));continue;
            }else if(Id.StartsWith(TEXT("beam_"))||Id.StartsWith(TEXT("broken_"))){
                const bool Broken=Flag(Car,Id.EndsWith(TEXT("l"))?TEXT("brokenL"):TEXT("brokenR"));
                Part->SetVisibility(Id.StartsWith(TEXT("broken_"))?Broken:!Broken&&Flag(Car,TEXT("lights")));continue;
            }else if(Id==TEXT("dial_light")){
                Part->SetVisibility(Flag(Car,TEXT("station")));continue;
            }else if(Id==TEXT("blade_stalk")||Id==TEXT("lamp_stalk")){
                Rotation=FQuat(FVector::ForwardVector,Id==TEXT("blade_stalk")?.13*(Wipers-1):(Flag(Car,TEXT("lights"))?.22:0.));
            }else if(Id==TEXT("fir")){
                Part->SetVisibility(Flag(Car,TEXT("tree")));
                Rotation=FRotator(Num(Car,TEXT("swing")),0.,Num(Car,TEXT("sway"))).Quaternion();
            }else if(Id==TEXT("tint")){
                Part->SetVisibility(Tint);continue;
            }else if(Id==TEXT("mist")){
                const double Fogged=Num(Car,TEXT("fog"));
                Part->SetVisibility(CabinView&&!Extra.Glasswork.Film&&Fogged>.002);
                if(CabinView&&Extra.Dew)Extra.Dew->SetScalarParameterValue(TEXT("Opacity"),Fogged*.84);
                continue;
            }else if(Id==TEXT("wash_spray")){
                const double Left=Num(Car,TEXT("washTime"));
                Part->SetVisibility(Left>0.);
                if(Left<=0.)continue;
                Location.X+=15.*FMath::Sin(Clock*6.);Location.Z+=8.*FMath::Cos(Clock*8.);
            }else if(Id.StartsWith(TEXT("stripe_"))){
                Part->SetVisibility(int(Num(Car,TEXT("stripe")))==Id[7]-'0');continue;
            }else if(Id==TEXT("cracks")){
                Part->SetVisibility(Flag(Car,TEXT("cracked"))||Num(Car,TEXT("frontDamage"))>=29.);
                continue;
            }else if(Id==TEXT("bumper")||Id==TEXT("rear_bumper")){
                const bool Front=Id==TEXT("bumper");
                const auto Debris=Obj(Car,Front?TEXT("frontBar"):TEXT("rearBar"));
                if(Debris){
                    const double Age=FMath::Clamp(Clock-Num(Debris,TEXT("born")),0.,1.4);
                    const double T=Ease(0.,1.4,Age),Sign=Num(Debris,TEXT("side"));
                    const double Angle=FMath::RadiansToDegrees(Num(Debris,TEXT("heading")));
                    FVector Origin(-Num(Debris,TEXT("z"))*100.,Num(Debris,TEXT("x"))*100.,0.);
                    Origin+=FRotator(0.,Angle,0.).Quaternion().RotateVector(FVector((Front?-1.:1.)*T*23.,T*Sign*83.,0.));
                    Origin.Z=Owner->GroundAt(Origin.X,Origin.Y)+7.1+
                        FMath::Max(0.,Location.Z-7.+106.*Age-490.*Age*Age)+FMath::Max(0.,6.-FMath::Square(Age-.63)*396.);
                    Part->SetWorldLocationAndRotation(Origin,FRotator(T*88.,Angle+Sign*41.*T,Sign*8.*FMath::Sin(PI*T)).Quaternion());continue;
                }
                const double Bent=FMath::Clamp((Num(Car,Front?TEXT("frontDamage"):TEXT("rearDamage"))-5.)*.024,0.,1.);
                Location.Z-=Bent*9.;Location.X+=(Front?-1.:1.)*Bent*5.;
                Rotation=FRotator(-Bent*12.,Bent*5.,-Bent*6.).Quaternion();
            }else if(Id.StartsWith(TEXT("wheel_"))||Id.StartsWith(TEXT("alloy_"))){
                const int ServiceCorner=Id.StartsWith(TEXT("wheel_m"))?-1:(Id.StartsWith(TEXT("wheel_f"))||Id.StartsWith(TEXT("alloy_f"))?1:3)+(Id.EndsWith(TEXT("r"))?1:0);
                const bool Removed=Unmounted==ServiceCorner;
                if(Removed){Part->SetVisibility(false,true);continue;}
                if(Extra.MissingWheel==ServiceCorner&&Id.StartsWith(TEXT("wheel_")))Part->SetVisibility(true,true);
                if(Id.StartsWith(TEXT("alloy_"))){
                    Part->SetVisibility(Flag(Car,TEXT("alloys")));
                    if(!Flag(Car,TEXT("alloys")))continue;
                }
                // Keep each tread on the sampled surface while the chassis pitches/rolls.
                const FVector Centre=Rig->Root->GetComponentTransform().TransformPosition(Location);
                const double LiftCm=Owner->GroundAt(Centre.X,Centre.Y)+Location.Z-Centre.Z;
                if(!Flag(Car,TEXT("flipped"))&&Str(Car,TEXT("bedRide")).IsEmpty()&&Num(Car,TEXT("shopLift"))<=0.&&Num(Car,TEXT("partyLift"))<=0.)Location.Z+=FMath::Clamp(LiftCm,-14.,14.);
                const bool Front=Id.StartsWith(TEXT("wheel_f"))||Id.StartsWith(TEXT("alloy_f"));
                const double Turn=Front?FMath::RadiansToDegrees(Num(Car,TEXT("steerAngle"),FMath::DegreesToRadians(Steering*28.))):0.;
                Rotation=FRotator(0,Turn,0).Quaternion()*FQuat(FVector::RightVector,Num(Car,TEXT("wheelAngle"))+
                    Num(Car,Front?TEXT("frontSpin"):TEXT("rearSpin")));
                if(Extra.Plates[0]){
                    const bool Left=Id.EndsWith(TEXT("l"));
                    const double Bend=Left?LeftFold:RightFold;
                    const double AxleFold=Front?FrontFold:RearFold;
                    const double Hit=FMath::Max(Bend,AxleFold*(ImpactSide==0.||(Left?ImpactSide<0.:ImpactSide>0.)?1.:.28));
                    const double Distortion=Ease(.46,.96,Hit);
                    Location.X+=(Front?-1.:1.)*Distortion*5.7;
                    Location.Y+=(Left?1.:-1.)*Distortion*3.1;
                    Rotation=FRotator(0,(Left?1.:-1.)*Distortion*5.,(Left?-1.:1.)*Distortion*9.).Quaternion()*Rotation;
                }
            }else if(Id==TEXT("steering")){
                const FVector Vertical=D.Tractor?FVector::UpVector:GripAxis(Rig->Model);
                const FVector Axis(Vertical.Z,0.,-Vertical.X);
                Rotation=FQuat(Axis,FMath::DegreesToRadians(-270*Steering+Num(Car,TEXT("winterShake"))));
                Location.Z+=.18*Num(Car,TEXT("winterShake"));
            }else if(Id.StartsWith(TEXT("door_"))||Id.StartsWith(TEXT("window_"))){
                const FString Door=Id.Replace(TEXT("window_"),TEXT("door_"));
                const bool Left=Id.EndsWith(TEXT("l"));
                const double Bent=Left?LeftFold:RightFold;
                const double Angle=Flag(Car,*Door)?(Left?68.:-68.):Bent*(Left?-3.2:3.2);
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),
                    FRotator(Bent*1.4,Angle,Bent*(Left?3.:-3.)).Quaternion(),Dt,7.f);
                Location.Y+=(Left?1.:-1.)*Bent*2.4;
                Location.Z-=Bent*2.8;
                if(Id.StartsWith(TEXT("window_"))){
                    const double Down=D.Roof-D.WindHeight+2.;
                    const double Slide=Num(Car,TEXT("windowOpen"));
                    Location.Z-=Down*Slide;
                    Part->SetVisibility(Slide<.98&&(Extra.Imported.Num()>0||VapourMaterial()));
                }
            }else if(Id==TEXT("trunk")||Id==TEXT("hood")){
                const bool Hood=Id==TEXT("hood");
                const double Fold=Hood?FrontFold:RearFold;
                const double Raise=Flag(Car,*Id)?(Hood?64.:D.CabRear>0.?105.:-100.):Fold*(Hood?9.:-11.);
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),
                    FRotator(Raise,Fold*ImpactSide*2.1,Fold*ImpactSide*4.).Quaternion(),Dt,6.f);
                Location.X+=(Hood?-1.:1.)*Fold*4.;
                Part->SetRelativeScale3D({1.-Fold*.081,1.,1.});
            }else if(Id==TEXT("glove"))Rotation=FRotator(Flag(Car,TEXT("glove"))?74:0,0,0).Quaternion();
            else if(Id==TEXT("rpm")||Id==TEXT("kmh")){
                const double Reading=Id==TEXT("rpm")?Num(Car,TEXT("rpm"))/8000.:FMath::Abs(Num(Car,TEXT("speed")))*3.6/(D.Tractor?40.:220.);
                Rotation=FQuat(FVector::ForwardVector,2.3-4.6*FMath::Clamp(Reading,0.,1.));
            }else if(Id.StartsWith(TEXT("wiper_"))){
                const double Tilt=FMath::Atan2(D.WindRake,D.Roof-D.WindHeight);
                Rotation=FQuat(FVector::RightVector,-Tilt)*FQuat(FVector::ForwardVector,AlderWiper::Rest+Sweep*AlderWiper::Travel);
            }else if(Id.StartsWith(TEXT("beads_"))){
                const int32 Sector=Id[6]-'0';
                const double Arc=(Sector+.5)/6.;
                if(Wiping&&Sector<6&&FMath::Abs(Arc-Sweep)<.133)Extra.ClearAt[Sector]=Clock+(Weather==TEXT("storm")?.19:.45);
                Part->SetVisibility(Wet&&CabinView&&Extra.ClearAt[Sector]<=Clock);
                if(!Wet||!CabinView)continue;
                const double Drop=1.8*FMath::Frac(Clock*(.58+.039*Sector)+Sector*.416);
                Location.Z-=Drop;Location.X+=Drop*D.WindRake/(D.Roof-D.WindHeight);
            }else if(Id.StartsWith(TEXT("stub_"))){
                Part->SetVisibility(Stubs>Id[5]-'0');continue;
            }else if(Id==TEXT("shade")){
                Location.Z-=100.*(Num(Car,TEXT("bounce"))+Num(Car,TEXT("shopLift"))+Num(Car,TEXT("partyLift")));
                Rotation=FRotator(-Num(Car,TEXT("pitch")),0,-Num(Car,TEXT("roll"))).Quaternion();
            }else if(Id.StartsWith(TEXT("pedal_"))){
                const bool Clutch=Id==TEXT("pedal_clutch");
                if(Clutch)Part->SetVisibility(Flag(Car,TEXT("manual")));
                if(Id==TEXT("pedal_brake")&&!Flag(Car,TEXT("manual")))Location.Y-=13.8;
                const double Press=Clutch?(Flag(Car,TEXT("clutch"))?1.:0.):Num(Car,Id==TEXT("pedal_gas")?TEXT("throttle"):TEXT("brake"));
                Location.X+=3.*Press;Location.Z-=5.5*Press;
                Rotation=FRotator(27.-Press*23.,0,0).Quaternion();
            }else if(Id==TEXT("lever")){
                Rotation=ShiftAngle(Car,Clock);
            }else if(Id==TEXT("subwoofer")||Id==TEXT("woofer_cone")){
                Part->SetVisibility(Flag(Car,TEXT("subwoofer")));
                if(!Flag(Car,TEXT("subwoofer")))continue;
                if(Id==TEXT("woofer_cone")&&Flag(Car,TEXT("station")))
                    Location.X-=.77*FMath::Sin(Clock*69.)*(.54+.46*FMath::Sin(Clock*9.67));
            }else if(Id==TEXT("sunroof")){
                const bool Open=Flag(Car,TEXT("sunroof"));
                const double Travel=FMath::FInterpTo(Location.X-Part->GetRelativeLocation().X,Open?47.:0.,Dt,5.);
                const double Raise=Ease(.01,5.,Travel);
                Location.X-=Travel;Location.Z+=Raise*4.3;
                Rotation=FRotator(-Raise*3.4,0.,0.).Quaternion();
            }else if(Id==TEXT("brake_lamps")){
                Part->SetVisibility(Flag(Car,TEXT("braking")));continue;
            }else continue;
            Part->SetRelativeLocationAndRotation(Location,Rotation);
        }
        Extra.MissingWheel=Unmounted;
        int SideLight=0;
        for(auto* Headlight:Rig->Lamps){
            const bool Broken=Flag(Car,SideLight==0?TEXT("brokenL"):TEXT("brokenR"));
            Headlight->SetVisibility(Flag(Car,TEXT("lights"))&&!Broken&&DistSq<FMath::Square(135.));
            ++SideLight;
        }
    }
    // Resolve endpoints after all vehicle transforms, regardless of which
    // participant was spawned first. A winch terminates at the selected tree.
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Car=V->AsObject();
        const FString Id=Str(Car,TEXT("id"));
        auto* Rig=Rigs.Find(Id);auto* Extras=Workshops.Find(Id);
        if(!Rig||!Extras||Extras->Hidden)continue;
        const FString Tow=Str(Car,TEXT("tow"));
        const auto Anchor=Obj(Car,TEXT("anchor"));
        auto* Target=Tow.IsEmpty()?nullptr:Rigs.Find(Tow);
        auto& Cable=Extras->Cable;
        if(!Target&&!Anchor){
            if(Cable.Section[0])ShowCable(Cable,Rig->Root,FVector::ZeroVector,FVector::ZeroVector,0.,false);
            continue;
        }
        auto Attachment=[](const FVehicleRig& Unit,double End){
            const auto Layout=CabinLayout(Unit.Model);
            const double Height=Layout.Van?54.6:Layout.Niva?43.5:36.;
            return Unit.Root->GetComponentTransform().TransformPosition({End*Layout.HalfLength,0.,Height});
        };
        const auto Start=Attachment(*Rig,Target?Num(Car,TEXT("towEnd"),-1.):1.);
        FVector Finish;
        if(Target)Finish=Attachment(*Target,Num(Car,TEXT("targetEnd"),1.));
        else{
            Finish={-Num(Anchor,TEXT("z"))*100.,Num(Anchor,TEXT("x"))*100.,0.};
            Finish.Z=Owner->GroundAt(Finish.X,Finish.Y)+59.;
        }
        ShowCable(Cable,Rig->Root,Start,Finish,Target?Num(Car,TEXT("tension")):1.,true);
    }

}

UProceduralMeshComponent* FAlderScenery::ItemMesh(const FString& Item,int32 Count,bool bOpen,USceneComponent* Parent)
{
    FBatch B;
    const auto Ivory=Ink(0xEFE8D8),Steel=Ink(0x9B9B91),Amber=Ink(0xBE7840);
    if(Item==TEXT("cross_wrench")){
        // Flat, palm-centred version doubles as a loose table prop.
        const auto Hub=Lift(.025);
        for(double K:{-1.,1.})for(int I=0;I<2;++I){
            const auto Axis=I?FVector(0,K,0):FVector(K,0,0);
            B.Rod(Zinc,Hub,Hub+Axis*.163,.011,.011,7,Steel);
            B.Rod(Zinc,Hub+Axis*.149,Hub+Axis*.181,.011,.02,6,Steel);
            B.Rod(Oxide,Hub+Axis*.181,Hub+Axis*.207,.02,.02,6,Ink(0x697176));
            B.Rod(Rust,Hub+Axis*.207,Hub+Axis*.209,.015,.015,6,Ink(0x232226));
        }
        B.Rod(Zinc,Hub-Lift(.021),Hub+Lift(.021),.024,.023,7,Steel);
    }else if(Item==TEXT("spanner17")){
        B.Box(Zinc,{0,0,.014},{.033,.23,.017},Steel);
        B.Box(Oxide,{0,0,.023},{.022,.161,.004},Ink(0x656765));
        B.Rod(Zinc,{0,.114,.003},{0,.114,.025},.034,.034,9,Steel);
        B.Rod(Rust,{0,.114,.024},{0,.114,.026},.021,.021,6,Ink(0x2F3438));
        for(double K:{-1.,1.}){
            B.Rod(Zinc,{0,-.093,.014},{K*.036,-.122,.014},.021,.012,6,Steel);
            B.Rod(Zinc,{K*.036,-.122,.014},{K*.034,-.149,.014},.012,.009,6,Steel);
        }
    }else if(Item==TEXT("mallet")){
        B.Rod(Board,{0,.169,.028},{0,-.151,.04},.018,.012,8,Ink(0xB88950));
        B.Rod(Canvas,{0,.183,.027},{0,.063,.032},.021,.019,9,Ink(0x983B2F));
        B.Rod(Rust,{-.075,-.132,.042},{.075,-.132,.042},.042,.042,10,Ink(0x3E4041));
        B.Rod(Zinc,{0,-.157,.041},{0,-.176,.041},.016,.016,7,Steel);
    }else if(Item==TEXT("beer_crate")){
        const auto Olive=Ink(0x31582B);
        B.Box(Canvas,{0,0,.012},{.415,.31,.024},Olive);
        for(double Side:{-1.,1.}){
            B.Box(Canvas,{0,Side*.151,.115},{.415,.014,.206},Olive);
            B.Box(Canvas,{Side*.201,0,.115},{.014,.31,.206},Olive);
            B.Box(Canvas,{0,Side*.152,.208},{.416,.018,.02},Ink(0x648344));
            B.Box(Canvas,{0,Side*.159,.116},{.224,.004,.046},Ivory);
            for(int I=-3;I<=3;I++)B.Box(Canvas,{I*.05,Side*.16,.115},{.009,.008,.194},Olive*.89f);
        }
        for(int I=0;I<FMath::Clamp(Count,0,12);I++){
            const FVector X((I%4-1.5)*.097,(I/4-1)*.095,0);
            B.Rod(Glass,X+Lift(.16),X+Lift(.25),.037,.018,8,Ink(0x4C3D21));
            B.Rod(Glass,X+Lift(.25),X+Lift(.305),.018,.016,8,Ink(0x4C3D21));
            B.Rod(Zinc,X+Lift(.305),X+Lift(.313),.017,.017,8,Amber);
        }
    }else if(Item==TEXT("cigarettes")){
        B.Box(Paper,{0,0,.04},{.061,.026,.08},Ivory);
        B.Box(Paper,{0,0,.057},{.0615,.0267,.026},Ink(0xA13D32));
        B.Box(Paper,{0,.0137,.016},{.05,.001,.02},Ink(0x343632));
        if(!bOpen)B.Box(Paper,{0,0,.086},{.061,.026,.014},Ivory);
        else{
            B.Box(Paper,{0,-.02,.089},{.061,.007,.023},Ivory);
            for(int I=0;I<FMath::Clamp(Count,0,20);I++){
                const FVector A((I%7-3)*.008,(I/7-1)*.008,.08);
                B.Rod(Paper,A,A+Lift(.008),.0037,.0037,7,Amber);
            }
        }
    }else if(Item==TEXT("lighter")){
        B.Box(Canvas,{0,0,.029},{.023,.014,.058},Ink(0x1674A5));
        B.Box(Zinc,{0,0,.065},{.023,.014,.014},Steel);
        B.Rod(Rust,{-.003,.009,.071},{-.003,-.009,.071},.005,.005,8,Ink(0x363A39));
        B.Box(Canvas,{.007,0,.071},{.011,.013,.004},Ink(0xD04420));
    }else if(Item==TEXT("lamp")){
        B.Rod(Rust,{0,.05,.024},{0,-.076,.024},.021,.021,10,Ink(0x282E34));
        B.Rod(Zinc,{0,-.076,.024},{0,-.105,.024},.021,.03,10,Steel);
        B.Rod(Glass,{0,-.105,.024},{0,-.107,.024},.025,.025,10,Ivory);
        B.Box(Canvas,{0,-.026,.046},{.012,.025,.006},Ink(0xDF6D40));
    }else if(Item==TEXT("rod")){
        B.Rod(Board,{0,.11,.015},{0,-.19,.015},.014,.011,9,Amber);
        B.Rod(Rust,{0,-.19,.015},{0,-.85,.015},.012,.004,8,Ink(0x384950));
        B.Rod(Zinc,{0,-.85,.015},{0,-1.62,.015},.004,.002,6,Steel);
        for(double K:{.25,.78,1.15,1.58})B.Rod(Zinc,{0,-K,.016},{0,-K,.029},.002,.002,5,Steel);
        B.Rod(Paper,{0,-.12,.032},{0,-1.58,.029},.001,.001,4,Ivory);
        B.Rod(Rust,{-.015,-.14,.033},{.015,-.14,.033},.028,.028,10,Ink(0x4D4F50));
    }else if(Item==TEXT("fish")){
        B.Blob(Glass,{0,0,.033},{.031,.126,.041},Ink(0x929F90),10,6,.02);
        for(double K:{-1.,1.}){
            B.Blob(Glass,{K*.018,-.083,.048},{.006,.007,.006},Ink(0x1C2722));
            B.Rod(Canvas,{0,.095,.03},{0,.17,.028+K*.027},.016,.005,7,Ink(0xA65E3C));
        }
#include "AlderProvisions.inl"
    }else if(Item==TEXT("cigarette")){
        B.Rod(Paper,{0,.017,.004},{0,-.007,.004},.004,.004,9,Amber);
        B.Rod(Paper,{0,-.007,.004},{0,-.068,.004},.004,.004,9,Ivory);
    }else if(Item==TEXT("butt")||Item==TEXT("stub")){
        B.Rod(Paper,{0,0,.004},{.021,0,.004},.004,.004,7,Amber);
    }else if(Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9")||
             Item==TEXT("russian_standard")||Item==TEXT("five_lakes")||Item==TEXT("nemiroff")||Item==TEXT("water")){
        const bool Beer=Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9");
        const auto Color=Beer?Ink(0x583D1E):Ink(0x9CCAC3);
        const auto Label=Item==TEXT("garage_lemon")?Ink(0xDABE4A):Item==TEXT("baltika9")?Ink(0x283D64):Item==TEXT("okhota")?Ink(0x99351C):Ivory;
        B.Rod(Glass,{0,0,0},{0,0,.20},.036,.037,14,Color);
        B.Rod(Glass,{0,0,.20},{0,0,.244},.037,.016,14,Color);
        B.Rod(Glass,{0,0,.244},{0,0,.31},.016,.014,10,Color);
        B.Rod(Glass,{0,0,.304},{0,0,.31},.016,.016,10,Color);
        if(!bOpen)B.Rod(Zinc,{0,0,.31},{0,0,.317},.017,.017,10,Amber);
        else B.Rod(Rust,{0,0,.31},{0,0,.311},.01,.01,10,Ink(0x191B1D));
        B.Rod(Paper,{0,0,.06},{0,0,.155},.038,.038,14,Label);
        for(double Line:{.063,.149})B.Rod(Paper,{0,0,Line},{0,0,Line+.003},.0385,.0385,14,Amber);
        B.Rod(Paper,{0,0,.261},{0,0,.289},.0165,.016,10,Label);
        const double Level=.012+.18*FMath::Clamp(double(Count)/(Beer?4.:8.),0.,1.);
        if(Count>0)B.Rod(Glass,{0,0,.008},{0,0,Level},.03765,.03765,14,Color*.58f);
    }else{
        B.Box(Canvas,{0,0,.046},{.121,.076,.092},Ink(0xA98254));
        B.Box(Paper,{0,0,.046},{.025,.077,.093},Ivory);
    }
    auto* Mesh=Emit(B,Parent);Mesh->SetCastShadow(false);return Mesh;
}

void FAlderScenery::UpdateItems(const JPtr& State)
{
    TSet<FString> Live;
    auto Visual=[&](const FString& Id,const JPtr& D){
        Live.Add(Id);
        const FString Item=Str(D,TEXT("item"));
        auto*& Mesh=LooseItems.FindOrAdd(Id);
        const int32 Count=int32(Num(D,TEXT("left"),1));const bool bOpen=Flag(D,TEXT("open"));
        const int32 Detail=Count*2+(bOpen?1:0);
        if(!Mesh||DropDetails.FindRef(Id)!=Detail){
            if(Mesh){Owned.Remove(Mesh);Mesh->DestroyComponent();}
            Mesh=ItemMesh(Item,Count,bOpen);DropDetails.Add(Id,Detail);
        }
        return Mesh;
    };
    // These are the topmost items in the same LIFO order as the take action.
    // Reuse the loose-item meshes and keep rendering bounded even with a full boot.
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Car=V->AsObject();if(!Flag(Car,TEXT("trunk")))continue;
        const FString StorageId=Str(Car,TEXT("id"));
        auto AtBack=[&](const JPtr& Person){
            const auto Trip=Obj(Person,TEXT("drive"));
            return Str(Trip,TEXT("id"))==StorageId&&Str(Trip,TEXT("seat"))==TEXT("boot");
        };
        bool Occupied=AtBack(State);
        for(const auto& FriendData:Array(State,TEXT("friends")))if(AtBack(FriendData->AsObject()))Occupied=true;
        if(Occupied)continue;
        const auto* Rig=Rigs.Find(StorageId);if(!Rig)continue;
        const auto Layout=CabinLayout(Rig->Model);
        const FTransform& Frame=Rig->Root->GetComponentTransform();
        const auto& Cargo=Array(Car,TEXT("cargoData"));
        const bool SideBox=Rig->Model==TEXT("izh");
        for(int I=0;I<(SideBox?2:6)&&I<Cargo.Num();I++){
            const auto D=Cargo[Cargo.Num()-1-I]->AsObject();
            auto* Mesh=Visual(Str(D,TEXT("uid")),D);
            const bool Rod=Str(D,TEXT("item"))==TEXT("rod");
            const double Side=I%3==0?0.:I%3==1?-43.:43.;
            const double ForwardShift=Num(Car,TEXT("cargoX"))*100.,SideShift=Num(Car,TEXT("cargoY"))*100.;
            const FVector Local=SideBox?FVector(-58.,42.+(I?9.:-9.),59.):FVector(39.-Layout.HalfLength+(Rod?20.:I<3?-8.:12.)+ForwardShift,
                (Rod?-57.:Side)+SideShift,Layout.CargoHeight()+(Rod?I*3.:0.));
            const FQuat Rotation=Frame.GetRotation()*FRotator(0,Rod?90.:SideShift*(I%2?1.2:-1.),0).Quaternion();
            Mesh->SetWorldTransform(FTransform(Rotation,Frame.TransformPosition(Local),FVector(Rod?.75:1.,1.,1.)));
        }
    }
    for(const auto& V:Array(State,TEXT("drops"))){
        const auto D=V->AsObject();
        auto* Mesh=Visual(Str(D,TEXT("id")),D);
        const FString Item=Str(D,TEXT("item"));
        const double X=Num(D,TEXT("x")),Z=Num(D,TEXT("z"));
        FVector Pos(-Z*100,X*100,Owner->GroundAt(-Z*100,X*100)+Num(D,TEXT("h"))*100);
        FRotator Angle(0,FMath::RadiansToDegrees(Num(D,TEXT("heading"))),0);
        if(const auto* Inside=Rigs.Find(Str(D,TEXT("cabin")))){
            const FTransform& Frame=Inside->Root->GetComponentTransform();
            const auto Layout=CabinLayout(Inside->Model);
            const bool OnFloor=Flag(D,TEXT("floor"));
            const bool Bottle=Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9")||
                Item==TEXT("russian_standard")||Item==TEXT("five_lakes")||Item==TEXT("nemiroff")||Item==TEXT("water");
            const double Floor=Layout.FloorHeight();
            const double Seat=Inside->Model==TEXT("skyline")?53.:Layout.Cushion();
            const FString Shelf=Str(D,TEXT("shelf"));
            FVector Local(Num(D,TEXT("along"))*100.,Num(D,TEXT("across"))*100.,OnFloor?Floor:Seat);
            if(Shelf==TEXT("cup"))Local.Z=Seat-3.;
            if(Shelf==TEXT("dash"))Local.Z=Seat+(Layout.Van||Layout.Niva||Inside->Model==TEXT("skyline")?40.7:37.);
            Angle=Frame.Rotator();
            if(Bottle&&OnFloor){
                Local.Z+=4.;Local.X-=15.;
                Angle=(Frame.GetRotation()*FRotator(-90.,0,0).Quaternion()).Rotator();
            }
            const double Roll=Num(D,TEXT("rollDegrees"));
            if(FMath::Abs(Roll)>.01&&!(Bottle&&OnFloor)){
                const bool Heavy=Item==TEXT("beer_crate");
                const double Radians=FMath::DegreesToRadians(Roll);
                Local.Z+=(Heavy?20.8:3.9)*FMath::Abs(FMath::Sin(Radians));
                Angle=(Angle.Quaternion()*FQuat(Heavy?FVector::ForwardVector:FVector::RightVector,Radians)).Rotator();
            }
            Pos=Frame.TransformPosition(Local);
        }else if(const auto* Rig=Rigs.Find(Str(D,TEXT("roof")))){
            const FTransform& Frame=Rig->Root->GetComponentTransform();
            FVector Local=Frame.InverseTransformPosition(Pos);
            Local.Z=CabinLayout(Rig->Model).Roof;
            Pos=Frame.TransformPosition(Local);Angle=Frame.Rotator();
        }
        Mesh->SetWorldTransform(FTransform(Angle,Pos));
    }
    for(auto It=LooseItems.CreateIterator();It;++It)if(!Live.Contains(It.Key())){
        DropDetails.Remove(It.Key());Owned.Remove(It.Value());It.Value()->DestroyComponent();It.RemoveCurrent();
    }
}

TArray<TSharedPtr<FJsonValue>> AAlderLandscape::SolidObstacles() const
{
    TArray<TSharedPtr<FJsonValue>> Out;if(!Scenery)return Out;
    for(int32 TreeIndex=0;TreeIndex<Scenery->SolidTrees.Num();++TreeIndex){
        const auto& T=Scenery->SolidTrees[TreeIndex];
        auto J=MakeShared<FJsonObject>();
        if(Scenery->WinchTrees.Contains(TreeIndex))J->SetBoolField(TEXT("tree"),true);
        J->SetNumberField(TEXT("x"),T.X);J->SetNumberField(TEXT("z"),T.Y);J->SetNumberField(TEXT("radius"),T.Z);Out.Add(MakeShared<FJsonValueObject>(J));}
    return Out;
}

TSharedPtr<FJsonObject> AAlderLandscape::UseTarget(const FVector& Eye,const FVector& Direction,const JPtr& State,TArray<FVector>* Markers) const
{
    JPtr Best;double Score=1e9;if(!Scenery||Flag(State,TEXT("thirdPerson")))return Best;
    auto Candidate=[&](const FString& Id,const FString& Action,const FString& Label,const FVector& P,double Range,bool Control=false,const TCHAR* CloseAction=nullptr,bool Surface=false){
        const FVector Delta=P-Eye;const double Dist=Delta.Size();if(Dist>Range||Dist<1)return;
        const double Facing=FVector::DotProduct(Delta/Dist,Direction);
        if(Control&&Markers&&Facing>.48)Markers->Add(P);
        if(Facing<(Control?.994:.951))return;
        // A broad panel hit fills gaps between anchor points. A precise aim
        // at a handle, pickup, seat or bonnet still wins along the same ray.
        const double Value=(1-Facing)*1800+(Surface?Range:Dist)*.15;if(Value>=Score)return;Score=Value;
        Best=MakeShared<FJsonObject>();Best->SetStringField(TEXT("id"),Id);Best->SetStringField(TEXT("action"),Action);Best->SetStringField(TEXT("label"),Label);
        if(CloseAction)Best->SetStringField(TEXT("closeAction"),CloseAction);
        if(Control){
            Best->SetBoolField(TEXT("control"),true);
            Best->SetNumberField(TEXT("wx"),P.X);Best->SetNumberField(TEXT("wy"),P.Y);Best->SetNumberField(TEXT("wz"),P.Z);
        }
    };
    const FString Ride=Str(Obj(State,TEXT("drive")),TEXT("id"));
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Car=V->AsObject();const FString Id=Str(Car,TEXT("id"));const auto* Rig=Scenery->Rigs.Find(Id);if(!Rig||(!Ride.IsEmpty()&&Ride!=Id))continue;
        const bool Driving=Ride==Id;
        const auto D=FAlderScenery::CabinLayout(Rig->Model);
        const auto& BodyFrame=Rig->Root->GetComponentTransform();
        const FVector LocalEye=BodyFrame.InverseTransformPosition(Eye);
        if(!Driving&&(LocalEye.Size2D()>580.||FMath::Square(Num(Car,TEXT("speed")))+FMath::Square(Num(Car,TEXT("slip")))>FMath::Square(.55)))continue;
        auto Occupied=[&](const TCHAR* Place){
            for(const auto& FriendValue:Array(State,TEXT("friends"))){
                const auto OtherRide=Obj(FriendValue->AsObject(),TEXT("drive"));
                if(Str(OtherRide,TEXT("id"))==Id&&Str(OtherRide,TEXT("seat"))==Place)return true;
            }
            return false;
        };
        auto C=[&](const TCHAR* A,const TCHAR* Label,FVector P){Candidate(Id,A,Label,BodyFrame.TransformPosition(P),Driving?125:265,Driving);};
        if(Driving&&Str(Obj(State,TEXT("drive")),TEXT("seat"))==TEXT("boot"))continue;
        if(D.Tractor){
            if(Driving){
                auto TractorControl=[&](const TCHAR* A,const TCHAR* Caption,FVector Point){
                    Candidate(Id,A,Caption,BodyFrame.TransformPosition(Point),130.,true);
                };
                TractorControl(TEXT("ignition"),Flag(Car,TEXT("ignition"))?TEXT("Заглушить трактор"):TEXT("Запустить трактор"),D.Hub);
                TractorControl(TEXT("lights"),Flag(Car,TEXT("lights"))?TEXT("Погасить фары"):TEXT("Включить фары"),{-8,-19,171});
                TractorControl(TEXT("winter-blade"),Flag(Car,TEXT("plough"))?TEXT("Поднять отвал"):TEXT("Опустить отвал"),{-29,48,176});
                for(double Side:{-1.,1.})C(TEXT("seat"),TEXT("Слезть с трактора"),{-13.,Side*64.,180.});
            }else if(!Occupied(TEXT("driver"))){
                C(TEXT("seat"),TEXT("Сесть в трактор"),{-59.,0.,151.});
                for(double Side:{-1.,1.}){
                    C(TEXT("seat"),TEXT("Сесть в трактор"),{-7.,Side*69.,112.});
                    C(TEXT("seat"),TEXT("Сесть в трактор"),{20.,Side*64.,169.});
                    C(TEXT("seat"),TEXT("Сесть в трактор"),{-37.,Side*64.,157.});
                }
            }
            continue;
        }
        if(Rig->Model==TEXT("izh")){
            if(Driving||!Occupied(TEXT("driver")))C(TEXT("seat"),Driving?TEXT("Слезть"):TEXT("Сесть за руль"),{-8,-42,81});
            if(!Driving&&!Occupied(TEXT("passenger")))C(TEXT("passenger"),TEXT("Сесть в коляску"),{-7,42,71});
            if(Driving)C(TEXT("ignition"),Flag(Car,TEXT("ignition"))?TEXT("Заглушить"):TEXT("Завести"),D.Hub);
            C(TEXT("trunk"),Flag(Car,TEXT("trunk"))?TEXT("Закрыть ящик"):TEXT("Открыть ящик"),{-78,42,72});
            if(!Driving&&Flag(Car,TEXT("trunk")))C(TEXT("cargo"),TEXT("Ящик коляски"),{-64,42,59});
            continue;
        }
        if(Rig->Model==TEXT("bike")||Rig->Model==TEXT("moped")||Rig->Model==TEXT("quad")||Rig->Model==TEXT("sled")){
            if(Driving||!Occupied(TEXT("driver")))C(TEXT("seat"),Driving?TEXT("Слезть"):TEXT("Сесть"),{-10,0,81});
            if(Driving&&Rig->Model!=TEXT("bike"))
                C(TEXT("ignition"),Flag(Car,TEXT("ignition"))?TEXT("Заглушить"):TEXT("Завести"),D.Hub);
            continue;
        }
        if(Rig->Model==TEXT("camper")){
            C(TEXT("trunk"),Flag(Car,TEXT("trunk"))?TEXT("Закрыть ящик"):TEXT("Открыть ящик"),{-210,0,78});
            if(Flag(Car,TEXT("trunk")))C(TEXT("cargo"),TEXT("Ящик прицепа"),{-192,0,103});
            continue;
        }
        const double DoorX=D.Eye.X+10,DoorZ=D.Eye.Z-27;
        if(Driving){
            C(TEXT("door_fl"),Flag(Car,TEXT("door_fl"))?TEXT("Закрыть дверь"):TEXT("Открыть дверь"),{DoorX,-D.HalfWidth,DoorZ});
            C(TEXT("door_fr"),Flag(Car,TEXT("door_fr"))?TEXT("Закрыть дверь"):TEXT("Открыть дверь"),{DoorX,D.HalfWidth,DoorZ});
        }else{
            const bool RightSide=LocalEye.Y>0.,DriverSide=AlderCarEntry::DriverSide(LocalEye.Y,D.Eye.Y);
            const TCHAR* Door=RightSide?TEXT("door_fr"):TEXT("door_fl");
            const bool Open=Flag(Car,Door),Taken=Occupied(DriverSide?TEXT("driver"):TEXT("passenger"));
            auto FrontTarget=[&](const FVector& Point,bool AimAtSeat,bool Surface=false){
                using AlderCarEntry::Action;
                switch(AlderCarEntry::Target(DriverSide,Open,Taken,AimAtSeat)){
                    case Action::Open:Candidate(Id,Door,TEXT("Открыть дверь"),Point,265.,false,nullptr,Surface);break;
                    case Action::Close:Candidate(Id,Door,TEXT("Место занято · закрыть дверь"),Point,265.,false,nullptr,Surface);break;
                    case Action::Driver:Candidate(Id,TEXT("seat"),TEXT("Сесть за руль"),Point,265.,false,Open?Door:nullptr,Surface);break;
                    case Action::Passenger:Candidate(Id,TEXT("passenger"),TEXT("Сесть пассажиром"),Point,265.,false,Open?Door:nullptr,Surface);break;
                    case Action::Ignore:break;
                }
            };
            FrontTarget(BodyFrame.TransformPosition({DoorX,RightSide?D.HalfWidth:-D.HalfWidth,DoorZ}),false);
            FrontTarget(BodyFrame.TransformPosition({D.Eye.X,DriverSide?D.Eye.Y:-D.Eye.Y,D.Eye.Z-14.}),true);
            if(const auto* Panel=Rig->Parts.FindRef(Door)){
                const FVector Hinge=Panel->GetRelativeLocation();
                const auto* Rear=Rig->Pivots.Find(RightSide?TEXT("door_rr"):TEXT("door_rl"));
                const double Width=Rear?Hinge.X-Rear->X:110.;
                auto HitPanel=[&](const FTransform& Frame,const FVector& Offset){
                    const FVector Start=Frame.InverseTransformPosition(Eye);
                    const FVector Ray=Frame.InverseTransformPosition(Eye+Direction)-Start;
                    const double Hit=AlderCarEntry::DoorHit(Start-Offset,Ray,Width,D.FloorHeight()-Hinge.Z,(Open?D.Roof-5.:D.WindHeight)-Hinge.Z);
                    if(Hit>0.)FrontTarget(Eye+Direction*Hit,false,true);
                };
                HitPanel(BodyFrame,Hinge);
                if(Open)HitPanel(Panel->GetComponentTransform(),FVector::ZeroVector);
            }
        }
        if(!Driving&&Rig->Parts.Contains(TEXT("door_rl"))){
            C(TEXT("door_rl"),TEXT("Открыть / закрыть заднюю дверь"),{-58,-80,95});
            C(TEXT("door_rr"),TEXT("Открыть / закрыть заднюю дверь"),{-58,80,95});
        }
        if(!Driving){
            C(TEXT("trunk"),Flag(Car,TEXT("trunk"))?TEXT("Закрыть багажник"):TEXT("Открыть багажник"),{-D.HalfLength,0,D.CabRear>0.?D.CargoHeight()+24.:92.});
            if(Scenery->Winter&&Str(State,TEXT("held"))==TEXT("brush")){
                for(double Side:{-.56,0.,.56})
                    C(TEXT("brush"),TEXT("Смести снег и очистить стёкла"),{D.WindBase-D.WindRake*.35,D.HalfWidth*Side,D.WindHeight+(D.Roof-D.WindHeight)*.35});
                C(TEXT("brush"),TEXT("Смести снег и очистить стёкла"),{D.HalfLength-23,0,D.WindHeight});
            }else C(TEXT("hood"),Flag(Car,TEXT("hood"))?TEXT("Закрыть капот"):TEXT("Открыть капот"),{D.HalfLength-23,0,D.WindHeight});
            if(Flag(Car,TEXT("trunk"))){
                C(TEXT("cargo"),TEXT("Багажник · положить или взять"),{39.-D.HalfLength,0,D.CargoHeight()+9.});
                if(!Occupied(TEXT("boot")))C(TEXT("boot"),TEXT("Сесть в багажник"),{9.-D.HalfLength,D.HalfWidth*.59,D.CargoHeight()+9.});
            }
        }else{
            // The camera is the pointer. Reject the large outer selection
            // cone for the small dashboard targets so looking down the road
            // does not activate a control when using something in hand.
            auto Button=[&](const TCHAR* Key,const TCHAR* Caption,FVector Local){
                const auto P=Rig->Root->GetComponentTransform().TransformPosition(Local);
                Candidate(Id,Key,Caption,P,137.,true);
            };
            const double Inward=D.Hub.Y>0.?-1.:1.;
            const bool Driver=Str(Obj(State,TEXT("drive")),TEXT("seat"))!=TEXT("passenger");
            const double SeatHeight=Rig->Model==TEXT("skyline")?53.:D.Cushion();
            if(!Str(State,TEXT("held")).IsEmpty()){
                Button(TEXT("place-cup"),TEXT("Поставить в подстаканник"),{D.Eye.X+3.7,0.,SeatHeight});
                const double LiftCm=D.Van||D.Niva||Rig->Model==TEXT("skyline")?40.7:37.;
                Button(TEXT("place-dash"),TEXT("Положить на панель"),{D.Eye.X+62.,-D.Eye.Y,SeatHeight+LiftCm});
            }
            if(Driver)Button(TEXT("ignition"),Flag(Car,TEXT("ignition"))?TEXT("Заглушить двигатель"):TEXT("Повернуть ключ"),D.Hub+FVector(1.,Inward*14.,-14.));
            Button(TEXT("station"),Flag(Car,TEXT("station"))?TEXT("Выключить радио"):TEXT("Включить радио"),{D.Hub.X+7.,0.,D.Hub.Z+1.});
            Button(TEXT("blower"),Flag(Car,TEXT("blower"))?TEXT("Выключить обдув"):Scenery->Winter?TEXT("Включить обогрев стёкол"):TEXT("Направить воздух на стекло"),{D.Hub.X+6.,0.,D.Hub.Z-8.3});
            Button(TEXT("hazards"),Flag(Car,TEXT("hazards"))?TEXT("Погасить аварийку"):TEXT("Включить аварийку"),{D.Hub.X+7.,0.,D.Hub.Z+9.});
            Button(TEXT("interior"),Flag(Car,TEXT("interior"))?TEXT("Погасить плафон"):TEXT("Зажечь плафон"),{D.Eye.X+29.,0.,D.Roof-6.});
            Button(TEXT("wipers"),TEXT("Дворники · сменить режим"),D.Hub+FVector(1.,Inward*21.,3.));
            Button(TEXT("lights"),Flag(Car,TEXT("lights"))?TEXT("Погасить фары"):TEXT("Включить фары"),D.Hub+FVector(1.,-Inward*21.,3.));
            if(Rig->Model==TEXT("bmw"))Button(TEXT("rescue-sunroof"),Flag(Car,TEXT("sunroof"))?TEXT("Закрыть люк"):TEXT("Открыть люк"),{D.Eye.X+9.,0.,D.Roof-6.});
            Button(TEXT("tree"),Flag(Car,TEXT("tree"))?TEXT("Убрать ёлочку"):TEXT("Повесить ёлочку"),{D.WindBase-D.WindRake-8.,0.,D.Roof-12.});
            for(double Side:{-1.,1.})
                Button(TEXT("windows"),Flag(Car,TEXT("windows"))?TEXT("Поднять стёкла"):TEXT("Опустить стёкла"),{D.Eye.X+23.,Side*(D.HalfWidth-5.),D.Eye.Z-41.});
            C(TEXT("seat"),TEXT("Выйти из машины"),{D.Eye.X+8,Str(Obj(State,TEXT("drive")),TEXT("seat"))==TEXT("passenger")?-D.Eye.Y:D.Eye.Y,D.Eye.Z-55});
            C(TEXT("glove"),Flag(Car,TEXT("glove"))?TEXT("Закрыть бардачок"):TEXT("Открыть бардачок"),{D.Hub.X+10,-D.Hub.Y,D.Hub.Z-4});
            if(Flag(Car,TEXT("glove")))C(TEXT("glovebox"),TEXT("Бардачок: положить / взять"),{D.Hub.X+21,-D.Hub.Y,D.Hub.Z-15});
        }
    }
    for(const auto& V:Array(State,TEXT("drops"))){
        const auto D=V->AsObject();if(Str(D,TEXT("cabin"))!=Ride)continue;
        const double X=Num(D,TEXT("x")),Z=Num(D,TEXT("z"));
        const FString Id=Str(D,TEXT("id"));const auto* Mesh=Scenery->LooseItems.Find(Id);
        Candidate(Id,TEXT("pickup"),TEXT("Поднять предмет"),Mesh&&*Mesh?(*Mesh)->Bounds.Origin:FVector(-Z*100,X*100,GroundAt(-Z*100,X*100)+Num(D,TEXT("h"))*100+6),230);
    }
    return Best;
}
