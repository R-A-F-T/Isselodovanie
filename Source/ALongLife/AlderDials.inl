// Fixed-size instruments share the map's vector batch, including at Retina DPI.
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
        const auto M=D.Middle;
        if(Weather==TEXT("snow"))Flake(D,M,11,Aqua);
        else if(Weather==TEXT("fog")){
            for(int I=-1;I<=1;++I){
                const float X=I?-1.5f:1.5f;
                D.Stroke(M+FVector2f(X-9,5*I),M+FVector2f(X+9,5*I),2,Aqua);
            }
        }else if(Weather==TEXT("rain")||Weather==TEXT("storm")){
            D.Disc(M+FVector2f(-6,-2),4,Paper);
            D.Disc(M+FVector2f(0,-4),6,Paper);
            D.Disc(M+FVector2f(6,-2),4,Paper);
            D.Rect(M-FVector2f(6,2),{12,4},Paper);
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

    // Seven-segment glass. Bevel the ends so the gaps stay visible at small sizes.
    static void SpeedDigits(FAtlasPaint& D,FVector2f At,int32 Kmh)
    {
        static constexpr uint8 Segments[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        const int32 Count=Kmh>=100?3:Kmh>=10?2:1;
        if(Kmh==1)At.X-=9; // A single 1 only lights the right edge.
        for(int32 I=0;I<Count;++I,Kmh/=10){
            const auto Origin=At+FVector2f((Count-1-2*I)*14.f,0);
            auto Bar=[&](int Bit,float X,float Y,bool Vertical){
                const auto M=Origin+FVector2f(X,Y);
                const FVector2f Along=Vertical?FVector2f(0,1):FVector2f(1,0);
                const FVector2f Across(-Along.Y*2.15f,Along.X*2.15f);
                const auto End=Along*8.15f,Edge=Along*6.15f;
                D.Poly({M-End,M-Edge-Across,M+Edge-Across,M+End,M+Edge+Across,M-Edge+Across},
                    (Segments[Kmh%10]&(1<<Bit))?Paper:RGB(194,222,215,19));
            };
            Bar(0,0,-18,false);Bar(1,9,-9,true);Bar(2,9,9,true);Bar(3,0,18,false);
            Bar(4,-9,9,true);Bar(5,-9,-9,true);Bar(6,0,0,false);
        }
    }

    static void Lamps(FAtlasPaint& D,FVector2f M,const J& Car)
    {
        const auto Dim=RGB(69,83,86);
        const bool Flash=Flag(Car,TEXT("blink"));
        for(float Side:{-1.f,1.f}){
            const auto At=M+FVector2f(24*Side,0);
            const bool On=Flash&&(Flag(Car,TEXT("hazards"))||Num(Car,TEXT("signal"))*Side>0);
            const auto Tint=On?RGB(130,239,174):Dim;
            D.Stroke(At-FVector2f(7*Side,0),At+FVector2f(3*Side,0),3,Tint);
            D.Poly({At+FVector2f(1*Side,-5),At+FVector2f(8*Side,0),At+FVector2f(1*Side,5)},Tint);
        }
        const auto Beam=Flag(Car,TEXT("lights"))?RGB(125,215,246):Dim;
        D.Stroke(M+FVector2f(-1,-5),M+FVector2f(-1,5),1.6f,Beam);
        for(int I=0;I<10;++I){
            auto Rim=[&](int Jt){
                const auto V=D.Unit(-1.57079633f+Jt*.31415926f);
                return M+FVector2f(V.X*8-1,V.Y*5);
            };
            D.Stroke(Rim(I),Rim(I+1),1.7f,Beam);
        }
        for(float Y:{-4.f,0.f,4.f})D.Stroke(M+FVector2f(-9,Y),M+FVector2f(-3,Y),1.6f,Beam);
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
    virtual FVector2D ComputeDesiredSize(float) const override{return Climate?FVector2D(24,24):FVector2D(198,198);}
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
            WeatherIcon(D,C->State);
            D.Flush();return D.Layer;
        }
        const auto Car=CarFor(C,Driving(C));
        if(!Car)return Layer;
        const auto M=D.Middle;
        const auto Red=RGB(248,112,83);
        const bool Cycle=Str(Car,TEXT("model"))==TEXT("bike");
        const int32 Divisions=Cycle?8:7;
        const float Speed=FMath::Abs(Num(Car,TEXT("speed")))*3.6f;
        const float Rpm=Flag(Car,TEXT("ignition"))?Num(Car,TEXT("rpm")):0.f;
        const float Value=FMath::Clamp(Cycle?Speed/40.f:Rpm/7000.f,0.f,1.f);
        auto Axis=[](float T){return FAtlasPaint::Unit(2.35619449f+T*4.71238898f);};
        D.Disc(M,96,RGB(14,24,29,216),64);
        D.Disc(M,92,RGB(146,177,170),64);
        D.Disc(M,91,RGB(22,29,33),64);
        D.Disc(M,51,RGB(15,21,24),48);
        for(int32 I=0;I<=Divisions*5;++I){
            const auto V=Axis(float(I)/(Divisions*5));
            const bool Major=I%5==0;
            const auto Color=!Cycle&&I>=30?Red:Major?Paper:Aqua;
            D.Stroke(M+V*(Major?71.f:77.f),M+V*82,Major?2.5f:1.3f,Color);
        }
        // Keep the pointer outside the digital window and its numerals.
        for(int I=0;I<72;++I){
            const float Start=I/72.f,End=(I+1)/72.f;
            const auto Tint=!Cycle&&Start>=6.f/7.f?Red:Start<Value?Copper:RGB(57,73,76);
            D.Stroke(M+Axis(Start)*86,M+Axis(End)*86,2.4f,Tint);
        }
        const auto Needle=Axis(Value),Normal=FVector2f(-Needle.Y,Needle.X);
        D.Poly({M+Needle*89,M+Needle*69+Normal*4,M+Needle*69-Normal*4},Copper);
        SpeedDigits(D,M-FVector2f(0,5),FMath::RoundToInt(Speed));
        if(!Cycle)Lamps(D,M-FVector2f(0,38),Car);
        else{
            const auto Bike=M-FVector2f(0,37);
            const auto Color=Flag(Car,TEXT("lights"))?RGB(125,215,246):Aqua;
            for(float Side:{-1.f,1.f}){
                const auto Hub=Bike+FVector2f(10*Side,0);
                D.Disc(Hub,5.5f,Color);D.Disc(Hub,4,Ink);
                D.Stroke(Hub,Bike+FVector2f(5*Side,-8),1.5f,Color);
                D.Stroke(Bike+FVector2f(5*Side,-8),Bike,1.5f,Color);
                D.Stroke(Bike+FVector2f(5*Side,-8),Bike+FVector2f(8*Side,-8),1.5f,Color);
            }
            D.Stroke(Bike-FVector2f(10,0),Bike,1.5f,Color);
            D.Stroke(Bike-FVector2f(4,6),Bike+FVector2f(5,-6),1.5f,Color);
        }
        const auto Road=Str(Car,TEXT("surface"));
        const bool Ice=Road==TEXT("ice")||Num(Car,TEXT("iceFactor"))>.55f;
        const bool Snow=Road==TEXT("packed")||Road==TEXT("slush")||Road==TEXT("deep")||Num(Car,TEXT("snowBank"))>.15f;
        if(Ice||Snow)Flake(D,M+FVector2f(-25,47),9,Ice?RGB(130,217,255):Aqua);
        if(Flag(Car,TEXT("braking"))){
            const auto Brake=M+FVector2f(25,47);
            D.Disc(Brake,7,Red);D.Disc(Brake,5.3f,Ink);
            D.Stroke(Brake-FVector2f(0,3),Brake+FVector2f(0,1),1.7f,Red);
            D.Disc(Brake+FVector2f(0,3),.9f,Red);
        }
        if(FMath::Abs(Num(Car,TEXT("slip")))>2.f){
            const float Shift=FMath::Clamp(Num(Car,TEXT("slip"))*2.f,-18.f,18.f);
            const auto Marker=M+FVector2f(0,Cycle?58.f:63.f);
            D.Stroke(Marker-FVector2f(20,0),Marker+FVector2f(20,0),1.5f,Rule);
            D.Disc(Marker+FVector2f(Shift,0),2.7f,Copper);
        }
        D.Flush();
        auto Print=[&](FVector2f At,const FString& Text,int32 Size,FLinearColor Tint){
            const auto Face=Font(Size,true);
            const FVector2f Extent(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Face));
            FSlateDrawElement::MakeText(Out,D.Layer,G.ToPaintGeometry(FSlateLayoutTransform(At-Extent*.5f)),
                FText::FromString(Text),Face,ESlateDrawEffect::None,Tint);
        };
        for(int32 I=0;I<=Divisions;++I)
            Print(M+Axis(float(I)/Divisions)*60,FString::FromInt(Cycle?I*5:I),10,!Cycle&&I>=6?Red:Paper);
        Print(M+FVector2f(0,26),TEXT("км/ч"),10,Aqua);
        if(Cycle){
            Print(M+FVector2f(0,71),DistanceLabel(Num(Car,TEXT("odometer"))),11,Copper);
        }else{
            const int32 Gear=int32(Num(Car,TEXT("gear")));
            const FString Ratio=Gear<0?FString(TEXT("R")):Gear==0?FString(TEXT("N")):TEXT("D")+FString::FromInt(Gear);
            Print(M+FVector2f(0,47),Ratio,15,Copper);
            Print(M+FVector2f(0,74),FString::Printf(TEXT("%d об/мин"),FMath::RoundToInt(Rpm)),9,Aqua);
        }
        return D.Layer;
    }
};
