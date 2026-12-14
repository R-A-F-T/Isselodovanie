#include "AlderUI.h"
#include "AlderController.h"
#include "AlderKeepsakes.h"
#include "AlderLandscape.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Input/DragAndDrop.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

#include "AlderRoadGraph.h"
#include "Fonts/FontMeasure.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"

namespace AlderUI
{
using J = TSharedPtr<FJsonObject>;
using Values = TArray<TSharedPtr<FJsonValue>>;

FLinearColor RGB(uint8 R,uint8 G,uint8 B,uint8 A=255)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B,A));
}
const FLinearColor Ink=RGB(14,18,24), PanelInk=RGB(17,23,31,237), Paper=RGB(251,235,204),
    Aqua=RGB(134,211,242), Muted=RGB(178,188,198), Copper=RGB(249,164,50), Rule=RGB(176,193,210,56),
    Backdrop=RGB(12,16,24,181), SignBlue=RGB(43,79,119);

J Obj(const TSharedPtr<FJsonValue>& V)
{
    return V.IsValid() && V->Type==EJson::Object ? V->AsObject() : nullptr;
}
J Child(const J& O,const FString& K)
{
    const TSharedPtr<FJsonObject>* V=nullptr;
    return O.IsValid() && O->TryGetObjectField(K,V) && V ? *V : nullptr;
}
const Values& Array(const J& O,const TCHAR* K)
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
J ById(const Values& Vals,const FString& Id)
{
    for(const auto& V:Vals)
    {
        const J O=Obj(V);
        if(Str(O,TEXT("id"))==Id && O.IsValid()) return O;
    }
    return {};
}
J CarFor(AAlderController* C,const FString& Id)
{
    return Id.IsEmpty()?J():ById(Array(C->State,TEXT("vehicles")),Id);
}
FString Driving(AAlderController* C){return Str(Child(C->State,TEXT("drive")),TEXT("id"));}
bool Riding(AAlderController* C)
{
    const auto Model=Str(CarFor(C,Driving(C)),TEXT("model"));
    return Model==TEXT("bike")||Model==TEXT("moped")||Model==TEXT("quad")||Model==TEXT("sled");
}
bool Bulky(const FString& Type){return Type==TEXT("beer_crate")||Type==TEXT("rod")||Type==TEXT("spare")||Type==TEXT("folding_grill")||Type==TEXT("shovel")||Type==TEXT("planks");}
int32 PlayerCount(AAlderController* C)
{
    int32 Count=1;
    for(const auto& V:Array(C->State,TEXT("friends")))
        if(Str(Child(Obj(V),TEXT("player")),TEXT("id"))!=TEXT("local"))++Count;
    return Count;
}
bool Tennis(AAlderController* C){return Flag(Child(C->State,TEXT("tennis")),TEXT("active"));}
float Range(const J& A,const J& B)
{
    return FMath::Sqrt(FMath::Square(Num(A,TEXT("x"))-Num(B,TEXT("x"))) +
                       FMath::Square(Num(A,TEXT("z"))-Num(B,TEXT("z"))));
}
FString DistanceLabel(float Meters)
{
    return Meters<1000.f ? FString::Printf(TEXT("%d м"),FMath::RoundToInt(Meters))
                         : FString::Printf(TEXT("%.1f км"),Meters/1000.f);
}
FString Clock(const J& S)
{
    const int32 Minutes=FMath::FloorToInt(Num(S,TEXT("hour"))*60.f)%1440;
    return FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60);
}
FString Conditions(AAlderController* C)
{
    return Clock(C->State)+TEXT("   /   ")+Str(Child(C->Definitions,TEXT("weather")),Str(C->State,TEXT("weather")));
}
FString ItemName(AAlderController* C,const FString& Type)
{
    const FString Name=Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("name"));
    return Name.IsEmpty()?Type:Name;
}
FString Remaining(AAlderController* C,const J& Instance)
{
    const FString Type=Str(Instance,TEXT("item"));
    const int32 Left=int32(Num(Instance,TEXT("left")));
    const int32 Condition=int32(Num(Instance,TEXT("condition"),-1));
    if(Condition>=0)return FString::Printf(TEXT("Состояние   %d%%"),Condition);
    if(Type==TEXT("shawarma"))return FString::Printf(TEXT("Осталось укусов  %d / 3"),Left);
    if(Type==TEXT("tarkhun")){
        if(Left<=0)return TEXT("Пустая бутылка");
        return Flag(Instance,TEXT("open"))?FString::Printf(TEXT("Открыт   ·   %d мл"),Left*125):TEXT("Закрыт   ·   500 мл");
    }
    if(Type==TEXT("cigarettes"))return FString::Printf(TEXT("%d / 20 шт."),Left);
    if(Type==TEXT("beer_crate"))return FString::Printf(TEXT("%d / 12 бут."),Left);
    const float Strength=Num(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("alcohol"));
    if(Strength>0.f){
        if(!Left)return TEXT("Пустая бутылка");
        return Flag(Instance,TEXT("open"))?FString::Printf(TEXT("Глотков   %d / %d"),Left,Strength>25.f?8:4):TEXT("Закрыта   ·   100%");
    }
    return {};
}
FString Quick(AAlderController* C,int32 Index)
{
    const auto& Slots=Array(C->State,TEXT("quick"));
    FString Type;
    if(Slots.IsValidIndex(Index)&&Slots[Index].IsValid())Slots[Index]->TryGetString(Type);
    return Type;
}

