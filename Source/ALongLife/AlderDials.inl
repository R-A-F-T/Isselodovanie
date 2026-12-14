// Instruments, directions and cabin prompts use the same local coordinates as
// the vector atlas. Shadows are drawn beneath the glyphs (not on the world).
struct FDashInk {
    static FSlateFontInfo Face(int32 Height,bool Slant=false)
    {
        return FCoreStyle::GetDefaultFontStyle(Slant?TEXT("BoldItalic"):TEXT("Bold"),Height);
    }
    static FVector2f Measure(const FString& Value,int32 Height,bool Slant=false)
    {
        return FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Face(Height,Slant)));
    }
    static void Write(FAtlasPaint& D,FVector2f Centre,const FString& Value,int32 Height,FLinearColor InkColor,bool Slant=false)
    {
        const auto Corner=Centre-Measure(Value,Height,Slant)*.5f;
        const auto FontInfo=Face(Height,Slant);
        const auto Copy=FText::FromString(Value);
        auto TextAt=[&](FVector2f Pos,FLinearColor Color){
            FSlateDrawElement::MakeText(D.Out,D.Layer,D.G.ToPaintGeometry(FSlateLayoutTransform(Pos)),Copy,FontInfo,ESlateDrawEffect::None,Color);
        };
        TextAt(Corner+FVector2f(1,1.8f),RGB(1,4,10,205));
        TextAt(Corner-FVector2f(.7f,.5f),RGB(1,4,10,107));
        TextAt(Corner,InkColor);
    }
    static void Ring(FAtlasPaint& D,FVector2f Centre,float R,float Width,FLinearColor Tint)
    {
        auto A=Centre+FVector2f(R,0);
        for(int I=1;I<=40;++I){
            const auto B=Centre+D.Unit(I*.15707963f)*R;
            D.Stroke(A,B,Width,Tint);A=B;
        }
    }
    static void Shade(FAtlasPaint& D,FVector2f At,float W,float H)
    {
        // Three concentric ovals keep light type readable on fresh snow.
        for(int I=0;I<3;++I){
            FVector2f P[32];
            for(int Jt=0;Jt<32;++Jt){
                const auto V=D.Unit(Jt*.19634954f);
                P[Jt]=At+FVector2f(W*V.X,H*V.Y)*(1.f-.14f*I);
            }
            D.Fill(P,32,RGB(9,14,21,21+I*5));
        }
    }
};

class SFieldDial : public SLeafWidget
{
    TWeakObjectPtr<AAlderController> Owner;
    bool Climate=false;

    static void Flake(FAtlasPaint& D,FVector2f At,float R,FLinearColor Color)
    {
        for(int I=0;I<6;++I){
            const auto Axis=D.Unit(1.04719755f*I-1.57079633f);
            const auto Cross=FVector2f(-Axis.Y,Axis.X)*(.23f*R);
            D.Stroke(At,At+Axis*R,1.5f,Color);
            for(float Side:{-1.f,1.f})
                D.Stroke(At+Axis*(.52f*R),At+Axis*(.75f*R)+Cross*Side,1.3f,Color);
        }
    }

