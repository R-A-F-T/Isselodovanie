// Loaded once per local controller. WorldData changes on a new game / LAN join.
// Graph, camera and user bookmarks survive Slate's panel rebuilds.
enum class EPlace : uint8 { All, Fun, Lake, Service, Ride, Sights, Saved, Winter };
enum class EArt : uint8 { Town, Table, Court, Shore, Pool, Bath, Camp, Service, Auto, Shop, Trail, Race, Home, Tennis, Football, Bowling, Beach, Rink, Drift, Tube, Kiosk, Photo };
enum class EMapFocus : uint8 { Nearby, Here, Region, Route, Target, Manual };

struct FAtlasPlace
{
    FString Id,Title,Hint;
    FVector2f At{0,0};
    EPlace Group=EPlace::Sights;
    EArt Art=EArt::Town;
    bool WinterActivity()const{return Art==EArt::Rink||Art==EArt::Drift||Art==EArt::Tube;}
};
FVector2f AtlasPosition(const J& O){return {Num(O,TEXT("x")),Num(O,TEXT("z"))};}
AlderRoad::Point Metres(FVector2f At){return {At.X,At.Y};}
FVector2f AtlasPoint(AlderRoad::Point At){return {At.x,At.z};}
FLinearColor AtlasTint(EPlace Group)
{
    switch(Group){
        case EPlace::Fun:return RGB(255,172,90);
        case EPlace::Lake:return RGB(112,223,236);
        case EPlace::Service:return RGB(253,221,128);
        case EPlace::Ride:return RGB(186,171,255);
        case EPlace::Saved:return RGB(252,149,173);
        default:return RGB(170,221,151);
    }
}
FAtlasPlace ReadPlace(const J& Site)
{
    FAtlasPlace P;
    P.Id=Str(Site,TEXT("id"));P.Title=Str(Site,TEXT("name"));P.At=AtlasPosition(Site);
    const auto Kind=Str(Site,TEXT("kind"));
    const auto& Id=P.Id;
    auto Set=[&](EPlace Group,EArt Art,const TCHAR* Hint){P.Group=Group;P.Art=Art;P.Hint=Hint;};
    if(!Str(Site,TEXT("model")).IsEmpty())
        Set(EPlace::Ride,EArt::Auto,TEXT("E на двери — открыть, ещё раз E — сесть. Удерживайте E для других действий."));
    else if(Id==TEXT("out-ice-hole"))Set(EPlace::Lake,EArt::Drift,TEXT("Тонкий лёд над ключом. При треске уезжайте к берегу."));
    else if(Id==TEXT("out-pad")||Id==TEXT("out-ford"))Set(EPlace::Fun,EArt::Drift,TEXT("Зимний маршрут"));
    else if(Id==TEXT("out-logging")||Id==TEXT("out-camp"))Set(EPlace::Fun,EArt::Trail,TEXT("В Еловом логу"));
    else if(Id==TEXT("winter-rink"))
        Set(EPlace::Fun,EArt::Rink,TEXT("Зимой на катке. E — удар по шайбе, удержание E — пас."));
    else if(Id==TEXT("winter-drift"))
        Set(EPlace::Fun,EArt::Drift,TEXT("Зимой заезжайте на озеро с берега. Удерживайте E для старта."));
    else if(Id==TEXT("winter-tube"))
        Set(EPlace::Fun,EArt::Tube,TEXT("Зимой у стоящей машины удерживайте E, чтобы прицепить ватрушку."));
    else if(Id==TEXT("town-kiosk")||Id==TEXT("town-night"))
        Set(EPlace::Service,EArt::Kiosk,TEXT("Подойдите к окошку и удерживайте E. Здесь готовят шаурму."));
    else if(Id==TEXT("town-busport")||Id==TEXT("town-station"))
        Set(EPlace::Ride,EArt::Auto,TEXT("Ориентир для встречи с друзьями."));
    else if(Id==TEXT("town-wash"))
        Set(EPlace::Service,EArt::Service,TEXT("Заедьте с улицы в бокс мойки."));
    else if(Id==TEXT("town-square")||Id==TEXT("town-old")||Id==TEXT("town-wood")||Id==TEXT("town-towers")||
            Id==TEXT("town-plant")||Id==TEXT("town-row")||Id==TEXT("town-edge"))
        Set(EPlace::Sights,EArt::Town,TEXT("Прогулка по городу. Нажмите N для фотографии."));
    else if(Kind==TEXT("leisure")||Id.StartsWith(TEXT("le-"))){
        const auto Art=Id==TEXT("le-dacha")?EArt::Home:Id==TEXT("le-race")?EArt::Race:
            Id==TEXT("le-beach")?EArt::Beach:Id==TEXT("le-dk")?EArt::Bowling:
            Id==TEXT("le-box")?EArt::Service:Id==TEXT("le-foot")?EArt::Football:EArt::Court;
        Set(EPlace::Fun,Art,TEXT("Подойдите к площадке и удерживайте E для выбора занятия."));
    }else if(Kind==TEXT("fish"))
        Set(EPlace::Lake,EArt::Shore,TEXT("На настиле удерживайте E для рыбалки. У причала летом ждёт лодка."));
    else if(Id==TEXT("tennis"))
        Set(EPlace::Fun,EArt::Tennis,TEXT("У стола удерживайте E. Сыграйте с ботом, со стенкой или с другом."));
    else if(Id==TEXT("banya"))
        Set(EPlace::Fun,EArt::Bath,TEXT("Войдите через ворота. Удерживайте E в парной, чтобы сесть на полок и поддать пару."));
    else if(Id==TEXT("estate-steps")){
        P.Title=TEXT("Бильярд, карты и домино");
        Set(EPlace::Fun,EArt::Table,TEXT("По лестнице во дворе бани на второй этаж. У стола удерживайте E."));
    }else if(Id==TEXT("estate-barbecue"))
        Set(EPlace::Fun,EArt::Camp,TEXT("У мангала во дворе бани удерживайте E. Можно пожарить свой улов."));
    else if(Id==TEXT("estate-fire"))
        Set(EPlace::Fun,EArt::Camp,TEXT("За воротами бани поверните налево. У костра удерживайте E и выберите место."));
    else if(Id==TEXT("estate-ladder")){
        P.Title=TEXT("Открытый бассейн");
        Set(EPlace::Fun,EArt::Pool,TEXT("Спуститесь по лесенке или прыгните с балкона второго этажа."));
    }else if(Id==TEXT("garage")||Id==TEXT("dealer"))
        Set(EPlace::Service,EArt::Service,TEXT("Остановитесь в боксе и удерживайте E для обслуживания."));
    else if(Id==TEXT("field-shop"))
        Set(EPlace::Service,EArt::Shop,TEXT("Зайдите за фотоаппаратом или колонкой. Удерживайте E для выбора товаров."));
    else if(Id==TEXT("fasol")||Id==TEXT("camp")||Kind==TEXT("store"))
        Set(EPlace::Service,EArt::Shop,TEXT("У прилавка удерживайте E для выбора товаров."));
    else if(Id==TEXT("tract-log")||Id==TEXT("tract-meet"))
        Set(EPlace::Fun,Id==TEXT("tract-meet")?EArt::Auto:EArt::Race,TEXT("Подойдите к стенду и нажмите E."));
    else if(Id.StartsWith(TEXT("tract-hill-"))||Id==TEXT("tract-work-pass"))
        Set(EPlace::Ride,EArt::Race,TEXT("Перевальный маршрут Р-17."));
    else if(Id==TEXT("tract-home")||Id==TEXT("tract-steam"))
        Set(EPlace::Fun,Id==TEXT("tract-home")?EArt::Home:EArt::Bath,TEXT("Внутри удерживайте E."));
    else if(Id==TEXT("tract-dock")||Id==TEXT("night-hole"))
        Set(EPlace::Lake,EArt::Shore,TEXT("Подойдите к воде и нажмите E."));
    else if(Id==TEXT("tract-farm")||Id==TEXT("tract-weekend")||Id==TEXT("tract-canteen"))
        Set(EPlace::Service,EArt::Shop,TEXT("Удерживайте E у прилавка."));
    else if(Id==TEXT("tract-hide")||Id==TEXT("tract-pump")||Id==TEXT("tract-keys"))
        Set(EPlace::Sights,EArt::Trail,TEXT("Сверните на просёлок."));
    else if(Id==TEXT("night-spray")||Id==TEXT("town-tyres")||Id==TEXT("town-bay")||Id==TEXT("town-breakers"))
        Set(EPlace::Service,EArt::Service,TEXT("Удерживайте E у оборудования."));
    else if(Id.StartsWith(TEXT("night-")))
        Set(EPlace::Fun,Id==TEXT("night-pins")?EArt::Bowling:EArt::Table,TEXT("Подойдите и нажмите E для игры."));
    else if(Id==TEXT("town-used")||Id==TEXT("town-barn")||Id==TEXT("town-trains")||Id.StartsWith(TEXT("town-express")))
        Set(EPlace::Ride,EArt::Auto,TEXT("На месте нажмите E."));
    else if(Id==TEXT("town-sledhill")||Id==TEXT("town-poolside"))
        Set(EPlace::Fun,Id==TEXT("town-sledhill")?EArt::Tube:EArt::Rink,TEXT("Зимняя площадка у клуба."));
    else if(Id==TEXT("town-orbit")||Id==TEXT("town-lan")||Id==TEXT("town-cinema")||Id==TEXT("town-billiards"))
        Set(EPlace::Fun,Id==TEXT("town-billiards")?EArt::Table:EArt::Town,TEXT("Зайдите в клуб и нажмите E."));
    else if(Id.StartsWith(TEXT("town-swing"))||Id==TEXT("town-miniball"))
        Set(EPlace::Fun,Id==TEXT("town-miniball")?EArt::Football:EArt::Court,TEXT("Подойдите к площадке и нажмите E."));
    else if(Id==TEXT("town-plantview")||Id==TEXT("town-shopfloor")||Id==TEXT("town-subway")||
            Id==TEXT("town-lookout")||Id==TEXT("town-billboard")||Id.StartsWith(TEXT("town-lift")))
        Set(EPlace::Sights,EArt::Town,TEXT("Городские прогулки."));
    else if(Id.StartsWith(TEXT("tract-truck-")))
        Set(EPlace::Service,EArt::Auto,TEXT("Сверните на стоянку у трассы. Здесь можно сделать остановку."));
    else if(Id==TEXT("tract-fuel")||Id==TEXT("tract-wash"))
        Set(EPlace::Service,EArt::Service,Id==TEXT("tract-wash")?
            TEXT("Сверните к АЗС и заедьте между стенками мойки."):TEXT("Съезд с трассы к колонкам и придорожному кафе."));
    else if(Id.StartsWith(TEXT("town-stop")))
        Set(EPlace::Ride,EArt::Auto,TEXT("Дождитесь автобуса у таблички, нажмите E для посадки."));
    else if(Id==TEXT("town-park")||Id==TEXT("town-works")||Id==TEXT("town-shell")||Id==TEXT("town-san")||Id==TEXT("town-garden"))
        Set(EPlace::Sights,EArt::Trail,TEXT("Прогулка и фото на память. N — снимок, Y — селфи."));
    else if(Id.StartsWith(TEXT("town-")))
        Set(EPlace::Service,Id==TEXT("town-home")?EArt::Home:EArt::Shop,TEXT("Подойдите ко входу и нажмите E."));
    else if(Id==TEXT("tract-cross"))
        Set(EPlace::Sights,EArt::Town,TEXT("Товарный поезд и электричка ходят по очереди. Для фотографии нажмите N."));
    else if(Id==TEXT("tract-ruin")||Id==TEXT("tract-mill"))
        Set(EPlace::Sights,EArt::Trail,TEXT("Прогулка у старых построек. Нажмите N, чтобы снять панораму."));
    else if(Id==TEXT("highway")||Id==TEXT("motherland"))
        Set(EPlace::Sights,EArt::Race,TEXT("На свободном участке задайте старт и финиш заезда через K."));
    else Set(EPlace::Sights,EArt::Town,TEXT("Место для прогулки и фото. N — снимок, Y — селфи."));
    if(Id==TEXT("winter-rink"))P.Title=TEXT("Хоккей · Ледовая коробка");
    if(Id==TEXT("le-foot"))P.Title=TEXT("Футбол · Дворовая лига");
    if(Id==TEXT("le-dk"))P.Title=TEXT("Боулинг и танцы · ДК");
    if(Id==TEXT("le-race"))P.Title=TEXT("Заезд · Старый аэродром");
    if(Id==TEXT("le-beach"))P.Title=TEXT("Гидроциклы · Чайка");
    const auto Hint=Str(Site,TEXT("hint"));
    if(!Hint.IsEmpty())P.Hint=Hint;
    return P;
}