const FSlateBrush* White(){return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));}
FSlateFontInfo Font(int32 Size,bool Bold){return FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),Size);}
TSharedRef<STextBlock> Label(const FString& S,int32 Size=15,FLinearColor Color=Paper,bool Bold=false)
{
    return SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true);
}
TSharedRef<STextBlock> Floating(const FString& S,int32 Size,FLinearColor Color=Paper,bool Bold=false)
{
    return SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true)
        .ShadowOffset(FVector2D(1.,1.)).ShadowColorAndOpacity(RGB(5,9,13,190));
}
TSharedRef<SWidget> RuleBar(float Height,FLinearColor Tint)
{
    return SNew(SBox).HeightOverride(Height)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Tint).Padding(0)[SNullWidget::NullWidget]];
}
TSharedRef<SWidget> Box(TSharedRef<SWidget> W,FLinearColor Color,FMargin Padding=FMargin(0.f))
{
    static const FSlateRoundedBoxBrush Surface(RGB(255,255,255),9.f);
    return SNew(SBorder).BorderImage(&Surface).BorderBackgroundColor(Color).Padding(Padding)[W];
}
TSharedRef<SWidget> Line(){return RuleBar(1,Rule);}
// A single type and underline language throughout, with a quiet focus wash.
// Keys are drawn as rings so they cannot be mistaken for item slots.
TSharedRef<SWidget> KeyLegend(const FString& Key,bool Active=false)
{
    static const FSlateRoundedBoxBrush Ring(RGB(14,18,24,112),16.f,Paper,1.3f);
    static const FSlateRoundedBoxBrush Chosen(Copper,16.f);
    return SNew(SBox).WidthOverride(Key==TEXT("Esc")?46.f:28.f).HeightOverride(28.f)
        [SNew(SBorder).BorderImage(Active?&Chosen:&Ring).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .Padding(0)[Label(Key,12,Active?Ink:Paper,true)]];
}
const FButtonStyle* SurfaceStyle(bool Primary)
{
    auto Palette=[](FLinearColor Normal,FLinearColor Hover,FLinearColor Pressed){
        FButtonStyle Style=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
        Style.SetNormal(FSlateRoundedBoxBrush(Normal,3.f));
        Style.SetHovered(FSlateRoundedBoxBrush(Hover,3.f));
        Style.SetPressed(FSlateRoundedBoxBrush(Pressed,3.f));
        return Style;
    };
    static const FButtonStyle Main=Palette(RGB(252,159,33,26),RGB(252,159,33,62),RGB(252,159,33,92));
    static const FButtonStyle Plain=Palette(RGB(0,0,0,0),RGB(154,199,223,40),RGB(154,199,223,68));
    return Primary?&Main:&Plain;
}
TSharedRef<SButton> Button(const FString& Caption,TFunction<void()> Callback,bool Primary=false,bool Enabled=true)
{
    auto CaptionBox=SNew(SVerticalBox);
    CaptionBox->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(6,5)
        [Label(Caption,13,Primary?Copper:Paper,true)];
    CaptionBox->AddSlot().AutoHeight()[RuleBar(Primary?2.f:1.f,Primary?Copper:Rule)];
    return SNew(SButton).ButtonStyle(SurfaceStyle(Primary)).IsEnabled(Enabled).ContentPadding(FMargin(0))
        .OnClicked_Lambda([Callback=MoveTemp(Callback)](){Callback();return FReply::Handled();})[CaptionBox];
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

#include "AlderInspect.inl"

// Only send the instance ID when dropping. Cancelling a drag never changes the hand or moves a bottle.
class FPocketDrag : public FGameDragDropOperation
{
public:
    DRAG_DROP_OPERATOR_TYPE(FPocketDrag,FGameDragDropOperation)
    FString Uid,Store;
    FString Caption;
    static TSharedRef<FPocketDrag> New(const FString& ItemUid,const FString& Name,const FString& Origin)
    {
        auto Op=MakeShared<FPocketDrag>();
        Op->Uid=ItemUid;Op->Store=Origin;
        Op->Caption=Name;
        Op->Construct();
        return Op;
    }
    virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
    {
        return Box(Label(Caption,13,Ink,true),Copper,FMargin(10,6));
    }
};

class SThingIcon : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SThingIcon) : _Side(38.f) {}
        SLATE_ARGUMENT(FString, TypeId)
        SLATE_ARGUMENT(float, Side)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Side=Args._Side>0?Args._Side:38.f;
        TypeId=Args._TypeId;
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(Side,Side);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f Size(G.GetLocalSize());
        const float Zoom=FMath::Min(Size.X,Size.Y)/38.f;
        const FVector2f Offset=(Size-FVector2f(38*Zoom))*.5f;
        auto Rect=[&](int32 Level,float X,float Y,float W,float H,FLinearColor Color){
            FSlateDrawElement::MakeBox(Out,Layer+Level,G.ToPaintGeometry(FVector2f(W,H)*Zoom,FSlateLayoutTransform(Offset+FVector2f(X,Y)*Zoom)),
                White(),ESlateDrawEffect::None,Color);
        };
        const auto Glass=RGB(90,158,118), Red=RGB(222,81,58), BrownBottle=RGB(144,87,37);
        if(TypeId==TEXT("planks")){
            const auto Sawn=RGB(155,96,59),Sap=RGB(248,191,119);
            for(int32 I=0;I<2;++I){
                const float X=I*4+3,Y=I*12+8;
                Rect(0,X,Y,28,10,Sawn);Rect(1,X,Y,27,8,Sap);
                Rect(1,X,Y,27,1,Paper); Rect(2,X+3,Y+5,9,1,Sawn);
                Rect(2,X+11,Y+2,11,1,Copper);Rect(2,X+22,Y+4,3,2,Sawn);
                Rect(3,X+1,Y+2,1,3,Sawn);Rect(3,X+17,Y+5,6,1,Copper);
            }
        }else if(TypeId==TEXT("shovel")){
            const auto Steel=RGB(111,146,166);
            Rect(0,17,7,4,19,Copper);Rect(1,17,7,1,18,Paper);
            Rect(2,12,3,14,7,Red);Rect(3,14,5,10,3,Ink);
            Rect(1,8,21,22,12,Steel);Rect(1,6,25,26,10,Steel);
            Rect(2,7,33,24,2,Paper);Rect(2,17,19,4,9,Muted);
            for(int32 I=0;I<3;++I)Rect(3,11+7*I,23,2,8,Aqua);
        }else if(TypeId==TEXT("jump_leads")){
            const auto Rubber=RGB(17,24,36);
            for(int32 I=0;I<2;++I){
                const auto Tint=I?Red:Rubber;
                const float X=7+6*I,Y=6+3*I;
                Rect(0,X,Y,16,24,Tint);Rect(0,X-3,Y+4,22,16,Tint);
                Rect(1,X+1,Y+4,13,16,Ink);Rect(2,X+3,Y+6,10,11,SignBlue);
                const float K=4+I*23;
                Rect(2,K,Y+12,7,11,Tint);Rect(3,K+1,Y+15,2,5,Muted);
                Rect(3,K+1,Y+8,2,5,Paper);Rect(3,K+5,Y+8,2,5,Paper);
                Rect(4,K+2,Y+13,3,2,Copper);
            }
        }else if(TypeId==TEXT("pelmeni")||TypeId==TEXT("cutlet")){
            Rect(0,4,13,30,13,Muted);Rect(0,8,10,22,20,Muted);
            Rect(1,5,14,28,10,Paper);Rect(1,9,11,20,17,Paper);
            const auto Dough=RGB(230,189,111);
            if(TypeId==TEXT("pelmeni")){
                for(int32 I=0;I<6;++I){
                    const float X=9+7*(I%3),Y=13+7*(I/3);
                    Rect(2,X,Y+1,6,4,Dough);Rect(2,X+1,Y,4,4,Dough);
                    Rect(3,X+2,Y+2,2,2,Paper);Rect(3,X+4,Y,1,1,Glass);
                }
            }else{
                Rect(2,10,13,10,13,Dough);Rect(2,8,15,12,8,Dough);
                for(int32 I=0;I<4;++I)Rect(3,10,15+2*I,6,1,Paper);
                Rect(2,19,15,12,9,RGB(131,66,33));Rect(2,21,13,8,13,RGB(146,78,38));
                Rect(3,22,15,4,2,Copper);Rect(3,23,20,5,1,Copper);
            }
        }else if(TypeId==TEXT("shawarma")){
            const auto Crust=RGB(184,107,48),Wrap=RGB(248,201,125);
            Rect(0,10,7,18,17,Crust);Rect(0,12,4,14,7,Crust);
            Rect(1,11,6,16,6,RGB(108,55,34));
            Rect(1,10,5,7,3,RGB(128,176,67));Rect(1,13,3,3,4,RGB(194,219,92));
            Rect(1,17,5,5,3,Red);Rect(1,21,3,5,3,Red);Rect(2,20,7,5,2,Paper);
            Rect(1,11,9,15,12,Wrap);Rect(1,12,19,14,14,Paper);Rect(1,14,32,10,3,Muted);
            for(int32 I=0;I<4;++I){
                Rect(2,12+I*3,11+I%2,2,1,Crust);Rect(2,14+I*3,15-I,2,1,Crust);
                Rect(2,11+I*4,17+I,4,5,Paper);
            }
            Rect(3,12,24,14,4,Red);Rect(4,17,23,4,6,Paper);Rect(4,12,29,2,4,Muted);
        }else if(TypeId==TEXT("tarkhun")){
            const auto Bottle=RGB(29,117,73),Soda=RGB(88,194,61);
            Rect(0,16,4,6,12,Bottle);Rect(0,14,12,10,4,Bottle);Rect(0,12,15,14,19,Bottle);
            Rect(1,14,14,8,19,Soda);Rect(1,15,3,8,3,Copper);Rect(1,16,9,6,2,Soda);
            Rect(1,12,19,14,9,RGB(254,227,114));Rect(2,17,18,5,11,RGB(230,197,72));
            Rect(3,16,21,7,2,Bottle);Rect(3,18,22,2,4,Bottle);Rect(3,13,16,1,16,Paper);
            Rect(3,17,6,1,6,Paper);Rect(3,22,15,1,2,Aqua);Rect(3,21,30,1,1,Aqua);
        }else if(TypeId==TEXT("brush")){
            Rect(0,4,20,30,3,Muted);Rect(1,2,17,15,4,Copper); Rect(1,4,13,11,5,Aqua);
            Rect(1,21,19,13,5,Red);Rect(1,31,17,5,9,Red);
            for(int32 I=0;I<6;++I){
                Rect(2,4+2*I,12+I%2,1,5,SignBlue);Rect(2,21+I*2,20,1,3,RGB(136,44,31));
            }
        }else if(TypeId==TEXT("snowball")||TypeId==TEXT("spare")){
            const bool Tyre=TypeId==TEXT("spare");
            const auto Base=Tyre?RGB(56,63,70):RGB(154,183,213);
            for(int32 I=0;I<15;++I){
                const float Run=FMath::RoundToInt(FMath::Sqrt(56.f-FMath::Square(float(I-7))))*2.f;
                Rect(1,19-Run,4+2*I,2*Run,2,Base);
                if(!Tyre&&I<12)Rect(2,19-Run,4+2*I,2*Run-3,2,RGB(222,239,250));
            }
            if(Tyre){
                Rect(2,12,10,14,18,Muted);Rect(2,10,12,18,14,Muted);Rect(3,15,15,8,8,Ink);
                for(int32 I=0;I<4;++I){
                    Rect(3,13+10*(I%2),13+10*(I/2),2,2,Ink);Rect(3,5+8*I,16,2,3,RGB(106,111,113));
                }
            }else{
                Rect(3,11,11,7,3,RGB(255,255,255));Rect(3,9,14,3,4,RGB(255,255,255));
                Rect(3,21,24,3,2,Base);Rect(3,26,19,2,2,Base);Rect(3,17,26,2,2,Base);
            }
        }else if(TypeId==TEXT("folding_grill")){
            Rect(0,7,16,3,18,Muted);Rect(0,28,16,3,18,Muted);Rect(0,4,11,30,13,RGB(81,89,102));
            Rect(1,4,10,30,4,Red);Rect(1,4,9,30,2,Paper);
            for(int32 I=0;I<6;++I){
                Rect(2,6+I*5,7,2,7,Muted);Rect(2,6+I*5,19,2,2,Ink);
            }
        }else if(TypeId==TEXT("cigarettes")){
            Rect(0,8,6,22,27,Paper);Rect(1,8,6,22,8,Red);Rect(1,27,14,3,19,Muted);
            Rect(2,8,12,22,1,RGB(141,53,40));Rect(1,12,22,12,3,Ink);
            Rect(2,16,16,5,4,Copper);Rect(1,10,27,15,4,Ink);Rect(2,11,28,12,1,Paper);
        }else if(TypeId==TEXT("cigarette")){
            Rect(0,4,17,30,4,Paper); Rect(1,4,17,8,4,Copper); Rect(1,32,17,2,4,Red);
        }else if(TypeId==TEXT("lighter")){
            Rect(0,12,10,14,23,RGB(34,112,166)); Rect(1,12,5,9,7,Paper); Rect(1,22,7,4,5,Red);
            Rect(1,14,13,2,18,Aqua);Rect(1,23,12,3,21,SignBlue);
            Rect(2,15,3,5,4,Ink);Rect(2,13,9,7,1,Muted);
            Rect(2,15,22,8,6,Paper);Rect(3,16,24,6,2,Red);Rect(2,17,3,1,4,Muted);
        }else if(TypeId==TEXT("beer_crate")){
            for(int32 I=0;I<4;I++){
                Rect(0,6+I*7,8,4,9,BrownBottle);Rect(0,5+I*7,13,6,6,BrownBottle);
                Rect(1,6+I*7,7,4,2,Copper);Rect(1,7+I*7,9,1,6,Paper);
            }
            Rect(1,3,17,32,15,Glass);Rect(2,3,17,32,2,RGB(171,201,110));
            for(int32 I=0;I<5;I++)Rect(2,7+I*5,20,3,9,RGB(31,67,52));
            Rect(3,10,22,18,5,Paper);Rect(4,13,24,12,2,Red);
        }else if(TypeId==TEXT("lamp")){
            Rect(0,14,12,10,22,RGB(72,86,99));Rect(1,12,9,14,7,Muted);
            Rect(1,10,5,18,8,RGB(102,121,129));Rect(2,10,5,18,3,Paper);
            Rect(2,12,10,2,3,Aqua);Rect(2,15,15,2,16,Muted);
            Rect(2,13,30,12,3,Ink);Rect(3,18,17,4,4,Red);
            for(int32 I=0;I<3;++I)Rect(3,17,23+I*2,6,1,Ink);
        }else if(TypeId==TEXT("rod")){
            for(int32 I=0;I<12;++I){
                Rect(0,6+2*I,30-2*I,I<5?4:3,I<5?4:3,I<5?Copper:Muted);
                if(I%3==0)Rect(1,8+2*I,30-2*I,2,2,Ink);
            }
            Rect(0,29,8,1,18,Muted);Rect(1,27,22,5,7,Paper);Rect(2,27,21,5,3,Red);
            Rect(1,13,23,8,7,RGB(69,89,107));Rect(2,14,24,6,5,Aqua);Rect(3,15,25,4,3,SignBlue);
            Rect(2,20,27,3,2,Paper);Rect(3,21,28,2,3,Muted);
        }else if(TypeId==TEXT("shashlik")){
            Rect(0,18,3,2,27,Muted);Rect(1,17,28,4,8,Copper);
            for(int32 I=0;I<4;I++){
                Rect(1,13+(I%2),6+I*5,10,4,RGB(191,88,45));
                Rect(2,15,7+I*5,3,1,Copper);
            }
        }else if(TypeId==TEXT("mushroom")){
            Rect(0,15,16,8,16,Paper); Rect(1,5,12,28,7,Copper);
            Rect(1,9,8,20,5,Copper); Rect(2,12,10,5,2,Paper);
        }else if(TypeId==TEXT("berries")){
            Rect(0,18,5,2,10,Glass);Rect(0,12,6,6,4,Glass);
            for(int32 I=0;I<7;I++){
                const float PX=12+7*(I%3)+(I==6?7:0), PY=16+6*(I/3);
                Rect(1,PX-3,PY-3,6,6,Red);Rect(2,PX-2,PY-2,2,2,Paper);
            }
        }else if(TypeId==TEXT("soup")||TypeId==TEXT("mors")||TypeId==TEXT("mushroom_mix")){
            Rect(0,24,13,9,11,Muted);Rect(1,26,15,5,7,Ink);Rect(1,7,10,20,20,Paper);
            Rect(2,8,10,18,4,TypeId==TEXT("mors")?Red:Copper);Rect(2,7,23,20,3,Glass);
        }else if(TypeId==TEXT("fur")||TypeId==TEXT("mittens")){
            for(int32 I=0;I<2;I++){
                Rect(0,6+I*14,7,11,21,Copper);Rect(1,6+I*14,25,11,6,Paper);
                Rect(1,4+I*18,16,4,6,Copper);Rect(2,9+I*14,12,5,6,Red);
            }
        }else if(TypeId==TEXT("antler")){
            Rect(0,18,8,3,24,Copper);Rect(1,10,14,9,3,Copper);Rect(1,8,7,3,10,Paper);
            Rect(0,20,21,9,3,Copper);Rect(1,26,12,3,10,Paper);
        }else if(TypeId==TEXT("feather")||TypeId==TEXT("lucky_charm")||TypeId==TEXT("case_rod")){
            Rect(0,18,5,2,29,Copper);
            for(int32 I=0;I<6;I++)Rect(1,12+(I%2),7+3*I,14,2,Paper);
            if(TypeId!=TEXT("feather"))Rect(2,14,23,10,6,Red);
        }else if(TypeId==TEXT("speaker")){
            Rect(0,4,12,30,18,RGB(95,109,117));Rect(1,5,13,28,16,Ink);
            Rect(0,11,8,16,2,Muted);Rect(0,11,10,2,3,Muted);Rect(0,25,10,2,3,Muted);
            for(int32 I=0;I<2;I++){
                Rect(2,7+14*I,16,10,10,Copper);Rect(3,8+14*I,17,8,8,RGB(64,68,72));
                Rect(4,10+14*I,19,4,4,Ink);
            }
            Rect(3,17,27,4,1,Red);
        }else if(TypeId==TEXT("coupon")||TypeId==TEXT("trophy")){
            if(TypeId==TEXT("trophy"))Rect(0,13,24,12,10,Red);
            Rect(1,7,10,24,16,Copper);Rect(1,10,7,18,22,Copper);Rect(2,11,10,16,16,RGB(35,82,75));
            Rect(3,18,12,2,12,Paper);Rect(3,16,15,6,2,Paper);Rect(3,14,18,10,2,Paper);
        }else if(TypeId.StartsWith(TEXT("field_"))){
            const auto Cloth=TypeId==TEXT("field_bow")?Glass:TypeId==TEXT("field_zoom")?RGB(91,104,161):RGB(170,105,66);
            Rect(0,4,12,30,17,Cloth);Rect(0,13,9,12,3,Muted);Rect(1,4,19,30,1,Ink);
            for(int32 I=0;I<2;I++){
                Rect(2,9+17*I,12,3,17,Ink);Rect(3,9+17*I,17,3,5,Copper);
            }
            Rect(3,15,17,8,6,Paper);Rect(4,17,19,4,2,Cloth);
        }else if(TypeId==TEXT("camera")){
            Rect(0,6,11,26,17,Muted);Rect(1,9,8,9,5,Paper);
            Rect(1,6,14,26,12,RGB(43,58,67));Rect(2,14,13,12,12,Ink);Rect(3,16,15,8,8,RGB(56,102,127));
            Rect(4,18,17,4,4,RGB(24,56,76));Rect(3,27,10,3,3,Red);Rect(2,7,16,4,10,Ink);
            Rect(4,17,16,2,2,Aqua);Rect(2,10,9,6,3,SignBlue);Rect(2,24,8,6,2,Muted);
            Rect(2,7,14,5,2,Paper);Rect(2,28,16,3,3,Red);
        }else if(TypeId==TEXT("fish")||TypeId==TEXT("grilled_fish")){
            const auto FishColor=TypeId==TEXT("fish")?Aqua:Copper;
            Rect(0,5,16,30,7,FishColor);Rect(0,12,13,16,13,FishColor);
            Rect(0,6,12,4,15,FishColor);Rect(2,27,17,3,3,Ink);
            if(TypeId==TEXT("grilled_fish"))for(int32 I=0;I<3;I++)Rect(1,15+4*I,16,2,8,RGB(127,75,27));
        }else if(TypeId==TEXT("cash")){
            Rect(0,4,10,30,18,Glass); Rect(1,6,12,26,14,Paper); Rect(2,15,14,8,10,Glass);
        }else if(!TypeId.IsEmpty()){
            const bool Spring=TypeId==TEXT("water"),Clear=Spring||TypeId==TEXT("five_lakes")||TypeId==TEXT("nemiroff")||TypeId==TEXT("russian_standard");
            const auto Band=TypeId==TEXT("okhota")?Red:TypeId==TEXT("garage_lemon")?Copper:
                TypeId==TEXT("baltika9")?SignBlue:Spring?RGB(59,144,191):TypeId==TEXT("nemiroff")?Glass:Paper;
            const auto Tint=Clear?Aqua:BrownBottle;
            Rect(0,16,5,6,10,Tint);Rect(0,14,12,10,4,Tint);Rect(1,12,15,14,19,Tint);
            Rect(2,16,4,6,3,Spring?SignBlue:Paper);Rect(2,12,18,14,9,Band);
            Rect(2,22,15,4,18,RGB(33,39,43,78));Rect(2,12,32,14,2,RGB(11,21,26,102));
            Rect(3,14,19,10,1,Clear?SignBlue:Paper);Rect(3,14,26,10,1,Clear?SignBlue:Copper);
            if(TypeId==TEXT("baltika9")){
                Rect(3,17,20,5,5,Paper);Rect(4,18,21,2,2,SignBlue);Rect(3,15,23,5,1,SignBlue);
            }else if(TypeId==TEXT("garage_lemon")){
                Rect(3,16,21,6,4,Paper);Rect(4,17,20,4,6,RGB(240,230,58));Rect(4,21,20,3,2,Glass);
            }else if(TypeId==TEXT("okhota")){
                Rect(3,16,21,6,4,Paper);Rect(4,18,22,2,2,Red);
            }else if(TypeId==TEXT("five_lakes")){
                for(int32 I=0;I<3;++I)Rect(3,15+2*I,24-I,6,2,SignBlue);
            }else{
                Rect(3,15,21,8,3,TypeId==TEXT("russian_standard")?Red:Spring?Paper:Ink);
            }
            Rect(4,13,15,1,16,RGB(252,252,239,160));Rect(3,16,9,6,2,Band);Rect(4,17,7,1,6,Paper);
        }
        return Layer+4;
    }