    static void WeatherIcon(FAtlasPaint& D,const J& State)
    {
        const auto Weather=Str(State,TEXT("weather"));
        const FVector2f M(16.f,18.f);
        if(Weather==TEXT("snow")||Weather==TEXT("blizzard")){
            Flake(D,M,13,Aqua);
            if(Weather==TEXT("blizzard"))for(int I=0;I<3;++I)
                D.Stroke(M+FVector2f(-15,8+I*3),M+FVector2f(-7,8+I*3),1.3f,Paper);
        }
        else if(Weather==TEXT("fog")){
            for(int I=-1;I<=1;++I){
                const float X=I?-1.5f:1.5f;
                D.Stroke(M+FVector2f(X-9,5*I),M+FVector2f(X+9,5*I),2,Aqua);
            }
        }else if(Weather==TEXT("rain")||Weather==TEXT("storm")||Weather==TEXT("overcast")){
            D.Disc(M+FVector2f(-6,-2),4,Paper);
            D.Disc(M+FVector2f(0,-4),6,Paper);
            D.Disc(M+FVector2f(6,-2),4,Paper);
            D.Rect(M-FVector2f(6,2),{12,4},Paper);
            if(Weather==TEXT("overcast"))return;
            if(Weather==TEXT("storm")){
                D.Poly({M+FVector2f(0,3),M+FVector2f(4,3),M+FVector2f(-4,8)},Copper);
                D.Poly({M+FVector2f(-1,6),M+FVector2f(4,6),M+FVector2f(-2,12)},Copper);
            }else for(float X:{-5.f,1.f,7.f})D.Stroke(M+FVector2f(X,4),M+FVector2f(X-2,9),2,Aqua);
        }else if(Num(State,TEXT("hour"))<6.f||Num(State,TEXT("hour"))>=21.f){
            // Crescent between two semicircular profiles, transparent on the inside.
            auto Point=[&](int I,float Depth){
                const auto V=D.Unit(I*.19634954f);
                return M+FVector2f(7*V.X-Depth*V.Y,7*V.X+Depth*V.Y);
            };
            for(int I=0;I<16;++I)D.Poly({Point(I,7),Point(I+1,7),Point(I+1,1),Point(I,1)},Paper);
            D.Disc(M+FVector2f(6,-6),1.6f,Copper);
        }else{
            D.Disc(M,5.5f,Copper);
            for(int I=0;I<8;++I){
                const auto V=D.Unit(.78539816f*I);
                D.Stroke(M+V*7.5f,M+V*11,2,Copper);
            }
        }
    }

