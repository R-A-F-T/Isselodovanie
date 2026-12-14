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
        auto Travel=SNew(SHorizontalBox);
        Append(Travel,Button(TEXT("Куда поехать"),[this,C]{ShowDirectory(C,EPlace::Fun);},true),true);
        Append(Travel,Button(TEXT("Мои места"),[this,C]{ShowDirectory(C,EPlace::Saved);}),true);
        Add(List,Travel,3);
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
            if(Id==TEXT("start")||Id==TEXT("finish")||Id==TEXT("join"))return 2;
            if(Id==TEXT("wave")||Id==TEXT("point")||Id==TEXT("dance")||Id==TEXT("clap")||
               Id==TEXT("cheers")||Id==TEXT("slip"))return 3;
            return 1;
        };
        const TCHAR* Groups[]={TEXT("Звонки"),TEXT("Чем заняться"),TEXT("Заезд"),TEXT("Жесты")};
        for(int32 I=0;I<4;++I){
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
    TArray<J> PocketItems(AAlderController* C) const
    {
        TArray<J> Show;
        TSet<FString> Shown;
        const auto Hand=Child(C->State,TEXT("hand"));
        const auto Held=Str(Hand,TEXT("item"));
        for(const auto& V:Array(C->State,TEXT("bag"))){
            const auto Instance=Obj(V);
            const auto Type=Str(Instance,TEXT("item"));
            const auto Metadata=Child(Child(C->Definitions,TEXT("items")),Type);
            const bool Food=Type==TEXT("beer_crate")||Type==TEXT("water")||Type==TEXT("fish")||Type==TEXT("berries")||
                Type==TEXT("mushroom")||Num(Metadata,TEXT("alcohol"))>0.f||
                (Type!=TEXT("folding_grill")&&Type!=TEXT("brush")&&Type!=TEXT("snowball")&&!Str(Metadata,TEXT("verb")).IsEmpty());
            if((BagTab==1&&!Food)||(BagTab==2&&Food))continue;
            // Keep each partly used bottle, crate and pack separately selectable.
            if(Stackable(Type)){
                if(Shown.Contains(Type))continue;
                Shown.Add(Type);
                if(Held==Type){Show.Add(Hand);continue;}
            }
            Show.Add(Instance);
        }
        return Show;
    }
    bool BagShortcut(AAlderController* C,const FKey& K,bool Repeat)
    {
        if(Tennis(C))return false;
        if(K==EKeys::Left||K==EKeys::Right){
            if(Repeat)return true;
            BagTab=(BagTab+(K==EKeys::Left?3:1))%4;
            if(SubScroll)SubScroll->SetScrollOffset(0);
            Dirty=true;return true;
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
        for(int32 I=0;I<Items.Num();++I)if(Str(Items[I],TEXT("uid"))==Held){
            Index=(I+Step+Items.Num())%Items.Num();
            break;
        }
        if(SubScroll){
            const float Top=SubScroll->GetScrollOffset(),Height=float(SubScroll->GetCachedGeometry().GetLocalSize().Y);
            const float Target=Index*PocketRowHeight;
            if(Target<Top)SubScroll->SetScrollOffset(Target);
            else if(Target+PocketRowHeight>Top+Height)SubScroll->SetScrollOffset(Target+PocketRowHeight-Height);
        }
        if(StorageScroll)StorageScroll->SetScrollOffset(0);
        const auto Id=Str(Items[Index],TEXT("uid"));
        if(Id!=Held)C->ItemAction(TEXT("hold"),Id);
        return true;
    }
    void HandDetails(AAlderController* C,const Column& Details)
    {
        const auto Hand=Child(C->State,TEXT("hand"));
        const FString Id=Str(Hand,TEXT("uid")),Type=Str(Hand,TEXT("item"));
        if(!Id.IsEmpty()){
            const auto Detail=Remaining(C,Hand);
            const auto Meta=Child(Child(C->Definitions,TEXT("items")),Type);
            auto Model=SNew(SObjectTurntable).Controller(C).Visibility(EVisibility::Visible);
            auto Preview=SNew(SOverlay);
            if(Model->HasModel())Preview->AddSlot()[Model];
            else Preview->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SThingIcon).TypeId(Type).Side(150)];
            Preview->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(5,6)[Label(TEXT("В РУКЕ"),11,Aqua,true)];
            if(Model->HasModel())Preview->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(6)
                [Label(TEXT("ЛКМ   Вращать"),11,Muted)];
            Add(Details,SNew(SBox).HeightOverride(172)[Preview],0);
            auto Heading=SNew(SHorizontalBox);
            Append(Heading,Label(ItemName(C,Type),19,Paper,true),true);
            if(!Detail.IsEmpty())Append(Heading,Label(Detail,12,Copper,true));
            Add(Details,Heading,2);
            Add(Details,Label(Str(Meta,TEXT("description")),13,Muted),3);
            Add(Details,Line(),6);
            const bool OnFoot=Driving(C).IsEmpty();
            auto Use=SNew(SHorizontalBox);
            const FString Verb=ItemVerb(C,Hand);
            if(!Verb.IsEmpty())Append(Use,ActionKey(TEXT("E"),Verb,[C,Id]{C->OpenPanel(TEXT("Play"));C->ItemAction(TEXT("use"),Id);},true));
            if(OnFoot||!Bulky(Type))Append(Use,ActionKey(TEXT("G"),OnFoot||Riding(C)?TEXT("Бросить"):TEXT("В окно"),
                [C,Id]{C->ItemAction(TEXT("drop"),Id);}));
            Append(Use,Button(TEXT("Осмотр"),[C]{C->OpenPanel(TEXT("Inspect"));}));
            Add(Details,Use,2);
            auto Move=SNew(SHorizontalBox);
            Append(Move,PocketButton(Label(TEXT("Убрать"),12,Aqua,true),[C,Id]{C->ItemAction(TEXT("stash"),Id);}));
            if(OnFoot||(!Riding(C)&&(Type==TEXT("beer_crate")||!Bulky(Type))))Append(Move,PocketButton(Label(OnFoot?TEXT("Поставить"):TEXT("На сиденье"),12,Aqua,true),
                [C,Id]{C->ItemAction(TEXT("place"),Id);}));
            Add(Details,Move,2);
            if(Type==TEXT("cigarettes"))Add(Details,Button(TEXT("Достать одну сигарету"),[C,Id]{C->ItemAction(TEXT("single"),Id);}),3);
        }else{
            Add(Details,SNew(STractDusk),1);
            Add(Details,Label(TEXT("Руки свободны"),18,Paper,true),5);
            Add(Details,Label(BagTab==3?TEXT("Выберите доступный рецепт. Готовая вещь сразу окажется в руке."):
                TEXT("Выберите вещь мышью или стрелками. Нажмите E, чтобы её использовать."),13,Muted),3);
        }
        if(Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))){
            auto Lit=SNew(SHorizontalBox);
            Append(Lit,Button(TEXT("Стряхнуть пепел"),[C]{C->ItemAction(TEXT("ash"));}));
            Append(Lit,Button(TEXT("Потушить"),[C]{C->ItemAction(TEXT("stub"));}));
            Add(Details,Lit,4);
        }
    }
    void StorageDetails(AAlderController* C,const Column& Details)
    {
        const J Player=Child(C->State,TEXT("player"));
        const FString Drive=Driving(C);
        const bool OnFoot=Drive.IsEmpty(),Carry=!Str(C->State,TEXT("held")).IsEmpty();
        bool StorageFound=false;
        for(const auto& V:Array(C->State,TEXT("vehicles"))){
            const J Car=Obj(V);
            const FString CarId=Str(Car,TEXT("id"));
            const bool Accessible=OnFoot?(Flag(Car,TEXT("trunk"))&&Range(Player,Car)<=4.5f):
                (Drive==CarId&&Flag(Car,TEXT("glove")));
            if(!Accessible)continue;
            StorageFound=true;
            const FString Part=OnFoot?TEXT("cargo"):TEXT("glovebox"),Store=CarId+TEXT("/")+Part;
            const auto& Stored=Array(Car,OnFoot?TEXT("cargoData"):TEXT("gloveboxData"));
            const int32 Capacity=OnFoot?24:4;
            const FString Space=FString::Printf(TEXT("%s   %d / %d"),OnFoot?TEXT("Багажник"):TEXT("Бардачок"),Stored.Num(),Capacity);
            Add(Details,Line(),5);
            Add(Details,Label(Space+TEXT("   ·   ")+Str(Car,TEXT("name")),13,Aqua,true),3);
            if(Carry&&Stored.Num()<Capacity)
                Add(Details,Button(OnFoot?TEXT("В багажник"):TEXT("В бардачок"),[C,Store]{C->ItemAction(TEXT("put"),Store);}),3);
            for(const auto& Record:Stored)ItemRow(C,Details,Obj(Record),Store);
        }
        if(!OnFoot)for(const auto& V:Array(C->State,TEXT("drops"))){
            const auto Loose=Obj(V);
            if(Str(Loose,TEXT("cabin"))!=Drive)continue;
            const auto Shelf=Str(Loose,TEXT("shelf"));
            const FString Location=Flag(Loose,TEXT("floor"))?TEXT("На полу"):Shelf==TEXT("cup")?TEXT("В подстаканнике"):
                Shelf==TEXT("dash")?TEXT("На панели"):TEXT("На сиденье");
            Add(Details,Label(Location,13,Aqua,true),3);
            ItemRow(C,Details,Loose,TEXT("cabin"));
        }
        if(!StorageFound&&!Riding(C)){
            Add(Details,Line(),5);
            Add(Details,Label(OnFoot?TEXT("Чтобы переложить вещи, подойдите к открытому багажнику."):
                TEXT("Чтобы переложить вещи, откройте бардачок."),12,Muted),3);
        }
        if(C->InRoom())Add(Details,Label(TEXT("Для передачи вещи в игре встаньте рядом и оба нажмите B."),12,Aqua));
    }
