#include "AlderUI.h"
#include "AlderController.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace AlderUI
{
using J = TSharedPtr<FJsonObject>;
using Values = TArray<TSharedPtr<FJsonValue>>;

FLinearColor RGB(uint8 R,uint8 G,uint8 B,uint8 A=255)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B,A));
}
const FLinearColor Ink = RGB(15,35,48), PanelInk=RGB(17,41,54,250), Paper=RGB(241,245,233),
    Aqua=RGB(139,222,219), Muted=RGB(173,197,196), Copper=RGB(244,147,94), Rule=RGB(65,102,108);

J Obj(const TSharedPtr<FJsonValue>& V)
{
    return V.IsValid() && V->Type==EJson::Object ? V->AsObject() : nullptr;
}
J Child(const J& O,const FString& K)
{
    const TSharedPtr<FJsonObject>* V=nullptr;
    return O.IsValid() && O->TryGetObjectField(K,V) && V ? *V : nullptr;
}
const Values& Array(const J& O,const FString& K)
{
    static const Values Empty;
    const Values* V=nullptr;
    return O.IsValid() && O->TryGetArrayField(K,V) && V ? *V : Empty;
}
FString Str(const J& O,const FString& K)
{
    FString V;
    if(O.IsValid()) O->TryGetStringField(K,V);
    return V;
}
float Num(const J& O,const FString& K,float Fallback=0.f)
{
    double V=0;
    return O.IsValid() && O->TryGetNumberField(K,V) ? float(V) : Fallback;
}
bool Flag(const J& O,const FString& K)
{
    bool V=false;
    return O.IsValid() && O->TryGetBoolField(K,V) && V;
}
bool Has(const Values& Vals,const FString& Id)
{
    return Vals.ContainsByPredicate([&](const TSharedPtr<FJsonValue>& V){return V.IsValid() && V->Type==EJson::String && V->AsString()==Id;});
}
J ById(const Values& Vals,const FString& Id)
{
    for(const auto& V:Vals)
    {
        const J O=Obj(V);
        if(Str(O,TEXT("id"))==Id && O.IsValid()) return O;
    }
    return {};
}
TArray<J> MapSites(AAlderController* C)
{
    TArray<J> Out;
    if(!C) return Out;
    for(const auto& V:Array(C->WorldData,TEXT("sites")))
    {
        const J P=Obj(V);
        if(!P || Str(P,TEXT("kind"))==TEXT("lore")) continue;
        if(Str(P,TEXT("id"))==TEXT("secret") && (!Flag(C->State,TEXT("secret")) || Flag(C->State,TEXT("secretTaken")))) continue;
        if(Str(P,TEXT("kind"))==TEXT("vehicle")){
            const J Car=ById(Array(C->State,TEXT("vehicles")),Str(P,TEXT("id")));
            if(Car){P->SetNumberField(TEXT("x"),Num(Car,TEXT("x")));P->SetNumberField(TEXT("z"),Num(Car,TEXT("z")));}
        }
        Out.Add(P);
    }
    return Out;
}
J Destination(AAlderController* C)
{
    if(!C) return {};
    return C->WaypointId.IsEmpty() ? Child(C->Objective,TEXT("target")) : ById(Array(C->WorldData,TEXT("sites")),C->WaypointId);
}
FString Clock(const J& S)
{
    const int32 Minutes=FMath::FloorToInt(Num(S,TEXT("hour"))*60.f)%1440;
    return FString::Printf(TEXT("День %d   /   %02d:%02d"), int32(Num(S,TEXT("day"))), Minutes/60,Minutes%60);
}
FString Conditions(AAlderController* C)
{
    return Str(Child(C->Definitions,TEXT("seasons")),Str(C->State,TEXT("season"))) + TEXT("   /   ") +
           Str(Child(C->Definitions,TEXT("weather")),Str(C->State,TEXT("weather")));
}
const FSlateBrush* White(){return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));}
FSlateFontInfo Font(int32 Size,bool Bold){return FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),Size);}
TSharedRef<STextBlock> Label(const FString& S,int32 Size=15,FLinearColor Color=Paper,bool Bold=false)
{
    return SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true);
}
TSharedRef<SWidget> Box(TSharedRef<SWidget> W,FLinearColor Color,FMargin Padding=FMargin(0.f))
{
    return SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Color).Padding(Padding)[W];
}
TSharedRef<SWidget> Line(){return SNew(SBox).HeightOverride(1)[Box(SNullWidget::NullWidget,Rule)];}
TSharedRef<SButton> Button(const FString& Caption,TFunction<void()> Callback,bool Primary=false,bool Enabled=true)
{
    // Solid fills keep labels legible independently of the desktop's default Slate theme.
    auto Palette=[](FLinearColor Normal,FLinearColor Hover,FLinearColor Pressed){
        FButtonStyle Style=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
        Style.SetNormal(FSlateRoundedBoxBrush(Normal,3.f));
        Style.SetHovered(FSlateRoundedBoxBrush(Hover,3.f));
        Style.SetPressed(FSlateRoundedBoxBrush(Pressed,3.f));
        return Style;
    };
    static const FButtonStyle Main=Palette(Copper,RGB(255,176,126),RGB(224,130,79));
    static const FButtonStyle Secondary=Palette(RGB(42,78,88),RGB(53,99,108),RGB(30,59,68));
    return SNew(SButton).ButtonStyle(Primary ? &Main : &Secondary).IsEnabled(Enabled).ContentPadding(FMargin(13,8))
        .OnClicked_Lambda([Callback=MoveTemp(Callback)](){Callback();return FReply::Handled();})
        [Label(Caption,15,Primary ? Ink : Paper,true)];
}
void Add(const TSharedRef<SVerticalBox>& List,TSharedRef<SWidget> W,float Pad=5)
{
    List->AddSlot().AutoHeight().Padding(0,Pad,0,Pad)[W];
}
void Row(const TSharedRef<SVerticalBox>& List,const FString& Name,const FString& Details,TSharedPtr<SWidget> Action={})
{
    auto Text=SNew(SVerticalBox);
    Add(Text,Label(Name,17,Paper,true),1);
    if(!Details.IsEmpty()) Add(Text,Label(Details,14,Muted),2);
    auto R=SNew(SHorizontalBox);
    R->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(0,0,13,0)[Text];
    if(Action.IsValid()) R->AddSlot().AutoWidth().VAlign(VAlign_Center)[Action.ToSharedRef()];
    Add(List,R,8);Add(List,Line(),0);
}