    static void Lamps(FAtlasPaint& D,FVector2f M,const J& Car)
    {
        if(Flag(Car,TEXT("blink")))for(float Side:{-1.f,1.f}){
            if(!Flag(Car,TEXT("hazards"))&&Num(Car,TEXT("signal"))*Side<=0)continue;
            const auto At=M+FVector2f(24*Side,0);
            const auto Green=RGB(155,235,194);
            D.Stroke(At-FVector2f(7*Side,0),At+FVector2f(3*Side,0),3,Green);
            D.Poly({At+FVector2f(1*Side,-5),At+FVector2f(8*Side,0),At+FVector2f(1*Side,5)},Green);
        }
        if(!Flag(Car,TEXT("lights")))return;
        D.Stroke(M+FVector2f(-1,-5),M+FVector2f(-1,5),1.6f,Aqua);
        for(int I=0;I<10;++I){
            auto Rim=[&](int Jt){
                const auto V=D.Unit(-1.57079633f+Jt*.31415926f);
                return M+FVector2f(V.X*8-1,V.Y*5);
            };
            D.Stroke(Rim(I),Rim(I+1),1.7f,Aqua);
        }
        for(float Y:{-4.f,0.f,4.f})D.Stroke(M+FVector2f(-9,Y),M+FVector2f(-3,Y),1.6f,Aqua);
    }
public:
    SLATE_BEGIN_ARGS(SFieldDial) : _Controller(nullptr),_Climate(false) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(bool, Climate)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Owner=Args._Controller;
        Climate=Args._Climate;
        SetCanTick(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override{return Climate?FVector2D(226,36):FVector2D(211,108);}
    virtual void Tick(const FGeometry& G,const double Time,const float Delta) override
    {
        SLeafWidget::Tick(G,Time,Delta);
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        auto* C=Owner.Get();
        if(!C)return Layer;
        FAtlasPaint D(G,Out,Layer);
        if(Climate){
            FDashInk::Shade(D,{103,18},102,18);
            WeatherIcon(D,C->State);
            D.Stroke({120,6},{120,30},1.6f,RGB(6,11,16,164));
            D.Stroke({119,6},{119,30},1,Paper);
            D.Flush();
            const auto Temperature=FMath::RoundToInt(Num(C->State,TEXT("temperature")));
            const auto Reading=FString::Printf(TEXT("%d °C"),Temperature);
            FDashInk::Write(D,{74,18},Clock(C->State),19,Paper);
            FDashInk::Write(D,{168,18},Reading,18,Aqua);
            return D.Layer;
        }
        const auto Car=CarFor(C,Driving(C));
        if(!Car)return Layer;
        const bool Cycle=Str(Car,TEXT("model"))==TEXT("bike");
        const float Forward=Num(Car,TEXT("speed")),Lateral=Num(Car,TEXT("slip"));
        // Print road speed even if the body has rotated across the lane.
        const float Speed=FVector2f(Forward,Lateral).Size()*3.6f;
        const auto Digits=FString::FromInt(FMath::RoundToInt(Speed));
        const int32 Size=Speed>=99.5f?33:39;
        const float Rpm=Flag(Car,TEXT("ignition"))?Num(Car,TEXT("rpm")):0.f;
        const float Gauge=FMath::Clamp(Cycle?Speed/40.f:Rpm/7000.f,0.f,1.f);
        const FVector2f Hub(96,107),GearAt(175,76);
        FDashInk::Shade(D,{103,68},103,40);
        auto Axis=[](float T){return FAtlasPaint::Unit(3.274f+T*1.98f);};
        for(int I=0;I<=24;++I){
            const auto V=Axis(float(I)/24.f);
            const float Reach=I%4==0?83.f:87.f;
            const auto A=Hub+V*Reach,B=Hub+V*94.f;
            D.Stroke(A,B,3.8f,RGB(11,15,20,169));
            D.Stroke(A,B,I%4==0?2.3f:1.55f,I>=20&&!Cycle?Copper:Paper);
        }
        for(int I=0;I<48;++I){
            const auto A=Axis(I/48.f),B=Axis((I+1)/48.f);
            if(I<48*Gauge)D.Stroke(Hub+A*78,Hub+B*78,2.4f,Copper);
        }
        Lamps(D,{67,7},Car);
        if(Cycle){
            // A bicycle has no numbered gearbox.
            for(float S:{-1.f,1.f})FDashInk::Ring(D,GearAt+FVector2f(S*8,3),5,1.6f,Paper);
            D.Poly({GearAt-FVector2f(7,-3),GearAt+FVector2f(4,-5),GearAt+FVector2f(1,3)},Aqua);
            D.Stroke(GearAt+FVector2f(4,-5),GearAt+FVector2f(8,3),1.5f,Aqua);
        }else{
            FDashInk::Ring(D,GearAt,18,4,RGB(9,13,16,194));
            FDashInk::Ring(D,GearAt,18,1.8f,Copper);
        }
        const auto Road=Str(Car,TEXT("surface"));
        const bool Ice=Road==TEXT("ice")||Num(Car,TEXT("iceFactor"))>.55f;
        const bool Snow=Road==TEXT("packed")||Road==TEXT("slush")||Road==TEXT("deep")||Num(Car,TEXT("snowBank"))>.15f;
        if(Ice||Snow)Flake(D,{169,31},10,Ice?RGB(105,208,248):Aqua);
        if(Flag(Car,TEXT("braking"))){
            const FVector2f Brake(197,31);
            const auto Red=RGB(255,132,88);
            FDashInk::Ring(D,Brake,7,1.5f,Red);
            D.Stroke(Brake-FVector2f(0,3),Brake+FVector2f(0,1),1.7f,Red);
            D.Disc(Brake+FVector2f(0,3),.9f,Red);
        }
        if(FMath::Abs(Lateral)>2.f){
            const float Shift=FMath::Clamp(Lateral*2.f,-30.f,30.f);
            D.Stroke({64,102},{128,102},1.5f,Muted);
            D.Disc({96+Shift,102},2.9f,Copper);
        }
        D.Flush();
        FDashInk::Write(D,{77,70},Digits,Size,Paper,true);
        FDashInk::Write(D,{131,83},TEXT("км/ч"),12,Paper,true);
        if(!Cycle){
            const int32 Gear=int32(Num(Car,TEXT("gear")));
            const FString Ratio=Gear<0?FString(TEXT("R")):Gear==0?FString(TEXT("N")):FString::FromInt(Gear);
            FDashInk::Write(D,GearAt,Ratio,19,Copper,true);
        }
        return D.Layer;
    }
};

// A small arrow above the map, sharing the same computed turn as the directory.
class SNextJunction : public SLeafWidget
{
    TWeakObjectPtr<AAlderController> Owner;
    TSharedPtr<FAtlas> Atlas;
public:
    SLATE_BEGIN_ARGS(SNextJunction) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(TSharedPtr<FAtlas>, Atlas)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){Owner=Args._Controller;Atlas=Args._Atlas;SetCanTick(true);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(220,43);}
    virtual void Tick(const FGeometry& G,const double T,const float Delta) override
    {
        SLeafWidget::Tick(G,T,Delta);Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        auto* C=Owner.Get();
        if(!C||!Atlas||!C->WorldData)return Layer;
        Atlas->Sync(C);
        if(!Atlas->HasGoal)return Layer;
        using Direction=FAtlas::EDirection;
        const auto Advice=Atlas->Advice(C);
        const auto Arrow=Advice.Arrow;
        const bool Simple=Arrow==Direction::Arrived||Arrow==Direction::Walk||Arrow==Direction::Approach||Arrow==Direction::Back;
        const auto Name=Simple?Atlas->Guidance(C):DistanceLabel(Advice.MetresLeft);
        const int32 FontSize=Simple?13:18;
        FAtlasPaint D(G,Out,Layer);
        const auto M=D.Middle;
        const float Width=FDashInk::Measure(Name,FontSize).X;
        const auto Centre=M-FVector2f(Width*.5f+6.f,0);
        FDashInk::Shade(D,M,Width*.5f+34,20);
        for(int Pass=0;Pass<2;++Pass){
            const auto Tint=Pass?(Arrow==Direction::Arrived?Aqua:Copper):RGB(3,8,11,185);
            const auto At=Centre+(Pass?FVector2f(0):FVector2f(1.5f,2));
            if(Arrow==Direction::Arrived){
                D.Stroke(At-FVector2f(10,0),At+FVector2f(-3,7),4,Tint);
                D.Stroke(At+FVector2f(-3,7),At+FVector2f(10,-8),4,Tint);
            }else if(Arrow==Direction::Left||Arrow==Direction::Right||Arrow==Direction::Back){
                const float S=Arrow==Direction::Left?-1.f:1.f;
                const auto Bend=At+FVector2f(1*S,4);
                const int N=Arrow==Direction::Back?16:8;
                for(int I=0;I<N;++I){
                    auto Arc=[&](int Index){
                        const auto V=D.Unit(Index*.19634954f);
                        return Bend-FVector2f(11*S*V.X,11*V.Y);
                    };
                    D.Stroke(Arc(I),Arc(I+1),5,Tint);
                }
                D.Stroke(At+FVector2f(-10*S,4),At+FVector2f(-10*S,12),5,Tint);
                if(N==16)D.Poly({At+FVector2f(6,3),At+FVector2f(18,3),At+FVector2f(12,12)},Tint);
                else{
                    D.Stroke(At+FVector2f(S,-7),At+FVector2f(7*S,-7),5,Tint);
                    D.Poly({At+FVector2f(6*S,-14),At+FVector2f(16*S,-7),At+FVector2f(6*S,0)},Tint);
                }
            }else{
                if(Arrow==Direction::Forward)D.Stroke(At+FVector2f(0,11),At-FVector2f(0,4),5,Tint);
                else for(int I=0;I<3;++I)D.Disc(At+FVector2f(0,I*6-2),2,Tint);
                D.Poly({At+FVector2f(-7,-3),At+FVector2f(0,-12),At+FVector2f(7,-3)},Tint);
            }
        }
        D.Flush();FDashInk::Write(D,M+FVector2f(21,0),Name,FontSize,Paper);
        return D.Layer;
    }
};