private:

    FString TypeId;
    float Side=38.f;
};

class SQuickTarget : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SQuickTarget) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(int32, Index)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        auto* C=Args._Controller;
        Owner=C;
        const int32 Index=Args._Index;
        KeyId=FString::FromInt(Index+1);
        const auto Assigned=Quick(C,Index);
        const auto Held=Str(C->State,TEXT("held"));
        const bool Carry=!Held.IsEmpty();
        const bool Available=Num(Child(C->State,TEXT("inventory")),Assigned)>0;
        const bool Active=Available&&Assigned==Held;
        const FString Caption=Available?ItemName(C,Assigned):Carry?TEXT("Назначить"):TEXT("Свободно");
        auto KeyRow=SNew(SHorizontalBox);
        KeyRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(3,0,4,0)[KeyLegend(KeyId,Active)];
        if(Available)KeyRow->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SThingIcon).TypeId(Assigned).Side(38)];
        KeyRow->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(3,0)
            [Label(Caption,11,Active?Copper:Available?Paper:Muted,Available)];
        // Empty slots must remain drop targets even with both hands free.
        if(!Carry&&!Available){ChildSlot[KeyRow];return;}
        ChildSlot[SNew(SButton).ButtonStyle(SurfaceStyle(Active)).ContentPadding(FMargin(0))
            .OnClicked_Lambda([C,Key=KeyId,Available]{
                C->ItemAction(Available?TEXT("slot"):TEXT("bind"),Key);
                return FReply::Handled();
            })[KeyRow]];
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override
    {
        auto* C=Owner.Get();
        if(!C||C->Panel!=TEXT("Bag")||Event.GetEffectingButton()!=EKeys::RightMouseButton)
            return FReply::Unhandled();
        C->ItemAction(TEXT("unbind"),KeyId);
        return FReply::Handled();
    }
    virtual FReply OnDrop(const FGeometry&,const FDragDropEvent& Event) override
    {
        const auto Op=Event.GetOperationAs<FPocketDrag>();
        auto* C=Owner.Get();
        if(!Op||!C||C->Panel!=TEXT("Bag"))return FReply::Unhandled();
        if(Op->Store.IsEmpty())C->ItemAction(TEXT("bind"),KeyId+TEXT("/")+Op->Uid);
        return FReply::Handled();
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
    FString KeyId;
};

#include "AlderAtlas.inl"
#include "AlderMapArt.inl"
#include "AlderRouteMap.inl"