// A schematic drawn from the generated valley, never a pre-rendered texture. Map and world share coordinates.
class SValleyMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SValleyMap) {} SLATE_ARGUMENT(AAlderController*, Controller) SLATE_END_ARGS()
    void Construct(const FArguments& Args){Owner=Args._Controller;SetCursor(EMouseCursor::Crosshairs);}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(640,350);}
    static FVector2f MapPoint(const FVector2f& Size,float X,float Z,float Extent)
    {
        const float Zoom=FMath::Min((Size.X-38.f)/2.f,(Size.Y-32.f)*.64f) / FMath::Max(1.f,Extent);
        return FVector2f(Size.X*.5f+X*Zoom, Size.Y*.5f+Z*Zoom*.78f);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        auto* C=Owner.Get();
        if(!C || E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        const FVector2f Size(G.GetLocalSize()), Here(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        const float Half=Num(C->WorldData,TEXT("halfSize"),135);
        float NearestSq=17.f*17.f;J Hit;
        for(const auto& P:MapSites(C)){
            const float Dist=(MapPoint(Size,Num(P,TEXT("x")),Num(P,TEXT("z")),Half)-Here).SizeSquared();
            if(Dist<NearestSq){NearestSq=Dist;Hit=P;}
        }
        if(Hit) C->SetWaypoint(Str(Hit,TEXT("id")));
        return FReply::Handled();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        AAlderController* C=Owner.Get();if(!C)return Layer;
        const FVector2f Size(G.GetLocalSize());
        const float Half=Num(C->WorldData,TEXT("halfSize"),135);
        auto P=[&](float X,float Z){return MapPoint(Size,X,Z,Half);};
        auto Path=[&](int32 Z,TArray<FVector2f> Points,FLinearColor Col,float W=1.f){
            FSlateDrawElement::MakeLines(Out,Layer+Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Col,true,W);
        };
        auto Rect=[&](int32 Z,FVector2f At,FVector2f Sz,FLinearColor Col){
            FSlateDrawElement::MakeBox(Out,Layer+Z,G.ToPaintGeometry(Sz,FSlateLayoutTransform(At)),White(),ESlateDrawEffect::None,Col);
        };
        Rect(0,{0,0},Size,RGB(24,56,66));
        for(int32 I=-150;I<=150;I+=15){
            const auto X=P(I,0).X, Y=P(0,I).Y;
            if(X>0 && X<Size.X)Path(1,{{X,0},{X,Size.Y}},RGB(46,80,87));
            if(Y>0 && Y<Size.Y)Path(1,{{0,Y},{Size.X,Y}},RGB(46,80,87));
        }
        for(const auto& V:Array(C->WorldData,TEXT("lakes"))){
            const J Lake=Obj(V);const float X=Num(Lake,TEXT("x")),Z=Num(Lake,TEXT("z")),Rx=Num(Lake,TEXT("rx")),Rz=Num(Lake,TEXT("rz"));
            for(int32 I=-24;I<=24;++I){
                const float T=I/24.f,D=Rx*FMath::Sqrt(FMath::Max(0.f,1.f-T*T));
                Path(2,{P(X-D,Z+Rz*T),P(X+D,Z+Rz*T)},RGB(52,134,148),2);
            }
        }
        for(const auto& V:Array(C->WorldData,TEXT("roads"))){
            const J R=Obj(V);Path(3,{P(Num(R,TEXT("x1")),Num(R,TEXT("z1"))),P(Num(R,TEXT("x2")),Num(R,TEXT("z2")))},RGB(148,162,150),2);
        }
        for(const auto& V:Array(C->WorldData,TEXT("obstacles"))){
            const J R=Obj(V);const auto At=P(Num(R,TEXT("x"))-Num(R,TEXT("w"))*.5f,Num(R,TEXT("z"))-Num(R,TEXT("d"))*.5f);
            Rect(4,At,P(Num(R,TEXT("w")),Num(R,TEXT("d")))-P(0,0),RGB(121,132,121));
        }
        for(const auto& S:MapSites(C)){
            const auto Q=P(Num(S,TEXT("x")),Num(S,TEXT("z")));
            const bool Res=Str(S,TEXT("kind"))==TEXT("resource");const float R=Res?2.3f:3.3f;
            Rect(5,Q-FVector2f(R),FVector2f(2*R),Res?Muted:Paper);
        }
        const J Mark=Destination(C);
        if(Mark){
            const auto Q=P(Num(Mark,TEXT("x")),Num(Mark,TEXT("z")));
            Path(6,{Q+FVector2f(0,-8),Q+FVector2f(8,0),Q+FVector2f(0,8),Q+FVector2f(-8,0),Q+FVector2f(0,-8)},Copper,2.4f);
        }
        const J Player=Child(C->State,TEXT("player"));const auto At=P(Num(Player,TEXT("x")),Num(Player,TEXT("z")));
        const float H=Num(Player,TEXT("heading"));const FVector2f F(FMath::Sin(H),-FMath::Cos(H)),R(-F.Y,F.X);
        Path(7,{At+F*10,At-F*5+R*5,At-F*3,At-F*5-R*5,At+F*10},Aqua,2.4f);
        FSlateDrawElement::MakeText(Out,Layer+7,G.ToPaintGeometry(FSlateLayoutTransform(FVector2f(10,6))),FText::FromString(TEXT("С ↑")),Font(13,true),ESlateDrawEffect::None,Paper);
        return Layer+7;
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
};

class SAlderShell : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAlderShell) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(UTexture2D*, Art)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Owner=Args._Controller;
        if(UTexture2D* T=Args._Art){
            Cover.SetResourceObject(T);
            Cover.SetImageSize(FVector2f(T->GetSizeX(),T->GetSizeY()));
            Cover.DrawAs=ESlateBrushDrawType::Image;
        }
        ChildSlot[SNew(SDPIScaler).DPIScale_Lambda([this]{
            const FVector2f Size(GetCachedGeometry().GetLocalSize());
            if(Size.X<1 || Size.Y<1)return 1.f;
            return FMath::Clamp(FMath::Min(Size.X/1040.f,Size.Y/680.f),.38f,1.65f);
        })[SAssignNew(Host,SOverlay)]];
        SetCanTick(true);
    }
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        auto* C=Owner.Get();
        if(!C || C->Panel==TEXT("Play"))return FReply::Unhandled();
        const FKey K=Event.GetKey();
        if(K==EKeys::Escape){if(!Event.IsRepeat())C->Back();return FReply::Handled();}
        if(!C->bPlayingSession || C->Panel==TEXT("Lost") || C->Panel==TEXT("Restart") ||
           C->Panel==TEXT("Settled") || C->Panel==TEXT("Title") || C->Panel==TEXT("Guide"))return FReply::Unhandled();
        FName P=NAME_None;
        if(K==EKeys::I)P=TEXT("Bag");
        else if(K==EKeys::M)P=TEXT("Map");
        else if(K==EKeys::K)P=TEXT("Skills");
        else if(K==EKeys::J)P=TEXT("Journal");
        if(P.IsNone())return FReply::Unhandled();
        if(!Event.IsRepeat()){
            if(C->Panel==P)C->Back();else C->OpenPanel(P);
        }
        return FReply::Handled();
    }
    virtual void Tick(const FGeometry& G,const double Time,const float Delta) override
    {
        SCompoundWidget::Tick(G,Time,Delta);
        AAlderController* C=Owner.Get();
        if(!C || !Host.IsValid())return;
        if(C->Panel!=LastPanel){
            LastPanel=C->Panel;
            Page=LastPanel==TEXT("Bag") && ShowCraft ? TEXT("craft") : TEXT("");
            if(LastPanel==TEXT("Bag"))ShowCraft=false;
            Report.Empty();Rebuild();
            if(LastPanel!=TEXT("Play"))FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
        } else if(LastPanel!=TEXT("Play") && C->Revision!=SeenRevision){
            Rebuild();
        }
    }