class SCabinLocator : public SLeafWidget
{
    TWeakObjectPtr<AAlderController> Owner;
public:
    SLATE_BEGIN_ARGS(SCabinLocator) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){Owner=Args._Controller;SetCanTick(true);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1.,1.);}
    virtual void Tick(const FGeometry& G,const double T,const float Delta) override
    {
        SLeafWidget::Tick(G,T,Delta);Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* C=Owner.Get();
        if(!C||!C->bCabinHints)return Layer;
        FAtlasPaint D(G,Out,Layer);
        for(const auto& UV:C->CabinMarks){
            if(C->bNearKnob&&(UV-C->KnobUV).SizeSquared()<.00013)continue;
            const FVector2f P(float(UV.X*D.Size.X),float(UV.Y*D.Size.Y));
            D.Disc(P,6.6f,RGB(7,14,18,142),16);
            FDashInk::Ring(D,P,5.3f,1.15f,RGB(235,219,196,192));
            D.Disc(P,1.6f,RGB(244,178,105,234),10);
        }
        if(!C->bNearKnob||C->InteractionHint.IsEmpty()){D.Flush();return D.Layer;}
        const FVector2f At(float(D.Size.X*C->KnobUV.X),float(D.Size.Y*C->KnobUV.Y));
        const auto& Caption=C->InteractionHint;
        const int32 Scale=FDashInk::Measure(Caption,14).X>286?11:14;
        const float Width=FDashInk::Measure(Caption,Scale).X;
        // Don't let the line or label cross the minimap or tachometer.
        const float S=At.X+Width+85.f>D.Size.X-226.f&&At.X-Width>310.f?-1.f:1.f;
        const auto Elbow=At+FVector2f(28*S,32);
        const auto Key=Elbow+FVector2f(28*S,0);
        const auto TitleAt=Key+FVector2f((23+Width*.5f)*S,0);
        FDashInk::Shade(D,TitleAt,Width*.5f+15,19);
        for(int Pass=0;Pass<=1;++Pass){
            const auto Tint=Pass?Paper:RGB(3,7,10,195);
            D.Stroke(At+FVector2f(6*S,7),Elbow,Pass?1.4f:3.6f,Tint);
            D.Stroke(Elbow,Key-FVector2f(15*S,0),Pass?1.4f:3.6f,Tint);
            FDashInk::Ring(D,At,9.f,Pass?1.6f:3.5f,Pass?Copper:Tint);
        }
        D.Disc(Key,15,RGB(11,16,21,225),36);
        FDashInk::Ring(D,Key,14,1.35f,Paper);
        D.Flush();
        FDashInk::Write(D,Key,TEXT("E"),13,Paper);
        FDashInk::Write(D,TitleAt,Caption,Scale,Paper);
        return D.Layer;
    }
};

