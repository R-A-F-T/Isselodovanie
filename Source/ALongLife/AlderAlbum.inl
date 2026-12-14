// Album art is quantised by the photographer. Join equal horizontal runs on
// the print so a blank sky is a single strip, not one primitive per pixel.
UProceduralMeshComponent* PhotoBoard=nullptr;
FString PhotoLayout;
void UpdatePrints(const JPtr& State){
    if(!State)return;
    const auto Person=Obj(State,TEXT("player"));
    if(FMath::Abs(Num(Person,TEXT("x"))+106.)>23.||FMath::Abs(Num(Person,TEXT("z"))-59.)>23.)return;
    const auto Book=Obj(State,TEXT("album"));
    FString Layout;
    for(const auto& Serial:Array(Book,TEXT("pins")))Layout+=FString::FromInt(int32(Serial->AsNumber()))+TEXT("/");
    if(Layout==PhotoLayout)return;
    PhotoLayout=Layout;
    if(PhotoLayout.IsEmpty()){if(PhotoBoard)PhotoBoard->SetVisibility(false);return;}
    FBatch AlbumPrints;
    int32 PlaceIndex=0;
    for(const auto& Serial:Array(Book,TEXT("pins"))){
        if(PlaceIndex>=4)break;
        FString Pic;
        for(const auto& V:Array(Book,TEXT("shots"))){
            const auto Card=V->AsObject();
            if(Num(Card,TEXT("serial"))==Serial->AsNumber()){Pic=Str(Card,TEXT("art"));break;}
        }
        if(Pic.Len()!=960)continue;
        const auto Base=Foot(-107.55+.64*PlaceIndex++,59.175,1.98);
        AlbumPrints.Box(Paper,Base,{.575,.011,.425},Ink(0xEFE7C9));
        AlbumPrints.Rod(Oxide,Base+FVector(0,0,.187),Base+FVector(0,.026,.187),.014,.016,7,Ink(0xB43722));
        constexpr double Unit=.013;
        for(int Y=0;Y<24;++Y)for(int X=0;X<40;){
            const int Tone=AlderKeepsakes::Value(Pic[Y*40+X]);
            int End=X+1;
            while(End<40&&Pic[Y*40+End]==Pic[Y*40+X])++End;
            const uint32 V=uint32(AlderKeepsakes::Shade(Tone>>4))*65536u+uint32(AlderKeepsakes::Shade(Tone>>2))*256u+
                uint32(AlderKeepsakes::Shade(Tone));
            const auto A=Base+FVector((X-20)*Unit,.009,.169-Y*Unit);
            const auto Span=FVector(Unit*(End-X),0.,0.);
            AlbumPrints.Quad(Paper,A,A+Span,A+Span-Lift(Unit),A-Lift(Unit),FVector(0,1,0),Ink(V));
            X=End;
        }
    }
    if(!PlaceIndex){if(PhotoBoard)PhotoBoard->SetVisibility(false);return;}
    if(!PhotoBoard){PhotoBoard=Emit(AlbumPrints);PhotoBoard->SetCullDistance(2000.f);PhotoBoard->SetCastShadow(false);}
    else AlbumPrints.Install(PhotoBoard,[this](int Surface)->UMaterialInterface*{return Palette[Surface].M;});
    PhotoBoard->SetVisibility(true);
}