using Column=TSharedRef<SVerticalBox>;
using Strip=TSharedRef<SHorizontalBox>;
void Append(const Strip& Bar,TSharedRef<SWidget> W,bool Fill=false)
{
    if(Fill)Bar->AddSlot().FillWidth(1).Padding(3,0).VAlign(VAlign_Center)[W];
    else Bar->AddSlot().AutoWidth().Padding(3,0).VAlign(VAlign_Center)[W];
}
TSharedRef<STextBlock> Live(TFunction<FString()> Fn,int32 Size,FLinearColor Color,bool Bold=false)
{
    return SNew(STextBlock).Text_Lambda([Fn=MoveTemp(Fn)]{return FText::FromString(Fn());})
        .Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true)
        .ShadowOffset(FVector2D(1.,1.)).ShadowColorAndOpacity(RGB(4,8,12,188));
}
FString ItemVerb(AAlderController* C,const J& Instance)
{
    const auto Type=Str(Instance,TEXT("item"));
    if(Type==TEXT("lamp"))return Flag(Child(C->State,TEXT("effects")),TEXT("lamp"))?TEXT("Выключить"):TEXT("Включить");
    if(Type==TEXT("water"))return TEXT("Выпить");
    if(Type==TEXT("tarkhun")){
        if(Num(Instance,TEXT("left"))<=0)return {};
        return Flag(Instance,TEXT("open"))?TEXT("Отпить"):TEXT("Открыть");
    }
    const auto Verb=Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("verb"));
    if(!Verb.IsEmpty())return Verb;
    if(Type==TEXT("beer_crate"))return Num(Instance,TEXT("left"))>0.f?TEXT("Достать бутылку"):TEXT("");
    if(Type==TEXT("cigarette")||Type==TEXT("cigarettes")||Type==TEXT("lighter"))
        return Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))?TEXT("Затянуться"):TEXT("Закурить");
    if(Num(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("alcohol"))>0.f&&Num(Instance,TEXT("left"))>0.f)
        return Flag(Instance,TEXT("open"))?TEXT("Отпить"):TEXT("Открыть");
    return {};
}

#include "AlderDials.inl"
#include "AlderInventoryWidgets.inl"