// An edge-to-edge fade keeps the current world visible behind the type. The
// three stops share a single draw call and do not need render targets.
class SMenuShade : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMenuShade) : _Wide(false) {}
        SLATE_ARGUMENT(bool, Wide)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){bWide=Args._Wide;}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1,1);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        FAtlasPaint D(G,Out,Layer);
        auto Stop=[&](float X,FLinearColor Tint){
            for(float Y:{0.f,D.Size.Y})D.Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
                G.GetAccumulatedRenderTransform(),FVector2f(X,Y),FVector2f(.5f,.5f),Tint.ToFColor(true),FColor::White));
        };
        if(bWide){
            Stop(0,RGB(9,15,23,207));Stop(D.Size.X*.5f,RGB(10,17,26,231));Stop(D.Size.X,RGB(10,17,23,201));
        }else{
            Stop(0,RGB(9,15,24,248));Stop(FMath::Min(402.f,D.Size.X*.48f),RGB(9,15,24,197));Stop(D.Size.X,RGB(9,15,24,0));
        }
        for(int32 I:{0,2,1,1,2,3,2,4,3,3,4,5})D.Indices.Add(SlateIndex(I));
        D.Flush();return D.Layer;
    }
private:
    bool bWide=false;
};

class SHandyFrame : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHandyFrame) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){Source=Args._Controller;SetCanTick(true);}
    virtual void Tick(const FGeometry& G,const double T,const float Delta) override
    {
        SLeafWidget::Tick(G,T,Delta);Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1,1);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        auto* C=Source.Get();
        if(!C||!Flag(C->State,TEXT("vhs")))return Layer;
        FAtlasPaint D(G,Out,Layer);
        const auto Bone=RGB(250,243,216,197);
        for(float SX:{-1.f,1.f})for(float SY:{-1.f,1.f}){
            const auto Edge=D.Middle+FVector2f((D.Middle.X-27)*SX,(D.Middle.Y-23)*SY);
            D.Stroke(Edge,Edge-FVector2f(32*SX,0),2,Bone);
            D.Stroke(Edge,Edge-FVector2f(0,32*SY),2,Bone);
        }
        const bool Writing=Flag(C->State,TEXT("recording"));
        const float Time=Num(C->State,TEXT("elapsed"));
        if(Writing)D.Disc({51.f,49.f},6.f,RGB(252,60,44,Time-FMath::FloorToInt(Time)<.68f?255:83));
        D.Flush();
        const int32 Days=FMath::Max(0,int32(Num(C->State,TEXT("day"),1))-1);
        const bool Snow=Str(C->State,TEXT("season"))==TEXT("winter");
        FDashInk::Write(D,{89,49},Writing?TEXT("REC"):TEXT("STBY"),16,Paper);
        if(Writing)FDashInk::Write(D,{161,49},FString::Printf(TEXT("00:%02d"),int32(Num(C->State,TEXT("clipSeconds")))),14,Paper);
        FDashInk::Write(D,{D.Size.X-92,49},TEXT("MiniDV"),16,Paper,true);
        if(!Writing&&!FScreenshotRequest::IsScreenshotRequested()&&!C->Notice.IsEmpty()&&FDashInk::Measure(C->Notice,11).X<D.Size.X-520)
            FDashInk::Write(D,{D.Middle.X,D.Size.Y-51},C->Notice,11,Paper);
        FDashInk::Write(D,{D.Size.X-141,D.Size.Y-51},FString::Printf(TEXT("%02d.%02d    "),Days%(Snow?31:30)+1,Snow?12:6)+Clock(C->State),17,Copper);
        FDashInk::Write(D,{159,D.Size.Y-51},Writing?TEXT("N   Кадр     F6   Стоп"):TEXT("N   Кадр     F6   Запись"),13,Paper);
        return D.Layer;
    }
