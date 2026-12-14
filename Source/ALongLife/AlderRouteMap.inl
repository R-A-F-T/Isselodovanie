struct FAtlasView
{
    FVector2f Size,Middle,Centre;
    float Zoom=1,MinZoom=.05f,Radius=0,Cos=1,Sin=0;
    FAtlasView(const FAtlas& Atlas,AAlderController* C,FVector2f Bounds,bool Mini)
        :Size(Bounds),Middle(Bounds*.5f),Centre(AtlasPosition(Child(C->State,TEXT("player"))))
    {
        MinZoom=FMath::Max(.001f,(FMath::Min(Size.X,Size.Y)-28.f)/(2*Atlas.Half));
        if(Mini){
            Radius=FMath::Min(Size.X,Size.Y)*.5f-8.f;
            const float Heading=Num(Child(C->State,TEXT("player")),TEXT("heading"));
            Cos=FMath::Cos(Heading);Sin=FMath::Sin(Heading);
            const auto Car=CarFor(C,Driving(C));
            const float Speed=FVector2f(Num(Car,TEXT("speed")),Num(Car,TEXT("slip"))).Size();
            Zoom=Radius/(66.f+FMath::Clamp(Speed*8.f,0.f,345.f));
        }else if(Atlas.Focus==EMapFocus::Manual){
            Centre=Atlas.Centre;Zoom=FMath::Clamp(Atlas.Zoom,MinZoom,8.f);
        }else if(Atlas.Focus==EMapFocus::Region){
            Centre={0,0};Zoom=MinZoom;
        }else if(Atlas.Focus==EMapFocus::Target&&Atlas.HasGoal){
            Centre=Atlas.Goal.At;Zoom=FMath::Max(.1f,Size.Y/101.f);
        }else if(Atlas.Focus==EMapFocus::Route&&Atlas.HasGoal){
            auto Lo=Centre,Hi=Centre;
            auto Include=[&](FVector2f V){
                Lo.X=FMath::Min(Lo.X,V.X);Lo.Y=FMath::Min(Lo.Y,V.Y);
                Hi.X=FMath::Max(Hi.X,V.X);Hi.Y=FMath::Max(Hi.Y,V.Y);
            };
            for(const auto Pt:Atlas.Route.line)Include(AtlasPoint(Pt));
            Include(Atlas.Goal.At);
            Centre=(Hi+Lo)*.5f;
            Zoom=FMath::Clamp(FMath::Min((Size.X-100.f)/FMath::Max(1.f,Hi.X-Lo.X),
                (Size.Y-92.f)/FMath::Max(1.f,Hi.Y-Lo.Y)),MinZoom,4.2f);
        }else if(Atlas.Focus==EMapFocus::Nearby&&Centre.X>-130&&Centre.X<235&&Centre.Y>-180&&Centre.Y<141){
            // Include the garage yard, leisure centre, beach and aerodrome on
            // the first view. “Где я” always returns to an exact local centre.
            Centre={46,-18};Zoom=FMath::Max(.1f,Size.Y/350.f);
        }else Zoom=FMath::Max(.1f,Size.Y/235.f);
    }
    FVector2f Project(FVector2f Pt) const
    {
        const auto D=(Pt-Centre)*Zoom;
        return Middle+FVector2f(D.X*Cos+D.Y*Sin,D.Y*Cos-D.X*Sin);
    }
    FVector2f Unproject(FVector2f Pt) const // full map is always north-up
    {
        return Centre+(Pt-Middle)*(1.f/Zoom);
    }
};

class SRouteMap : public SLeafWidget
{
    struct FHit {FVector2f Min,Max;FString Id;};
    struct FCaption {FVector2f At;FString Text;int32 Scale;FLinearColor Color;bool Bold;};
    TWeakObjectPtr<AAlderController> Owner;
    TSharedPtr<FAtlas> Atlas;
    bool Mini=false;
    mutable TArray<FHit> Hits;
    FVector2f Pressed{0,0},Anchor{0,0};
    bool Dragging=false;
    FString Hover;
    FString Pick(FVector2f At) const
    {
        for(const auto& H:Hits)
            if(At.X>=H.Min.X&&At.X<=H.Max.X&&At.Y>=H.Min.Y&&At.Y<=H.Max.Y)return H.Id;
        return {};
    }