class SAlderShell : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAlderShell) {} SLATE_ARGUMENT(AAlderController*, Controller) SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Owner=Args._Controller;
        ChildSlot[SNew(SDPIScaler).DPIScale_Lambda([this]{
            const FVector2f Size(GetCachedGeometry().GetLocalSize());
            if(Size.X<1||Size.Y<1)return 1.f;
            return FMath::Clamp(FMath::Min(Size.X/1080.f,Size.Y/700.f),.38f,1.8f);
        })[SAssignNew(Host,SOverlay)]];
        SetCanTick(true);
    }
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        auto* C=Owner.Get();
        if(!C||C->Panel==TEXT("Play"))return FReply::Unhandled();
        const FKey K=Event.GetKey();
        if(K==EKeys::Escape){
            if(!Event.IsRepeat()){
                if(C->Panel==TEXT("Bag")&&!BagMenu.IsEmpty()){BagMenu.Reset();Dirty=true;}
                else if(C->Panel==TEXT("Title")&&bLan){bLan=false;Dirty=true;}
                else C->Back();
            }
            return FReply::Handled();
        }
        if(C->Panel==TEXT("Messages"))return FReply::Unhandled();
        if(C->Panel==TEXT("Snake")){
            if(K==EKeys::Left)Worm.turn(-1);
            if(K==EKeys::Right)Worm.turn(1);
            if(K==EKeys::Up)Worm.turn(-21);
            if(K==EKeys::Down)Worm.turn(21);
            if(K==EKeys::Enter&&!Event.IsRepeat())SnakePause();
            return FReply::Handled();
        }
        if(!C->bPlayingSession||C->Panel==TEXT("Restart")||C->Panel==TEXT("Title")||C->Panel==TEXT("Guide"))
            return FReply::Unhandled();
        if(C->Panel==TEXT("Lesson")&&(K==EKeys::E||K==EKeys::Enter||K==EKeys::F1)){
            if(!Event.IsRepeat())C->ContinueLesson();
            return FReply::Handled();
        }
        if(C->Panel==TEXT("Wheel")){
            const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
            for(int32 I=0;I<ChoiceCodes.Num();++I){
                if(K==Numbers[I]||(I==0&&(K==EKeys::Enter||K==EKeys::E))){
                    if(!Event.IsRepeat())C->WheelSelect(ChoiceCodes[I]);
                    return FReply::Handled();
                }
            }
        }
        if(C->Panel==TEXT("Bag")&&BagShortcut(C,K,Event.IsRepeat()))return FReply::Handled();
        if(K==EKeys::E&&(C->Panel==TEXT("Bag")||C->Panel==TEXT("Inspect"))){
            if(Tennis(C))return FReply::Handled();
            const auto Hand=Child(C->State,TEXT("hand"));
            const bool Smoking=Str(Hand,TEXT("item")).IsEmpty()&&Flag(Child(C->State,TEXT("smoke")),TEXT("lit"));
            if(!Event.IsRepeat()&&(!ItemVerb(C,Hand).IsEmpty()||Smoking)){
                C->OpenPanel(TEXT("Play"));C->ItemAction(TEXT("use"));
            }
            return FReply::Handled();
        }
        if(K==EKeys::E&&C->Panel==TEXT("Actions")){
            if(!Event.IsRepeat())C->Back();
            return FReply::Handled();
        }
        FName P=NAME_None;
        if(K==EKeys::I||K==EKeys::Tab)P=TEXT("Bag");
        else if(K==EKeys::K)P=TEXT("Phone");
        else if(K==EKeys::M)P=TEXT("Map");
        if(P.IsNone())return FReply::Unhandled();
        if(!Event.IsRepeat()){
            if(C->Panel==P)C->Back();else C->OpenPanel(P);
        }
        return FReply::Handled();
    }
    virtual void Tick(const FGeometry& G,const double Time,const float Delta) override
    {
        SCompoundWidget::Tick(G,Time,Delta);
        auto* C=Owner.Get();if(!C||!Host)return;
        const bool Changed=LastPanel!=C->Panel;
        if(!Changed&&!Dirty&&C->Panel==TEXT("Messages")){
            // Preserve focus and the draft while typing. A guest receives
            // the authoritative message on a later room snapshot.
            if(!SMSBody.IsEmpty())return;
            if(LastMessages==int32(Num(Child(C->State,TEXT("pager")),TEXT("revision")))&&
                LastContacts==Array(C->State,TEXT("friends")).Num())return;
            Dirty=true;
        }
        if(C->Panel==TEXT("Snake")&&!Worm.paused&&!Worm.lost&&Time>=NextSnakeFrame){
            Worm.step();SnakeBest=FMath::Max(SnakeBest,Worm.count-3);
            NextSnakeFrame=Time+FMath::Max(.08,.205-.004*Worm.count);Dirty=true;
        }
        if(C->Panel==TEXT("Bag")&&BagChanged(C,Time))Dirty=true;
        if(!Changed&&!Dirty&&(LastPanel==TEXT("Play")||SeenRevision==C->Revision))return;
        if(Changed){
            if(LastPanel==TEXT("Snake"))Worm.paused=true;
            if(C->Panel==TEXT("Title")){SMSBody.Reset();Recipient.Reset();}
            LastPanel=C->Panel;
            bLan=false;BagTab=0;PauseTab=0;BagMenu.Reset();
            if(LastPanel!=TEXT("Phone")&&Atlas->AlbumOpen)Atlas->CloseAlbum();
            if(LastPanel==TEXT("Map")){
                Atlas->Sync(C);
                Atlas->Focus=Atlas->HasGoal?EMapFocus::Route:EMapFocus::Nearby;
            }
            Scroll.Reset();SubScroll.Reset();StorageScroll.Reset();LockerScroll.Reset();
        }
        Rebuild(C);
        // Selection destroys the old row and its focused button. Restore the
        // shell focus so the very next E or arrow reaches OnPreviewKeyDown.
        if(LastPanel!=TEXT("Play"))FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
    TSharedPtr<SOverlay> Host;
    TSharedPtr<SScrollBox> Scroll, SubScroll, StorageScroll, LockerScroll;
    FName LastPanel=NAME_None;
    int32 SeenRevision=-1;
    FString Address;
    bool Dirty=false,bLan=false;
    int32 BagTab=0,PauseTab=0;
    static constexpr float WideWidth=982.f,SheetHeight=646.f;
    TArray<int32> ChoiceCodes;

    // Change the widget tree on Tick, never while a Slate button owns the pointer event.
    void Rebuild(AAlderController* C)
    {
        auto Offset=[](const TSharedPtr<SScrollBox>& S){return S?S->GetScrollOffset():0.f;};
        const float Top=Offset(Scroll),Sub=Offset(SubScroll),Storage=Offset(StorageScroll);
        const float LockerTop=Offset(LockerScroll);
        LockerScroll.Reset();
        SeenRevision=C->Revision; Dirty=false;
        Host->ClearChildren();Scroll.Reset();SubScroll.Reset();StorageScroll.Reset();
        if(C->Panel==TEXT("Play"))Host->AddSlot()[Field(C)];
        else if(C->Panel==TEXT("Title"))Host->AddSlot()[Title(C)];
        else if(C->Panel==TEXT("Wheel"))Host->AddSlot()[ActionWheel(C)];
        else if(C->Panel==TEXT("Lesson"))Host->AddSlot()[LessonCard(C)];
        else Host->AddSlot()[Sheet(C)];
        if(Scroll&&Top>0)Scroll->SetScrollOffset(Top);
        if(SubScroll&&Sub>0)SubScroll->SetScrollOffset(Sub);
        if(StorageScroll&&Storage>0)StorageScroll->SetScrollOffset(Storage);
        if(LockerScroll&&LockerTop>0)LockerScroll->SetScrollOffset(LockerTop);
    }
    TSharedRef<SWidget> Title(AAlderController* C)
    {
        auto Content=SNew(SVerticalBox);
        auto Direction=SNew(SHorizontalBox);
        Append(Direction,Label(TEXT("А-310"),14,Copper,true));
        Append(Direction,Label(TEXT(" ЧЕЛЯБИНСК   —   ТРОИЦК"),12,Aqua,true));
        Add(Content,Direction,0);
        Content->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
        Add(Content,Floating(TEXT("ГДЕ-ТО\nНА УРАЛЕ"),47,Paper,true),5);
        Add(Content,Label(bLan?TEXT("Игра по локальной сети"):TEXT("Свободная игра"),17,Copper,true),6);
        Add(Content,Line(),10);
        if(C->InRoom()){
            Add(Content,Label(TEXT("Подключение к комнате…"),14,Aqua));
            Add(Content,Button(TEXT("Выйти из комнаты"),[C]{C->LeaveGame();}));
        }else if(bLan){
            Add(Content,Label(TEXT("До четырёх игроков в одной локальной сети. Комната откроется в мире создателя."),13,Muted));
            Add(Content,Button(TEXT("Создать комнату"),[C]{C->HostGame();},true,C->bRulesReady));
            Add(Content,Label(TEXT("Адрес компьютера создателя комнаты"),13,Muted),4);
            Add(Content,SNew(SEditableTextBox)
                .Text(FText::FromString(Address))
                .HintText(FText::FromString(TEXT("192.168.1.15:7777")))
                .OnTextChanged_Lambda([this](const FText& Value){Address=Value.ToString();})
                .OnTextCommitted_Lambda([C](const FText& Value,ETextCommit::Type How){
                    if(How==ETextCommit::OnEnter)C->JoinGame(Value.ToString().TrimStartAndEnd());
                }),3);
            Add(Content,Button(TEXT("Подключиться"),[this,C]{C->JoinGame(Address.TrimStartAndEnd());},false,C->bRulesReady));
            Add(Content,Button(TEXT("Назад"),[this]{bLan=false;Dirty=true;}));
        }else{
            if(C->bCanResume){
                Add(Content,Button(TEXT("Продолжить поездку"),[C]{C->StartLife(true);},true,C->bRulesReady));
                Add(Content,Button(TEXT("Начать заново"),[C]{C->OpenPanel(TEXT("Restart"));},false,C->bRulesReady));
            }else{
                auto Enter=Button(TEXT("Поехали"),[C]{C->StartLife(false);},true,C->bRulesReady);
                Enter->SetTag(TEXT("AlderEnterValley"));
                Add(Content,Enter);
            }
            Add(Content,Button(TEXT("С друзьями по LAN"),[this]{bLan=true;Dirty=true;},false,C->bRulesReady));
            auto Tools=SNew(SHorizontalBox);
            Append(Tools,Button(TEXT("Управление"),[C]{C->OpenPanel(TEXT("Guide"));}),true);
            Append(Tools,Button(C->bSoundOn?TEXT("Звук вкл."):TEXT("Звук выкл."),[C]{C->ToggleSound();}),true);
            Add(Content,Tools);
            Add(Content,Button(TEXT("Добавить MP3 для радио"),[C]{C->ImportMusic();}));
        }
        if(!C->ErrorText.IsEmpty())Add(Content,Label(C->ErrorText,13,Copper));
        else if(!C->Notice.IsEmpty())Add(Content,Label(C->Notice,13,Aqua));
        Content->AddSlot().FillHeight(.85f)[SNullWidget::NullWidget];
        Add(Content,Line(),6);
        Add(Content,Label(TEXT("Модели авто   Aslan, LePoint_BAT   /   CC BY 4.0"),10,Muted));
        auto Scene=SNew(SOverlay);
        Scene->AddSlot()[SNew(SMenuShade).Wide(false)];
        Scene->AddSlot().HAlign(HAlign_Left).Padding(54,34)[SNew(SBox).WidthOverride(348)[Content]];
        return Scene;
    }
#include "AlderLessons.inl"
    TSharedRef<SWidget> Field(AAlderController* C)
    {
        auto FieldLayer=SNew(SOverlay).Visibility_Lambda([C]{
            // The camera must still show that it is recording when the driver
            // has hidden normal instruments with Backspace.
            return C->bHideHUD&&!Flag(C->State,TEXT("vhs"))?EVisibility::Collapsed:EVisibility::HitTestInvisible;
        });
        auto O=SNew(SOverlay).Visibility_Lambda([C]{return Flag(C->State,TEXT("vhs"))?EVisibility::Collapsed:EVisibility::HitTestInvisible;});
        FieldLayer->AddSlot()[O];
        const auto Show=[](bool Value){return Value?EVisibility::HitTestInvisible:EVisibility::Collapsed;};
        auto Ribbon=[](TSharedRef<SWidget> W,FMargin Pad){return Box(W,Backdrop,Pad);};
        auto Sky=SNew(SVerticalBox);
        Add(Sky,SNew(SFieldDial).Controller(C).Climate(true),0);
        Sky->AddSlot().AutoHeight().Padding(4,3)[SNew(SBox).Visibility_Lambda([C,Show]{return Show(Flag(C->State,TEXT("walkie")));})
            [Floating(TEXT("РАЦИЯ"),11,Copper,true)]];
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32,23)[Sky];
        FieldLayer->AddSlot()[SNew(SHandyFrame).Controller(C).Visibility_Lambda([C,Show]{return Show(Flag(C->State,TEXT("vhs")));})];
        auto Score=SNew(SVerticalBox);
        Add(Score,Live([C]{
            const J Match=Child(C->State,TEXT("tennis"));
            if(Str(Match,TEXT("mode"))==TEXT("sun"))return FString::Printf(TEXT("Солнышко   ·   серия %d   ·   рекорд %d"),
                int32(Num(Match,TEXT("rally"))),int32(Num(Match,TEXT("best"))));
            if(Str(Match,TEXT("mode"))==TEXT("wall"))return FString::Printf(TEXT("Серия  %d    /    Рекорд  %d"),
                int32(Num(Match,TEXT("rally"))),int32(Num(Match,TEXT("best"))));
            return FString::Printf(TEXT("Вы    %d  :  %d    %s    ·    до %d"),int32(Num(Match,TEXT("you"))),int32(Num(Match,TEXT("bot"))),
                Str(Match,TEXT("mode"))==TEXT("duel")?TEXT("Друг"):TEXT("Бот"),int32(Num(Match,TEXT("limit"),11)));
        },19,Paper,true),0);
        Add(Score,Live([C]{return Str(Child(C->State,TEXT("tennis")),TEXT("shotInfo"));},12,Aqua,true),0);
        Add(Score,Live([C]{return Str(Child(C->State,TEXT("tennis")),TEXT("message"));},13,Copper),0);
        O->AddSlot()[SNew(SPhotoFrame).Visibility_Lambda([C,Show]{return Show(Flag(C->State,TEXT("optic")));})];
        auto Fishing=SNew(SVerticalBox);
        Add(Fishing,Live([C]{
            const J Fish=Child(C->State,TEXT("fishing"));
            if(Str(Fish,TEXT("phase"))==TEXT("aim"))return FString::Printf(TEXT("Сила заброса   %d%%"),FMath::RoundToInt(Num(Fish,TEXT("power"))*100));
            if(Str(Fish,TEXT("phase"))==TEXT("reel"))return FString::Printf(TEXT("Натяжение   %d%%     ·     Подтянуто   %d%%"),
                FMath::RoundToInt(Num(Fish,TEXT("tension"))*100),FMath::RoundToInt(Num(Fish,TEXT("progress"))*100));
            return Str(Fish,TEXT("phase"))==TEXT("bite")?FString(TEXT("Клюёт!")):FString(TEXT("Рыбалка"));
        },17,Copper,true),1);
        Add(Fishing,Live([C]{return Str(Child(C->State,TEXT("fishing")),TEXT("hint"));},13,Paper),1);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(16)
            [SNew(SBox).MaxDesiredWidth(414).Visibility_Lambda([C,Show]{return Show(Flag(Child(C->State,TEXT("fishing")),TEXT("active")));})[Box(Fishing,Backdrop,FMargin(14,8))]];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(16)
            [SNew(SBox).MaxDesiredWidth(416).Visibility_Lambda([C,Show]{return Show(Flag(Child(C->State,TEXT("club")),TEXT("active")));})
            [Box(Live([C]{return Str(Child(C->State,TEXT("club")),TEXT("hint"));},14,Copper,true),Backdrop,FMargin(14,8))]];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(16)
            [SNew(SBox).MaxDesiredWidth(420).Visibility_Lambda([C,Show]{return Show(Tennis(C));})[Box(Score,Backdrop,FMargin(14,8))]];
        static const FSlateRoundedBoxBrush Sight(Paper,3.f,RGB(14,20,24,164),1.f);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(5).HeightOverride(5).Visibility_Lambda([C,Show]{return Show(!Tennis(C)&&!C->bNearKnob&&Driving(C).IsEmpty()&&!Flag(C->State,TEXT("optic")));})
                [SNew(SBorder).BorderImage(&Sight).Padding(0)[SNullWidget::NullWidget]]];
        O->AddSlot()[SNew(SCabinLocator).Controller(C).Visibility_Lambda([C,Show]{return Show(C->bNearKnob||!C->CabinMarks.IsEmpty());})];
        auto Navigator=SNew(SVerticalBox);
        Add(Navigator,SNew(SNextJunction).Controller(C).Atlas(Atlas),0);
        Add(Navigator,SNew(SRouteMap).Controller(C).Atlas(Atlas).Mini(true),0);
        O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,23,26)
            [SNew(SBox).Visibility_Lambda([C,Show]{
                return Show(!Tennis(C)&&!Flag(C->State,TEXT("optic"))&&!Flag(Child(C->State,TEXT("club")),TEXT("active")));
            })[Navigator]];

        // Stack the hand, driving alerts and dial so a combination of all three
        // leaves both the interaction prompt and the minimap clear.
        auto Corner=SNew(SVerticalBox);
        auto InHand=SNew(SVerticalBox);
        Add(InHand,Live([C]{
            const J Hand=Child(C->State,TEXT("hand"));
            if(Str(C->State,TEXT("held")).IsEmpty())return FString(TEXT("Сигарета"));
            const FString Name=ItemName(C,Str(Hand,TEXT("item"))),Left=Remaining(C,Hand);
            return Left.IsEmpty()?Name:Name+TEXT("   ·   ")+Left;
        },13,Paper,true),0);
        Add(InHand,Live([C]{
            const auto Held=Str(C->State,TEXT("held"));
            const auto Use=C->HandHint();
            if(!Use.IsEmpty()&&Use!=C->InteractionHint)return TEXT("F   ")+Use;
            if(Flag(Child(C->State,TEXT("smoke")),TEXT("lit")))return FString(TEXT("Z  Пепел    ·    X  Потушить"));
            if(Held==TEXT("camera"))return FString(TEXT("ПКМ  Видоискатель    ·    N  Снять"));
            if(Held.StartsWith(TEXT("field_")))return FString(TEXT("ПКМ  Приблизить    ·    ЛКМ  Использовать"));
            if(Driving(C).IsEmpty())return FString(TEXT("T  Поставить    ·    G  Бросить"));
            if(Bulky(Held))return FString(TEXT("Tab  Инвентарь"));
            return Riding(C)?FString(TEXT("G  Бросить")):FString(TEXT("T  На сиденье    ·    G  В окно"));
        },11,Aqua),0);
        Corner->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4,0,0,7)
            [SNew(SBox).MaxDesiredWidth(245).Visibility_Lambda([C,Show]{
                return Show(!Tennis(C)&&!Flag(C->State,TEXT("optic"))&&
                    (!Str(C->State,TEXT("held")).IsEmpty()||Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))));
            })[Box(InHand,Backdrop,FMargin(12,8))]];
        auto DriverNote=[C]{
            const auto Car=CarFor(C,Driving(C));
            if(!Car)return FString();
            const auto Seat=Str(Child(C->State,TEXT("drive")),TEXT("seat"));
            if(Seat==TEXT("passenger"))return FString(TEXT("Пассажир   ·   R  Радио"));
            if(Seat==TEXT("boot"))return FString(TEXT("В багажнике"));
            if(Flag(Car,TEXT("flipped")))return FString(TEXT("Машина перевернулась   ·   P   Помощь"));
            if(Flag(Car,TEXT("stuck")))return FString(TEXT("Раскачайте машину   ·   W и S по очереди"));
            if(Num(Car,TEXT("spin"))>.6f)return FString(TEXT("Пробуксовка   ·   Отпустите газ"));
            if(Str(Car,TEXT("model"))!=TEXT("bike")&&!Flag(Car,TEXT("ignition")))return FString(TEXT("Мотор заглушён   ·   Удерж. E"));
            if(Num(Car,TEXT("fog"))>.54f&&!Flag(Car,TEXT("blower")))return FString(TEXT("Включите обдув   ·   Удерж. E"));
            if(Num(Car,TEXT("snowBank"))>.35f)return FString(TEXT("Сугроб"));
            if(Str(Car,TEXT("surface"))==TEXT("ice"))return FString(TEXT("Гололёд"));
            const int32 Health=FMath::RoundToInt(Num(Car,TEXT("health"),100));
            return Health<100?FString::Printf(TEXT("Состояние   %d%%"),Health):FString();
        };
        auto Timing=[C]{
            const auto Social=Child(C->State,TEXT("social"));
            if(Flag(Social,TEXT("racing"))&&Flag(Social,TEXT("launched")))
                return FString::Printf(TEXT("Заезд   %.1f с"),Num(C->State,TEXT("elapsed"))-Num(Social,TEXT("started")));
            if(Num(Social,TEXT("drift"))>=2.f)return FString::Printf(TEXT("Занос   %d"),FMath::RoundToInt(Num(Social,TEXT("drift"))));
            return FString();
        };
        Corner->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4,0,0,5)
            [SNew(SBox).MaxDesiredWidth(245).Visibility_Lambda([DriverNote,Show]{return Show(!DriverNote().IsEmpty());})
                [Ribbon(Live(DriverNote,11,Aqua,true),FMargin(13,6))]];
        Corner->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4,0,0,5)
            [SNew(SBox).Visibility_Lambda([C,Timing,Show]{return Show(!Driving(C).IsEmpty()&&!Timing().IsEmpty());})
                [Ribbon(Live(Timing,12,Copper,true),FMargin(13,6))]];
        Corner->AddSlot().AutoHeight().HAlign(HAlign_Left)
            [SNew(SFieldDial).Controller(C).Visibility_Lambda([C,Show]{return Show(!Driving(C).IsEmpty());})];
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18,0,0,29)[Corner];

        auto Prompt=SNew(SVerticalBox);
        // The default exit is unavailable until both forward and lateral
        // motion stop. Keep aimed cabin controls and hand actions usable.
        auto CanPrompt=[C]{
            if(Tennis(C)||C->bNearKnob||Flag(C->State,TEXT("optic"))||(!C->bCabinHints&&!Driving(C).IsEmpty()))return false;
            if(C->Actions.IsEmpty())return !C->InteractionHint.IsEmpty();
            const auto First=Obj(C->Actions[0]);
            if(Flag(First,TEXT("moving"))&&Str(First,TEXT("reason"))==C->InteractionHint)return false;
            if(Str(First,TEXT("id"))!=TEXT("exit-car")||C->InteractionHint!=Str(First,TEXT("label")))return true;
            const auto Car=CarFor(C,Driving(C));
            return FMath::Square(Num(Car,TEXT("speed")))+FMath::Square(Num(Car,TEXT("slip")))<=.55f*.55f;
        };
        Prompt->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,8)
            [SNew(SBox).MaxDesiredWidth(520).Visibility_Lambda([C,Show]{return Show(!C->Notice.IsEmpty()&&!Tennis(C));})
                [Ribbon(Live([C]{return C->Notice;},12,Paper),FMargin(16,8))]];
        auto ActivityHint=[C]{
            const FString Activity=Str(C->State,TEXT("winterHint"));
            return !Activity.IsEmpty()||!C->bCabinHints?Activity:Str(C->State,TEXT("cabinHint"));
        };
        Prompt->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,5)
            [SNew(SBox).MaxDesiredWidth(504).Visibility_Lambda([C,Show,ActivityHint]{return Show(!ActivityHint().IsEmpty()&&!Tennis(C));})
                [Ribbon(Live(ActivityHint,12,Aqua,true),FMargin(14,6))]];
        auto Tap=SNew(SHorizontalBox);
        Tap->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)
            [KeyLegend(TEXT("E"))];
        Tap->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Live([C]{
            return C->InteractionHint.IsEmpty()?FString(TEXT("Удерживайте для выбора")):C->InteractionHint;
        },13,Paper,true)];
        Tap->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).Visibility_Lambda([C,Show]{
            if(C->InteractionHint.IsEmpty()||C->Actions.IsEmpty())return Show(false);
            const auto First=Obj(C->Actions[0]);
            return Show(C->Actions.Num()>1||(Flag(First,TEXT("enabled"))&&Str(First,TEXT("label"))!=C->InteractionHint));
        })[Label(TEXT("    ·    удержать для выбора"),11,Aqua)]];
        Prompt->AddSlot().AutoHeight().HAlign(HAlign_Center)
            [SNew(SBox).MaxDesiredWidth(520).Visibility_Lambda([CanPrompt,Show]{return Show(CanPrompt());})
                [Ribbon(Tap,FMargin(6,6,16,6))]];
        Prompt->AddSlot().AutoHeight().HAlign(HAlign_Center)
            [SNew(SBox).Visibility_Lambda([C,Show]{return Show(Tennis(C));})
                [Ribbon(Label(TEXT("F1   Как играть    ·    Удерживайте E для выхода"),11,Paper),FMargin(14,7))]];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,24)[Prompt];
        auto WithGlass=SNew(SOverlay).Visibility(EVisibility::HitTestInvisible);
        WithGlass->AddSlot()[SNew(SWindscreenLight).Controller(C).Visibility_Lambda([Show,C]{
            return Show(C->DialReflection>.01f||!C->GlassPoints.IsEmpty());})];
        WithGlass->AddSlot()[FieldLayer];
        return WithGlass;
    }
    FString PanelTitle(AAlderController* C) const
    {
        const FName P=C->Panel;
        if(P==TEXT("Actions"))return Str(C->Nearest,TEXT("name"));
        if(P==TEXT("Bag"))return TEXT("Карманы");
        if(P==TEXT("Inspect"))return TEXT("Осмотр");
        if(P==TEXT("Messages"))return TEXT("Сообщения");
        if(P==TEXT("Snake"))return TEXT("Змейка");
        if(P==TEXT("Prints"))return TEXT("Общий альбом");
        if(P==TEXT("Phone"))return TEXT("Телефон");
        if(P==TEXT("Map"))return TEXT("Куда поехать");
        if(P==TEXT("Guide"))return TEXT("Управление");
        if(P==TEXT("Restart"))return TEXT("Начать заново?");
        return C->InRoom()?TEXT("Комната LAN"):TEXT("Пауза");
    }
    TSharedRef<SWidget> SheetSurface(TSharedRef<SWidget> Content)
    {
        static const FSlateRoundedBoxBrush Glass(PanelInk,24.f,RGB(173,204,205,47),1.f);
        return SNew(SBorder).BorderImage(&Glass).Padding(FMargin(24,16))[Content];
    }
    TSharedRef<SWidget> Sheet(AAlderController* C)
    {
        const FName P=C->Panel;
        if(P==TEXT("Bag"))return Bag(C);
        const bool Wide=P==TEXT("Map");
        auto Frame=SNew(SVerticalBox);
        auto Bar=SNew(SHorizontalBox);
        Append(Bar,Floating(PanelTitle(C),P==TEXT("Phone")?18:28,Paper,true),true);
        Append(Bar,ActionKey(TEXT("Esc"),TEXT("Назад"),[C]{C->Back();}));
        Add(Frame,Bar,6);Add(Frame,Line(),6);
        auto Body=SNew(SVerticalBox);
        Frame->AddSlot().FillHeight(1)[SAssignNew(Scroll,SScrollBox)+SScrollBox::Slot()[Body]];
        if(P==TEXT("Inspect"))Inspect(C,Body);
        else if(P==TEXT("Phone"))Phone(C,Body);
        else if(P==TEXT("Messages"))Messages(C,Body);
        else if(P==TEXT("Snake"))SnakePanel(Body);
        else if(P==TEXT("Prints"))Prints(C,Body);
        else if(P==TEXT("Map"))Map(C,Body);
        else if(P==TEXT("Actions"))Actions(C,Body);
        else if(P==TEXT("Guide"))Guide(C,Body);
        else if(P==TEXT("Restart")){
            Add(Body,Label(TEXT("Текущая поездка будет заменена новой. Изменения машин и вещей пропадут."),16),12);
            Add(Body,Button(TEXT("Отмена"),[C]{C->Back();},true));
            Add(Body,Button(TEXT("Начать новую игру"),[C]{C->StartLife(false);},false,!C->InRoom()));
        }else Pause(C,Body);
        if(!C->Notice.IsEmpty()){
            Add(Frame,Line(),4);Add(Frame,Label(C->Notice,13,Aqua,true),2);
        }
        auto O=SNew(SOverlay);
        if(P==TEXT("Inspect"))
            O->AddSlot()[SNew(SBackgroundBlur).BlurStrength(3.f).Visibility(EVisibility::HitTestInvisible)[SNullWidget::NullWidget]];
        if(P==TEXT("Phone")||P==TEXT("Messages")||P==TEXT("Snake")||P==TEXT("Prints")){
            // A handset lives to the right of the road, clear of the world centre.
            static const FSlateRoundedBoxBrush Case(RGB(12,18,24,252),34.f,RGB(89,101,110),2.f);
            auto Device=SNew(SVerticalBox);
            Device->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,5)
                [SNew(SBox).WidthOverride(64)[RuleBar(4,RGB(65,72,79))]];
            Device->AddSlot().FillHeight(1)[Frame];
            Device->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,7,0,0)
                [SNew(SBox).WidthOverride(106)[RuleBar(3,Muted)]];
            O->AddSlot()[Box(SNullWidget::NullWidget,RGB(3,6,10,97))];
            O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(44,14)
                [SNew(SBox).WidthOverride(416.f).HeightOverride(SheetHeight)
                    [SNew(SBorder).BorderImage(&Case).Padding(FMargin(21,15))[Device]]];
        }else{
            O->AddSlot()[SNew(SMenuShade).Wide(true)];
            O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(12)
                [SNew(SBox).WidthOverride(Wide?WideWidth:766.f).HeightOverride(P==TEXT("Restart")?310.f:SheetHeight)[Frame]];
        }
        return O;
    }
    TSharedRef<SWidget> PocketButton(TSharedRef<SWidget> Content,TFunction<void()> Invoke,
                                     bool Active=false,bool Enabled=true,FMargin Inset=FMargin(9,6))
    {
        return SNew(SButton).ButtonStyle(SurfaceStyle(Active)).ContentPadding(Inset).IsEnabled(Enabled)
            .OnClicked_Lambda([Invoke=MoveTemp(Invoke)]{Invoke();return FReply::Handled();})[Content];
    }
    TSharedRef<SWidget> ActionKey(const FString& Key,const FString& TitleText,TFunction<void()> Invoke,bool Primary=false)
    {
        auto Hint=SNew(SHorizontalBox);
        Append(Hint,KeyLegend(Key,Primary));
        Append(Hint,Label(TitleText,13,Primary?Copper:Paper,true));
        return PocketButton(Hint,MoveTemp(Invoke),Primary,true,FMargin(4,4));
    }
