// A coarse batch stays resident until the first contact. On transitions
// rebuild only the affected batch, removing the affected mounds entirely.
struct FDriftBatch {
    UProceduralMeshComponent* Mesh=nullptr;
    TArray<FVector> Mounds;
    uint32 Hidden=0;
};
TArray<FDriftBatch> SnowBatches;
UProceduralMeshComponent* SnowRelief=nullptr;
FString DrawnCuts;
double NextPowderUpdate=-1.;
TMap<int32,double> SnowFloor;
AlderPowder::Field PowderField;

void DistantMound(FBatch& B,const FVector& Spot){
    const double Height=FMath::Clamp(.61*Spot.Z,.34,1.50);
    const bool Dirty=FMath::Abs(Spot.Y-345.)<28.||(FMath::Abs(Spot.X)<230.&&FMath::Abs(Spot.Y)<250.);
    auto Surface=[&](double U,double V,double H){
        const double X=Spot.X+U*Spot.Z,Z=Spot.Y+V*Spot.Z;
        return FVector(X,Z,Ground(X,Z,true)+RoadHeight(X,Z)+H);
    };
    const auto Top=Surface(0.,0.,Height);
    FVector Rings[3][10];
    for(int I=0;I<10;++I){
        const double Az=I*.62831853+Spot.X;
        const double U=FMath::Cos(Az),V=FMath::Sin(Az),K=.033*FMath::Sin(Spot.Y*16.+I*4.);
        Rings[0][I]=Surface(.49*U,.49*V,Height*(.76+K));
        Rings[1][I]=Surface(.85*U,.85*V,Height*(.278+K));
        Rings[2][I]=Surface(U,V,-.045);
    }
    for(int I=0;I<10;++I){
        const int J=(I+1)%10;
        B.Face(Canvas,Top,Rings[0][I],Rings[0][J],FVector::UpVector,Ink(0xE2E9F1));
        B.Quad(Canvas,Rings[0][I],Rings[1][I],Rings[1][J],Rings[0][J],FVector::UpVector,
            Ink(Dirty&&I%3==1?0xBFB5A8:0xC4D4E1));
        B.Quad(Canvas,Rings[1][I],Rings[2][I],Rings[2][J],Rings[1][J],FVector::UpVector,
            Ink(Dirty?0x948982:0x9EABBA));
    }
}
void RefreshMounds(FDriftBatch& Group,uint32 Hidden){
    FBatch B;
    Group.Hidden=Hidden;
    for(int I=0;I<Group.Mounds.Num();++I)
        if(!(Hidden&(1u<<I)))DistantMound(B,Group.Mounds[I]);
    const bool Visible=!B.Sections[Canvas].I.IsEmpty();
    if(!Group.Mesh){
        Group.Mesh=Emit(B);Group.Mesh->SetCullDistance(28500.f);
        Group.Mesh->SetCastShadow(false);
    }else if(Visible)B.Install(Group.Mesh,[this](int S)->UMaterialInterface*{return Palette[S].M;});
    Group.Mesh->SetVisibility(Winter&&Visible);
}
void BuildMounds(){
    for(const FVector& Spot:Drifts){
        if(SnowBatches.IsEmpty()||SnowBatches.Last().Mounds.Num()>=24||
           (SnowBatches.Last().Mounds[0]-Spot).SizeSquared()>96.*96.)
            SnowBatches.Add(FDriftBatch{});
        SnowBatches.Last().Mounds.Add(Spot);
    }
    for(auto& Group:SnowBatches)RefreshMounds(Group,0);
}
void UpdatePowder(const JPtr& State){
    if(!Winter&&DrawnCuts.IsEmpty())return;
    if(Winter&&SkyAge<NextPowderUpdate)return;
    NextPowderUpdate=SkyAge+.087;
    FString Cuts=Winter?Str(State,TEXT("snowCuts")):FString();
    if(Cuts==DrawnCuts)return;
    DrawnCuts=MoveTemp(Cuts);
    PowderField.read(*DrawnCuts,DrawnCuts.Len());
    using Map=AlderPowder::Field;
    const auto Player=Obj(State,TEXT("player"));
    const FVector Centre(Num(Player,TEXT("x")),Num(Player,TEXT("z")),0.);
    for(auto& Group:SnowBatches){
        uint32 Hidden=0;
        for(int I=0;I<Group.Mounds.Num();++I){
            const auto& P=Group.Mounds[I];
            if((P-Centre).SizeSquared()<=45.*45.&&PowderField.bank(P.X,P.Y,P.Z))Hidden|=1u<<I;
        }
        if(Hidden!=Group.Hidden)RefreshMounds(Group,Hidden);
    }
    if(PowderField.nodes.empty()){
        if(SnowRelief)SnowRelief->SetVisibility(false);
        SnowFloor.Reset();return;
    }
    if(SnowFloor.Num()>32000)SnowFloor.Reset();
    // Only the four quads incident to a modified vertex need a height.
    TSet<int32> Cells;
    for(const auto& Site:PowderField.nodes){
        const auto K=Site.first;
        Cells.Add(K);Cells.Add(K-1);Cells.Add(K-Map::stride);Cells.Add(K-Map::stride-1);
    }
    auto Point=[&](int K){
        const double X=.25*Map::east(K),Z=.25*Map::south(K);
        const auto* Floor=SnowFloor.Find(K);
        const double H=Floor?*Floor:SnowFloor.Add(K,Ground(X,Z,true)+RoadHeight(X,Z));
        const auto It=PowderField.nodes.find(K);
        return FVector(X,Z,H+(It==PowderField.nodes.end()?-.022:It->second.rise()));
    };
    FBatch B;
    for(const int32 K:Cells){
        const int I=Map::east(K),J=Map::south(K);
        const auto A=PowderField.sample(I,J),E=PowderField.sample(I+1,J),
                   F=PowderField.sample(I+1,J+1),G=PowderField.sample(I,J+1);
        const int Press=A.cut+E.cut+F.cut+G.cut;
        const bool Ridge=A.bank+E.bank+F.bank+G.bank>10.;
        const float Shade=1.f-.028f*float((uint32(K)*2654435761u)>>30);
        const auto Tint=Ink(Press>21?0x8293A4:Press>0?0x9FB1C1:Press<0?0xECF2F9:
            Ridge?0xDCE5EF:0xC0CED9)*Shade;
        B.Quad(Canvas,Point(K),Point(K+Map::stride),Point(K+Map::stride+1),Point(K+1),FVector::UpVector,Tint);
    }
    if(!SnowRelief){
        SnowRelief=Emit(B);
        SnowRelief->SetCastShadow(false);
    }else B.Install(SnowRelief,[this](int S)->UMaterialInterface*{return Palette[S].M;});
    SnowRelief->SetVisibility(true);
}