FString AtlasLabel(const FAtlasPlace& Place)
{
    if(Place.Id==TEXT("out-pad"))return TEXT("За цехами");
    if(Place.Id==TEXT("out-ford"))return TEXT("Зимник");
    if(Place.Id==TEXT("town-poolside"))return TEXT("Каток у клуба");
    if(Place.Id==TEXT("town-sledhill"))return TEXT("Ледяной городок");
    if(Place.Art==EArt::Rink)return TEXT("Хоккей");
    if(Place.Art==EArt::Tube)return TEXT("Ватрушка");
    if(Place.Art==EArt::Drift)return TEXT("Ледовый круг");
    if(Place.Art==EArt::Kiosk)return TEXT("Шаурма");
    if(Place.Id==TEXT("le-foot"))return TEXT("Футбол");
    if(Place.Id==TEXT("le-dk"))return TEXT("ДК «Горняк»");
    if(Place.Id==TEXT("le-beach"))return TEXT("Пляж «Чайка»");
    if(Place.Id==TEXT("le-race"))return TEXT("Аэродром");
    if(Place.Id==TEXT("estate-steps"))return TEXT("Бильярд");
    if(Place.Id==TEXT("town-home"))return TEXT("Дом");
    if(Place.Id==TEXT("motherland"))return TEXT("Памятник");
    if(Place.Id==TEXT("highway"))return TEXT("А-310");
    if(Place.Id==TEXT("field-shop"))return TEXT("«Следопыт»");
    return Place.Title;
}

