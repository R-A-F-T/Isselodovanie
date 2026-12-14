    // The phone's mini-apps live in the regular menu. While the message
    // editor is focused the LAN clock must not rebuild its widget tree.
    FString SMSBody,Recipient;
    int32 LastMessages=-1,LastContacts=-1;
    AlderKeepsakes::Snake Worm;
    double NextSnakeFrame=0.;
    int32 SnakeBest=0;
    class SLiquidCrystal : public SLeafWidget {
    public:
        SLATE_BEGIN_ARGS(SLiquidCrystal) {}
            SLATE_ARGUMENT(FString, Caption)
        SLATE_END_ARGS()
        FString Art;
        void Construct(const FArguments& Args){Art=Args._Caption;}
        virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(314,184);}
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override{
            FAtlasPaint D(G,Out,Layer);
            const bool Game=Art.Len()==252;
            const int32 Cols=Game?21:40,Rows=Game?12:24;
            if(Art.Len()!=Cols*Rows)return Layer;
            D.Rect({0,0},D.Size,Game?RGB(174,184,114):Paper);
            const float DX=(D.Size.X-16.f)/Cols,DY=(D.Size.Y-16.f)/Rows;
            for(int32 I=0;I<Art.Len();++I){
                const int32 V=AlderKeepsakes::Value(Art[I]);
                const auto Tint=Game?(V==3?RGB(27,42,18):V==2?RGB(69,83,36):V?RGB(113,64,32):RGB(164,176,107)):
                    RGB(AlderKeepsakes::Shade(V>>4),AlderKeepsakes::Shade(V>>2),AlderKeepsakes::Shade(V));
                const float Gap=Game?1.f:0.f;
                D.Rect({8.f+DX*(I%Cols),8.f+DY*(I/Cols)},{DX-Gap,DY-Gap},Tint);
            }
            D.Flush();return D.Layer;
        }
    };
    void SnakePanel(const Column& List){
        FString Matrix;
        for(int32 I=0;I<252;++I)
            Matrix.AppendChar(I==Worm.cells[0]?'3':Worm.has(I,Worm.count)?'2':I==Worm.food?'1':'0');
        Add(List,Label(FString::Printf(TEXT("Счёт   %02d          Рекорд   %02d"),Worm.count-3,SnakeBest),16,Paper,true),6);
        Add(List,SNew(SLiquidCrystal).Caption(Matrix),5);
        Add(List,Label(Worm.lost?TEXT("Конец игры. Enter — ещё раз"):TEXT("Стрелки для движения, Enter для паузы"),13,Aqua),5);
        auto Steer=[this](int Step){Worm.turn(Step);};
        auto KeysRow=SNew(SHorizontalBox);
        for(int V:{-1,-21,21,1})
            Append(KeysRow,Button(V==-1?TEXT("←"):V==-21?TEXT("↑"):V==21?TEXT("↓"):TEXT("→"),[Steer,V]{Steer(V);}),true);
        Add(List,KeysRow,5);
        Add(List,Button(Worm.lost?TEXT("Новая игра"):Worm.paused?TEXT("Продолжить"):TEXT("Пауза"),[this]{SnakePause();}),2);
    }
    void SnakePause(){
        if(Worm.lost)Worm=AlderKeepsakes::Snake{};
        Worm.paused=!Worm.paused;Dirty=true;
    }
    void Messages(AAlderController* C,const Column& List){
        const auto Pager=Child(C->State,TEXT("pager"));
        const auto Peers=Array(C->State,TEXT("friends"));
        LastMessages=int32(Num(Pager,TEXT("revision")));
        LastContacts=Peers.Num();
        Add(List,Label(TEXT("SMS    /    112 символов"),13,Aqua,true),3);
        if(Peers.IsEmpty())Add(List,Label(TEXT("Когда друг зайдёт в комнату, здесь появится его номер."),14,Muted),5);
        else{
            bool Available=false;
            for(const auto& V:Peers)if(Recipient==Str(Child(Obj(V),TEXT("player")),TEXT("id")))Available=true;
            if(!Available)Recipient=Str(Child(Obj(Peers[0]),TEXT("player")),TEXT("id"));
            auto FriendsRow=SNew(SHorizontalBox);
            for(const auto& V:Peers){
                const auto Id=Str(Child(Obj(V),TEXT("player")),TEXT("id"));
                Append(FriendsRow,Button(Id,[this,Id]{Recipient=Id;Dirty=true;},Recipient==Id),true);
            }
            Add(List,FriendsRow,4);
            auto Send=[this,C]{
                if(SMSBody.TrimStartAndEnd().IsEmpty())return;
                const auto Answer=C->Perform(TEXT("pager"),TEXT("sms-")+Recipient+TEXT("|")+SMSBody.Left(112));
                if(C->IsGuest()||Flag(Answer,TEXT("ok")))SMSBody.Reset();
                Dirty=true;
            };
            Add(List,SNew(SEditableTextBox).Text(FText::FromString(SMSBody))
                .HintText(FText::FromString(TEXT("Написать другу")))
                .OnTextChanged_Lambda([this](const FText& Value){SMSBody=Value.ToString().Left(112);})
                .OnTextCommitted_Lambda([Send](const FText&,ETextCommit::Type How){if(How==ETextCommit::OnEnter)Send();}),5);
            Add(List,Button(TEXT("Отправить"),Send,true),4);
        }
        Add(List,Button(TEXT("Обновить переписку"),[this,C]{C->Perform(TEXT("pager"),TEXT("read"));Dirty=true;}),3);
        const auto History=Array(Pager,TEXT("log"));
        for(int32 I=History.Num()-1;I>=0;--I){
            const auto Msg=Obj(History[I]);const int32 Minute=int32(Num(Msg,TEXT("hour")));
            Add(List,Line(),3);
            Add(List,Label(FString::Printf(TEXT("%02d:%02d    "),Minute/60,Minute%60)+Str(Msg,TEXT("from"))+TEXT(" → ")+Str(Msg,TEXT("to")),12,Copper),2);
            Add(List,Label(Str(Msg,TEXT("body")),15,Paper),3);
        }
    }
    void Prints(AAlderController* C,const Column& List){
        Add(List,Button(TEXT("Снять через 1,25 с"),[C]{C->SnapPrint();},true),4);
        Add(List,Label(TEXT("Восемь карточек на компанию. В гараже № 17 можно повесить четыре из них на стену."),13,Muted),4);
        const auto Book=Child(C->State,TEXT("album"));
        const auto Cards=Array(Book,TEXT("shots"));
        for(int32 I=Cards.Num()-1;I>=0;--I){
            const auto Card=Obj(Cards[I]);const int32 Serial=int32(Num(Card,TEXT("serial")));
            bool Pinned=false;
            for(const auto& Slot:Array(Book,TEXT("pins")))if(int32(Slot->AsNumber())==Serial)Pinned=true;
            Add(List,SNew(SLiquidCrystal).Caption(Str(Card,TEXT("art"))),4);
            Add(List,Label(FString::Printf(TEXT("№ %d    /    день %d    /    "),Serial,int32(Num(Card,TEXT("day"))))+Str(Card,TEXT("author")),12,Copper),3);
            Add(List,Button(Pinned?TEXT("Снять со стены"):TEXT("На стену гаража"),
                [C,Serial]{C->Perform(TEXT("pager"),TEXT("pin-")+FString::FromInt(Serial));},Pinned),4);
        }
    }
    void Applications(AAlderController* C,const Column& List){
        const auto Pager=Child(C->State,TEXT("pager"));
        auto Apps=SNew(SHorizontalBox);
        const int32 Unread=int32(Num(Pager,TEXT("unread")));
        Append(Apps,Button(Unread?FString::Printf(TEXT("SMS · %d"),Unread):FString(TEXT("SMS")),[C]{
            C->Perform(TEXT("pager"),TEXT("read"));C->OpenPanel(TEXT("Messages"));},Unread>0),true);
        Append(Apps,Button(TEXT("Змейка"),[C]{C->OpenPanel(TEXT("Snake"));}),true);
        Append(Apps,Button(TEXT("Снимки"),[C]{C->OpenPanel(TEXT("Prints"));}),true);
        Add(List,Apps,3);
        const auto Mark=Str(Pager,TEXT("waypoint"));
        if(!Mark.IsEmpty())Add(List,Button(TEXT("По метке штурмана"),[C,Mark]{C->SetWaypoint(Mark);C->OpenPanel(TEXT("Play"));},true),3);
        if(Str(Child(C->State,TEXT("drive")),TEXT("seat"))==TEXT("passenger")&&!C->WaypointId.IsEmpty())
            Add(List,Button(TEXT("Передать маршрут водителю"),[C]{C->Perform(TEXT("pager"),TEXT("mark-")+C->WaypointId);},true),3);
        auto Channels=SNew(SHorizontalBox);
        Append(Channels,Button(Str(Pager,TEXT("channel")),[C]{C->Perform(TEXT("pager"),TEXT("band"));}),true);
        Append(Channels,Button(TEXT("Звонок · ")+Str(Pager,TEXT("melody")),[C]{C->Perform(TEXT("pager"),TEXT("tone"));}),true);
        Add(List,Channels,3);
        if(!Driving(C).IsEmpty())Add(List,Button(TEXT("Сменить волну · ")+Str(Pager,TEXT("wave")),
            [C]{C->Perform(TEXT("pager"),TEXT("wave"));}),3);
    }
