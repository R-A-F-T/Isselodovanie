// Street architecture. Units are metres in the east/south/up frame.
// Imported meshes have their pivot on grade, with the entrance facing south.
// The component owns the loaded asset. ResetTown clears the per-world cache.
UStaticMesh* HouseMeshes[2]={};
bool LookedUpHouse[2]={};
UProceduralMeshComponent* PorchDoor=nullptr;
UPointLightComponent* PorchBulb=nullptr;

bool PlaceHouse(bool Timber,FVector P,FVector2D Facing,double W,double D){
    const int K=Timber?1:0;
    if(!LookedUpHouse[K]){
        const TCHAR* Path=Timber?TEXT("/Game/Alder/Houses/Izba/SM_Izba.SM_Izba"):
            TEXT("/Game/Alder/Houses/Quarter/SM_Quarter.SM_Quarter");
        HouseMeshes[K]=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn);
        LookedUpHouse[K]=true;
    }
    if(!HouseMeshes[K])return false;
    auto* BuildingMesh=Make<UStaticMeshComponent>();
    BuildingMesh->SetStaticMesh(HouseMeshes[K]);
    // The metre-space footprint in tract.js also handles vehicle collisions.
    BuildingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BuildingMesh->SetRelativeLocationAndRotation(Unreal(P)*100.,
        FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(-Facing.X,Facing.Y)),0));
    BuildingMesh->SetRelativeScale3D(Timber?FVector(D/6.,W/8.,1.):FVector(D/10.,W/30.,1.));
    BuildingMesh->SetCullDistance(Timber?46500.f:84000.f);
    return true;
}

// The same steel door can be attached to a hinge, installed facing either
// street or left latched open against a wall. Hinge origin is bottom left.
void SteelLeaf(FBatch& B,FVector Hinge,double Angle,double Width,double Height,uint32 Paint){
    const FVector U(FMath::Cos(Angle),FMath::Sin(Angle),0),V(-U.Y,U.X,0);
    auto Part=[&](int Mat,double X,double Y,double Z,double A,double L,double C,uint32 Tint){
        B.Box(Mat,Hinge+U*X+V*Y+Lift(Z),{A,L,C},Ink(Tint),Angle);
    };
    constexpr uint32 Alloy=0x9BA49F,Black=0x253337;
    Part(Oxide,Width*.5,0,Height*.5,Width,.078,Height,Paint);
    for(double S:{-1.,1.}){
        Part(Zinc,Width*.5,S*.047,.177,Width-.06,.017,.26,0x676E6F);
        Part(Zinc,Width*.5,S*.045,Height-.555,Width*.67,.025,.489,Black);
        Part(Glass,Width*.5,S*.06,Height-.555,Width*.61,.015,.417,0x566F78);
        Part(Zinc,Width-.132,S*.052,1.027,.085,.029,.298,Alloy);
        Part(Oxide,Width-.132,S*.069,.946,.015,.009,.038,Black);
        Part(Zinc,Width-.132,S*.094,1.116,.046,.093,.047,Alloy);
        Part(Zinc,Width-.201,S*.139,1.116,.172,.037,.036,Alloy);
    }
    for(int I=1;I<=3;I++)Part(Zinc,Width*(.19+I*.155),.076,Height-.555,.022,.021,.44,Black);
    for(double Level:{.32,Height-.38}){
        const auto Pin=Hinge+V*.037+Lift(Level);
        B.Rod(Zinc,Pin,Pin+Lift(.138),.027,.027,6,Ink(Alloy));
    }
    Part(Zinc,.19,-.087,Height-.098,.294,.099,.085,0x384043);
    B.Rod(Zinc,Hinge+U*.215-V*.132+Lift(Height-.065),Hinge+U*.094-V*.188+Lift(Height+.025),
          .014,.014,5,Ink(Alloy));
}

void SteelFrame(FBatch& B,FVector P,double Side,double Width,double Height){
    for(double K:{-1.,1.})
        B.Box(Zinc,P+FVector(K*(Width+.073)*.5,0,Height*.5),{.072,.194,Height},Ink(0x293535));
    B.Box(Zinc,P+Lift(Height+.043),{Width+.148,.196,.086},Ink(0x293535));
    B.Box(Zinc,P+FVector(0,Side*.045,.019),{Width+.171,.278,.038},Ink(0x89908B));
}