private:
    TWeakObjectPtr<AAlderController> Source;
};

// One small atlas batch under the prompts. The reflection belongs to the
// windscreen and remains visible when the driver hides their HUD.
class SWindscreenLight : public SLeafWidget
{
    TWeakObjectPtr<AAlderController> Owner;
public:
    SLATE_BEGIN_ARGS(SWindscreenLight) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){Owner=Args._Controller;SetCanTick(true);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1.,1.);}
    virtual void Tick(const FGeometry& G,const double T,const float Delta) override{
        SLeafWidget::Tick(G,T,Delta);Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* C=Owner.Get();if(!C)return Layer;
        FAtlasPaint D(G,Out,Layer);
        for(const auto& Spot:C->GlassPoints){
            const auto At=FVector2f(float(Spot.X*D.Size.X),float(Spot.Y*D.Size.Y));
            const float Power=FMath::Min(1.f,C->GlassGlare);
            for(int I=1;I<=4;++I){
                const auto Ray=FVector2f(18.f*I*Power,1.3f*I);
                D.Stroke(At-Ray,At+Ray,1.65f,RGB(248,216,178,uint8(Power*(46-9*I))));
                D.Disc(At,(4.f+I*6.f)*Power,RGB(255,215,155,uint8(Power*(26-5*I))),16);
            }
            const auto Smear=FVector2f(4.f,-13.f)*Power;
            D.Stroke(At-Smear,At+Smear,2.f,RGB(255,238,216,uint8(Power*49)));
        }
        if(C->DialReflection>.01f){
            const auto Centre=FVector2f(float(C->DialPosition.X*D.Size.X),float(C->DialPosition.Y*D.Size.Y));
            const float Radius=D.Size.X*.043f;
            const auto TickInk=RGB(247,188,119,uint8(27*C->DialReflection));
            auto Face=[&](float T){return FVector2f(-FMath::Sin(T)*Radius,FMath::Cos(T)*Radius*.38f);};
            for(int I=-8;I<=8;++I){
                const auto N=Face(I*.154f);
                D.Stroke(Centre+N,Centre+N*(I%2?.91f:.8f),1.7f,TickInk);
            }
            D.Stroke(Centre,Centre+Face(C->DialSpeed*2.52f-1.26f)*.84f,1.85f,RGB(238,108,69,uint8(38*C->DialReflection)));
        }
        D.Flush();return D.Layer;
    }
};