struct FAtlas
{
    struct FStreet {FVector2f A,B;float Width;FString Name;};
    struct FPlot {FVector2f At,Half;};
    J Source;
    TArray<FAtlasPlace> Sites;
    TArray<FStreet> Streets;
    TArray<FPlot> Plots,Water;
    TArray<FString> Saved;
    EPlace Filter=EPlace::All;
    EMapFocus Focus=EMapFocus::Nearby;
    FVector2f Centre{0,0},Origin{0,0};
    float Zoom=1,Half=1800;
    bool HasGoal=false,TreeReady=false;
    FAtlasPlace Goal;
    AlderRoad::Graph Roads;
    AlderRoad::Path Route;
    enum class EDirection : uint8 { Forward, Left, Right, Back, Approach, Walk, Arrived };
    struct FAdvice { EDirection Arrow; float MetresLeft; };
    FAdvice NextTurn{EDirection::Forward,0.f};
    FString TurnStreet;
    bool AlbumOpen=false;
    int32 PhotoIndex=0;
    TArray<FString> Photos;
    FString LoadedPhoto;
    FSlateBrush PhotoBrush;
    TStrongObjectPtr<UTexture2D> Photo{nullptr};

    FAtlas()
    {
        if(GConfig)GConfig->GetArray(TEXT("AlderFalls.Map"),TEXT("Places"),Saved,GGameUserSettingsIni);
    }
    void Bookmark(const FString& Id)
    {
        if(Id.IsEmpty())return;
        if(Saved.Contains(Id))Saved.Remove(Id);
        else Saved.Add(Id);
        if(GConfig){
            GConfig->SetArray(TEXT("AlderFalls.Map"),TEXT("Places"),Saved,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
    }
    static FString PinAt(FVector2f At)
    {
        return FString::Printf(TEXT("pin_%d_%d"),FMath::RoundToInt(At.X),FMath::RoundToInt(At.Y));
    }
    bool Custom(const FString& Id,FAtlasPlace& Place) const
    {
        FString X,Z;
        if(!Id.StartsWith(TEXT("pin_"))||!Id.Mid(4).Split(TEXT("_"),&X,&Z)||!X.IsNumeric()||!Z.IsNumeric())return false;
        Place.At=FVector2f(float(FCString::Atoi(*X)),float(FCString::Atoi(*Z)));
        if(FMath::Abs(Place.At.X)>Half||FMath::Abs(Place.At.Y)>Half)return false;
        Place.Id=Id;Place.Title=TEXT("Метка  ")+X+TEXT(" / ")+Z;
        Place.Hint=TEXT("Личная точка. ПКМ на карте ставит новую метку.");
        Place.Group=EPlace::Saved;Place.Art=EArt::Photo;
        return true;
    }
    void Build(const J& World)
    {
        Source=World;
        Half=Num(World,TEXT("halfSize"),1800.f);
        Sites.Reset();Streets.Reset();Water.Reset();Plots.Reset();
        Origin={1.e6f,1.e6f};Focus=EMapFocus::Nearby;HasGoal=false;TreeReady=false;
        std::vector<AlderRoad::Road> Segments;
        for(const auto& V:Array(World,TEXT("roads"))){
            const auto R=Obj(V);
            const FVector2f A(Num(R,TEXT("x1")),Num(R,TEXT("z1"))),B(Num(R,TEXT("x2")),Num(R,TEXT("z2")));
            const float Width=Num(R,TEXT("width"),6);
            auto Title=Str(R,TEXT("name"));
            if(Title.IsEmpty()&&Flag(R,TEXT("ring")))Title=TEXT("А-310");
            Streets.Add({A,B,Width,Title});
            Segments.push_back({Metres(A),Metres(B),Width});
        }
        Roads.build(Segments);
        for(const auto& V:Array(World,TEXT("lakes"))){
            const J Lake=Obj(V);
            Water.Add({AtlasPosition(Lake),{Num(Lake,TEXT("rx")),Num(Lake,TEXT("rz"))}});
        }
        for(const TCHAR* Key:{TEXT("obstacles"),TEXT("blocks")})for(const auto& V:Array(World,Key)){
            const J O=Obj(V);
            const FVector2f Radius(Num(O,TEXT("w"))*.5f,Num(O,TEXT("d"))*.5f);
            if(Radius.X>=.8f&&Radius.Y>=.8f)Plots.Add({AtlasPosition(O),Radius});
        }
        for(const auto& V:Array(World,TEXT("sites"))){
            const auto S=Obj(V);
            if(!S||Str(S,TEXT("kind"))==TEXT("vehicle")||Str(S,TEXT("name")).IsEmpty()||Str(S,TEXT("id")).IsEmpty())continue;
            Sites.Add(ReadPlace(S));
        }
    }
    bool Find(AAlderController* C,const FString& Id,FAtlasPlace& Place) const
    {
        if(Id.IsEmpty())return false;
        if(Custom(Id,Place))return true;
        if(const J Vehicle=CarFor(C,Id)){Place=ReadPlace(Vehicle);return true;}
        for(const auto& S:Sites)if(S.Id==Id){Place=S;return true;}
        return false;
    }
    TArray<FAtlasPlace> Places(AAlderController* C,bool Mini,float Radius=0.f) const
    {
        TArray<FAtlasPlace> List;
        const bool Winter=Str(C->State,TEXT("season"))==TEXT("winter");
        auto InRange=[&](FVector2f Pt){return !Mini||(Pt-Origin).SizeSquared()<Radius*Radius;};
        auto Include=[&](const FAtlasPlace& Site){
            const bool OnIce=Site.WinterActivity();
            // Football and hockey share the same yard. Never let the closed
            // season hide the current activity under a second, identical pin.
            if(!Mini&&Filter==EPlace::Saved){
                if(Saved.Contains(Site.Id))List.Add(Site);
                return;
            }
            if((OnIce&&!Winter)||(Winter&&Site.Art==EArt::Football))return;
            if(Mini||Filter==EPlace::All||Filter==Site.Group||(Filter==EPlace::Winter&&OnIce)){
                List.Add(Site);
                if(Winter&&Site.Art==EArt::Beach){
                    auto& Closed=List[List.Num()-1];
                    Closed.Title=TEXT("Пляж «Чайка»");Closed.Hint=TEXT("Прокат гидроциклов откроется летом.");
                }
            }
        };
        for(const auto& Site:Sites)if(InRange(Site.At))Include(Site);
        const auto Driven=Driving(C);
        for(const auto& V:Array(C->State,TEXT("vehicles"))){
            const J Vehicle=Obj(V);
            if(!Vehicle||!InRange(AtlasPosition(Vehicle))||(Mini&&Str(Vehicle,TEXT("id"))==Driven))continue;
            Include(ReadPlace(Vehicle));
        }
        if(!Mini&&(Filter==EPlace::Saved||Filter==EPlace::All))for(const auto& Id:Saved){
            FAtlasPlace Pin;
            if(Custom(Id,Pin))List.Add(Pin);
        }
        return List;
    }
    AlderRoad::Path PathTo(const FAtlasPlace& Place,bool Geometry) const
    {
        // The swimming pool and balcony sit behind a fence with a single
        // street entrance. Use the actual gate for the driving approach.
        const bool ViaGate=(Place.Id==TEXT("banya")||Place.Id.StartsWith(TEXT("estate-")))&&
            !(Origin.X>=90&&Origin.X<=115&&Origin.Y>=-112&&Origin.Y<=-89);
        if(!ViaGate)return Roads.to(Metres(Place.At),Geometry);
        auto Path=Roads.to({103,-89.9f},Geometry);
        const float Yard=(Place.At-FVector2f(103,-89.9f)).Size();
        Path.walk+=Yard;Path.metres+=Yard;
        return Path;
    }
    FString StreetAlong(AlderRoad::Point A,AlderRoad::Point B) const
    {
        const auto Mid=(A+B)*.5f;
        for(const auto& Street:Streets){
            if(Street.Name.IsEmpty())continue;
            const auto Axis=AlderRoad::project(Mid,Metres(Street.A),Metres(Street.B));
            if(AlderRoad::distance(Mid,Axis)<.08f)return Street.Name;
        }
        return {};
    }
    void TurnByTurn()
    {
        const auto& Line=Route.line;
        float Ahead=Route.approach;
        for(int32 I=1;I<int32(Line.size());++I){
            const auto V=Line[I]-Line[I-1];
            Ahead+=AlderRoad::length(V);
            if(I+1==int32(Line.size()))break;
            const auto W=Line[I+1]-Line[I];
            const float Angle=FMath::Atan2(AlderRoad::cross(V,W),AlderRoad::dot(V,W));
            if(FMath::Abs(Angle)<=.56f)continue;
            TurnStreet=StreetAlong(Line[I],Line[I+1]);
            NextTurn={Angle>0?EDirection::Right:EDirection::Left,Ahead};
            return;
        }
        TurnStreet.Reset();
        NextTurn={EDirection::Forward,Ahead};
    }
    void Sync(AAlderController* C)
    {
        if(Source!=C->WorldData)Build(C->WorldData);
        const auto Player=AtlasPosition(Child(C->State,TEXT("player")));
        const bool Moved=(Player-Origin).SizeSquared()>.64f;
        if(Moved){Origin=Player;TreeReady=false;}
        if(!TreeReady&&(C->Panel==TEXT("Map")||!C->WaypointId.IsEmpty()||Child(C->State,TEXT("race")))){
            Roads.from(Metres(Origin));TreeReady=true;
        }
        FAtlasPlace Next;
        const J Race=Child(C->State,TEXT("race"));
        if(Race){
            Next.Id=TEXT("race");
            Next.Title=Flag(Child(C->State,TEXT("social")),TEXT("launched"))?TEXT("Финиш"):TEXT("Старт");
            Next.At=AtlasPosition(Race);
        }else if(!Find(C,C->WaypointId,Next)){HasGoal=false;Route={};return;}
        if(!HasGoal||Moved||Next.Id!=Goal.Id||Next.Title!=Goal.Title||(Next.At-Goal.At).SizeSquared()>.64f){
            Route=PathTo(Next,true);TurnByTurn();
            Goal=MoveTemp(Next);
        }
        HasGoal=true;
    }
    // Directions come straight from the path. Don't parse translated labels or
    // rebuild the graph when the driver looks sideways.
    FAdvice Advice(AAlderController* C) const
    {
        const auto Player=Child(C->State,TEXT("player"));
        const float Direct=(Goal.At-AtlasPosition(Player)).Size();
        if(Direct<4.f)return {EDirection::Arrived,0.f};
        const auto& Line=Route.line;
        if(Line.empty()||(NextTurn.MetresLeft<5.f&&Route.walk>4.f))
            return {EDirection::Walk,Direct};
        if(Route.approach>7.f)return {EDirection::Approach,Route.approach};
        const float H=Num(Player,TEXT("heading"));
        float Ahead=Route.approach;
        for(int I=1;I<int(Line.size())&&Ahead<3.f;++I){
            const auto V=Line[I]-Line[I-1];
            if(AlderRoad::length(V)>3&&AlderRoad::dot(V,{FMath::Sin(H),-FMath::Cos(H)})<-.72f*AlderRoad::length(V))
                return {EDirection::Back,0.f};
            Ahead+=AlderRoad::length(V);
        }
        return NextTurn;
    }
    FString Guidance(AAlderController* C) const
    {
        if(!HasGoal)return {};
        const auto Cue=Advice(C);
        const auto M=DistanceLabel(Cue.MetresLeft);
        switch(Cue.Arrow){
            case EDirection::Arrived:return TEXT("Вы на месте");
            case EDirection::Approach:return TEXT("До дороги   ")+M;
            case EDirection::Walk:return TEXT("Пешком   ")+M;
            case EDirection::Back:return Driving(C).IsEmpty()?TEXT("К маршруту"):TEXT("Разворот");
            case EDirection::Left:return TEXT("Налево   ")+M;
            case EDirection::Right:return TEXT("Направо   ")+M;
            default:return TEXT("Прямо   ")+M;
        }
    }
    void CloseAlbum()
    {
        AlbumOpen=false;LoadedPhoto.Reset();PhotoBrush.SetResourceObject(nullptr);Photo.Reset();
    }
    void OpenAlbum()
    {
        Photos.Reset();
        IFileManager::Get().FindFiles(Photos,*(FPaths::ProjectSavedDir()/TEXT("Photos")/TEXT("*.png")),true,false);
        Photos.Sort([](const FString& A,const FString& B){return B<A;});
        PhotoIndex=0;AlbumOpen=true;
    }
    bool LoadPhoto()
    {
        if(!Photos.IsValidIndex(PhotoIndex))return false;
        const FString& Name=Photos[PhotoIndex];
        if(Name==LoadedPhoto&&Photo.IsValid())return true;
        LoadedPhoto=Name;
        const auto File=FPaths::ProjectSavedDir()/TEXT("Photos")/Name;
        PhotoBrush.SetResourceObject(nullptr);Photo.Reset();
        const auto Bytes=IFileManager::Get().FileSize(*File);
        if(Bytes<32||Bytes>64LL*1024*1024)return false;
        Photo.Reset(FImageUtils::ImportFileAsTexture2D(File));
        if(!Photo.IsValid())return false;
        PhotoBrush.SetResourceObject(Photo.Get());
        PhotoBrush.ImageSize=FVector2f(float(Photo->GetSizeX()),float(Photo->GetSizeY()));
        return true;
    }
    FString PhotoPin() const
    {
        FString Stamp,Coords,X,Z;
        if(!FPaths::GetBaseFilename(LoadedPhoto).Split(TEXT("_x"),&Stamp,&Coords)||!Coords.Split(TEXT("_z"),&X,&Z))return {};
        const auto Id=TEXT("pin_")+X+TEXT("_")+Z;
        FAtlasPlace P;
        return Custom(Id,P)?Id:FString();
    }
};
