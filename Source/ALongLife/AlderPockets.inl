    // The same stretch of road heads the phone and the empty-hand view.
    // Paint in local Slate units so the sky and verge reach both edges at any DPI.
    class STractDusk : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(STractDusk) {} SLATE_END_ARGS()
        void Construct(const FArguments&){SetClipping(EWidgetClipping::ClipToBounds);}
        virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(280,82);}
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            FAtlasPaint D(G,Out,Layer);
            const float W=D.Size.X,H=D.Size.Y;
            if(W<=0||H<=0)return Layer;
            auto P=[W,H](float U,float V){return FVector2f(U*W,V*H);};
            const auto Shade=RGB(21,37,44),Pine=RGB(30,57,62);
            D.Rect({0,0},D.Size,RGB(81,116,132));
            D.Rect(P(0,.35f),P(1,.65f),RGB(215,144,105));
            D.Disc(P(.75f,.39f),H*.235f,RGB(255,209,127),40);
            for(float U:{.22f,.47f,.88f})
                D.Poly({P(U-.28f,.68f),P(U,.26f),P(U+.28f,.68f)},RGB(58,85,96));
            D.Rect(P(0,.6f),P(1,.4f),Pine);
            for(int32 I=0;I<68;++I){
                const float U=I/67.f,Y=.6f-.19f*FMath::Abs(FMath::Sin(11.f*U))-.09f*FMath::Cos(105.f*U);
                D.Poly({P(U-.017f,.63f),P(U,Y),P(U+.017f,.63f)},Pine);
            }
            D.Poly({P(.63f,.6f),P(.66f,.6f),P(.94f,1),P(.27f,1)},RGB(61,74,78));
            D.Stroke(P(.66f,.6f),P(.94f,1),1.5f,RGB(203,158,103));
            for(float T:{.03f,.14f,.38f,.84f})
                D.Stroke(P(.65f-.04f*T,.6f+.4f*T),P(.65f-.026f*T,.6f+.26f*T),.6f+T*2,Copper);
            D.Poly({P(0,0),P(.4f,.22f),P(.57f,.6f),P(.26f,1),P(0,1)},Shade);
            FVector2f Cable=P(.31f,-.2f);
            for(float T:{1.f,.56f,.29f,.13f}){
                const float U=.615f-.2f*T,Y=.56f-.46f*T;
                const auto Cross=P(U,Y),Bow=(Cable+Cross)*.5f+P(0,.15f*T);
                D.Stroke(Cable,Bow,.9f,Shade);
                D.Stroke(Bow,Cross,.9f,Shade);
                D.Stroke(P(U,Y-.05f*T),P(U,.61f+.17f*T),1.f+T*1.6f,Shade);
                D.Stroke(P(U-.023f*T,Y),P(U+.023f*T,Y),1.f+T,Shade);
                Cable=Cross;
            }
            for(float U:{.03f,.16f,.31f,.96f}){
                const float Y=U==.96f?.07f:.09f+U;
                D.Poly({P(U-.054f,.92f),P(U,Y),P(U+.054f,.92f)},Shade);
                D.Poly({P(U-.065f,1),P(U,Y+.23f),P(U+.065f,1)},Shade);
            }
            for(int32 I=0;I<44;++I){
                const float PX=float((I*197)%521)/521.f,PY=float((I*I*17)%137)/137.f;
                const float R=I%5?1.f:2.f;
                D.Rect(P(PX,PY),{R,R},RGB(242,246,250,151));
            }
            D.Flush();return D.Layer;
        }
    };
    void Phone(AAlderController* C,const Column& List)
    {
        if(Atlas->AlbumOpen){Album(C,List);return;}
        const auto Screen=Child(C->State,TEXT("phone"));
        auto Banner=SNew(SOverlay);
        Banner->AddSlot()[SNew(STractDusk)];
        auto Status=SNew(SVerticalBox);
        Add(Status,Floating(Clock(C->State),24,Paper,true),0);
        Add(Status,Floating(Str(Screen,TEXT("title")),12,Aqua,true),0);
        Banner->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(12,0)[Status];
        Add(List,Banner,2);
        const auto Summary=Str(Screen,TEXT("sub"));
        Add(List,Label(C->InRoom()?Summary:Summary.Replace(TEXT("В сети 1"),TEXT("Автономно")),12,Muted),4);
        Applications(C,List);
        auto Travel=SNew(SHorizontalBox);
        Append(Travel,Button(TEXT("Куда поехать"),[this,C]{ShowDirectory(C,EPlace::Fun);},true),true);
        Append(Travel,Button(TEXT("Мои места"),[this,C]{ShowDirectory(C,EPlace::Saved);}),true);
        Add(List,Travel,3);
        for(const auto& FriendValue:Array(C->State,TEXT("friends"))){
            const auto Peer=Child(Obj(FriendValue),TEXT("player"));
            if(Num(Peer,TEXT("sos"))<=Num(C->State,TEXT("elapsed")))continue;
            const auto Pin=FAtlas::PinAt(AtlasPosition(Peer));
            Add(List,Button(TEXT("SOS   /   К месту вызова · ")+Str(Peer,TEXT("id")),[C,Pin]{C->SetWaypoint(Pin);C->OpenPanel(TEXT("Play"));},true),4);
        }
        auto Camera=SNew(SHorizontalBox);
        Append(Camera,PocketButton(Label(TEXT("Фотоальбом"),13,Aqua,true),[this]{
            Atlas->OpenAlbum();Dirty=true;
            if(Scroll)Scroll->SetScrollOffset(0);
        }),true);
        Append(Camera,PocketButton(Label(TEXT("Общее фото · 5 с"),13,Aqua,true),[C]{C->StartGroupPhoto();}),true);
        Add(List,Camera,2);

        // Sort by purpose while preserving server order and availability within each group.
        auto Group=[](const FString& Id){
            if(Id==TEXT("answer")||Id==TEXT("hang")||Id.StartsWith(TEXT("call-")))return 0;
            if(Id.StartsWith(TEXT("play-")))return 1;
            if(Id==TEXT("start")||Id==TEXT("finish")||Id==TEXT("join"))return 3;
            if(Id==TEXT("wave")||Id==TEXT("point")||Id==TEXT("dance")||Id==TEXT("clap")||
               Id==TEXT("cheers")||Id==TEXT("slip"))return 4;
            return 2;
        };
        const TCHAR* Groups[]={TEXT("Звонки"),TEXT("Игры и испытания"),TEXT("Чем заняться"),TEXT("Заезд"),TEXT("Жесты")};
        for(int32 I=0;I<5;++I){
            bool First=true;
            for(const auto& V:Array(Screen,TEXT("rows"))){
                const auto Action=Obj(V);
                const auto Id=Str(Action,TEXT("id"));
                if(Group(Id)!=I)continue;
                if(First){
                    Add(List,Line(),4);Add(List,Label(Groups[I],13,Copper,true),3);
                    First=false;
                }
                const bool Enabled=Flag(Action,TEXT("enabled"));
                auto Entry=SNew(SHorizontalBox);
                Append(Entry,Label(Str(Action,TEXT("label")),14,Enabled?Paper:Muted),true);
                Append(Entry,Label(Enabled?TEXT("›"):TEXT("—"),15,Aqua,true));
                auto Choice=PocketButton(Entry,[C,Id]{C->Perform(TEXT("phone"),Id);},Id==TEXT("answer"),Enabled);
                Add(List,Choice,1);
                if(!Enabled&&I==2)Add(List,Label(Id==TEXT("finish")?TEXT("Отойдите от старта больше чем на 50 м."):
                    TEXT("Сядьте за руль для участия в заезде."),12,Muted),2);
            }
        }
        Add(List,Line(),5);
        Add(List,Label(C->InRoom()?TEXT("LAN    ·    N   Фото     Y   Селфи     M   Карта"):
            TEXT("В игре    ·    N   Фото     Y   Селфи     M   Карта"),12,Aqua,true),4);
    }
    void Inspect(AAlderController* C,const Column& List)
    {
        const auto Hand=Child(C->State,TEXT("hand"));
        const auto Type=Str(Hand,TEXT("item")),Id=Str(Hand,TEXT("uid"));
        if(Type.IsEmpty()){
            Add(List,Label(TEXT("Возьмите вещь в руку и нажмите правую кнопку мыши."),16,Muted));
            Add(List,Button(TEXT("Открыть инвентарь"),[C]{C->OpenPanel(TEXT("Bag"));},true));
            return;
        }
        auto Header=SNew(SHorizontalBox);
        Append(Header,Label(ItemName(C,Type),22,Paper,true),true);
        Append(Header,Label(Remaining(C,Hand),14,Copper,true));
        Add(List,Header,4);
        auto Model=SNew(SObjectTurntable).Controller(C).Visibility(EVisibility::Visible);
        auto Stage=SNew(SOverlay);
        if(Model->HasModel()){
            Stage->AddSlot()[Model];
            Stage->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(12)
                [Label(TEXT("Вращайте мышью с зажатой ЛКМ"),12,Aqua)];
        }else Stage->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SThingIcon).TypeId(Type).Side(154)];
        Add(List,SNew(SBox).HeightOverride(358)[Stage],5);
        Add(List,Label(Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("description")),14,Muted),4);
        auto Tools=SNew(SHorizontalBox);
        Append(Tools,Button(TEXT("В инвентарь"),[C]{C->OpenPanel(TEXT("Bag"));}),true);
        const auto Verb=ItemVerb(C,Hand);
        if(!Verb.IsEmpty())Append(Tools,ActionKey(TEXT("E"),Verb,[C,Id]{C->OpenPanel(TEXT("Play"));C->ItemAction(TEXT("use"),Id);},true),true);
        Add(List,Tools,6);
    }
    void Craft(AAlderController* C,const Column& List)
    {
        const auto Inventory=Child(C->State,TEXT("inventory"));
        Add(List,Label(TEXT("Ингредиенты     ·     есть / нужно"),12,Aqua,true),5);
        for(const auto& Value:Array(C->Definitions,TEXT("recipes"))){
            const auto Recipe=Obj(Value);
            const auto Result=Str(Recipe,TEXT("item"));
            const bool Full=Num(Inventory,Result)>=99.f;
            bool Ready=!Full;
            auto RecipeRow=SNew(SHorizontalBox);
            auto Caption=SNew(SVerticalBox);
            Add(Caption,Label(ItemName(C,Result),14,Paper,true),1);
            for(const auto& V:Array(Recipe,TEXT("ingredients"))){
                const auto Ingredient=Obj(V);
                const auto Type=Str(Ingredient,TEXT("item"));
                const int32 Required=int32(Num(Ingredient,TEXT("count"))),Available=int32(Num(Inventory,Type));
                Ready=Ready&&Available>=Required;
                const auto Detail=FString::Printf(TEXT("%s   %d / %d"),*ItemName(C,Type),Available,Required);
                Add(Caption,Label(Detail,12,Available>=Required?Aqua:Copper),0);
            }
            Append(RecipeRow,SNew(SThingIcon).TypeId(Result).Side(41));
            Append(RecipeRow,Caption,true);
            if(Ready)Append(RecipeRow,Button(TEXT("Создать"),[this,C,Result]{
                if(StorageScroll)StorageScroll->SetScrollOffset(0);
                C->ItemAction(TEXT("craft"),Result);
            },true));
            else Append(RecipeRow,Label(Full?TEXT("Нет места"):TEXT("Не хватает"),12,Muted));
            Add(List,RecipeRow,7);Add(List,Line(),0);
        }
        Add(List,Label(TEXT("Рыбу можно пожарить и на мангале во дворе бани."),12,Muted),6);
    }
    bool Stackable(const FString& Type) const
    {
        return Type==TEXT("berries")||Type==TEXT("mushroom")||Type==TEXT("fur")||Type==TEXT("fish")||
            Type==TEXT("antler")||Type==TEXT("feather")||Type==TEXT("water")||Type==TEXT("coupon")||Type==TEXT("snowball");
    }
    FString BagMenu;
    FString SharedBag;
    double CheckBagAt=0.;
    // A trunk can change while its owner is still looking at the bag.
    // Don't rebuild Slate on every room snapshot or a mouse gesture will
    // lose its target midway through a drag or a turntable rotation.
    bool BagChanged(AAlderController* C,double Now)
    {
        if(!C->InRoom()||Now<CheckBagAt)return false;
        CheckBagAt=Now+.25;
        const auto Driver=Driving(C);
        const auto Player=Child(C->State,TEXT("player"));
        FString Stamp=Driver+TEXT("/")+Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        auto Item=[&](const J& Record){
            Stamp=Stamp+TEXT("|")+Str(Record,TEXT("uid"))+TEXT("/")+FString::FromInt(int32(Num(Record,TEXT("condition"))));
        };
        for(const auto& V:Array(C->State,TEXT("vehicles"))){
            const auto Vehicle=Obj(V);
            const auto CarId=Str(Vehicle,TEXT("id"));
            if(Driver.IsEmpty()?Flag(Vehicle,TEXT("trunk"))&&Range(Player,Vehicle)<=4.5f:
                                CarId==Driver&&Flag(Vehicle,TEXT("glove"))){
                Stamp=Stamp+TEXT("@")+CarId;
                for(const auto& Piece:Array(Vehicle,Driver.IsEmpty()?TEXT("cargoData"):TEXT("gloveboxData")))Item(Obj(Piece));
            }
        }
        if(!Driver.IsEmpty())for(const auto& V:Array(C->State,TEXT("drops"))){
            const auto Record=Obj(V);
            if(Str(Record,TEXT("cabin"))==Driver)
                Stamp=Stamp+TEXT("#")+Str(Record,TEXT("id"))+(Flag(Record,TEXT("floor"))?TEXT("f"):TEXT("s"));
        }
        if(SharedBag==Stamp)return false;
        SharedBag=MoveTemp(Stamp);
        return true;
    }
    int32 BagWidth=5;
    static constexpr float PocketRowHeight=126.f;
    struct FBagEntry
    {
        J Record;
        int32 Count=1;
    };
    TArray<FBagEntry> PocketItems(AAlderController* C) const
    {
        TArray<FBagEntry> Entries;
        const auto HeldUid=Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        TMap<FString,int32> Stacks;
        for(const auto& V:Array(C->State,TEXT("bag"))){
            const auto Instance=Obj(V);
            const auto Type=Str(Instance,TEXT("item"));
            const bool Pocket=Flag(Instance,TEXT("pocket"));
            if(Type.IsEmpty()||(BagTab==1&&!Pocket)||(BagTab==2&&Pocket))continue;
            // Keep visibly identical items grouped by container. Never merge
            // two bottles, crates or packs that have independent contents.
            if(Stackable(Type)){
                const auto Stack=Type+(Pocket?TEXT("/p"):TEXT("/b"));
                if(const auto* First=Stacks.Find(Stack)){
                    auto& Entry=Entries[*First];
                    ++Entry.Count;
                    if(Str(Instance,TEXT("uid"))==HeldUid)Entry.Record=Instance;
                    continue;
                }
                Stacks.Add(Stack,Entries.Num());
            }
            Entries.Add(FBagEntry{Instance,1});
        }
        return Entries;
    }
    void ShowPocket(int32 Index)
    {
        BagTab=Index;Dirty=true;BagMenu.Reset();
        if(SubScroll)SubScroll->SetScrollOffset(0);
    }
    bool BagShortcut(AAlderController* C,const FKey& K,bool Repeat)
    {
        if(Tennis(C))return false;
        if(K==EKeys::Left||K==EKeys::Right){
            if(!Repeat)ShowPocket((BagTab+(K==EKeys::Left?3:1))%4);
            return true;
        }
        if(K==EKeys::B&&C->InRoom()){
            if(!Repeat)C->ItemAction(TEXT("give"));
            return true;
        }
        if(K==EKeys::G){
            const auto Carry=Child(C->State,TEXT("hand"));
            const auto Uid=Str(Carry,TEXT("uid"));
            if(!Repeat&&!Uid.IsEmpty()&&(Driving(C).IsEmpty()||!Bulky(Str(Carry,TEXT("item")))))
                C->ItemAction(TEXT("drop"),Uid);
            return true;
        }
        const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int32 I=0;I<5;++I)if(K==Numbers[I]){
            if(Repeat)return true;
            const auto Assigned=Quick(C,I);
            const bool Available=Num(Child(C->State,TEXT("inventory")),Assigned)>0;
            if(!Available&&Str(C->State,TEXT("held")).IsEmpty())return true;
            if(StorageScroll)StorageScroll->SetScrollOffset(0);
            BagMenu.Reset();
            C->ItemAction(Available?TEXT("slot"):TEXT("bind"),FString::FromInt(I+1));
            return true;
        }
        if(BagTab==3||(K!=EKeys::Up&&K!=EKeys::Down))return false;
        if(Repeat)return true;
        const auto Items=PocketItems(C);
        if(Items.IsEmpty())return true;
        const auto Held=Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        const int32 Step=K==EKeys::Up?-1:1;
        int32 Index=Step<0?Items.Num()-1:0;
        for(int32 I=0;I<Items.Num();++I)if(Str(Items[I].Record,TEXT("uid"))==Held){
            Index=(I+Step+Items.Num())%Items.Num();
            break;
        }
        if(SubScroll){
            const float Top=SubScroll->GetScrollOffset(),Height=float(SubScroll->GetCachedGeometry().GetLocalSize().Y);
            const float Target=(Index/BagWidth)*PocketRowHeight;
            if(Target<Top)SubScroll->SetScrollOffset(Target);
            else if(Target+PocketRowHeight>Top+Height)SubScroll->SetScrollOffset(Target+PocketRowHeight-Height);
        }
        if(StorageScroll)StorageScroll->SetScrollOffset(0);
        const auto Id=Str(Items[Index].Record,TEXT("uid"));
        BagMenu.Reset();
        if(Id!=Held)C->ItemAction(TEXT("hold"),Id);
        return true;
    }
    // Capacity follows the same units as Things.portions. Tool condition is
    // visual wear, not a second consumable resource.
    float ItemFill(AAlderController* C,const J& Record) const
    {
        const auto Type=Str(Record,TEXT("item"));
        const float Condition=Num(Record,TEXT("condition"),-1);
        if(Condition>=0)return Condition/100.f;
        const float Strength=Num(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("alcohol"));
        const float Capacity=Strength>25?8:Strength>0||Type==TEXT("tarkhun")?4:
            Type==TEXT("shawarma")?3:Type==TEXT("beer_crate")?12:Type==TEXT("cigarettes")?20:0;
        return Capacity>0?FMath::Clamp(Num(Record,TEXT("left"))/Capacity,0.f,1.f):-1.f;
    }
    TSharedRef<SWidget> ItemMeter(float Fraction)
    {
        auto Meter=SNew(SHorizontalBox);
        const auto Color=Fraction<.27f?Copper:Aqua;
        if(Fraction>0)Meter->AddSlot().FillWidth(Fraction)[RuleBar(3,Color)];
        if(Fraction<1)Meter->AddSlot().FillWidth(1-Fraction)[RuleBar(3,Rule)];
        return Meter;
    }
    static void Retrieve(AAlderController* C,const FString& Store,const FString& Id)
    {
        if(Store==TEXT("cabin"))C->ItemAction(TEXT("pickup"),Id);
        else if(!Store.IsEmpty())C->ItemAction(TEXT("take"),Store+TEXT("/")+Id);
    }
    // Drop targets resolve the source at release, leaving the hand unchanged
    // if the transfer fails, e.g. a friend just closed the boot.
    TSharedRef<SWidget> PocketTarget(AAlderController* C,TSharedRef<SWidget> Inner,int32 Index)
    {
        return SNew(SBagDestination).Inner(Inner).Visibility(EVisibility::Visible)
            .MoveItem([this,C,Index](const FPocketDrag& Op){
                if(C->Panel!=TEXT("Bag"))return;
                const FString Cmd=Index==1?TEXT("pocket"):Index==2?TEXT("pack"):TEXT("hold");
                if(!Op.Store.IsEmpty()){
                    if(Index==1||Index==2)
                        C->ItemAction(Cmd,Op.Store+TEXT("/")+Op.Uid);
                    else Retrieve(C,Op.Store,Op.Uid);
                }else if(Index!=0)C->ItemAction(Cmd,Op.Uid);
                BagMenu.Reset();
            });
    }
    TSharedRef<SWidget> PocketTile(AAlderController* C,const FBagEntry& Entry)
    {
        const J Instance=Entry.Record;
        const FString Id=Str(Instance,TEXT("uid")),Type=Str(Instance,TEXT("item"));
        const auto Name=ItemName(C,Type);
        const bool Held=Id==Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        const auto Fill=ItemFill(C,Instance);
        auto Tile=SNew(SOverlay);
        Tile->AddSlot()[SNew(SBorder).BorderImage(White()).Padding(0)
            .BorderBackgroundColor(Held?RGB(130,87,37,132):RGB(47,73,91,92))[SNullWidget::NullWidget]];
        Tile->AddSlot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0,7,0,0)
            [SNew(SThingIcon).TypeId(Type).Side(66)];
        if(Entry.Count>1)Tile->AddSlot().VAlign(VAlign_Top).HAlign(HAlign_Right).Padding(4)
            [Label(FString::Printf(TEXT("×%d"),Entry.Count),11,Paper,true)];
        if(Flag(Instance,TEXT("pocket"))&&BagTab==0)
            Tile->AddSlot().VAlign(VAlign_Top).HAlign(HAlign_Left).Padding(5)
                [Label(TEXT("К"),10,Aqua,true)];
        if(Held)Tile->AddSlot().VAlign(VAlign_Top)[RuleBar(2,Copper)];
        Tile->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(5,73,5,0)
            [Label(Name,11,Held?Copper:Paper,true)];
        if(Fill>=0)Tile->AddSlot().VAlign(VAlign_Bottom).Padding(8,0,8,7)[ItemMeter(Fill)];
        Tile->SetClipping(EWidgetClipping::ClipToBounds);
        auto Cell=SNew(SBagEntry).Uid(Id).Caption(Name).Inner(Tile).Visibility(EVisibility::Visible)
            .Pick([this,C,Id,Held](bool Context){
                if(C->Panel!=TEXT("Bag"))return;
                BagMenu=Context&&BagMenu!=Id?Id:FString();
                if(StorageScroll)StorageScroll->SetScrollOffset(0);
                if(!Held)C->ItemAction(TEXT("hold"),Id);
                Dirty=true;
            });
        const auto Container=Flag(Instance,TEXT("pocket"))?TEXT("Карман"):TEXT("Рюкзак");
        Cell->SetToolTipText(FText::FromString(Name+TEXT("   ·   ")+Container+TEXT("\n")+Remaining(C,Instance)));
        return Cell;
    }
    TSharedRef<SWidget> BagShelf(AAlderController* C)
    {
        auto Shelf=SNew(SVerticalBox);
        auto Nav=SNew(SHorizontalBox);
        const TCHAR* Names[]={TEXT("Всё"),TEXT("Карманы"),TEXT("Рюкзак"),TEXT("Крафт")};
        for(int32 I=0;I<4;++I){
            auto Tab=Button(Names[I],[this,I]{ShowPocket(I);},BagTab==I);
            Nav->AddSlot().FillWidth(I?1.f:.65f).Padding(2,0)[PocketTarget(C,Tab,I==3?0:I)];
        }
        Add(Shelf,Nav,4);
        auto BagItems=SNew(SVerticalBox);
        if(BagTab==3)Craft(C,BagItems);
        else{
            const auto Items=PocketItems(C);
            if(Items.IsEmpty()){
                Add(BagItems,Label(TEXT("Здесь свободно"),19,Paper,true),6);
                Add(BagItems,Label(BagTab?TEXT("Перетащите вещь на название отделения."):
                    TEXT("У гаражей можно подобрать ящик. В «Фасоли» есть еда на дорогу."),13,Muted),3);
            }
            for(int32 I=0;I<Items.Num();I+=BagWidth){
                auto Cells=SNew(SHorizontalBox);
                for(int32 K=0;K<BagWidth;++K){
                    if(Items.IsValidIndex(I+K))
                        Cells->AddSlot().FillWidth(1).Padding(3)[PocketTile(C,Items[I+K])];
                    else Cells->AddSlot().FillWidth(1).Padding(3)[SNullWidget::NullWidget];
                }
                Add(BagItems,SNew(SBox).HeightOverride(PocketRowHeight)[Cells],0);
            }
        }
        auto InventoryScroll=SAssignNew(SubScroll,SScrollBox)+SScrollBox::Slot()[BagItems];
        Shelf->AddSlot().FillHeight(1).Padding(0,5,0,0)[PocketTarget(C,InventoryScroll,BagTab==3?0:BagTab)];
        return Shelf;
    }
    void HandDetails(AAlderController* C,const Column& Details)
    {
        const auto Hand=Child(C->State,TEXT("hand"));
        const FString Id=Str(Hand,TEXT("uid")),Type=Str(Hand,TEXT("item"));
        if(!Id.IsEmpty()){
            const auto Meta=Child(Child(C->Definitions,TEXT("items")),Type);
            const auto Verb=ItemVerb(C,Hand);
            const bool OnFoot=Driving(C).IsEmpty();
            const bool Pocket=Flag(Hand,TEXT("pocket"));
            const bool Expanded=BagMenu==Id;
            auto Heading=SNew(SHorizontalBox);
            Append(Heading,Label(TEXT("В РУКЕ"),12,Copper,true),true);
            Append(Heading,PocketButton(Label(Expanded?TEXT("Esc    Свернуть"):TEXT("ПКМ    Действия"),12,Aqua,true),
                [this,Id,Expanded]{BagMenu=Expanded?FString():Id;Dirty=true;}));
            Add(Details,Heading,2);
            if(!Expanded){
                auto Model=SNew(SObjectTurntable).Controller(C).Visibility(EVisibility::Visible);
                auto Preview=SNew(SOverlay);
                Preview->AddSlot()[SNew(SBagProof).Visibility(EVisibility::HitTestInvisible)];
                if(Model->HasModel()){
                    Preview->AddSlot()[Model];
                    Preview->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(15,13)
                        [Floating(TEXT("ЛКМ    Вращать"),11,Paper,true)];
                }else Preview->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SThingIcon).TypeId(Type).Side(128)];
                Add(Details,SNew(SBox).HeightOverride(193)[PocketTarget(C,Preview,-1)],2);
            }
            Add(Details,Label(ItemName(C,Type),20,Paper,true),3);
            const auto Rest=Remaining(C,Hand);
            if(!Rest.IsEmpty()){
                Add(Details,Label(Rest,13,Copper,true),2);
                const auto Fill=ItemFill(C,Hand);
                if(Fill>=0)Add(Details,ItemMeter(Fill),3);
            }
            if(!Expanded)Add(Details,Label(Str(Meta,TEXT("description")),13,Muted),4);
            auto Main=SNew(SHorizontalBox);
            if(!Verb.IsEmpty())Append(Main,ActionKey(TEXT("E"),Verb,[C,Id]{C->OpenPanel(TEXT("Play"));C->ItemAction(TEXT("use"),Id);},true));
            Append(Main,Button(TEXT("Осмотр"),[C]{C->OpenPanel(TEXT("Inspect"));}));
            Append(Main,Button(TEXT("Убрать"),[C]{C->ItemAction(TEXT("stash"));}));
            Add(Details,Main,5);
            if(Expanded){
                Add(Details,Line(),3);
                auto Action=[&](const FString& Text,const FString& Command){
                    Add(Details,PocketButton(Label(Text,13,Paper,true),[this,C,Command,Id]{
                        BagMenu.Reset();Dirty=true;C->ItemAction(Command,Id);
                    }),1);
                };
                Action(Pocket?TEXT("Переложить в рюкзак"):TEXT("Переложить в карман"),Pocket?TEXT("pack"):TEXT("pocket"));
                if(Type==TEXT("cigarettes"))Action(TEXT("Достать одну сигарету"),TEXT("single"));
                if(OnFoot||(!Riding(C)&&(Type==TEXT("beer_crate")||!Bulky(Type))))
                    Action(OnFoot?TEXT("Поставить рядом"):TEXT("Положить на сиденье"),TEXT("place"));
                if(!OnFoot&&!Riding(C)){
                    if(Num(Meta,TEXT("alcohol"))>0||Type==TEXT("water")||Type==TEXT("tarkhun"))
                        Action(TEXT("В подстаканник"),TEXT("place-cup"));
                    if(Type==TEXT("lamp")||Type==TEXT("cigarettes")||Type==TEXT("lighter")||
                        Type==TEXT("cigarette")||Type==TEXT("camera")||Type==TEXT("speaker"))
                        Action(TEXT("На приборную панель"),TEXT("place-dash"));
                }
                if(OnFoot||!Bulky(Type))Action(OnFoot||Riding(C)?TEXT("G    Бросить"):TEXT("G    В окно"),TEXT("drop"));
            }
        }else{
            Add(Details,SNew(SBox).HeightOverride(140)[SNew(STractDusk)],3);
            Add(Details,Label(TEXT("Руки свободны"),22,Paper,true),6);
            Add(Details,Label(BagTab==3?TEXT("В готовом рецепте активна кнопка «Создать». Вещь сразу окажется в руке."):
                TEXT("Нажмите на вещь, чтобы взять её. Клавиша E выполнит действие, указанное под предметом."),14,Muted),4);
            Add(Details,Line(),8);
            Add(Details,Label(TEXT("Перетащите вещь на «Карманы» или «Рюкзак». У открытого багажника появится ещё одно отделение."),13,Aqua),3);
        }
        if(C->InRoom()){
            Add(Details,ActionKey(TEXT("B"),Id.IsEmpty()?TEXT("Принять вещь"):TEXT("Передать или принять"),[C]{C->ItemAction(TEXT("give"));}),3);
            Add(Details,Label(TEXT("Встаньте рядом или сядьте в одну машину. Друг подтверждает передачу клавишей B."),12,Muted),2);
        }
        if(Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))){
            auto Lit=SNew(SHorizontalBox);
            Append(Lit,Button(TEXT("Стряхнуть пепел"),[C]{C->ItemAction(TEXT("ash"));}),true);
            Append(Lit,Button(TEXT("Потушить"),[C]{C->ItemAction(TEXT("stub"));}),true);
            Add(Details,Lit,4);
        }
    }
    void LockerEntry(AAlderController* C,const Column& List,const J& Record,const FString& Store)
    {
        const auto Id=Str(Record,Store==TEXT("cabin")?TEXT("id"):TEXT("uid"));
        const auto Type=Str(Record,TEXT("item"));
        if(Id.IsEmpty()||Type.IsEmpty())return;
        const auto Name=ItemName(C,Type);
        auto RowContent=SNew(SHorizontalBox);
        Append(RowContent,SNew(SThingIcon).TypeId(Type).Side(43));
        auto Caption=SNew(SVerticalBox);
        Add(Caption,Label(Name,12,Paper,true),1);
        const auto Detail=Remaining(C,Record);
        if(!Detail.IsEmpty())Add(Caption,Label(Detail,11,Muted),1);
        Append(RowContent,Caption,true);
        Append(RowContent,Label(TEXT("‹"),19,Aqua,true));
        auto Pick=SNew(SBagEntry).Uid(Id).Store(Store).Caption(Name).Inner(RowContent)
            .Visibility(EVisibility::Visible).Pick([this,C,Id,Store](bool){
                if(C->Panel!=TEXT("Bag"))return;
                BagMenu.Reset();
                if(StorageScroll)StorageScroll->SetScrollOffset(0);
                Retrieve(C,Store,Id);
            });
        Pick->SetToolTipText(FText::FromString(TEXT("Взять · ")+Name));
        Add(List,Pick,3);
        Add(List,Line(),1);
    }
    TSharedPtr<SWidget> Locker(AAlderController* C)
    {
        const J Player=Child(C->State,TEXT("player"));
        const FString Drive=Driving(C);
        const bool OnFoot=Drive.IsEmpty();
        const auto Carry=Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        auto Contents=SNew(SVerticalBox);
        bool Visible=false;
        for(const auto& V:Array(C->State,TEXT("vehicles"))){
            const auto Car=Obj(V);
            const auto CarId=Str(Car,TEXT("id"));
            const bool Accessible=OnFoot?(Flag(Car,TEXT("trunk"))&&Range(Player,Car)<=4.5f):
                (Drive==CarId&&Flag(Car,TEXT("glove")));
            if(!Accessible)continue;
            Visible=true;
            const auto Store=CarId+(OnFoot?TEXT("/cargo"):TEXT("/glovebox"));
            const auto& Stored=Array(Car,OnFoot?TEXT("cargoData"):TEXT("gloveboxData"));
            const int32 Capacity=OnFoot?24:4;
            auto Group=SNew(SVerticalBox);
            auto TitleLine=SNew(SHorizontalBox);
            Append(TitleLine,Label(OnFoot?TEXT("Багажник"):TEXT("Бардачок"),17,Paper,true),true);
            Append(TitleLine,Label(FString::Printf(TEXT("%d / %d"),Stored.Num(),Capacity),12,Aqua,true));
            Add(Group,TitleLine,3);
            Add(Group,Label(Str(Car,TEXT("name")),12,Muted),3);
            Add(Group,Line(),5);
            if(Stored.Num()<Capacity){
                if(Carry.IsEmpty())Add(Group,Label(TEXT("Перетащите вещь сюда"),12,Aqua),6);
                else Add(Group,Button(OnFoot?TEXT("Убрать в багажник"):TEXT("Убрать в бардачок"),
                    [C,Store,Carry]{C->ItemAction(TEXT("put"),Store+TEXT("/")+Carry);},true),4);
            }else Add(Group,Label(TEXT("Нет места"),12,Copper,true),6);
            for(const auto& Record:Stored)LockerEntry(C,Group,Obj(Record),Store);
            // Give an empty container a generous target without reserving
            // blank space for all 24 slots or concealing the next open car.
            if(Stored.Num()<2)Add(Group,SNew(SBox).HeightOverride(122)[SNullWidget::NullWidget],0);
            auto Drop=SNew(SBagDestination).Inner(Box(Group,RGB(34,58,71,146),FMargin(11,10))).Visibility(EVisibility::Visible)
                .MoveItem([C,Store](const FPocketDrag& Op){
                    if(C->Panel==TEXT("Bag")&&Op.Store.IsEmpty())
                        C->ItemAction(TEXT("put"),Store+TEXT("/")+Op.Uid);
                });
            Add(Contents,Drop,5);
        }
        if(!OnFoot)for(const auto& V:Array(C->State,TEXT("drops"))){
            const auto Loose=Obj(V);
            if(Str(Loose,TEXT("cabin"))!=Drive)continue;
            Visible=true;
            const auto Shelf=Str(Loose,TEXT("shelf"));
            const FString Location=Flag(Loose,TEXT("floor"))?TEXT("На полу"):Shelf==TEXT("cup")?TEXT("В подстаканнике"):
                Shelf==TEXT("dash")?TEXT("На панели"):TEXT("На сиденье");
            Add(Contents,Label(Location,13,Aqua,true),3);
            LockerEntry(C,Contents,Loose,TEXT("cabin"));
        }
        if(!Visible)return {};
        return SAssignNew(LockerScroll,SScrollBox)+SScrollBox::Slot()[Contents];
    }
    TSharedRef<SWidget> Bag(AAlderController* C)
    {
        auto O=SNew(SOverlay);
        O->AddSlot()[SNew(SBackgroundBlur).BlurStrength(3.f).Visibility(EVisibility::HitTestInvisible)[SNullWidget::NullWidget]];
        O->AddSlot()[SNew(SMenuShade).Wide(true).Visibility(EVisibility::HitTestInvisible)];
        auto Page=SNew(SVerticalBox);
        Page->SetTag(TEXT("AlderInventory"));
        auto Head=SNew(SHorizontalBox);
        Append(Head,Floating(TEXT("Инвентарь"),28,Paper,true));
        Append(Head,Label(FString::Printf(TEXT("  /  %d с собой"),Array(C->State,TEXT("bag")).Num()),13,Muted,true),true);
        Append(Head,Label(Conditions(C),13,Aqua,true));
        Append(Head,ActionKey(TEXT("Esc"),TEXT("Закрыть"),[C]{C->Back();}));
        Add(Page,Head,5);
        Add(Page,RuleBar(2,RGB(191,203,199,92)),5);
        if(Tennis(C)){
            Add(Page,Label(TEXT("Чтобы воспользоваться вещами, удерживайте E в игре и завершите партию."),15,Muted),12);
        }else{
            const auto Car=Locker(C);
            BagWidth=Car?3:5;
            auto Columns=SNew(SHorizontalBox);
            Columns->AddSlot().FillWidth(1)[BagShelf(C)];
            if(Car)Columns->AddSlot().AutoWidth().Padding(10,0,0,0)
                [SNew(SBox).WidthOverride(245)[Car.ToSharedRef()]];
            auto Details=SNew(SVerticalBox);
            HandDetails(C,Details);
            Columns->AddSlot().AutoWidth().Padding(18,0,0,0)
                [SNew(SBox).WidthOverride(353)[SAssignNew(StorageScroll,SScrollBox)+SScrollBox::Slot()[Details]]];
            Page->AddSlot().FillHeight(1).Padding(0,4,0,4)[Columns];
            Add(Page,Line(),3);
            auto Tips=SNew(SHorizontalBox);
            Append(Tips,Label(TEXT("БЫСТРЫЙ ДОСТУП"),12,Copper,true));
            Append(Tips,Label(TEXT("   Перетащите вещь на цифру   ·   ПКМ, чтобы очистить слот"),12,Muted));
            Tips->AddSlot().FillWidth(1).VAlign(VAlign_Center).HAlign(HAlign_Right)
                [Label(TEXT("К — карман    ·    ПКМ — действия"),12,Aqua,true)];
            Add(Page,Tips,5);
            auto Slots=SNew(SHorizontalBox);
            for(int32 I=0;I<5;++I)
                Slots->AddSlot().FillWidth(1).Padding(3,0)
                    [Box(SNew(SQuickTarget).Controller(C).Index(I).Visibility(EVisibility::Visible),RGB(43,65,79,141),FMargin(4,4))];
            Add(Page,SNew(SBox).HeightOverride(58)[Slots],2);
            if(!C->Notice.IsEmpty())Add(Page,Label(C->Notice,13,Aqua,true),3);
        }
        // SDPIScaler keeps at least 1080 x 700 logical units on both Retina
        // and 16:9 screens. The two scroll regions remain independent.
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(8)
            [SNew(SBox).WidthOverride(1028).HeightOverride(656)[Page]];
        return O;
    }
