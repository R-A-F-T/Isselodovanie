    void Phone(AAlderController* C,const Column& List)
    {
        if(Atlas->AlbumOpen){Album(C,List);return;}
        const auto Screen=Child(C->State,TEXT("phone"));
        auto Status=SNew(SHorizontalBox);
        Append(Status,Label(Clock(C->State),24,Paper,true),true);
        Append(Status,Label(C->InRoom()?TEXT("LAN"):TEXT("Автономно"),12,Aqua,true));
        Add(List,Status,7);
        auto Travel=SNew(SHorizontalBox);
        Append(Travel,Button(TEXT("Куда поехать"),[this,C]{ShowDirectory(C,EPlace::Fun);},true),true);
        Append(Travel,Button(TEXT("Мои места"),[this,C]{ShowDirectory(C,EPlace::Saved);}),true);
        Add(List,Travel,3);
        auto Camera=SNew(SHorizontalBox);
        Append(Camera,Button(TEXT("Альбом"),[this]{
            Atlas->OpenAlbum();Dirty=true;
            if(Scroll)Scroll->SetScrollOffset(0);
        }),true);
        Append(Camera,Button(TEXT("Общее фото · 5 с"),[C]{C->StartGroupPhoto();}));
        Add(List,Camera,3);
        Add(List,Label(Str(Screen,TEXT("title")),18,Copper,true),5);
        Add(List,Label(Str(Screen,TEXT("sub")),13,Muted),4);
        for(const auto& V:Array(Screen,TEXT("rows"))){
            const auto Action=Obj(V);
            const auto Id=Str(Action,TEXT("id"));
            Add(List,Button(Str(Action,TEXT("label")),[C,Id]{C->Perform(TEXT("phone"),Id);},false,Flag(Action,TEXT("enabled"))),4);
        }
        Add(List,Label(TEXT("N   Фото      Y   Селфи      M   Карта"),12,Aqua,true),9);
    }
    void Inspect(AAlderController* C,const Column& List)
    {
        const auto Hand=Child(C->State,TEXT("hand"));
        const auto Type=Str(Hand,TEXT("item"));
        if(Type.IsEmpty()){
            Add(List,Label(TEXT("Возьмите вещь в руку и нажмите правую кнопку мыши."),16,Muted));
            Add(List,Button(TEXT("Открыть инвентарь"),[C]{C->OpenPanel(TEXT("Bag"));},true));
            return;
        }
        auto Model=SNew(SObjectTurntable).Controller(C).Visibility(EVisibility::Visible);
        auto Stage=SNew(SOverlay);
        if(Model->HasModel())Stage->AddSlot()[Model];
        else Stage->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SThingIcon).TypeId(Type).Side(154)];

        Stage->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(12)
            [Label(Remaining(C,Hand),14,Copper,true)];
        if(Model->HasModel())Stage->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(12)
            [Label(TEXT("ЛКМ + мышь   Вращать"),11,Muted)];
        Add(List,SNew(SBox).HeightOverride(318)[Box(Stage,Ink)],6);
        Add(List,Label(ItemName(C,Type),22,Paper,true),3);
        Add(List,Label(Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("description")),14,Muted),4);
        auto Tools=SNew(SHorizontalBox);
        Append(Tools,Button(TEXT("В инвентарь"),[C]{C->OpenPanel(TEXT("Bag"));}),true);
        const auto Verb=ItemVerb(C,Hand);
        if(!Verb.IsEmpty())Append(Tools,Button(Verb,[C]{C->ItemAction(TEXT("use"));C->Back();},true),true);
        Add(List,Tools,6);
    }
    void Craft(AAlderController* C,const Column& List)
    {
        const auto Inventory=Child(C->State,TEXT("inventory"));
        for(const auto& Value:Array(C->Definitions,TEXT("recipes"))){
            const auto Recipe=Obj(Value);
            const auto Result=Str(Recipe,TEXT("item"));
            bool Ready=Num(Inventory,Result)<99.f;
            auto RecipeRow=SNew(SHorizontalBox);
            auto Caption=SNew(SVerticalBox);
            Add(Caption,Label(ItemName(C,Result),15,Paper,true),1);
            auto Inputs=SNew(SHorizontalBox);
            for(const auto& V:Array(Recipe,TEXT("ingredients"))){
                const auto Ingredient=Obj(V);
                const auto Type=Str(Ingredient,TEXT("item"));
                const int32 Required=int32(Num(Ingredient,TEXT("count"))),Available=int32(Num(Inventory,Type));
                Ready=Ready&&Available>=Required;
                const auto Detail=FString::Printf(TEXT("%s   %d/%d"),*ItemName(C,Type),Available,Required);
                Append(Inputs,Label(Detail,11,Available>=Required?Aqua:Copper),true);
            }
            Add(Caption,Inputs,3);
            Append(RecipeRow,SNew(SThingIcon).TypeId(Result).Side(49));
            Append(RecipeRow,Caption,true);
            Append(RecipeRow,Button(TEXT("Создать"),[C,Result]{C->ItemAction(TEXT("craft"),Result);},Ready,Ready));
            Add(List,Box(RecipeRow,RGB(37,39,42),FMargin(9,7)),3);
        }
        Add(List,Label(TEXT("Рыбу можно пожарить и на мангале во дворе бани."),12,Muted),6);
    }
    TSharedRef<SWidget> Miniature(AAlderController* C,const FString& Type)
    {
        auto Model=SNew(SObjectTurntable).Controller(C).Visibility(EVisibility::Visible);
        if(Model->HasModel())return Model;
        return SNew(SThingIcon).TypeId(Type).Side(68);
    }
    bool Stackable(const FString& Type) const
    {
        return Type==TEXT("berries")||Type==TEXT("mushroom")||Type==TEXT("fur")||Type==TEXT("fish")||
            Type==TEXT("antler")||Type==TEXT("feather")||Type==TEXT("water")||Type==TEXT("coupon");
    }
    TSharedRef<SWidget> ItemCard(AAlderController* C,const J& Instance)
    {
        const auto Id=Str(Instance,TEXT("uid")),Type=Str(Instance,TEXT("item"));
        const bool Equipped=Id==Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        const auto Title=ItemName(C,Type);
        auto Tile=SNew(SVerticalBox);
        auto Head=SNew(SHorizontalBox);
        const FString Left=Remaining(C,Instance);
        const FLinearColor Mark=Equipped?Copper:Aqua;
        const int32 Count=int32(Num(Child(C->State,TEXT("inventory")),Type));
        const auto CountText=Count>1&&Stackable(Type)?FString::Printf(TEXT("× %d"),Count):FString();
        Append(Head,Label(Equipped?FString(TEXT("В РУКЕ")):Left,11,Mark,true),true);
        Append(Head,Label(CountText,11,Muted,true));
        Add(Tile,Head,0);
        auto Icon=SNew(SThingIcon).Controller(C).TypeId(Type).Uid(Id).Caption(Title).Side(78).Visibility(EVisibility::Visible);
        Tile->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Icon];
        Add(Tile,Button(Title,[C,Id]{C->ItemAction(TEXT("hold"),Id);},Equipped),0);
        const auto Color=Equipped?RGB(76,56,35):RGB(39,41,44);
        return SNew(SBox).HeightOverride(150)[Box(Tile,Color,FMargin(8,7))];
    }
    void PocketGrid(AAlderController* C,const Column& List)
    {
        const auto& Items=Array(C->State,TEXT("bag"));
        TArray<J> Show;
        // Only stack identical unopened one-use resources. An opened pack or
        // bottle can always be selected individually by its inventory ID.
        TSet<FString> Shown;
        const FString Held=Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        for(const auto& V:Items){
            const auto Instance=Obj(V);
            const auto Type=Str(Instance,TEXT("item"));
            const auto Metadata=Child(Child(C->Definitions,TEXT("items")),Type);
            const bool Food=Type==TEXT("beer_crate")||Type==TEXT("water")||Type==TEXT("fish")||Type==TEXT("berries")||
                Type==TEXT("mushroom")||Num(Metadata,TEXT("alcohol"))>0.f||!Str(Metadata,TEXT("verb")).IsEmpty();
            if((BagTab==1&&!Food)||(BagTab==2&&Food))continue;
            if(Stackable(Type)){
                if(Shown.Contains(Type))continue;
                Shown.Add(Type);
                if(Str(Child(C->State,TEXT("hand")),TEXT("item"))==Type&&!Held.IsEmpty()){
                    Show.Add(Child(C->State,TEXT("hand")));continue;
                }
            }
            Show.Add(Instance);
        }
        if(Show.IsEmpty())Add(List,Label(TEXT("Пока пусто. Загляните в «Фасоль» или выберите другую вкладку."),14,Muted));
        for(int32 I=0;I<Show.Num();I+=3){
            auto Cards=SNew(SHorizontalBox);
            for(int32 N=0;N<3;N++){
                if(Show.IsValidIndex(I+N))Append(Cards,ItemCard(C,Show[I+N]),true);
                else Append(Cards,SNullWidget::NullWidget,true);
            }
            Add(List,Cards,3);
        }
    }