void PanelPorch(FBatch& B,FBatch& Detail,FBatch& Frost,FVector P,double Side,int Number){
    const auto Landing=P+Lift(.17);
    SteelFrame(B,Landing,Side,1.31,2.25);
    SteelLeaf(Detail,Landing+FVector(-Side*.642,Side*.056,.036),Side>0?0.:double(PI),1.284,2.203,
              Number%3?0x3D5955:0x603735);
    // Keep a dark recess at distance when the close-up mesh is culled.
    B.Box(Oxide,Landing+Lift(1.11),{1.312,.022,2.22},Ink(0x212D31));
    B.Box(Concrete,P+FVector(0,Side*.49,.068),{2.27,1.176,.224},Ink(0x88847B));
    B.Box(Concrete,P+FVector(0,Side*.55,2.684),{2.61,1.325,.162},Ink(0x807F78));
    Frost.Box(Ice,P+FVector(-.09,Side*.562,2.803),{2.384,1.25,.091},Ink(0xD6E3EA));
    for(double K:{-1.,1.}){
        const FVector Root=P+FVector(.969*K,Side*.042,2.146);
        Detail.Rod(Zinc,Root,Root+FVector(0,Side*.815,.49),.034,.034,4,Ink(0x41494D));
    }
    const auto Pad=P+FVector(-Side*.984,Side*.118,1.425);
    Detail.Box(Oxide,Pad,{.222,.103,.38},Ink(0x232E32));
    Detail.Box(Glass,Pad+FVector(0,Side*.056,.115),{.145,.021,.048},Ink(0x78BA89));
    for(int I=-1;I<2;I++)for(int J=0;J<4;J++)
        Detail.Box(Zinc,Pad+FVector(I*.051,Side*.061,.048-J*.056),{.038,.017,.035},Ink(0xB9BEB7));
    const auto Plate=P+FVector(Side*1.032,Side*.13,2.027);
    Detail.Box(Oxide,Plate,{.46,.047,.318},Ink(0x294C68));
    StreetType(Detail,FString::FromInt(Number),Plate+FVector(0,Side*.029,0),.32,.154,Side,0xF5E9CD);
    Detail.Box(Zinc,P+FVector(0,Side*.462,2.578),{.581,.236,.065},Ink(0x454947));
    Detail.Box(Paper,P+FVector(0,Side*.462,2.537),{.492,.176,.025},Ink(0xFFE8B3));
}

void HouseTrim(FBatch& Detail,FBatch& Frost,FVector P,double W,double D,int Number){
    // A riser at the gable feeds an above-ground gas main. A drain elbow,
    // clamps and cellar vents give the blank plinth a human scale.
    for(double Side:{-1.,1.}){
        const FVector U(Side,0,0),V(0,Side,0);
        const auto Corner=P+U*(.5*W-.26)+V*(.5*D+.153);
        Detail.Rod(Zinc,Corner+Lift(.31),Corner+Lift(14.98),.067,.067,8,Ink(0x7C827C));
        Detail.Rod(Zinc,Corner+Lift(.31),Corner+V*.218+Lift(.171),.067,.084,8,Ink(0x677678));
        for(int I=0;I<5;I++)Detail.Box(Oxide,Corner+Lift(.76+2.982*I),{.183,.226,.069},Ink(0x464E51));
        const auto Gas=P+U*(.5*W+.165)+V*(.44*D);
        Detail.Rod(Oxide,Gas-Lift(.14),Gas+Lift(3.43),.049,.049,7,Ink(0xC69B36));
        Detail.Rod(Oxide,Gas+Lift(3.43),Gas-V*(.89*D)+Lift(3.43),.044,.044,7,Ink(0xC69B36));
        Detail.Box(Oxide,Gas+Lift(1.427),{.308,.45,.569},Ink(0xB98C2D));
        for(int I=0;I<3;I++){
            const auto Vent=P+U*(.5*W+.057)+V*(D*(I-1)*.31)+Lift(.372);
            Detail.Box(Concrete,Vent,{.169,1.207,.452},Ink(0x756F65));
            Detail.Box(Zinc,Vent+U*.093,{.03,1.012,.284},Ink(0x252A2D));
            for(int J=-2;J<=2;J++)
                Detail.Box(Zinc,Vent+U*.121+V*(J*.156),{.028,.037,.29},Ink(0x4C5758));
            Frost.Box(Ice,Vent+Lift(.261),{.22,1.11,.07},Ink(0xD1DFE3));
        }
    }
    const FVector Out(Number%2?1.:-1.,0,0);
    const auto Plate=P+Out*(.5*W+.092)+Lift(5.58);
    Detail.Box(Oxide,Plate,{.121,1.12,.91},Ink(0x2B5471));
    Inscription(FString::FromInt(Number),Plate+Out*.069,FRotator(0,Out.X>0.?90.:-90.,0),49);
}

void HeatHatches(){
    const double Spots[][2]={{25.,62.9},{339.,-107.},{163.,-67.}};
    for(const auto& Spot:Spots){
        FBatch Grate;
        const auto P=Foot(Spot[0],Spot[1]);
        Grate.Rod(Concrete,P-Lift(.08),P+Lift(.089),.598,.554,12,Ink(0x787263));
        Grate.Rod(Rust,P+Lift(.086),P+Lift(.11),.434,.426,16,Ink(0x363433));
        for(int I=-3;I<=3;I++){
            const double R=.77-.043*I*I;
            Grate.Box(Zinc,P+FVector(.095*I,0,.112),{.041,R,.011},Ink(0x515451),.0);
        }
        for(double K:{-.23,.23})Grate.Box(Oxide,P+FVector(K,0,.118),{.057,.126,.012},Ink(0x181C1D));
        Emit(Grate)->SetCullDistance(11600.f);
    }
}

bool DistrictOutage(double Elapsed)const{
    const double Phase=FMath::Fmod(Elapsed+11.,78.);
    return (Weather==TEXT("storm")||Weather==TEXT("blizzard"))&&Phase>.31&&Phase<4.2;
}