private:
    TWeakObjectPtr<AAlderController> Owner;
    TSharedPtr<SOverlay> Host;
    TSharedPtr<SScrollBox> Scroll;
    FSlateBrush Cover;
    FName LastPanel=NAME_None;
    int32 SeenRevision=-1, NoteIndex=-1;
    FString Page, Report;
    bool ShowCraft=false;

    void Rebuild(bool PreserveScroll=false)
    {
        auto* C=Owner.Get();
        if(!C || !Host)return;
        const float Offset=(PreserveScroll && Scroll.IsValid()) ? Scroll->GetScrollOffset() : 0.f;
        SeenRevision=C->Revision;Host->ClearChildren();Scroll.Reset();
        if(C->Panel==TEXT("Play"))Host->AddSlot()[Field(C)];
        else if(C->Panel==TEXT("Title"))Host->AddSlot()[Title(C)];
        else Host->AddSlot()[Sheet(C)];
        if(Scroll.IsValid() && Offset>0)Scroll->SetScrollOffset(Offset);
    }
    void SwitchPage(const FString& Next)
    {
        Page=Next;Report.Empty();Rebuild();
    }
    void Act(const FString& Kind,const FString& Id)
    {
        auto* C=Owner.Get();if(!C)return;
        const J R=C->Perform(Kind,Id);
        Report=Str(R,TEXT("message"));
        if(Flag(R,TEXT("ok")) && Kind==TEXT("interact") && C->Panel!=TEXT("Lost") && C->Panel!=TEXT("Settled")){
            if(R->HasTypedField<EJson::Number>(TEXT("noteIndex"))){
                NoteIndex=int32(Num(R,TEXT("noteIndex")));C->OpenPanel(TEXT("Note"));
            }else if(Id==TEXT("table")){
                ShowCraft=true;C->OpenPanel(TEXT("Bag"));
            }else if(C->Panel==TEXT("Actions")){
                C->Back();
            }
        }
        if(C->Panel==LastPanel)Rebuild(true);
    }
    TSharedRef<SWidget> Title(AAlderController* C)
    {
        auto Scene=SNew(SOverlay);
        if(Cover.GetResourceObject()){
            Scene->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)
                [SNew(SImage).Image(&Cover).Visibility(EVisibility::HitTestInvisible)]];
        }
        auto Content=SNew(SVerticalBox);
        Content->AddSlot().AutoHeight()[Label(TEXT("ГДЕ-ТО НА УРАЛЕ   /   СВОБОДНАЯ ИГРА"),13,Aqua,true)];
        Content->AddSlot().AutoHeight().Padding(0,14)[Line()];
        Content->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
        Add(Content,Label(TEXT("A LONG\nLIFE"),68,Paper,true),0);
        Add(Content,Label(TEXT("Семёрка у старта. Магазин, гараж, баня и дороги — выбирай, чем заняться."),19,Muted),11);
        auto Start=[C]{C->StartLife(false);};
        if(C->bCanResume){
            Add(Content,Button(TEXT("Продолжить жизнь"),[C]{C->StartLife(true);},true,C->bRulesReady),3);
            Add(Content,Button(TEXT("Новая жизнь"),[C]{C->OpenPanel(TEXT("Restart"));},false,C->bRulesReady),3);
        }else{
            auto EnterValley=Button(TEXT("Войти в долину"),Start,true,C->bRulesReady);
            EnterValley->SetTag(TEXT("AlderEnterValley"));
            Add(Content,EnterValley,3);
        }
        auto Tools=SNew(SHorizontalBox);
        Tools->AddSlot().AutoWidth().Padding(0,0,6,0)[Button(TEXT("Управление"),[C]{C->OpenPanel(TEXT("Guide"));})];
        Tools->AddSlot().AutoWidth()[Button(C->bSoundOn?TEXT("Звук включён"):TEXT("Звук выключен"),[this,C]{C->ToggleSound();Rebuild();})];
        Add(Content,Tools,6);
        Add(Content,Button(TEXT("Добавить MP3 для радио"),[C]{C->ImportMusic();}),3);
        if(!C->ErrorText.IsEmpty())Add(Content,Label(C->ErrorText,13,Copper),4);
        Content->AddSlot().FillHeight(.7f)[SNullWidget::NullWidget];
        Add(Content,Line(),7);Add(Content,Label(TEXT("1 сутки  /  7 минут      •      4 сезона"),13,Aqua,true));
        Add(Content,Label(TEXT("Автомобили: Aslan, LePoint_BAT / CC BY 4.0"),11,Muted));
        Scene->AddSlot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(447)
            [Box(Content,RGB(12,33,45,237),FMargin(34,28))]];
        return Scene;
    }
    FString RouteInfo(AAlderController* C) const
    {
        const J T=Destination(C), Player=Child(C->State,TEXT("player"));
        if(!T || !Player)return {};
        const float X=Num(T,TEXT("x"))-Num(Player,TEXT("x")),Z=Num(T,TEXT("z"))-Num(Player,TEXT("z"));
        const float Relative=FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(X,-Z)-Num(Player,TEXT("heading"))));
        FString Bearing=FMath::Abs(Relative)<18 ? TEXT("прямо") : (FMath::Abs(Relative)>146?TEXT("позади"):(Relative>0?TEXT("правее"):TEXT("левее")));
        return FString::Printf(TEXT("%s   •   %d м   /   %s"),*Str(T,TEXT("name")),FMath::RoundToInt(FMath::Sqrt(X*X+Z*Z)),*Bearing);
    }
    TSharedRef<STextBlock> Live(TFunction<FString()> Fn,int32 Size,FLinearColor Color,bool Bold=false)
    {
        return SNew(STextBlock).Text_Lambda([Fn=MoveTemp(Fn)]{return FText::FromString(Fn());})
            .Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true);
    }
    TSharedRef<SWidget> Field(AAlderController* C)
    {
        auto O=SNew(SOverlay).Visibility(EVisibility::HitTestInvisible);
        auto Objective=SNew(SVerticalBox);
        Add(Objective,Live([C]{return C->WaypointId.IsEmpty()?Str(C->Objective,TEXT("title")):FString(TEXT("Отметка на карте"));},19,Paper,true),1);
        Add(Objective,Live([C]{return Str(C->Objective,TEXT("text"));},14,Muted),1);
        Add(Objective,Live([this,C]{return RouteInfo(C);},13,Aqua,true),3);
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18)[SNew(SBox).WidthOverride(357)
            .Visibility_Lambda([C]{return C->WaypointId.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible;})
            [Box(Objective,RGB(11,32,45,218),FMargin(13,9))]];
        auto Bearing=Live([C]{
            const float Yaw=FMath::Fmod(FMath::RadiansToDegrees(Num(Child(C->State,TEXT("player")),TEXT("heading")))+360.f,360.f);
            const TCHAR* Sectors[]={TEXT("С"),TEXT("СВ"),TEXT("В"),TEXT("ЮВ"),TEXT("Ю"),TEXT("ЮЗ"),TEXT("З"),TEXT("СЗ")};
            return FString::Printf(TEXT("%s   /   %03d°"),Sectors[FMath::RoundToInt(Yaw/45.f)%8],FMath::RoundToInt(Yaw)%360);
        },16,Aqua,true);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(18)[Box(Bearing,RGB(11,32,45,218),FMargin(13,6))];
        auto Date=SNew(SVerticalBox);
        Add(Date,Live([C]{return Clock(C->State);},17,Paper,true),1);
        Add(Date,Live([C]{return Conditions(C);},14,Aqua),1);
        O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(18)[Box(Date,RGB(11,32,45,218),FMargin(13,9))];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(3).HeightOverride(3)[Box(SNullWidget::NullWidget,Paper)]];
        auto Readings=SNew(SHorizontalBox);
        const TCHAR* Keys[]={TEXT("health"),TEXT("food"),TEXT("water"),TEXT("warmth"),TEXT("stamina"),TEXT("intoxication")};
        const TCHAR* Names[]={TEXT("Здоровье"),TEXT("Сытость"),TEXT("Вода"),TEXT("Тепло"),TEXT("Силы"),TEXT("Опьянение")};
        const FLinearColor Tints[]={Copper,RGB(204,187,115),Aqua,RGB(244,181,125),RGB(170,207,146),RGB(205,116,194)};
        for(int32 I=0;I<6;I++){
            const FString Id=Keys[I],Name=Names[I];
            auto Gauge=SNew(SVerticalBox);
            Add(Gauge,Label(Name,12,Muted),0);
            Add(Gauge,Live([C,Id]{return FString::FromInt(FMath::CeilToInt(Num(Child(C->State,TEXT("stats")),Id)));},16,Paper,true),0);
            auto P=SNew(SProgressBar).Percent_Lambda([C,Id]()->TOptional<float>{return Num(Child(C->State,TEXT("stats")),Id)/100.f;})
                .FillColorAndOpacity(Tints[I]);
            Gauge->AddSlot().AutoHeight().Padding(0,4,0,0)[SNew(SBox).HeightOverride(4)[P]];
            Readings->AddSlot().AutoWidth().Padding(0,0,I==5?0:10,0)[SNew(SBox).WidthOverride(72)[Gauge]];
        }
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18)[Box(Readings,RGB(11,32,45,218),FMargin(12,10))];
        O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(18)
            [Box(Live([C]{return Str(Child(C->State,TEXT("drive")),TEXT("id")).IsEmpty()
                ?FString(TEXT("Space  Прыжок   Ctrl  Присесть   I  Рюкзак   M  Карта"))
                :FString(TEXT("Q  Камера   R  Радио   L  Фары   V  Стёкла   H  Гудок"));},13,Paper),RGB(11,32,45,218),FMargin(10,8))];
        auto Prompt=SNew(SVerticalBox);
        Add(Prompt,Live([C]{return C->VehicleStatus;},15,Aqua,true),2);
        Add(Prompt,Live([C]{const FString Held=Str(C->State,TEXT("held"));return Held.IsEmpty()?FString():Str(Child(Child(C->Definitions,TEXT("items")),Held),TEXT("name"))+TEXT("  ·  F использовать / G бросить");},13,Muted),1);
        Add(Prompt,Live([C]{return C->Notice;},15,Paper,true),2);
        Add(Prompt,Live([C]{
            return C->InteractionHint.IsEmpty()?FString():FString(TEXT("[ E ]   "))+C->InteractionHint;
        },17,Copper,true),2);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,73)
            [SNew(SBox).MaxDesiredWidth(640).Visibility_Lambda([C]{return !C->InteractionHint.IsEmpty()||!C->VehicleStatus.IsEmpty()||!C->Notice.IsEmpty()||!Str(C->State,TEXT("held")).IsEmpty()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
                [Box(Prompt,RGB(11,32,45,225),FMargin(12,5))]];
        return O;
    }
    FString PanelTitle(AAlderController* C) const
    {
        const FName P=C->Panel;
        if(P==TEXT("Actions"))return Str(C->Nearest,TEXT("name"));
        if(P==TEXT("Bag"))return TEXT("Рюкзак");
        if(P==TEXT("Map"))return TEXT("Карта долины");
        if(P==TEXT("Skills"))return TEXT("Умения");
        if(P==TEXT("Journal"))return TEXT("Полевой дневник");
        if(P==TEXT("Guide"))return TEXT("Управление");
        if(P==TEXT("Lost"))return TEXT("Запись оборвалась");
        if(P==TEXT("Settled"))return TEXT("Теперь это дом");
        if(P==TEXT("Restart"))return TEXT("Начать новую жизнь?");
        if(P==TEXT("Note"))return TEXT("Находка");
        return TEXT("Привал");
    }
    TSharedRef<SWidget> Sheet(AAlderController* C)
    {
        auto Frame=SNew(SVerticalBox);auto Bar=SNew(SHorizontalBox);
        Bar->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Label(PanelTitle(C),31,Paper,true)];
        if(C->Panel!=TEXT("Lost"))Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("Назад   Esc"),[C]{C->Back();})];
        Add(Frame,Label(TEXT("ГДЕ-ТО НА УРАЛЕ   /   СВОБОДНАЯ ИГРА"),12,Aqua,true),2);
        Add(Frame,Bar,6);Add(Frame,Line(),5);
        auto Body=SNew(SVerticalBox);
        Frame->AddSlot().FillHeight(1)[SAssignNew(Scroll,SScrollBox)+SScrollBox::Slot()[Body]];
        const FName P=C->Panel;
        if(P==TEXT("Bag"))Bag(C,Body);
        else if(P==TEXT("Skills"))Skills(C,Body);
        else if(P==TEXT("Map"))Map(C,Body);
        else if(P==TEXT("Journal"))Journal(C,Body);
        else if(P==TEXT("Actions"))Actions(C,Body);
        else Other(C,Body);
        if(!Report.IsEmpty()){
            Add(Frame,Line(),4);Add(Frame,Label(Report,15,Aqua,true),2);
        }
        auto O=SNew(SOverlay);
        O->AddSlot()[Box(SNullWidget::NullWidget,RGB(5,20,28,154))];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(12)
            [SNew(SBox).WidthOverride(754).HeightOverride(572)[Box(Frame,PanelInk,FMargin(24,16))]];
        return O;
    }
    void Tabs(const TSharedRef<SVerticalBox>& List,const TArray<TPair<FString,FString>>& Entries)
    {
        auto R=SNew(SHorizontalBox);
        for(const auto& KV:Entries){
            const FString Key=KV.Key;
            R->AddSlot().AutoWidth().Padding(0,0,5,0)[Button(KV.Value,[this,Key]{SwitchPage(Key);},Page==Key)];
        }
        Add(List,R,8);
    }
    FString Cost(AAlderController* C,const J& Recipe) const
    {
        const J Required=Child(Recipe,TEXT("cost"));
        if(!Required)return {};
        TArray<FString> Terms;
        for(const auto& Pair:Required->Values){
            const FString ItemId(*Pair.Key);
            const FString Item=Str(Child(Child(C->Definitions,TEXT("items")),ItemId),TEXT("name"));
            Terms.Add(FString::Printf(TEXT("%s %d/%d"),*Item,int32(Num(Child(C->State,TEXT("inventory")),ItemId)),int32(Num(Required,ItemId))));
        }
        return FString::Join(Terms,TEXT("   ·   "));
    }
    void Bag(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        List->SetTag(TEXT("AlderInventory"));
        Tabs(List,{{TEXT(""),TEXT("Вещи")},{TEXT("craft"),TEXT("Крафт")}});
        if(Page==TEXT("craft")){
            for(const auto& V:Array(C->Definitions,TEXT("recipes"))){
                const J Recipe=Obj(V);const FString Id=Str(Recipe,TEXT("id"));
                const J Info=Child(ById(C->Recipes,Id),TEXT("info"));
                FString D=Str(Recipe,TEXT("description"))+TEXT("\n")+Cost(C,Recipe);
                D+=Str(Recipe,TEXT("station"))==TEXT("bench")?TEXT("\nУ верстака"):TEXT("\nВ пути");
                if(!Str(Recipe,TEXT("season")).IsEmpty())D+=TEXT("   /   ")+Str(Child(C->Definitions,TEXT("seasons")),Str(Recipe,TEXT("season")));
                if(!Flag(Info,TEXT("ok")))D+=TEXT("\n")+Str(Info,TEXT("message"));
                Row(List,Str(Recipe,TEXT("name")),D,Button(TEXT("Сделать"),[this,Id]{Act(TEXT("craft"),Id);},true,Flag(Info,TEXT("ok"))));
            }
            return;
        }
        const J Inv=Child(C->State,TEXT("inventory")),Types=Child(C->Definitions,TEXT("items"));
        if(!Inv || !Types)return;
        TArray<FString> Ids;
        for(const auto& KV:Inv->Values){
            FString Id(*KV.Key);
            if(Num(Inv,Id)>0)Ids.Add(MoveTemp(Id));
        }
        Ids.Sort([&](const FString& A,const FString& B){return Str(Child(Types,A),TEXT("name"))<Str(Child(Types,B),TEXT("name"));});
        for(const FString& Id:Ids){
            const J Item=Child(Types,Id);
            const FString Title=FString::Printf(TEXT("%s   × %d"),*Str(Item,TEXT("name")),int32(Num(Inv,Id)));
            TSharedPtr<SWidget> Use;
            if(Flag(Item,TEXT("usable"))){
                FString Verb=TEXT("Использовать");
                if(Id==TEXT("water"))Verb=TEXT("Выпить");
                if(Id==TEXT("lamp"))Verb=Flag(Child(C->State,TEXT("effects")),TEXT("lamp"))?TEXT("Выключить"):TEXT("Включить");
                Use=Button(Verb,[this,Id]{Act(TEXT("use"),Id);});
            }
            auto Buttons=SNew(SHorizontalBox);
            Buttons->AddSlot().AutoWidth().Padding(3)[Button(TEXT("В руку"),[C,Id]{C->ItemAction(TEXT("hold"),Id);})];
            if(Use)Buttons->AddSlot().AutoWidth().Padding(3)[Use.ToSharedRef()];
            Row(List,Title,Str(Item,TEXT("description")),Buttons);
        }
        if(Ids.IsEmpty())Add(List,Label(TEXT("Рюкзак пуст. Начните с валежника у тропы.")));
    }
    void Skills(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        Add(List,Label(FString::Printf(TEXT("Очки практики   %d"),int32(Num(C->State,TEXT("points")))),18,Aqua,true));
        const auto& Defs=Array(C->Definitions,TEXT("skills"));
        const auto& Learnt=Array(C->State,TEXT("skills"));
        FString Last;
        for(const auto& V:Defs){
            const J S=Obj(V);const FString Id=Str(S,TEXT("id")),Branch=Str(S,TEXT("branch")),Req=Str(S,TEXT("requires"));
            if(Last!=Branch){Add(List,Label(Branch,21,Copper,true),7);Last=Branch;}
            const bool Known=Has(Learnt,Id),Ready=Req.IsEmpty() || Has(Learnt,Req);
            FString D=Str(S,TEXT("description"));
            if(!Ready)D+=TEXT("\nСначала изучите «")+Str(ById(Defs,Req),TEXT("name"))+TEXT("».");
            Row(List,Str(S,TEXT("name")),D,Button(Known?TEXT("Применить"):TEXT("Изучить · 1"),
                [this,Id,Known]{Act(Known?TEXT("skill"):TEXT("learn"),Id);},Known,Known || (Ready && Num(C->State,TEXT("points"))>=1)));
        }
    }
    void Map(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        Add(List,SNew(SValleyMap).Controller(C),3);
        Add(List,Label(TEXT("Стрелка — вы. Медный ромб — маршрут. Щёлкните по точке, чтобы выбрать ориентир."),14,Muted),3);
        const J T=Destination(C);
        FString Name=Str(T,TEXT("name"));if(Name.IsEmpty())Name=Str(C->Objective,TEXT("title"));
        auto Cycle=[C](int32 Direction){
            const auto Sites=MapSites(C);if(!Sites.Num())return;
            int32 Index=Sites.IndexOfByPredicate([C](const J& P){return Str(P,TEXT("id"))==C->WaypointId;});
            if(Index==INDEX_NONE)Index=Direction>0?-1:0;
            Index=(Index+Sites.Num()+Direction)%Sites.Num();
            C->SetWaypoint(Str(Sites[Index],TEXT("id")));
        };
        auto Choices=SNew(SHorizontalBox);
        Choices->AddSlot().AutoWidth().Padding(0,0,5,0)[Button(TEXT("Предыдущая"),[Cycle]{Cycle(-1);})];
        Choices->AddSlot().AutoWidth().Padding(0,0,5,0)[Button(TEXT("Следующая"),[Cycle]{Cycle(1);})];
        Choices->AddSlot().AutoWidth()[Button(TEXT("Убрать метку"),[C]{C->SetWaypoint(FString());})];
        Row(List,Name,RouteInfo(C),Choices);
        const J E=Child(C->State,TEXT("activeEvent"));
        if(E){
            const J Site=ById(Array(C->WorldData,TEXT("sites")),Str(E,TEXT("siteId")));
            Add(List,Label(TEXT("Изменения в долине   /   ")+Str(Site,TEXT("name")),14,Copper));
        }
    }
    void Journal(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        Tabs(List,{{TEXT(""),TEXT("Записи")},{TEXT("awards"),TEXT("Достижения")}});
        if(Page==TEXT("finds")){
            const auto& Collected=Array(C->State,TEXT("notes"));const auto& Notes=Array(C->Definitions,TEXT("notes"));
            if(!Collected.Num())Add(List,Label(TEXT("Пока ни одного письма. Ищите тетради у домов и воды.")));
            for(int32 I=Collected.Num()-1;I>=0;--I){
                const int32 Index=int32(Collected[I]->AsNumber());if(!Notes.IsValidIndex(Index))continue;
                const J N=Obj(Notes[Index]);Row(List,Str(N,TEXT("title")),Str(N,TEXT("type"))+TEXT("\n")+Str(N,TEXT("text")));
            }
            return;
        }
        if(Page==TEXT("awards")){
            const auto& Unlocked=Array(C->State,TEXT("achievements"));const auto& A=Array(C->Definitions,TEXT("achievements"));
            Add(List,Label(FString::Printf(TEXT("Получено  %d / %d"),Unlocked.Num(),A.Num()),17,Aqua,true));
            for(const auto& V:A){
                const J One=Obj(V);
                Row(List,Str(One,TEXT("name")),Str(One,TEXT("description")),Label(Has(Unlocked,Str(One,TEXT("id")))?TEXT("Получено"):TEXT("Впереди"),14,Muted));
            }
            return;
        }
        if(Page==TEXT("groups")){
            const TCHAR* Groups[][3]={{TEXT("keepers"),TEXT("Обходчики"),TEXT("Содержат мельницу и мостовую вахту.")},
                {TEXT("shore"),TEXT("Береговые дворы"),TEXT("Делят улов между хозяйствами у заводи.")},
                {TEXT("depot"),TEXT("Артель депо"),TEXT("Меняет городские запасы на провизию.")}};
            for(const auto& G:Groups)
                Row(List,G[1],G[2],Label(FString::Printf(TEXT("Доверие  %d"),int32(Num(Child(C->State,TEXT("reputation")),G[0]))),15,Aqua));
            return;
        }
        TArray<FString> Observed;
        for(const auto& V:Array(C->State,TEXT("observed")))Observed.Add(Str(Child(C->Definitions,TEXT("animals")),V->AsString()));
        Row(List,TEXT("Наблюдения за животными"),Observed.Num()?FString::Join(Observed,TEXT(", ")):FString(TEXT("Подойдите к зверю и сделайте зарисовку.")));
        const auto& Log=Array(C->State,TEXT("events"));
        Add(List,Label(TEXT("Хроника"),20,Copper,true));
        if(!Log.Num())Add(List,Label(TEXT("Первое утро. Стоянка и верстак отмечены на карте.")));
        for(int32 I=Log.Num()-1;I>=0;--I)Add(List,Label(Log[I]->AsString(),15,Muted),4);
    }
    void Actions(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        const FString Id=Str(C->Nearest,TEXT("id")),Kind=Str(C->Nearest,TEXT("kind"));const J Home=Child(C->State,TEXT("home"));
        if(Id==TEXT("gate") && Str(C->State,TEXT("gate"))!=TEXT("open"))
            Add(List,Label(TEXT("Вахтенная придерживает калитку. «У нас третья доска сгнила. Ты по делу или просто пройдёшь?»"),18,Paper));
        else if(Kind==TEXT("camp"))Add(List,Label(TEXT("Под навесом тепло. Ночёвка стоит одну порцию еды и одну флягу воды."),15,Muted));
        else if(Kind==TEXT("plot") && Str(Home,TEXT("siteId"))==Id)
            Add(List,Label(FString::Printf(TEXT("Дом   /   запас погреба  %d из 12"),int32(Num(Home,TEXT("food")))),16,Aqua,true));
        if(C->Actions.Num()==0)Add(List,Label(TEXT("Подойдите ближе к объекту.")));
        for(const auto& V:C->Actions){
            const J A=Obj(V);const FString ActionId=Str(A,TEXT("id"));
            Add(List,Button(Str(A,TEXT("label")),[this,ActionId]{Act(TEXT("interact"),ActionId);},Flag(A,TEXT("enabled")),Flag(A,TEXT("enabled"))),4);
            const FString Reason=Str(A,TEXT("reason"));if(!Reason.IsEmpty())Add(List,Label(Reason,14,Muted),1);
        }
    }
    void Other(AAlderController* C,const TSharedRef<SVerticalBox>& List)
    {
        const FName P=C->Panel;
        if(P==TEXT("Note")){
            const auto& Notes=Array(C->Definitions,TEXT("notes"));
            if(Notes.IsValidIndex(NoteIndex)){
                const J N=Obj(Notes[NoteIndex]);
                Add(List,Label(Str(N,TEXT("type")),13,Aqua,true));
                Add(List,Label(Str(N,TEXT("title")),27,Paper,true));
                Add(List,Label(Str(N,TEXT("text")),20,Paper),14);
            }
            Add(List,Button(TEXT("Убрать в дневник"),[C]{C->Back();},true));
        }else if(P==TEXT("Lost")){
            Add(List,Label(FString::Printf(TEXT("Вы продержались до %d-го дня."),int32(Num(C->State,TEXT("day")))),19));
            Add(List,Button(TEXT("Новая жизнь"),[C]{C->StartLife(false);},true));
            Add(List,Button(TEXT("В главное меню"),[C]{C->ToTitle();}));
        }else if(P==TEXT("Settled")){
            Add(List,Label(TEXT("Рут прикрывает дверь погреба и оставляет чашку на полке. Теперь можно уйти на целый день и знать, куда возвращаться."),20));
            Add(List,Label(TEXT("Заготовьте еду, исследуйте город или дождитесь мороза, чтобы сохранить зимний лёд."),16,Muted));
            Add(List,Button(TEXT("Остаться в долине"),[C]{C->OpenPanel(TEXT("Play"));},true));
            Add(List,Button(TEXT("В главное меню"),[C]{C->ToTitle();}));
        }else if(P==TEXT("Restart")){
            Add(List,Label(TEXT("Новая экспедиция заменит текущее сохранение. Постройки, вещи и записи прежнего пути будут утрачены."),18));
            Add(List,Button(TEXT("Сохранить нынешний путь"),[C]{C->Back();},true));
            Add(List,Button(TEXT("Начать заново"),[C]{C->StartLife(false);}));
        }else if(P==TEXT("Guide")){
            Row(List,TEXT("Взаимодействия"),TEXT("E — сразу выполнить действие под прицелом: дверь, багажник, предмет, сиденье. Tab — дополнительные действия (магазин, ремонт). I → В руку, F — выпить/курить, G — бросить. Открытый багажник рядом принимает брошенный предмет."));
            Row(List,TEXT("Машина и радио"),TEXT("Space — ручник, R — радио, L — фары, V — стеклоподъёмники. MP3 хранятся в папке Music рядом с проектом. Передачи переключаются автоматически."));
            Add(List,Button(TEXT("Добавить MP3"),[C]{C->ImportMusic();}));
            Add(List,Button(TEXT("Открыть папку Music"),[C]{C->OpenMusicFolder();}));
            Row(List,TEXT("Свободная игра"),TEXT("Без сюжета и обязательных заданий. ВАЗ-2107 стоит рядом со стартом. Магазин «Фасоль», гараж, баня и теннисный стол отмечены на карте."));
            Row(List,TEXT("Передвижение"),TEXT("WASD — шаг, Shift — бег, Space — прыжок, Ctrl/C — присесть. Обзор мышью. E сразу выполняет действие, Tab открывает дополнительные действия."));
            Row(List,TEXT("За рулём"),TEXT("W/S — газ и тормоз/задний ход, A/D — руль, H — гудок. По умолчанию вид из салона; Q переключает камеру. E — действия и выход. Ремонт только в гараже."));
            Row(List,TEXT("Полевое снаряжение"),TEXT("I — рюкзак и крафт, M — карта, K — активные умения, J — дневник. Esc закрывает окно или открывает привал. В меню время останавливается."));
            Row(List,TEXT("Сезонный маршрут"),TEXT("Сутки занимают семь минут. Сезон длится три дня. Зимой по льду можно срезать дорогу и собрать ледовую кассету для погреба."));
            Row(List,TEXT("Дом у воды или ближе к городу"),TEXT("Отметьте один из трёх участков на карте. Для дома нужны четыре бревна, три доски и шнур. Погреб добавит место для припасов."));
        }else{
            Add(List,Label(Clock(C->State)+TEXT("     ")+Conditions(C),18,Aqua,true));
            Add(List,Button(TEXT("Вернуться в долину"),[C]{C->OpenPanel(TEXT("Play"));},true));
            Add(List,Button(TEXT("Управление и первые шаги"),[C]{C->OpenPanel(TEXT("Guide"));}));
            Add(List,Button(TEXT("Добавить MP3 для радио"),[C]{C->ImportMusic();}));
            Add(List,Button(TEXT("Открыть папку Music"),[C]{C->OpenMusicFolder();}));
            Add(List,Button(C->bSoundOn?TEXT("Выключить звук"):TEXT("Включить звук"),[this,C]{C->ToggleSound();Rebuild();}));
            Add(List,Button(TEXT("Новая жизнь"),[C]{C->OpenPanel(TEXT("Restart"));}));
            Add(List,Button(TEXT("Сохранить и выйти в меню"),[C]{C->ToTitle();}));
        }
    }
};

} // namespace AlderUI

void AAlderHUD::BeginPlay()
{
    Super::BeginPlay();
    AAlderController* PC=Cast<AAlderController>(GetOwningPlayerController());
    if(!PC || !PC->IsLocalController() || !GetWorld())return;
    Viewport=GetWorld()->GetGameViewport();
    if(!Viewport.IsValid())return;
    MenuArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Alder/MenuKey.MenuKey"));
    SAssignNew(Shell,AlderUI::SAlderShell).Controller(PC).Art(MenuArt.Get());
    Viewport->AddViewportWidgetContent(Shell.ToSharedRef(),20);
}

void AAlderHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Viewport.IsValid() && Shell.IsValid())Viewport->RemoveViewportWidgetContent(Shell.ToSharedRef());
    Shell.Reset();
    Super::EndPlay(Reason);
}
