// Lens centres on the prepared bodies in metres. Traffic and the player's
// spotlights, damaged glass, stop lamps and turn signals use the same sockets.
struct FLenses { const TCHAR* Name;double Front,Side,Height,Tail,Roof,Rear; };
static const FLenses* VehicleLenses(const FString& Model)
{
    static constexpr FLenses Sockets[]={
        {TEXT("lada"),2.029,.575,.663,.67,1.44,2.025},
        {TEXT("skyline"),2.202,.545,.692,.801,1.41,2.300},
        {TEXT("uaz"),2.16,.53,1.005,.83,2.05,2.158},
        {TEXT("niva"),1.73,.59,.785,.76,1.62,1.801},
        {TEXT("bmw"),2.258,.593,.658,.728,1.41,2.272},
        {TEXT("priora"),2.02,.58,.677,.735,1.43,2.055},
        {TEXT("mark2"),2.27,.538,.699,.819,1.4,2.313},
        {TEXT("vaz2109"),1.93,.54,.66,.677,1.4,1.925},
        {TEXT("vaz2114"),1.94,.535,.64,.68,1.41,1.973}};
    for(const auto& Entry:Sockets)if(Model==Entry.Name)return &Entry;
    return nullptr;
}

// Inside FAlderScenery. Resolve the whole assembly before registering a
// component. A missing part must never leave a second, incomplete car behind.
struct FImportedPanel
{
    FString Id;
    FVector Pivot;
    UStaticMesh* Asset=nullptr;
};
JPtr VehicleCatalogue[2];
bool VehicleCatalogueRead[2]={false,false};

bool ReadVehicleParts(const FString& Model,bool Traffic,TArray<FImportedPanel>& Panels)
{
    const int Catalogue=(Model==TEXT("lada")||Model==TEXT("skyline"))?0:1;
    if(!VehicleCatalogueRead[Catalogue]){
        VehicleCatalogueRead[Catalogue]=true;
        FString Raw;
        const TCHAR* File=Catalogue?TEXT("Rules/showroom_assets.json"):TEXT("Rules/vehicle_assets.json");
        if(FFileHelper::LoadFileToString(Raw,*(FPaths::ProjectContentDir()/File)))
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),VehicleCatalogue[Catalogue]);
    }
    const auto Entry=Obj(VehicleCatalogue[Catalogue],*Model);
    const auto& Parts=Array(Entry,Traffic?TEXT("traffic"):TEXT("parts"));
    if(Parts.Num()==0||(Traffic&&Parts.Num()!=3))return false;
    bool HasBody=false,HasFront=false,HasRear=false;
    for(const auto& V:Parts){
        const auto Part=V->AsObject();
        const FString Id=Str(Part,TEXT("id")),Name=Str(Part,TEXT("mesh"));
        const auto& A=Array(Part,TEXT("pivot"));
        if(A.Num()!=3||Id.IsEmpty()||Name.IsEmpty())return false;
        const FString AssetPath=FString::Printf(TEXT("/Game/Alder/Vehicles/%s/%s.%s"),*Model,*Name,*Name);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*AssetPath,nullptr,LOAD_NoWarn);
        if(!Asset){
            UE_LOG(LogTemp,Warning,TEXT("Vehicle %s using built-in coachwork. Missing %s"),*Model,*AssetPath);
            return false;
        }
        HasBody=HasBody||Id==(Traffic?TEXT("traffic"):TEXT("body"));
        HasFront=HasFront||Id==(Traffic?TEXT("axle_f"):TEXT("wheel_fl"));
        HasRear=HasRear||Id==(Traffic?TEXT("axle_r"):TEXT("wheel_rl"));
        Panels.Add(FImportedPanel{Id,FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber()),Asset});
    }
    return HasBody&&HasFront&&HasRear;
}

UStaticMeshComponent* MountVehiclePart(USceneComponent* Parent,const FImportedPanel& Panel)
{
    auto* Part=Make<UStaticMeshComponent>(Parent);
    Part->bDisallowNanite=true;
    Part->SetStaticMesh(Panel.Asset);
    Part->SetRelativeLocation(Panel.Pivot);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    return Part;
}

bool ImportedNPC(const FString& Model,FPassingVehicle& Rig,double W,double L)
{
    // One rigid shell and two rotating axles share the player's materials.
    // The simulation owns contacts, dimensions and suspension in both variants.
    if(!Rig.Root||W<=0.||L<=0.)return false;
    TArray<FImportedPanel> Panels;
    if(!ReadVehicleParts(Model,true,Panels))return false;
    for(const auto& Panel:Panels){
        auto* Part=MountVehiclePart(Rig.Root,Panel);
        if(Panel.Id==TEXT("traffic"))Rig.Shell=Part;
        else Rig.Axle[Panel.Id==TEXT("axle_f")?0:1]=Part;
    }
    return true;
}

// Bumper centreline samples in UE centimetres. The body already includes
// its steelwork. Mount just the plate surround immediately on the skin.
struct FPlateMount { const TCHAR* Model;double Nose,FrontHeight,Tail,RearHeight; };
static FVector PlateMount(const FString& Model,bool Rear,double HalfLength,double DefaultHeight)
{
    static constexpr FPlateMount Fits[]={
        {TEXT("lada"),209.,40.,209.,41.},
        {TEXT("skyline"),238.4,49.,239.,60.},
        {TEXT("bmw"),234.8,50.,236.2,51.},
        {TEXT("mark2"),235.3,49.,237.9,58.},
        {TEXT("niva"),187.1,52.,187.1,52.},
        {TEXT("uaz"),222.1,65.,222.1,65.},
        {TEXT("priora"),216.2,44.,209.5,73.},
        {TEXT("vaz2109"),201.1,52.,201.1,51.},
        {TEXT("vaz2114"),207.1,49.,206.2,51.}};
    for(const auto& Fit:Fits)if(Model==Fit.Model)
        return Rear?FVector(-Fit.Tail,0.,Fit.RearHeight):FVector(Fit.Nose,0.,Fit.FrontHeight);
    return {(Rear?-1.:1.)*HalfLength,0.,DefaultHeight};
}