    void Move(FVector2f Centre,float Zoom)
    {
        Atlas->Focus=EMapFocus::Manual;Atlas->Zoom=Zoom;
        Atlas->Centre={FMath::Clamp(Centre.X,-Atlas->Half,Atlas->Half),FMath::Clamp(Centre.Y,-Atlas->Half,Atlas->Half)};
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void Select(AAlderController* C,const FString& Id)
    {
        if(Id.IsEmpty()||Child(C->State,TEXT("race")))return;
        C->SetWaypoint(Id);Atlas->Focus=EMapFocus::Route;
    }
public:
    SLATE_BEGIN_ARGS(SRouteMap){}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(TSharedPtr<FAtlas>, Atlas)
        SLATE_ARGUMENT(bool, Mini)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Owner=Args._Controller;Atlas=Args._Atlas;Mini=Args._Mini;
        SetClipping(EWidgetClipping::ClipToBounds);
        if(!Mini)SetCursor(EMouseCursor::Crosshairs);
        SetCanTick(Mini);
    }
    virtual void Tick(const FGeometry& G,const double Time,const float Delta) override
    {
        SLeafWidget::Tick(G,Time,Delta);
        if(Mini)Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual FVector2D ComputeDesiredSize(float) const override{return Mini?FVector2D(220,220):FVector2D(514,360);}
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        auto* C=Owner.Get();
        if(Mini||!C||!Atlas)return FReply::Unhandled();
        const FAtlasView View(*Atlas,C,FVector2f(G.GetLocalSize()),false);
        Pressed=FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        Anchor=View.Unproject(Pressed);Dragging=false;
        if(E.GetEffectingButton()==EKeys::RightMouseButton){
            if(FMath::Abs(Anchor.X)<=Atlas->Half&&FMath::Abs(Anchor.Y)<=Atlas->Half)
                Select(C,FAtlas::PinAt(Anchor));
            return FReply::Handled();
        }
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        return FReply::Handled().CaptureMouse(AsShared());
    }
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {
        auto* C=Owner.Get();
        if(!C||!Atlas||Mini)return FReply::Unhandled();
        const FVector2f Pos(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        if(!HasMouseCapture()){
            const auto Id=Pick(Pos);
            if(Id!=Hover){
                Hover=Id;
                FAtlasPlace Place;
                const auto Hint=Atlas->Find(C,Id,Place)?Place.Title+TEXT("\n")+Place.Hint:FString();
                SetToolTipText(FText::FromString(Hint));
            }
            return FReply::Unhandled();
        }
        if((Pos-Pressed).SizeSquared()>16.f)Dragging=true;
        if(Dragging){
            const FAtlasView View(*Atlas,C,FVector2f(G.GetLocalSize()),false);
            Move(Anchor-(Pos-View.Middle)*(1.f/View.Zoom),View.Zoom);
        }
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
    {
        if(!HasMouseCapture()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        const FVector2f At(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        if(!Dragging&&Owner.Get())Select(Owner.Get(),Pick(At));
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& E) override
    {
        auto* C=Owner.Get();
        if(Mini||!C||!Atlas)return FReply::Unhandled();
        const FAtlasView View(*Atlas,C,FVector2f(G.GetLocalSize()),false);
        const FVector2f Here(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        const float Zoom=FMath::Clamp(View.Zoom*FMath::Pow(1.32f,E.GetWheelDelta()),View.MinZoom,8.f);
        Move(View.Unproject(Here)-(Here-View.Middle)*(1.f/Zoom),Zoom);
        return FReply::Handled();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        auto* C=Owner.Get();
        if(!C||!Atlas||!C->WorldData)return Layer;
        Atlas->Sync(C);
        FAtlasPaint D(G,Out,Layer);
        const auto Size=D.Size,Mid=D.Middle;
        if(Size.X<40||Size.Y<40)return Layer;
        const FAtlasView V(*Atlas,C,Size,Mini);
        const float R=V.Radius;
        auto Project=[&](FVector2f Pt){return V.Project(Pt);};
        const bool Winter=Str(C->State,TEXT("season"))==TEXT("winter");
        const bool Navigator=!Mini&&Str(Child(C->State,TEXT("drive")),TEXT("seat"))==TEXT("passenger");
        const auto Ground=Navigator?RGB(151,144,116):RGB(30,40,50),Deep=RGB(12,18,24),
                   Gold=Navigator?RGB(140,46,15):Copper,Sea=Winter?RGB(81,118,144):RGB(45,90,116);
        if(Mini){
            D.Disc(Mid,R+7,RGB(6,10,16,220),64);
            D.Disc(Mid,R+5,Paper,64);
            D.Disc(Mid,R+3.6f,Deep,64);
            D.Disc(Mid,R+1.6f,RGB(223,197,158),64);
            D.Disc(Mid,R+.5f,Ground,64);
            D.RoundClip(R);
        }else{
            D.Rect({0,0},Size,Deep);
            const auto Upper=Project({-Atlas->Half,-Atlas->Half});
            D.Rect(Upper,FVector2f(2*Atlas->Half*V.Zoom),Ground);
            // Metre grid scales with the viewport. It stays fixed to the world while dragging.
            const float Step=V.Zoom<.2f?500.f:V.Zoom<.8f?200.f:V.Zoom<3.f?50.f:20.f;
            for(float M=-FMath::FloorToInt(Atlas->Half/Step)*Step;M<=Atlas->Half;M+=Step){
                D.Stroke(Project({M,-Atlas->Half}),Project({M,Atlas->Half}),.7f,RGB(48,58,72));
                D.Stroke(Project({-Atlas->Half,M}),Project({Atlas->Half,M}),.7f,RGB(48,58,72));
            }
        }
        for(const auto& Lake:Atlas->Water){
            if(!D.Visible(Project(Lake.At),Lake.Half.Size()*V.Zoom+3))continue;
            for(float Rim:{1.6f,0.f}){
                FVector2f Water[56];
                for(int32 I=0;I<56;++I){
                    const auto A=D.Unit(I*(6.2831853f/56));
                    Water[I]=Project(Lake.At+FVector2f(A.X*(Lake.Half.X+Rim/V.Zoom),A.Y*(Lake.Half.Y+Rim/V.Zoom)));
                }
                D.Polygon(Water,56,Rim>0?RGB(79,142,163):Sea);
            }
        }
        if(V.Zoom>.21f)for(const auto& Plot:Atlas->Plots){
            if(!D.Visible(Project(Plot.At),Plot.Half.Size()*V.Zoom))continue;
            const FVector2f X(Plot.Half.X,0),Y(0,Plot.Half.Y);
            const auto A=Project(Plot.At-X-Y),B=Project(Plot.At+X-Y);
            D.Poly({A,B,Project(Plot.At+X+Y),Project(Plot.At-X+Y)},RGB(75,84,93));
            D.Stroke(A,B,1,RGB(101,108,119));
        }
        // Draw all casings first so the centre of a junction stays open.
        for(int32 Pass=0;Pass<2;++Pass)for(const auto& Street:Atlas->Streets){
            const auto A=Project(Street.A),B=Project(Street.B);
            const bool Main=Street.Width>=9;
            const float Width=FMath::Max(Main?3.7f:1.75f,V.Zoom*Street.Width)+(Pass?0.f:2.4f);
            if(!D.SegmentVisible(A,B,Width))continue;
            const auto Tint=!Pass?Deep:Main?RGB(164,166,163):RGB(112,122,131);
            D.Stroke(A,B,Width,Tint);
            if(Width>3){D.Disc(A,Width*.5f,Tint,10);D.Disc(B,Width*.5f,Tint,10);}
        }
        const auto Player=Child(C->State,TEXT("player"));
        const auto Me=Project(AtlasPosition(Player));
        const auto Target=Project(Atlas->Goal.At);
        if(Atlas->HasGoal){
            const auto& Route=Atlas->Route.line;
            auto Dotted=[&](FVector2f A,FVector2f B){
                const auto Diff=B-A;
                const float Length=Diff.Size();
                if(Length<2)return;
                const float Stride=FMath::Max(7.f,Length/450.f);
                for(float S=0;S<Length;S+=Stride)D.Disc(A+Diff*(S/Length),1.85f,Paper,8);
            };
            if(Route.empty())Dotted(Me,Target);
            else{
                for(int32 Pass=0;Pass<2;++Pass)for(int32 I=1;I<int32(Route.size());++I){
                    const auto A=Project(AtlasPoint(Route[I-1])),B=Project(AtlasPoint(Route[I]));
                    if(!D.SegmentVisible(A,B,8))continue;
                    const float Width=Pass?4.6f:7.8f;
                    const auto Tint=Pass?Gold:RGB(35,27,19);
                    D.Stroke(A,B,Width,Tint);D.Disc(B,Width*.5f,Tint,12);
                }
                Dotted(Me,Project(AtlasPoint(Route.front())));
                const auto End=Project(AtlasPoint(Route.back()));
                if((Atlas->Goal.Id==TEXT("banya")||Atlas->Goal.Id.StartsWith(TEXT("estate-")))&&
                    Atlas->Route.walk>3.f){
                    const auto Gate=Project({103,-89.9f});Dotted(End,Gate);Dotted(Gate,Target);
                }else Dotted(End,Target);
            }
        }
        Hits.Reset();
        TArray<FCaption> Captions;
        TArray<FHit> Reserved;
        auto Reserve=[&](FVector2f At,float Radius){Reserved.Add({At-FVector2f(Radius),At+FVector2f(Radius),{}});};
        auto Free=[&](FVector2f A,FVector2f B){
            for(const auto& Q:Reserved)if(Q.Min.X<B.X&&Q.Min.Y<B.Y&&Q.Max.X>A.X&&Q.Max.Y>A.Y)return false;
            return true;
        };
        auto CrossesRoute=[&](FVector2f Min,FVector2f Max){
            if(!Atlas->HasGoal)return false;
            const auto& Line=Atlas->Route.line;
            for(int32 I=1;I<int32(Line.size());++I){
                const auto A=Project(AtlasPoint(Line[I-1])),B=Project(AtlasPoint(Line[I]));
                float Lo=0,Hi=1;
                auto Axis=[&](float A0,float B0,float Lower,float Upper){
                    if(FMath::Abs(B0-A0)<.0001f)return A0>=Lower&&A0<=Upper;
                    const float P=(Lower-A0)/(B0-A0),Q=(Upper-A0)/(B0-A0);
                    Lo=FMath::Max(Lo,FMath::Min(P,Q));Hi=FMath::Min(Hi,FMath::Max(P,Q));
                    return Lo<=Hi;
                };
                if(Axis(A.X,B.X,Min.X-4,Max.X+4)&&Axis(A.Y,B.Y,Min.Y-4,Max.Y+4))return true;
            }
            return false;
        };
        auto Caption=[&](FVector2f At,const FString& Text,const FString& Id,FLinearColor Color,bool Street){
            if(Mini||Text.IsEmpty())return;
            const int32 Scale=Street?9:10;
            const FVector2f TextSize(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font(Scale,!Street)));
            const auto BoxSize=TextSize+FVector2f(10,4);
            for(const float Side:{3.f,1.f,-1.f,0.f,2.f}){
                if(Side==3.f&&!Street)continue;
                const auto Start=Side==3.f?At-BoxSize*.5f:
                    Side==1?At+FVector2f(12,-BoxSize.Y*.5f):
                    Side==-1?At-FVector2f(12+BoxSize.X,BoxSize.Y*.5f):
                    At+FVector2f(-BoxSize.X*.5f,Side==0?12.f:-12.f-BoxSize.Y);
                const auto End=Start+BoxSize;
                if(Start.X<4||Start.Y<4||End.X>Size.X-4||End.Y>Size.Y-4||!Free(Start,End)||CrossesRoute(Start,End))continue;
                D.Rect(Start,BoxSize,Street?RGB(21,46,46,215):RGB(10,28,34,237));
                Reserved.Add({Start,End,Id});
                if(!Id.IsEmpty())Hits.Add({Start,End,Id});
                Captions.Add({Start+FVector2f(5,2),Text,Scale,Color,!Street});
                return;
            }
        };
        Reserve(Me,12);
        if(!Mini){
            Reserved.Add({{0,0},{53,36},{}});
            Reserved.Add({{0,Size.Y-34},{124,Size.Y},{}});
        }
        FVector2f Mark=Target;
        if(Atlas->HasGoal){
            if(Mini&&(Mark-Mid).SizeSquared()>(R-17)*(R-17))Mark=Mid+(Mark-Mid)*((R-17)/(Mark-Mid).Size());
            Reserve(Mark-FVector2f(0,5),13);
        }
        if(!Flag(C->State,TEXT("partyHidden")))for(const auto& Friend:Array(C->State,TEXT("friends"))){
            const auto Peer=Child(Obj(Friend),TEXT("player"));
            if(!Peer||Str(Peer,TEXT("id"))==Str(Player,TEXT("id")))continue;
            const auto At=Project(AtlasPosition(Peer));
            if(!D.Visible(At,-6))continue;
            const bool CallForHelp=Num(Peer,TEXT("sos"))>Num(C->State,TEXT("elapsed"));
            if(CallForHelp){D.Disc(At,11,RGB(245,72,48,170));D.Disc(At,8,Deep);}
            D.Disc(At,6,Deep);D.Disc(At,4,CallForHelp?RGB(255,113,62):RGB(255,122,183));Reserve(At,7);
            Caption(At,CallForHelp?FString(TEXT("SOS")):Str(Peer,TEXT("id")),{},RGB(255,165,204),false);
        }
        // Pick the highest-priority visible icon first. Suppressed markers
        // remain available in the directory. Hidden markers cannot steal clicks.
        TArray<FAtlasPlace> Displayed;
        const bool City=Atlas->Filter==EPlace::All&&V.Zoom>.24f&&V.Zoom<1.6f;
        const float Badge=Mini?6.7f:City?8.f:9.f;
        // En route the navigator shows only the route, friends and the
        // destination. The unpinned map still reveals nearby activities.
        const auto Places=Mini&&Atlas->HasGoal?TArray<FAtlasPlace>():Atlas->Places(C,Mini,R/V.Zoom+1.f);
        for(int32 Pass=0;Pass<3;++Pass)for(const auto& Place:Places){
            const bool Highlight=Place.Group==EPlace::Fun;
            const bool OnIce=Place.WinterActivity();
            const int32 Priority=OnIce?0:Highlight||Place.Art==EArt::Kiosk?1:2;
            if(Priority!=Pass||(Atlas->HasGoal&&Atlas->Goal.Id==Place.Id))continue;
            const auto At=Project(Place.At);
            if((Mini&&Displayed.Num()>=6)||!D.Visible(At,-Badge-2)||!Free(At-FVector2f(Badge),At+FVector2f(Badge)))continue;
            const float Icon=City&&!Highlight&&!Mini?6.5f:Badge;
            if(CrossesRoute(At-FVector2f(Icon),At+FVector2f(Icon)))continue;
            D.Badge(At,Place.Group,Icon,Place.Art);Reserve(At,Icon+2);
            Displayed.Add(Place);
            if(!Mini){
                Hits.Add({At-FVector2f(11),At+FVector2f(11),Place.Id});
            }
        }
        if(Atlas->HasGoal){
            D.Poly({Mark+FVector2f(-7,-5),Mark+FVector2f(7,-5),Mark+FVector2f(0,5)},Aqua);
            D.Disc(Mark-FVector2f(0,8),8,Deep);
            D.Disc(Mark-FVector2f(0,8),6.5f,Aqua);
            D.Disc(Mark-FVector2f(0,8),2.6f,Deep);
            Caption(Mark,Atlas->Goal.Title,Atlas->Goal.Id,Gold,false);
        }
        if(!Mini){
            for(const auto& Place:Displayed){
                if(City&&Place.Group!=EPlace::Fun&&Place.Group!=EPlace::Lake&&Place.Art!=EArt::Kiosk)continue;
                Caption(Project(Place.At),AtlasLabel(Place),Place.Id,Paper,false);
            }
            TSet<FString> Named;
            for(const auto& Street:Atlas->Streets){
                if(Street.Name.IsEmpty()||Named.Contains(Street.Name))continue;
                const auto A=Project(Street.A),B=Project(Street.B);
                if((A-B).SizeSquared()<3000.f)continue;
                const auto At=(A+B)*.5f;
                if(!D.Visible(At,0))continue;
                const int32 Before=Captions.Num();
                Caption(At,Street.Name,{},Aqua,true);
                if(Captions.Num()>Before)Named.Add(Street.Name);
            }
            if(V.Zoom<.27f){
                auto Town=[&](FVector2f At,const TCHAR* Name){
                    Caption(Project(At),Name,{},RGB(187,218,191),true);
                };
                Town({22,-222},TEXT("ТРОИЦК"));
                Town({-1360,285},TEXT("ЕМАНЖЕЛИНСК"));
                Town({-630,-492},TEXT("ЛЕСНАЯ"));
                Town({-850,1180},TEXT("НАГОРНЫЙ"));
                Town({1440,-770},TEXT("БЕРЁЗОВЫЙ"));
            }
        }
        const float H=Mini?0.f:Num(Player,TEXT("heading"));
        const FVector2f Forward(FMath::Sin(H),-FMath::Cos(H)),Right(-Forward.Y,Forward.X);
        for(float S:{1.34f,1.f}){
            const auto Tint=S>1?Deep:Paper;
            for(float Side:{-1.f,1.f})
                D.Poly({Me+Forward*(11*S),Me-Forward*(7*S)+Right*(7*S*Side),Me-Forward*(3*S)},Tint);
        }
        if(Mini){
            D.Radius=0;
            // Tiny north index. The two cream bezels read as one instrument
            // even over white snow and bright sky.
            const auto North=FVector2f(-V.Sin,-V.Cos);
            const auto Edge=Mid+North*R;
            const auto Perp=FVector2f(-North.Y,North.X)*3.f;
            D.Poly({Edge+Perp,Edge-Perp,Edge-North*6.f},Aqua);
        }else{
            D.Disc({22,21},14,Deep);
            Captions.Add({{16,11},TEXT("С"),12,Paper,true});
            const float Scale=V.Zoom<.16f?500:V.Zoom<.4f?200:V.Zoom<.85f?100:V.Zoom<1.6f?50:V.Zoom<3.6f?20:10;
            D.Rect({8,Size.Y-30},{110,26},Deep);
            D.Rect({14,Size.Y-10},{Scale*V.Zoom,2},Paper);
            Captions.Add({{14,Size.Y-29},DistanceLabel(Scale),10,Paper,true});
        }
        D.Flush();
        for(const auto& Label:Captions)
            FSlateDrawElement::MakeText(Out,D.Layer,G.ToPaintGeometry(FSlateLayoutTransform(Label.At)),
                FText::FromString(Label.Text),Font(Label.Scale,Label.Bold),ESlateDrawEffect::None,Label.Color);
        return D.Layer;
    }
};
