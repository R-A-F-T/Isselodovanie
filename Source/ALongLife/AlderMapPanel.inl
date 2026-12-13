    TSharedPtr<FAtlas> Atlas=MakeShared<FAtlas>();

    void ShowDirectory(AAlderController* C,EPlace Group)
    {
        Atlas->Filter=Group;
        C->OpenPanel(TEXT("Map"));
    }
    void Album(AAlderController* C,const Column& List)
    {
        auto Nav=SNew(SHorizontalBox);
        Append(Nav,Label(TEXT("Фотоальбом"),19,Paper,true),true);
        Append(Nav,Button(TEXT("К телефону"),[this]{Atlas->CloseAlbum();Dirty=true;}));
        Add(List,Nav,5);
        if(Atlas->Photos.IsEmpty()){
            Add(List,Label(TEXT("Здесь появятся ваши фотографии. Нажмите N для снимка или Y для селфи, затем N."),14,Muted),12);
            return;
        }
        if(Atlas->LoadPhoto()){
            Add(List,SNew(SBox).HeightOverride(228)[Box(SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [SNew(SImage).Image(&Atlas->PhotoBrush)],Ink)],6);
            const auto Id=Atlas->PhotoPin();
            if(!Id.IsEmpty()){
                Add(List,Button(TEXT("Маршрут к месту съёмки"),[this,C,Id]{
                    C->SetWaypoint(Id);ShowDirectory(C,EPlace::All);
                },true,!Child(C->State,TEXT("race"))),3);
            }
        }else Add(List,Label(TEXT("Этот снимок не удалось открыть."),14,Muted),8);
        const auto Count=Atlas->Photos.Num();
        auto Page=SNew(SHorizontalBox);
        Append(Page,Button(TEXT("Новее"),[this]{--Atlas->PhotoIndex;Dirty=true;},false,Atlas->PhotoIndex>0));
        Append(Page,Label(FString::Printf(TEXT("    %d / %d"),Atlas->PhotoIndex+1,Count),14,Aqua,true),true);
        Append(Page,Button(TEXT("Старее"),[this]{++Atlas->PhotoIndex;Dirty=true;},false,Atlas->PhotoIndex+1<Count));
        Add(List,Page,7);
        Add(List,Label(Atlas->LoadedPhoto.Left(19).Replace(TEXT("_"),TEXT("   ")),12,Muted),3);
    }
    void Map(AAlderController* C,const Column& List)
    {
        Atlas->Sync(C);
        const bool Racing=bool(Child(C->State,TEXT("race")));
        auto Filters=SNew(SHorizontalBox);
        auto Filter=[&](const TCHAR* Name,EPlace Group){
            Append(Filters,Button(Name,[this,Group]{
                Atlas->Filter=Group;Dirty=true;
                if(SubScroll)SubScroll->SetScrollOffset(0);
            },Atlas->Filter==Group));
        };
        Filter(TEXT("Все"),EPlace::All);
        Filter(TEXT("Досуг"),EPlace::Fun);
        Filter(TEXT("Рыбалка"),EPlace::Lake);
        Filter(TEXT("Магазины и услуги"),EPlace::Service);
        Filter(TEXT("Транспорт"),EPlace::Ride);
        Filter(TEXT("Прогулки"),EPlace::Sights);
        Filter(TEXT("Мои места"),EPlace::Saved);
        Add(List,Filters,5);
        auto Columns=SNew(SHorizontalBox);
        auto MapColumn=SNew(SVerticalBox);
        MapColumn->AddSlot().FillHeight(1)[SNew(SRouteMap).Controller(C).Atlas(Atlas).Mini(false).Visibility(EVisibility::Visible)];
        auto Controls=SNew(SHorizontalBox);
        Append(Controls,Button(TEXT("Где я"),[this]{Atlas->Focus=EMapFocus::Here;Dirty=true;}));
        Append(Controls,Button(TEXT("Весь край"),[this]{Atlas->Focus=EMapFocus::Region;Dirty=true;}));
        Append(Controls,Button(TEXT("Путь"),[this]{Atlas->Focus=EMapFocus::Route;Dirty=true;},false,Atlas->HasGoal));
        Append(Controls,Button(TEXT("К цели"),[this]{Atlas->Focus=EMapFocus::Target;Dirty=true;},false,Atlas->HasGoal));
        Append(Controls,Button(TEXT("Снять"),[C]{C->SetWaypoint(FString());},false,Atlas->HasGoal&&!Racing));
        Add(MapColumn,Controls,4);
        Columns->AddSlot().FillWidth(1.46f).Padding(0,0,12,0)[MapColumn];
        auto Places=SNew(SVerticalBox);
        struct FRow {FAtlasPlace Place;float Distance;};
        TArray<FRow> Directory;
        for(const auto& P:Atlas->Places(C,false))Directory.Add({P,Atlas->PathTo(P,false).metres});
        Directory.StableSort([this](const FRow& A,const FRow& B){
            if(Atlas->Filter==EPlace::All){
                const bool FunA=A.Place.Group==EPlace::Fun,FunB=B.Place.Group==EPlace::Fun;
                if(FunA!=FunB)return FunA;
            }
            return A.Distance<B.Distance;
        });
        const auto& Base=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
        auto Style=[&](FLinearColor Normal){
            FButtonStyle S=Base;
            S.SetNormal(FSlateRoundedBoxBrush(Normal,7.f));
            S.SetHovered(FSlateRoundedBoxBrush(RGB(57,78,78),7.f));
            S.SetPressed(FSlateRoundedBoxBrush(RGB(78,75,58),7.f));
            return S;
        };
        static const FButtonStyle Card=Style(RGB(36,47,50));
        static const FButtonStyle Selected=Style(RGB(84,64,43));
        if(Directory.IsEmpty())Add(Places,Label(TEXT("Пока пусто. Выберите место или поставьте метку правой кнопкой мыши, затем нажмите «Сохранить»."),14,Muted),12);
        for(const auto& RowData:Directory){
            const auto& P=RowData.Place;
            const auto Id=P.Id;
            const bool Active=Atlas->HasGoal&&Atlas->Goal.Id==Id;
            auto Tile=SNew(SHorizontalBox);
            Tile->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,9,0)[SNew(SBox).WidthOverride(92).HeightOverride(74)[SNew(SAtlasCard).Art(P.Art)]];
            auto Copy=SNew(SVerticalBox);
            Add(Copy,Label(P.Title,13,Paper,true),1);
            const auto Detail=DistanceLabel(RowData.Distance)+(Active?TEXT("   ·   маршрут"):Atlas->Saved.Contains(Id)?TEXT("   ·   в моих местах"):TEXT(""));
            Add(Copy,Label(Detail,11,AtlasTint(P.Group),true),1);
            Add(Copy,Label(P.Hint,11,RGB(215,221,214)),1);
            Tile->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Copy];
            Add(Places,SNew(SButton).ButtonStyle(Active?&Selected:&Card).ContentPadding(FMargin(8,7))
                .IsEnabled(!Racing).OnClicked_Lambda([this,C,Id]{
                    C->SetWaypoint(Id);Atlas->Focus=EMapFocus::Route;return FReply::Handled();
                })[Tile],3);
        }
        Columns->AddSlot().FillWidth(1)[SAssignNew(SubScroll,SScrollBox)+SScrollBox::Slot()[Places]];
        Add(List,SNew(SBox).HeightOverride(382)[Columns],2);
        auto Bottom=SNew(SHorizontalBox);
        const auto Current=Atlas->HasGoal?Atlas->Goal.Id:FAtlas::PinAt(AtlasPosition(Child(C->State,TEXT("player"))));
        FString Instruction=Atlas->HasGoal?Atlas->Goal.Title+TEXT("   ·   ")+DistanceLabel(Atlas->Route.metres):
            TEXT("Нажмите на карточку или значок, чтобы проложить маршрут.");
        if(Racing)Instruction=TEXT("Заезд   ·   ")+Instruction;
        Append(Bottom,Label(Instruction,13,Atlas->HasGoal?Copper:Paper,true),true);
        Append(Bottom,Button(Atlas->Saved.Contains(Current)?TEXT("Убрать из моих"):Atlas->HasGoal?TEXT("Сохранить"):TEXT("Запомнить, где я"),
            [this,Current]{Atlas->Bookmark(Current);Dirty=true;},false,!Racing));
        Add(List,Bottom,2);
        Add(List,Label(TEXT("Тяните карту мышью    ·    Колесо меняет масштаб    ·    ПКМ ставит метку    ·    Пунктир ведёт пешком"),11,Muted),2);
    }