#include "AlderPager.inl"
#include "AlderPockets.inl"
#include "AlderMapPanel.inl"
    void Actions(AAlderController* C,const Column& List)
    {
        if(C->Actions.IsEmpty())Add(List,Label(TEXT("Подойдите ближе к объекту.")));
        bool Primary=true;
        const FString Kind=Str(C->Nearest,TEXT("kind"));
        const bool Shop=Kind==TEXT("camp")||Kind==TEXT("store")||Kind==TEXT("outfit")||Kind==TEXT("dealer");
        if(Shop)Add(List,Label(TEXT("Выберите вещи и нажмите Esc, когда закончите."),14,Muted));
        for(const auto& V:C->Actions){
            const J A=Obj(V);
            const FString Id=Str(A,TEXT("id")),TitleText=Str(A,TEXT("label")),Reason=Str(A,TEXT("reason"));
            const bool Enabled=Flag(A,TEXT("enabled"));
            auto Invoke=[C,Id,Shop]{
                const J Answer=C->Perform(TEXT("interact"),Id);
                const auto Club=Child(C->State,TEXT("club"));
                const bool Playing=Flag(Club,TEXT("active"))&&Str(Club,TEXT("kind"))!=TEXT("pool");
                if(!Shop&&!Playing&&(C->IsGuest()||Flag(Answer,TEXT("ok")))&&C->Panel==TEXT("Actions"))C->Back();
            };
            if(Shop&&(Id.StartsWith(TEXT("take-"))||Id.StartsWith(TEXT("gear-")))){
                auto Pick=SNew(SHorizontalBox);
                const FString Type=Id.Mid(5);
                Append(Pick,SNew(SThingIcon).TypeId(Type));
                Append(Pick,Label(ItemName(C,Type),15,Paper,true),true);
                Append(Pick,Label(FString::Printf(TEXT("С собой  %d   "),int32(Num(Child(C->State,TEXT("inventory")),Type))),13,Muted));
                Append(Pick,Button(TEXT("Взять"),Invoke,false,Enabled));
                Add(List,Pick,4);Add(List,Line(),0);
            }else{
                Add(List,Button(TitleText,Invoke,Primary&&Enabled,Enabled),4);
                if(Enabled)Primary=false;
            }
            if(!Reason.IsEmpty())Add(List,Label(Reason,13,Muted),2);
        }
    }
    void Guide(AAlderController* C,const Column& List)
    {
        Row(List,TEXT("Во дворе"),TEXT("WASD — движение, мышь — обзор. Shift — бег, Space — прыжок, Ctrl или C — присесть. E — действие из подсказки, F — вещь в руке. Удерживайте E для списка, выберите мышью или цифрой."));
        Row(List,TEXT("За рулём"),TEXT("W — газ, S — тормоз и задний ход, A / D — руль, Space — ручник. Q меняет камеру. L — фары, V — стёкла, H — гудок, E на радио, R — MP3. P возвращает застрявшую машину на дорогу."));
        Row(List,TEXT("Посадка и выход"),TEXT("E на передней двери — открыть, ещё раз E там же — сесть. На остановке посмотрите вперёд и нажмите E при подсказке «Выйти». Удерживайте E для выбора места и закрытия двери."));
        Row(List,TEXT("Зимняя дорога"),TEXT("У гаражей удерживайте E для смены летних шин. В снегу раскачивайте машину клавишами W и S. Снаружи выберите лопату или доски. K — помощь или SOS. Водитель застрявшей машины разрешает буксировку через удержание E."));
        Row(List,TEXT("Экран"),TEXT("F1 — помощь по текущему занятию. Backspace (Delete на Mac) — скрыть или вернуть интерфейс. Esc — смена сезона, погоды и плотности потока. Во вкладке «Картинка» можно менять свет и размер пикселя."));
        Row(List,TEXT("Инвентарь"),TEXT("I или Tab открывает вещи. ЛКМ берёт предмет в руку, E использует, ПКМ показывает действия. Вверх и вниз выбирают вещь, вправо и влево меняют вкладку. Перетяните предмет в карман, рюкзак, багажник или на цифру 1–5. ПКМ по цифре освобождает слот."));
        Row(List,TEXT("В дороге"),TEXT("Откройте багажник или бардачок и нажмите I. B предлагает вещь другу рядом или принимает её. В игре ПКМ открывает осмотр, T ставит вещь, G бросает. M открывает карту."));
        Row(List,TEXT("В салоне"),TEXT("Мышью можно посмотреть назад. Alt возвращает взгляд на дорогу. T кладёт небольшую вещь на пассажирское место. Опустите стекло клавишей V, чтобы выбросить её через окно клавишей G. Чтобы подобрать вещь с пола, нажмите I и выберите «Поднять»."));
        Row(List,TEXT("Зимний выезд"),TEXT("M → Досуг → Р-17. У стенда на перевале возьмите путевой лист и пересеките белую черту на восток. Для дерби берите одну Оку в гаражах «Восход», вторую у площадки."));
        Row(List,TEXT("Игры и испытания"),TEXT("K за рулём открывает дерби, дрифт, парковку и доставку. Пешком можно расставить ворота для своей трассы. В «Орбите» вас ждут бильярд и караоке."));
        Row(List,TEXT("Механика"),TEXT("Для смены коробки остановитесь и удерживайте E. Сцепление — левый Shift. Точка повышает передачу, запятая понижает. На автомате достаточно W и S."));
        Row(List,TEXT("Снимки"),TEXT("K → Снимки. На подготовку есть 1,25 секунды. Четыре общие фотографии можно повесить в гараже. Запись аварий включается отдельно в настройках."));
        Row(List,TEXT("Радио"),TEXT("Удержание E в машине — включить «Радио двора». Снаружи лучше слышно с открытыми окнами. R включает личные MP3 в салоне или на колонке. В телефоне K можно включить караоке и выбрать колонку."));
        Row(List,TEXT("За столом"),TEXT("ЛКМ и взмах мышью — удар. Вверх — накат, вниз — подрезка. A / D меняют направление. Чтобы выйти, удерживайте E и выберите «Закончить игру»."));
        Row(List,TEXT("В бане"),TEXT("Пройдите в парилку. E у камней — поддать пару, E у полка — сесть или встать. В предбаннике можно опрокинуть ведро воды. Дополнительные действия доступны через удержание E."));
        Row(List,TEXT("Предметы"),TEXT("E на ящике — достать бутылку, ещё раз — открыть, затем отпить. E на пачке — закурить, Z — стряхнуть пепел, X — потушить. Для передачи выберите вещь в руке и нажмите B рядом с другом. Он подтверждает передачу клавишей B."));
        Row(List,TEXT("На рыбалке"),TEXT("E или ЛКМ — начать заброс и подсечь. Подматывайте короткими нажатиями. Если натяжение растёт, дайте леске слабину."));
        Row(List,TEXT("Связь и фото"),TEXT("K — телефон и действия с друзьями. N — фото, Y — селфи. Камера MiniDV в телефоне. F6 — запись без звука до 15 секунд в Saved/Clips. Повторное нажатие или меню завершат запись. Удерживайте U для голоса на Mac по LAN. В телефоне можно начать заезд и позвонить другу."));
        Row(List,TEXT("Вместе по локальной сети"),TEXT("Один игрок создаёт комнату в главном меню. Остальные вводят адрес его компьютера, например 192.168.1.15 или 192.168.1.15:7777. Esc открывает меню. В комнате время продолжает идти."));
        Add(List,Button(TEXT("Добавить MP3 для радио"),[C]{C->ImportMusic();}));
        Add(List,Button(TEXT("Открыть папку Music"),[C]{C->OpenMusicFolder();}));
    }
    void Pause(AAlderController* C,const Column& List)
    {
        const bool Room=C->InRoom(),Guest=C->IsGuest();
        auto Top=SNew(SHorizontalBox);
        Append(Top,Button(TEXT("Продолжить"),[C]{C->OpenPanel(TEXT("Play"));},true),true);
        Append(Top,Button(TEXT("Управление"),[C]{C->OpenPanel(TEXT("Guide"));}),true);
        Add(List,Top,3);
        if(Room)Add(List,Label(FString::Printf(TEXT("По сети   ·   %d / 4   ·   Игра продолжается"),PlayerCount(C)),13,Muted));
        const auto Settings=Child(C->State,TEXT("settings"));
        const auto Use=[C](FString Id){C->Perform(TEXT("setting"),Id);};
        auto Tabs=SNew(SHorizontalBox);
        const TCHAR* Names[]={TEXT("Мир"),TEXT("Картинка"),TEXT("Звук")};
        for(int32 I=0;I<3;++I){
            Append(Tabs,Button(Names[I],[this,I]{
                PauseTab=I;Dirty=true;
                if(Scroll)Scroll->SetScrollOffset(0);
            },PauseTab==I),true);
        }
        Add(List,Tabs,11);
        auto Section=[&](const FString& Text){Add(List,Label(Text,12,Aqua,true),3);};
        if(PauseTab==0){
            if(Guest)Add(List,Label(TEXT("Миром управляет создатель комнаты."),13,Muted));
            auto Option=[&](const Strip& Bar,const TCHAR* Caption,const TCHAR* Key,const TCHAR* Id){
                Append(Bar,Button(Caption,[Use,Id]{Use(Id);},Str(Settings,Key)==Id,!Guest),true);
            };
            Section(TEXT("Моя куртка"));
            auto Jackets=SNew(SHorizontalBox);
            const TCHAR* Fabrics[]={TEXT("Синяя"),TEXT("Бордо"),TEXT("Хаки"),TEXT("Графит")};
            for(int32 JIndex=0;JIndex<4;++JIndex)
                Append(Jackets,Button(Fabrics[JIndex],[C,JIndex]{C->Perform(TEXT("outfit"),FString::FromInt(JIndex));},
                    int32(Num(Child(C->State,TEXT("player")),TEXT("outfit")))==JIndex),true);
            Add(List,Jackets,4);
            Section(TEXT("Сезон"));
            auto Seasons=SNew(SHorizontalBox);
            Option(Seasons,TEXT("Зима"),TEXT("season"),TEXT("winter"));
            Option(Seasons,TEXT("Лето"),TEXT("season"),TEXT("summer"));
            Append(Seasons,Button(TEXT("Новый год"),[Use]{Use(TEXT("new-year"));},Flag(Settings,TEXT("newYear")),!Guest),true);
            Add(List,Seasons,4);
            Section(TEXT("Погода   /   ")+Conditions(C));
            auto Weather=SNew(SHorizontalBox);
            Option(Weather,TEXT("Ясно"),TEXT("weather"),TEXT("clear"));
            Option(Weather,TEXT("Пасмурно"),TEXT("weather"),TEXT("overcast"));
            Option(Weather,TEXT("Туман"),TEXT("weather"),TEXT("fog"));
            if(Str(Settings,TEXT("season"))==TEXT("winter")){
                Option(Weather,TEXT("Снег"),TEXT("weather"),TEXT("snow"));
                Option(Weather,TEXT("Метель"),TEXT("weather"),TEXT("blizzard"));
            }else{
                Option(Weather,TEXT("Дождь"),TEXT("weather"),TEXT("rain"));
                Option(Weather,TEXT("Гроза"),TEXT("weather"),TEXT("storm"));
            }
            Option(Weather,TEXT("Меняется"),TEXT("weather"),TEXT("auto-weather"));
            Add(List,Weather,4);
            Section(TEXT("Время суток"));
            auto Time=SNew(SHorizontalBox);
            Option(Time,TEXT("День"),TEXT("clock"),TEXT("day"));
            Option(Time,TEXT("Вечер"),TEXT("clock"),TEXT("summer-evening"));
            Option(Time,TEXT("Ночь"),TEXT("clock"),TEXT("night"));
            Option(Time,TEXT("Сутки за 4 мин"),TEXT("clock"),TEXT("clock"));
            Option(Time,TEXT("Замереть"),TEXT("clock"),TEXT("freeze"));
            Add(List,Time,4);
            Section(TEXT("Поток машин"));
            auto Traffic=SNew(SHorizontalBox);
            Option(Traffic,TEXT("Редкий"),TEXT("traffic"),TEXT("light"));
            Option(Traffic,TEXT("Обычный"),TEXT("traffic"),TEXT("normal"));
            Option(Traffic,TEXT("Плотный"),TEXT("traffic"),TEXT("busy"));
            Add(List,Traffic,4);
        }else if(PauseTab==1){
            Section(TEXT("Свет"));
            auto Light=SNew(SHorizontalBox);
            Append(Light,Button(TEXT("Инди"),[C]{C->ApplyLook(true,C->PixelMode);},C->bIndieLook),true);
            Append(Light,Button(TEXT("Обычный"),[C]{C->ApplyLook(false,C->PixelMode);},!C->bIndieLook),true);
            Add(List,Light,4);
            auto Pixels=SNew(SHorizontalBox);
            const TCHAR* Sizes[]={TEXT("Сглаживание"),TEXT("Мелкий пиксель"),TEXT("Крупный пиксель")};
            for(int32 I=0;I<3;++I)Append(Pixels,Button(Sizes[I],[C,I]{C->ApplyLook(C->bIndieLook,I);},C->PixelMode==I),true);
            Add(List,Pixels,4);
            auto FilmTools=SNew(SHorizontalBox);
            Append(FilmTools,Button(C->bFilm?TEXT("Зерно вкл."):TEXT("Зерно выкл."),[C]{C->CyclePreference(TEXT("Film"));},C->bFilm),true);
            Append(FilmTools,Button(FString::Printf(TEXT("Виньетка   %d"),C->VignetteLevel),[C]{C->CyclePreference(TEXT("Vignette"));}),true);
            Append(FilmTools,Button(C->bRecorder?TEXT("Регистратор вкл."):TEXT("Регистратор выкл."),[C]{C->CyclePreference(TEXT("DVR"));},C->bRecorder),true);
            Add(List,FilmTools,4);
            Section(TEXT("Качество на этом устройстве"));
            auto Presets=SNew(SHorizontalBox);
            const TCHAR* Profiles[]={TEXT("Экономия"),TEXT("Баланс"),TEXT("Качество")};
            for(int32 I=0;I<3;++I)Append(Presets,Button(Profiles[I],[C,I]{C->ApplyPreset(I);},C->Quality==I),true);
            Add(List,Presets,4);
            auto Options=SNew(SHorizontalBox);
            Append(Options,Button(Flag(Child(C->State,TEXT("smoke")),TEXT("visible"))?TEXT("Скрыть дым"):TEXT("Показать дым"),
                [C]{C->ItemAction(TEXT("toggle-smoke"));}),true);
            Append(Options,Button(TEXT("30 FPS"),[Use]{Use(TEXT("fps30"));},Num(Settings,TEXT("fps"))==30.f),true);
            Append(Options,Button(TEXT("60 FPS"),[Use]{Use(TEXT("fps60"));},Num(Settings,TEXT("fps"))==60.f),true);
            Add(List,Options,4);
            Section(TEXT("В салоне   /   Alt или нажатие колеса мыши — смотреть вперёд"));
            auto DriverOptions=SNew(SHorizontalBox);
            Append(DriverOptions,Button(FString::Printf(TEXT("Обзор  %d°"),C->CabinFov),[C]{C->CyclePreference(TEXT("Fov"));}),true);
            Append(DriverOptions,Button(FString::Printf(TEXT("Кресло  %+d см"),C->SeatOffset),[C]{C->CyclePreference(TEXT("Seat"));}),true);
            Append(DriverOptions,Button(C->bCabinHints?TEXT("Метки вкл."):TEXT("Метки выкл."),[C]{C->CyclePreference(TEXT("Hints"));},C->bCabinHints),true);
            Add(List,DriverOptions,4);
            if(!Guest){
                Section(TEXT("Камера"));
                auto Camera=SNew(SHorizontalBox);
                Append(Camera,Button(Flag(Settings,TEXT("bob"))?TEXT("Камера подвижная"):TEXT("Камера спокойная"),[Use]{Use(TEXT("camera-bob"));},Flag(Settings,TEXT("bob"))),true);
                Append(Camera,Button(Flag(Settings,TEXT("effects"))?TEXT("Эффекты вкл."):TEXT("Эффекты выкл."),[Use]{Use(TEXT("effects"));},Flag(Settings,TEXT("effects"))),true);
                Add(List,Camera,4);
            }
        }else{
            Section(TEXT("Звук игры"));
            auto Volume=SNew(SHorizontalBox);
            Append(Volume,Button(C->bSoundOn?TEXT("Звук включён"):TEXT("Звук выключен"),[C]{C->ToggleSound();},C->bSoundOn),true);
            Append(Volume,Button(FString::Printf(TEXT("Радио двора   %d%%"),C->StationLevel),[C]{C->CycleStationLevel();}),true);
            Add(List,Volume,6);
            auto Mix=SNew(SHorizontalBox);
            Append(Mix,Button(FString::Printf(TEXT("Мотор   %d%%"),C->MotorLevel),[C]{C->CyclePreference(TEXT("Motor"));}),true);
            Append(Mix,Button(FString::Printf(TEXT("Окружение   %d%%"),C->AmbienceLevel),[C]{C->CyclePreference(TEXT("Ambience"));}),true);
            Add(List,Mix,6);
            Section(TEXT("Своя музыка   /   R в машине или у колонки"));
            auto Audio=SNew(SHorizontalBox);
            Append(Audio,Button(TEXT("Добавить MP3"),[C]{C->ImportMusic();}),true);
            Append(Audio,Button(TEXT("Папка Music"),[C]{C->OpenMusicFolder();}),true);
            Add(List,Audio,6);
        }
        Add(List,Line(),14);
        if(Room)Add(List,Button(Guest?TEXT("Выйти из комнаты"):TEXT("Закрыть комнату и выйти"),[C]{C->LeaveGame();}));
        else{
            auto Leave=SNew(SHorizontalBox);
            Append(Leave,Button(TEXT("Начать заново"),[C]{C->OpenPanel(TEXT("Restart"));}),true);
            Append(Leave,Button(TEXT("Сохранить и выйти в меню"),[C]{C->ToTitle();}),true);
            Add(List,Leave);
        }
    }
};

} // namespace AlderUI

void AAlderHUD::BeginPlay()
{
    Super::BeginPlay();
    AAlderController* PC=Cast<AAlderController>(GetOwningPlayerController());
    if(!PC||!PC->IsLocalController()||!GetWorld())return;
    Viewport=GetWorld()->GetGameViewport();
    if(!Viewport.IsValid())return;
    SAssignNew(Shell,AlderUI::SAlderShell).Controller(PC);
    Viewport->AddViewportWidgetContent(Shell.ToSharedRef(),20);
}

void AAlderHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Viewport.IsValid()&&Shell.IsValid())Viewport->RemoveViewportWidgetContent(Shell.ToSharedRef());
    Shell.Reset();
    Super::EndPlay(Reason);
}
