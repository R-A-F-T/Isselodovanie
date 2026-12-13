#include "AlderUI.h"
#include "AlderController.h"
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

namespace AlderUI
{
using J = TSharedPtr<FJsonObject>;
using Values = TArray<TSharedPtr<FJsonValue>>;

FLinearColor RGB(uint8 R,uint8 G,uint8 B,uint8 A=255)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B,A));
}
const FLinearColor Ink=RGB(20,21,24), PanelInk=RGB(26,27,30,247), Paper=RGB(255,251,238),
    Aqua=RGB(169,207,204), Muted=RGB(183,185,189), Copper=RGB(249,183,94), Rule=RGB(68,69,72),
    Backdrop=RGB(19,20,23,227), SignBlue=RGB(38,88,157);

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
    return Model==TEXT("bike")||Model==TEXT("moped");
}
bool Bulky(const FString& Type){return Type==TEXT("beer_crate")||Type==TEXT("rod");}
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
    if(Type==TEXT("cigarettes"))return FString::Printf(TEXT("%d / 20 шт."),Left);
    if(Type==TEXT("beer_crate"))return FString::Printf(TEXT("%d / 12 бут."),Left);
    if(Num(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("alcohol"))>0.f){
        if(!Left)return TEXT("Пустая бутылка");
        return Flag(Instance,TEXT("open"))?FString::Printf(TEXT("%d гл."),Left):TEXT("Закрыта");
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
        Style.SetNormal(FSlateRoundedBoxBrush(Normal,6.f));
        Style.SetHovered(FSlateRoundedBoxBrush(Hover,6.f));
        Style.SetPressed(FSlateRoundedBoxBrush(Pressed,6.f));
        return Style;
    };
    static const FButtonStyle Main=Palette(Copper,RGB(255,209,148),RGB(222,159,74));
    static const FButtonStyle Secondary=Palette(RGB(48,50,54),RGB(68,70,75),RGB(39,40,44));
    return SNew(SButton).ButtonStyle(Primary ? &Main : &Secondary).IsEnabled(Enabled).ContentPadding(FMargin(12,8))
        .OnClicked_Lambda([Callback=MoveTemp(Callback)](){Callback();return FReply::Handled();})
        [Label(Caption,14,Primary ? Ink : Paper,true)];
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
    FString Uid;
    FString Caption;
    static TSharedRef<FPocketDrag> New(const FString& ItemUid,const FString& Name)
    {
        auto Op=MakeShared<FPocketDrag>();
        Op->Uid=ItemUid;
        Op->Caption=Name;
        Op->Construct();
        return Op;
    }
    virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
    {
        return Box(Label(Caption,13,Ink,true),Copper,FMargin(10,6));
    }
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
        const auto Caption=KeyId+TEXT("   ")+(Available?ItemName(C,Assigned):FString(TEXT("Свободно")));
        ChildSlot[Button(Caption,[C,Key=KeyId,Carry]{
            C->ItemAction(Carry?TEXT("bind"):TEXT("slot"),Key);
        },Carry&&Assigned==Held,Carry||Available)];
    }
    virtual FReply OnDrop(const FGeometry&,const FDragDropEvent& Event) override
    {
        const auto Op=Event.GetOperationAs<FPocketDrag>();
        auto* C=Owner.Get();
        if(!Op||!C||C->Panel!=TEXT("Bag"))return FReply::Unhandled();
        C->ItemAction(TEXT("bind"),KeyId+TEXT("/")+Op->Uid);
        return FReply::Handled();
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
    FString KeyId;
};

// Small, resolution independent silhouettes. Kept in Slate so menus need no texture import.
class SThingIcon : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SThingIcon) : _Side(38.f),_Controller(nullptr) {}
        SLATE_ARGUMENT(FString, TypeId)
        SLATE_ARGUMENT(FString, Uid)
        SLATE_ARGUMENT(FString, Caption)
        SLATE_ARGUMENT(float, Side)
        SLATE_ARGUMENT(AAlderController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        IconOwner=Args._Controller;
        Side=Args._Side>0?Args._Side:38.f;
        TypeId=Args._TypeId;
        Uid=Args._Uid;
        Caption=Args._Caption;
        if(!Uid.IsEmpty())SetCursor(EMouseCursor::GrabHand);
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if(Uid.IsEmpty()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        return FReply::Handled().CaptureMouse(AsShared()).DetectDrag(AsShared(),EKeys::LeftMouseButton);
    }
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if(!HasMouseCapture()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        auto* C=IconOwner.Get();
        if(C&&C->Panel==TEXT("Bag")&&!Uid.IsEmpty())C->ItemAction(TEXT("hold"),Uid);
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual FReply OnDragDetected(const FGeometry&,const FPointerEvent&) override
    {
        if(Uid.IsEmpty())return FReply::Unhandled();
        return FReply::Handled().BeginDragDrop(FPocketDrag::New(Uid,Caption));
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
        const auto Glass=RGB(90,158,118), Red=RGB(222,81,58);
        if(TypeId==TEXT("cigarettes")){
            Rect(0,8,6,22,27,Paper); Rect(1,8,6,22,8,Red); Rect(1,12,22,14,3,Ink);
        }else if(TypeId==TEXT("cigarette")){
            Rect(0,4,17,30,4,Paper); Rect(1,4,17,8,4,Copper); Rect(1,32,17,2,4,Red);
        }else if(TypeId==TEXT("lighter")){
            Rect(0,12,10,14,23,Red); Rect(1,12,5,9,7,Paper); Rect(1,22,7,4,5,Muted);
        }else if(TypeId==TEXT("beer_crate")){
            for(int32 I=0;I<4;I++){
                Rect(0,6+I*7,8,4,9,Glass);Rect(0,5+I*7,13,6,6,Glass);
            }
            Rect(1,3,17,32,15,Copper);
            for(int32 I=0;I<5;I++)Rect(2,7+I*5,20,3,9,Ink);
        }else if(TypeId==TEXT("lamp")){
            Rect(0,14,13,10,20,Muted); Rect(1,10,7,18,10,Paper); Rect(2,10,6,18,3,Copper);
        }else if(TypeId==TEXT("rod")){
            Rect(0,8,7,3,27,Copper); Rect(0,8,6,20,2,Copper);
            Rect(0,26,8,1,14,Muted); Rect(1,24,21,5,7,Paper); Rect(2,24,20,5,3,Red);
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
            Rect(1,14,13,12,12,Ink);Rect(2,16,15,8,8,Aqua);
            Rect(3,18,17,4,4,RGB(24,56,76));Rect(3,27,10,3,3,Red);Rect(2,7,16,4,10,Ink);
        }else if(TypeId==TEXT("fish")||TypeId==TEXT("grilled_fish")){
            const auto FishColor=TypeId==TEXT("fish")?Aqua:Copper;
            Rect(0,5,16,30,7,FishColor);Rect(0,12,13,16,13,FishColor);
            Rect(0,6,12,4,15,FishColor);Rect(2,27,17,3,3,Ink);
            if(TypeId==TEXT("grilled_fish"))for(int32 I=0;I<3;I++)Rect(1,15+4*I,16,2,8,RGB(127,75,27));
        }else if(TypeId==TEXT("cash")){
            Rect(0,4,10,30,18,Glass); Rect(1,6,12,26,14,Paper); Rect(2,15,14,8,10,Glass);
        }else if(!TypeId.IsEmpty()){
            const bool Clear=TypeId==TEXT("water")||TypeId==TEXT("five_lakes")||TypeId==TEXT("nemiroff")||TypeId==TEXT("russian_standard");
            Rect(0,16,5,6,10,Clear?Aqua:Glass); Rect(1,12,13,14,20,Clear?Aqua:Glass);
            const auto Band=TypeId==TEXT("okhota")?Red:TypeId==TEXT("garage_lemon")?Copper:
                TypeId==TEXT("baltika9")?SignBlue:TypeId==TEXT("water")?RGB(59,144,191):Paper;
            Rect(2,16,4,6,3,Paper);Rect(2,12,18,14,9,Band);
            Rect(3,15,21,8,3,TypeId==TEXT("baltika9")?Paper:Ink);
            Rect(3,13,14,1,17,RGB(252,252,239,134));Rect(2,16,9,6,2,Band);
        }
        return Layer+4;
    }
private:
    FString TypeId,Uid,Caption;
    float Side=38.f;
    TWeakObjectPtr<AAlderController> IconOwner;
};

// A vehicle's live position comes from the current snapshot. Never mutate the map just to render a pin.
TArray<J> MapSites(AAlderController* C)
{
    TArray<J> Out;
    for(const auto& V:Array(C->WorldData,TEXT("sites"))){
        const J Site=Obj(V);
        if(!Site||Str(Site,TEXT("name")).IsEmpty()||Str(Site,TEXT("kind"))==TEXT("vehicle"))continue;
        Out.Add(Site);
    }
    for(const auto& V:Array(C->State,TEXT("vehicles")))if(const J Car=Obj(V))Out.Add(Car);
    return Out;
}
J Destination(AAlderController* C)
{
    if(const J Route=Child(C->State,TEXT("race")))return Route;
    if(C->WaypointId.IsEmpty())return {};
    if(const J Car=CarFor(C,C->WaypointId))return Car;
    return ById(Array(C->WorldData,TEXT("sites")),C->WaypointId);
}

struct FRouteView
{
    FVector2f Centre{0,0};
    float HalfX=145, HalfZ=145;
    FRouteView(AAlderController* C,bool Wide)
    {
        if(!Wide){
            const auto Driver=Child(C->State,TEXT("player"));
            Centre={Num(Driver,TEXT("x")),Num(Driver,TEXT("z"))};
            HalfX=188;HalfZ=150;
            return;
        }
        // Fit the extent of the route, not a hard-coded town-sized square.
        const float Half=Num(C->WorldData,TEXT("halfSize"),1800.f);
        float MinX=-Half,MaxX=Half,MinZ=-Half,MaxZ=Half;
        auto Include=[&](float X,float Z){
            MinX=FMath::Min(MinX,X); MaxX=FMath::Max(MaxX,X);
            MinZ=FMath::Min(MinZ,Z); MaxZ=FMath::Max(MaxZ,Z);
        };
        for(const auto& V:Array(C->WorldData,TEXT("roads"))){
            const auto Road=Obj(V);
            Include(Num(Road,TEXT("x1")),Num(Road,TEXT("z1")));
            Include(Num(Road,TEXT("x2")),Num(Road,TEXT("z2")));
        }
        for(const auto& Site:MapSites(C))Include(Num(Site,TEXT("x")),Num(Site,TEXT("z")));
        for(const auto& V:Array(C->State,TEXT("friends"))){
            const auto Peer=Child(Obj(V),TEXT("player"));
            Include(Num(Peer,TEXT("x")),Num(Peer,TEXT("z")));
        }
        const auto Driver=Child(C->State,TEXT("player"));
        Include(Num(Driver,TEXT("x")),Num(Driver,TEXT("z")));
        Centre={(MinX+MaxX)*.5f,(MinZ+MaxZ)*.5f};
        HalfX=(MaxX-MinX)*.5f;HalfZ=(MaxZ-MinZ)*.5f;
    }
    FVector2f Project(FVector2f Size,float X,float Z) const
    {
        const float Zoom=FMath::Max(.001f,FMath::Min((Size.X-30.f)/HalfX,(Size.Y-30.f)/HalfZ)*.5f);
        return (FVector2f(X,Z)-Centre)*Zoom+Size*.5f;
    }
};

class SRouteMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SRouteMap) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
        SLATE_ARGUMENT(bool, Wide)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Owner=Args._Controller; bWide=Args._Wide;
        SetClipping(EWidgetClipping::ClipToBounds);
        SetCursor(EMouseCursor::Crosshairs);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(520,360);}
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        auto* C=Owner.Get();
        if(!C||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        const FVector2f Size(G.GetLocalSize()), Here(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
        const FRouteView View(C,bWide);
        float NearestSq=16.f*16.f;
        J Hit;
        for(const auto& P:MapSites(C)){
            const float Dist=(View.Project(Size,Num(P,TEXT("x")),Num(P,TEXT("z")))-Here).SizeSquared();
            if(Dist<NearestSq){NearestSq=Dist;Hit=P;}
        }
        if(Hit)C->SetWaypoint(Str(Hit,TEXT("id")));
        return FReply::Handled();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        AAlderController* C=Owner.Get();if(!C)return Layer;
        const FVector2f Size(G.GetLocalSize());
        const FRouteView View(C,bWide);
        auto P=[&](float X,float Z){return View.Project(Size,X,Z);};
        auto Path=[&](int32 Z,TArray<FVector2f> Points,FLinearColor Col,float W=1.f){
            FSlateDrawElement::MakeLines(Out,Layer+Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Col,true,W);
        };
        auto Rect=[&](int32 Z,FVector2f At,FVector2f Sz,FLinearColor Col){
            FSlateDrawElement::MakeBox(Out,Layer+Z,G.ToPaintGeometry(Sz,FSlateLayoutTransform(At)),White(),ESlateDrawEffect::None,Col);
        };
        Rect(0,{0,0},Size,RGB(30,48,57));
        for(int32 I=1;I<12;++I){
            const float X=Size.X*I/12.f,Y=Size.Y*I/12.f;
            Path(1,{{X,0},{X,Size.Y}},RGB(40,61,72));
            Path(1,{{0,Y},{Size.X,Y}},RGB(40,61,72));
        }
        for(const auto& V:Array(C->WorldData,TEXT("lakes"))){
            const J Lake=Obj(V);
            const float X=Num(Lake,TEXT("x")),Z=Num(Lake,TEXT("z")),Rx=Num(Lake,TEXT("rx")),Rz=Num(Lake,TEXT("rz"));
            for(int32 I=-24;I<=24;++I){
                const float T=I/24.f,D=Rx*FMath::Sqrt(FMath::Max(0.f,1.f-T*T));
                Path(2,{P(X-D,Z+Rz*T),P(X+D,Z+Rz*T)},RGB(52,127,162),2);
            }
        }
        for(const auto& V:Array(C->WorldData,TEXT("roads"))){
            const J R=Obj(V);
            const bool Main=Num(R,TEXT("width"))>=9.f;
            const auto A=P(Num(R,TEXT("x1")),Num(R,TEXT("z1"))),B=P(Num(R,TEXT("x2")),Num(R,TEXT("z2")));
            if(FMath::Max(A.X,B.X)<0||FMath::Min(A.X,B.X)>Size.X||FMath::Max(A.Y,B.Y)<0||FMath::Min(A.Y,B.Y)>Size.Y)continue;
            Path(3,{A,B},Main?RGB(217,180,118):RGB(115,136,149),Main?3.f:1.75f);
        }
        if(!bWide)for(const auto& V:Array(C->WorldData,TEXT("obstacles"))){
            const J R=Obj(V);
            const float W=Num(R,TEXT("w")),D=Num(R,TEXT("d"));
            Rect(4,P(Num(R,TEXT("x"))-W*.5f,Num(R,TEXT("z"))-D*.5f),P(W,D)-P(0,0),RGB(96,116,124));
        }
        for(const auto& S:MapSites(C)){
            const auto Q=P(Num(S,TEXT("x")),Num(S,TEXT("z")));
            const bool Car=!Str(S,TEXT("model")).IsEmpty();
            const float R=Car?2.8f:3.4f;
            Rect(5,Q-FVector2f(R),FVector2f(2*R),Car?Aqua:Paper);
        }
        for(const auto& V:Array(C->State,TEXT("friends"))){
            const auto Peer=Child(Obj(V),TEXT("player"));
            if(Str(Peer,TEXT("id"))==TEXT("local"))continue;
            const auto Q=P(Num(Peer,TEXT("x")),Num(Peer,TEXT("z")));
            const auto Pink=RGB(250,142,176);
            Path(6,{Q-FVector2f(4,0),Q+FVector2f(4,0)},Pink,3);
            Path(6,{Q-FVector2f(0,4),Q+FVector2f(0,4)},Pink,3);
        }
        if(const J Mark=Destination(C)){
            const auto Q=P(Num(Mark,TEXT("x")),Num(Mark,TEXT("z")));
            Path(6,{Q+FVector2f(0,-9),Q+FVector2f(9,0),Q+FVector2f(0,9),Q+FVector2f(-9,0),Q+FVector2f(0,-9)},Copper,2.4f);
        }
        const J Player=Child(C->State,TEXT("player"));const auto At=P(Num(Player,TEXT("x")),Num(Player,TEXT("z")));
        const float H=Num(Player,TEXT("heading"));const FVector2f F(FMath::Sin(H),-FMath::Cos(H)),R(-F.Y,F.X);
        Path(7,{At+F*10,At-F*5+R*5,At-F*3,At-F*5-R*5,At+F*10},RGB(112,253,189),2.6f);
        FSlateDrawElement::MakeText(Out,Layer+7,G.ToPaintGeometry(FSlateLayoutTransform(FVector2f(10,6))),
            FText::FromString(TEXT("С ↑")),Font(13,true),ESlateDrawEffect::None,Paper);
        return Layer+7;
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
    bool bWide=false;
};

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
        .Font(Font(Size,Bold)).ColorAndOpacity(Color).AutoWrapText(true);
}
FString RouteInfo(AAlderController* C)
{
    const J T=Destination(C), Player=Child(C->State,TEXT("player"));
    if(!T||!Player)return {};
    const float X=Num(T,TEXT("x"))-Num(Player,TEXT("x")),Z=Num(T,TEXT("z"))-Num(Player,TEXT("z"));
    const float Relative=FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(X,-Z)-Num(Player,TEXT("heading"))));
    const TCHAR* Bearing=FMath::Abs(Relative)<18?TEXT("прямо"):FMath::Abs(Relative)>146?TEXT("позади"):Relative>0?TEXT("правее"):TEXT("левее");
    const float Distance=Range(T,Player);
    const auto Social=Child(C->State,TEXT("social"));
    const FString Name=Flag(Social,TEXT("racing"))?FString(Flag(Social,TEXT("launched"))?TEXT("Финиш"):TEXT("Старт")):Str(T,TEXT("name"));
    return Name+TEXT("   /   ")+(Distance<4.f?FString(TEXT("На месте")):DistanceLabel(Distance)+TEXT("  •  ")+Bearing);
}
FString ItemVerb(AAlderController* C,const J& Instance)
{
    const auto Type=Str(Instance,TEXT("item"));
    if(Type==TEXT("lamp"))return Flag(Child(C->State,TEXT("effects")),TEXT("lamp"))?TEXT("Выключить"):TEXT("Включить");
    if(Type==TEXT("water"))return TEXT("Выпить");
    const auto Verb=Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("verb"));
    if(!Verb.IsEmpty())return Verb;
    if(Type==TEXT("beer_crate"))return Num(Instance,TEXT("left"))>0.f?TEXT("Достать бутылку"):TEXT("");
    if(Type==TEXT("cigarette")||Type==TEXT("cigarettes")||Type==TEXT("lighter"))
        return Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))?TEXT("Затянуться"):TEXT("Закурить");
    if(Num(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("alcohol"))>0.f&&Num(Instance,TEXT("left"))>0.f)
        return Flag(Instance,TEXT("open"))?TEXT("Отпить"):TEXT("Открыть");
    return {};
}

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
                if(C->Panel==TEXT("Title")&&bLan){bLan=false;Dirty=true;}
                else C->Back();
            }
            return FReply::Handled();
        }
        if(!C->bPlayingSession||C->Panel==TEXT("Restart")||C->Panel==TEXT("Title")||C->Panel==TEXT("Guide"))
            return FReply::Unhandled();
        if(K==EKeys::J&&C->Panel==TEXT("Actions")){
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
        if(!Changed&&!Dirty&&(LastPanel==TEXT("Play")||SeenRevision==C->Revision))return;
        if(Changed){
            LastPanel=C->Panel;
            bLan=false;bWide=false;BagTab=0;
            Scroll.Reset();SubScroll.Reset();StorageScroll.Reset();
        }
        Rebuild(C);
        if((Changed||LastPanel==TEXT("Title"))&&LastPanel!=TEXT("Play"))FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
    }
private:
    TWeakObjectPtr<AAlderController> Owner;
    TSharedPtr<SOverlay> Host;
    TSharedPtr<SScrollBox> Scroll, SubScroll, StorageScroll;
    FName LastPanel=NAME_None;
    int32 SeenRevision=-1;
    FString Address;
    bool Dirty=false,bLan=false,bWide=false;
    int32 BagTab=0;

    // Change the widget tree on Tick, never while a Slate button owns the pointer event.
    void Rebuild(AAlderController* C)
    {
        auto Offset=[](const TSharedPtr<SScrollBox>& S){return S?S->GetScrollOffset():0.f;};
        const float Top=Offset(Scroll),Sub=Offset(SubScroll),Storage=Offset(StorageScroll);
        SeenRevision=C->Revision; Dirty=false;
        Host->ClearChildren();Scroll.Reset();SubScroll.Reset();StorageScroll.Reset();
        if(C->Panel==TEXT("Play"))Host->AddSlot()[Field(C)];
        else if(C->Panel==TEXT("Title"))Host->AddSlot()[Title(C)];
        else Host->AddSlot()[Sheet(C)];
        if(Scroll&&Top>0)Scroll->SetScrollOffset(Top);
        if(SubScroll&&Sub>0)SubScroll->SetScrollOffset(Sub);
        if(StorageScroll&&Storage>0)StorageScroll->SetScrollOffset(Storage);
    }
    TSharedRef<SWidget> Title(AAlderController* C)
    {
        auto Content=SNew(SVerticalBox);
        auto Direction=SNew(SHorizontalBox);
        Append(Direction,Box(Label(TEXT("А-310"),14,Paper,true),SignBlue,FMargin(10,4)));
        Append(Direction,Label(TEXT(" ЧЕЛЯБИНСК   —   ТРОИЦК"),12,Aqua,true));
        Add(Content,Direction,0);
        Content->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
        Add(Content,Label(TEXT("ГДЕ-ТО\nНА УРАЛЕ"),45,Paper,true),5);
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
        Scene->AddSlot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(404)
            [Box(Content,RGB(14,22,32,231),FMargin(34,30))]];
        return Scene;
    }
    TSharedRef<SWidget> Field(AAlderController* C)
    {
        auto O=SNew(SOverlay).Visibility(EVisibility::HitTestInvisible);
        const auto Show=[](bool Value){return Value?EVisibility::HitTestInvisible:EVisibility::Collapsed;};
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18)[SNew(SBox).MaxDesiredWidth(354)
            .Visibility_Lambda([C,Show]{return Show((!C->WaypointId.IsEmpty()||Flag(Child(C->State,TEXT("social")),TEXT("racing")))&&!Tennis(C));})
            [Box(Live([C]{return RouteInfo(C);},13,Aqua,true),Backdrop,FMargin(12,7))]];
        O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(18)
            [Box(Live([C]{return Conditions(C);},13,Paper,true),Backdrop,FMargin(12,7))];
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
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(4).HeightOverride(4).Visibility_Lambda([C,Show]{return Show(!Tennis(C));})[Box(SNullWidget::NullWidget,Paper)]];
        auto Driver=SNew(SVerticalBox);
        Add(Driver,Live([C]{
            const J Car=CarFor(C,Driving(C));
            if(!Car)return FString();
            const int32 Gear=int32(Num(Car,TEXT("gear")));
            const FString Indicator=Gear<0?FString(TEXT("R")):Gear==0?FString(TEXT("N")):TEXT("D")+FString::FromInt(Gear);
            return FString::Printf(TEXT("%d км/ч   %s"),FMath::RoundToInt(FMath::Abs(Num(Car,TEXT("speed")))*3.6f),*Indicator);
        },22,Paper,true),0);
        Add(Driver,Live([C]{
            const J Car=CarFor(C,Driving(C));
            if(Str(Child(C->State,TEXT("drive")),TEXT("seat"))==TEXT("passenger"))return FString(TEXT("Пассажир   ·   J радио   ·   R MP3"));
            const auto Model=Str(Car,TEXT("model"));
            if(Model==TEXT("bike"))return FString(TEXT("Велосипед  ·  E слезть"));
            if(!Flag(Car,TEXT("ignition")))return FString(TEXT("Двигатель заглушён   ·   J ключ"));
            if(Num(Car,TEXT("fog"))>.54f&&!Flag(Car,TEXT("blower")))return FString(TEXT("Стекло запотело   ·   J обдув"));
            return FString::Printf(TEXT("%d об/мин  ·  %d%%"),int32(Num(Car,TEXT("rpm"))),int32(Num(Car,TEXT("health"))));
        },12,Aqua),0);
        Add(Driver,Live([C]{
            const auto Social=Child(C->State,TEXT("social"));
            if(Flag(Social,TEXT("racing"))&&Flag(Social,TEXT("launched")))
                return FString::Printf(TEXT("Заезд   %.1f с"),Num(C->State,TEXT("elapsed"))-Num(Social,TEXT("started")));
            if(Num(Social,TEXT("drift"))>=2.f)return FString::Printf(TEXT("Занос   %d"),FMath::RoundToInt(Num(Social,TEXT("drift"))));
            return FString();
        },12,Copper,true),0);
        O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(18)
            [SNew(SBox).Visibility_Lambda([C,Show]{return Show(!Driving(C).IsEmpty());})[Box(Driver,Backdrop,FMargin(14,8))]];
        auto InHand=SNew(SVerticalBox);
        Add(InHand,Live([C]{
            const J Hand=Child(C->State,TEXT("hand"));
            const FString Name=ItemName(C,Str(Hand,TEXT("item"))),Left=Remaining(C,Hand);
            return Left.IsEmpty()?Name:Name+TEXT("   ")+Left;
        },14,Paper,true),0);
        Add(InHand,Live([C]{
            const auto Verb=ItemVerb(C,Child(C->State,TEXT("hand")));
            if(Str(C->State,TEXT("held")).IsEmpty())return FString();
            const auto Place=Driving(C).IsEmpty()?FString(TEXT("T поставить  ·  G бросить")):
                Bulky(Str(C->State,TEXT("held")))?FString(TEXT("I карманы")):Riding(C)?FString(TEXT("G бросить")):FString(TEXT("T на сиденье  ·  G в окно"));
            return (Verb.IsEmpty()?FString():TEXT("E / F ")+Verb+TEXT("  ·  "))+Place;
        },11,Muted),0);
        Add(InHand,Live([C]{
            return FString(Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))?TEXT("Z стряхнуть пепел   ·   X потушить"):TEXT(""));
        },11,Copper),0);
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18)
            [SNew(SBox).MaxDesiredWidth(286).Visibility_Lambda([C,Show]{
                return Show(!Tennis(C)&&(!Str(C->State,TEXT("held")).IsEmpty()||Flag(Child(C->State,TEXT("smoke")),TEXT("lit"))));
            })[Box(InHand,Backdrop,FMargin(12,8))]];
        auto Prompt=SNew(SVerticalBox);
        Add(Prompt,Live([C]{
            if(Tennis(C))return FString(TEXT("ЛКМ + взмах мышью   ·   вверх — накат, вниз — подрезка   ·   A / D — направление   ·   J — выход"));
            const FString More=C->Actions.Num()>1?TEXT("   ·   J  ещё"):TEXT("");
            if(C->InteractionHint.IsEmpty())return C->Actions.IsEmpty()?FString():FString(TEXT("J  действия"));
            return TEXT("E   ")+C->InteractionHint+More;
        },14,Copper,true),0);
        Add(Prompt,Live([C]{return C->Notice;},13,Paper),0);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,86)
            [SNew(SBox).MaxDesiredWidth(544).Visibility_Lambda([C,Show]{
                return Show(Tennis(C)||!C->InteractionHint.IsEmpty()||!C->Notice.IsEmpty()||!C->Actions.IsEmpty());
            })[Box(Prompt,Backdrop,FMargin(12,8))]];
        return O;
    }
    FString PanelTitle(AAlderController* C) const
    {
        const FName P=C->Panel;
        if(P==TEXT("Actions"))return Str(C->Nearest,TEXT("name"));
        if(P==TEXT("Bag"))return TEXT("Инвентарь");
        if(P==TEXT("Inspect"))return TEXT("Осмотр");
        if(P==TEXT("Phone"))return TEXT("Телефон");
        if(P==TEXT("Map"))return TEXT("Троицкий тракт");
        if(P==TEXT("Guide"))return TEXT("Управление");
        if(P==TEXT("Restart"))return TEXT("Начать заново?");
        return C->InRoom()?TEXT("Комната LAN"):TEXT("Пауза");
    }
    TSharedRef<SWidget> Sheet(AAlderController* C)
    {
        const FName P=C->Panel;
        const bool Wide=P==TEXT("Bag")||P==TEXT("Map");
        auto Frame=SNew(SVerticalBox);
        auto Bar=SNew(SHorizontalBox);
        Append(Bar,Label(PanelTitle(C),26,Paper,true),true);
        Append(Bar,Button(TEXT("Назад   Esc"),[C]{C->Back();}));
        Add(Frame,Label(TEXT("ГДЕ-ТО НА УРАЛЕ     /     А-310"),11,Aqua,true),2);
        Add(Frame,Bar,6);Add(Frame,Line(),5);
        auto Body=SNew(SVerticalBox);
        Frame->AddSlot().FillHeight(1)[SAssignNew(Scroll,SScrollBox)+SScrollBox::Slot()[Body]];
        if(P==TEXT("Bag"))Bag(C,Body);
        else if(P==TEXT("Inspect"))Inspect(C,Body);
        else if(P==TEXT("Phone"))Phone(C,Body);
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
        if(P==TEXT("Bag")||P==TEXT("Inspect"))
            O->AddSlot()[SNew(SBackgroundBlur).BlurStrength(3.f).Visibility(EVisibility::HitTestInvisible)[SNullWidget::NullWidget]];
        O->AddSlot()[Box(SNullWidget::NullWidget,RGB(7,9,12,140))];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(12)
            [SNew(SBox).WidthOverride(P==TEXT("Bag")?1010.f:P==TEXT("Phone")?444.f:Wide?940.f:764.f).HeightOverride(P==TEXT("Restart")?310.f:626.f)
                [Box(Frame,PanelInk,FMargin(24,16))]];
        return O;
    }
    void ItemRow(AAlderController* C,const Column& List,const J& Instance,const FString& Store)
    {
        const FString Id=Store==TEXT("cabin")?Str(Instance,TEXT("id")):Str(Instance,TEXT("uid")),Type=Str(Instance,TEXT("item"));
        if(Id.IsEmpty()||Type.IsEmpty())return;
        const bool Held=Id==Str(Child(C->State,TEXT("hand")),TEXT("uid"));
        auto R=SNew(SHorizontalBox);
        Append(R,SNew(SThingIcon).Visibility(EVisibility::Visible).TypeId(Type).Uid(Store.IsEmpty()?Id:FString()).Caption(ItemName(C,Type)));
        auto Text=SNew(SVerticalBox);
        Add(Text,Label(ItemName(C,Type),14,Held?Copper:Paper,true),0);
        const auto Detail=Remaining(C,Instance);
        if(!Detail.IsEmpty())Add(Text,Label(Detail,12,Muted),0);
        Append(R,Text,true);
        if(Store.IsEmpty())Append(R,Button(Held?TEXT("В руке"):TEXT("Взять"),[C,Id]{C->ItemAction(TEXT("hold"),Id);},Held,!Held));
        else if(Store==TEXT("cabin"))Append(R,Button(TEXT("Поднять"),[C,Id]{C->ItemAction(TEXT("pickup"),Id);}));
        else Append(R,Button(TEXT("Забрать"),[C,Id,Store]{C->ItemAction(TEXT("take"),Store+TEXT("/")+Id);}));
        Add(List,Box(R,Held?RGB(46,57,67):Ink,FMargin(5,4)),2);
    }
#include "AlderPockets.inl"
    void Bag(AAlderController* C,const Column& List)
    {
        List->SetTag(TEXT("AlderInventory"));
        if(Tennis(C)){
            Add(List,Label(TEXT("Завершите партию через J, чтобы воспользоваться вещами."),15,Muted));
            return;
        }
        const J Hand=Child(C->State,TEXT("hand")),Smoke=Child(C->State,TEXT("smoke"));
        const FString Id=Str(Hand,TEXT("uid")),Type=Str(Hand,TEXT("item"));
        const bool Carry=!Id.IsEmpty(),OnFoot=Driving(C).IsEmpty();
        auto Nav=SNew(SHorizontalBox);
        const TCHAR* Names[]={TEXT("Всё"),TEXT("Карманы"),TEXT("Рюкзак"),TEXT("Крафт")};
        for(int32 I=0;I<4;I++)Append(Nav,Button(Names[I],[this,I]{
            BagTab=I;Dirty=true;
            if(SubScroll)SubScroll->SetScrollOffset(0);
        },BagTab==I),true);
        Append(Nav,Label(FString::Printf(TEXT("   С собой  %d"),Array(C->State,TEXT("bag")).Num()),13,Muted,true));
        Add(List,Nav,4);
        auto Columns=SNew(SHorizontalBox);
        auto BagItems=SNew(SVerticalBox);
        if(BagTab==3)Craft(C,BagItems);else PocketGrid(C,BagItems);
        Columns->AddSlot().FillWidth(1.38f).Padding(0,0,14,0)
            [SNew(SBox).HeightOverride(337)[SAssignNew(SubScroll,SScrollBox)+SScrollBox::Slot()[BagItems]]];

        auto Details=SNew(SVerticalBox);
        auto NameRow=SNew(SHorizontalBox);
        Append(NameRow,Label(Carry?ItemName(C,Type):FString(TEXT("Руки свободны")),18,Copper,true),true);
        if(Carry)Append(NameRow,Button(TEXT("Убрать"),[C]{C->ItemAction(TEXT("stash"));}));
        Add(Details,NameRow,4);
        if(Carry){
            auto Intro=SNew(SHorizontalBox);
            Append(Intro,SNew(SBox).WidthOverride(118).HeightOverride(95)
                [Box(Miniature(C,Type),Ink)]);
            auto Note=SNew(SVerticalBox);
            const auto Detail=Remaining(C,Hand);
            if(!Detail.IsEmpty())Add(Note,Label(Detail,14,Aqua,true),1);
            Add(Note,Label(Str(Child(Child(C->Definitions,TEXT("items")),Type),TEXT("description")),12,Muted),2);
            Add(Note,Button(TEXT("Осмотреть"),[C]{C->OpenPanel(TEXT("Inspect"));}),3);
            Append(Intro,Note,true);
            Add(Details,Intro,4);
            const FString Verb=ItemVerb(C,Hand);
            auto Buttons=SNew(SHorizontalBox);
            if(!Verb.IsEmpty())Append(Buttons,Button(Verb,[C,Id]{C->ItemAction(TEXT("use"),Id);},true),true);
            if(OnFoot||Type!=TEXT("rod")){
                if(!Riding(C))Append(Buttons,Button(OnFoot?TEXT("Поставить"):TEXT("На сиденье"),[C,Id]{C->ItemAction(TEXT("place"),Id);}),true);
                if(OnFoot||!Bulky(Type))Append(Buttons,Button(OnFoot||Riding(C)?TEXT("Бросить"):TEXT("В окно"),[C,Id]{C->ItemAction(TEXT("drop"),Id);}),true);
            }
            Add(Details,Buttons,4);
            if(Type==TEXT("cigarettes"))Add(Details,Button(TEXT("Достать одну сигарету"),[C,Id]{C->ItemAction(TEXT("single"),Id);}),3);
        }else Add(Details,Label(TEXT("Нажмите на название предмета, чтобы взять его в руку. Действия появятся здесь."),13,Muted));
        if(Flag(Smoke,TEXT("lit"))){
            auto Lit=SNew(SHorizontalBox);
            Append(Lit,Button(TEXT("Стряхнуть пепел"),[C]{C->ItemAction(TEXT("ash"));}));
            Append(Lit,Button(TEXT("Потушить"),[C]{C->ItemAction(TEXT("stub"));}));
            Add(Details,Lit,4);
        }
        Add(Details,Line(),6);
        const J Player=Child(C->State,TEXT("player"));
        const FString Drive=Driving(C);
        if(!OnFoot)for(const auto& V:Array(C->State,TEXT("drops"))){
            const auto Loose=Obj(V);
            if(Str(Loose,TEXT("cabin"))!=Drive)continue;
            Add(Details,Label(Flag(Loose,TEXT("floor"))?TEXT("На полу"):TEXT("На сиденье"),14,Aqua,true),3);
            ItemRow(C,Details,Loose,TEXT("cabin"));
        }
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
            const FString Space=FString::Printf(TEXT("%s   %d / %d"),OnFoot?TEXT("Багажник"):TEXT("Бардачок"),Stored.Num(),OnFoot?24:4);
            Add(Details,Label(Space+TEXT("   ·   ")+Str(Car,TEXT("name")),14,Aqua,true),3);
            if(Carry)Add(Details,Button(TEXT("Положить из руки"),[C,Store]{C->ItemAction(TEXT("put"),Store);}),3);
            for(const auto& Record:Stored)ItemRow(C,Details,Obj(Record),Store);
        }
        if(!StorageFound&&!Riding(C))Add(Details,Label(OnFoot?TEXT("Подойдите к открытому багажнику, чтобы переложить вещи."):
            TEXT("Откройте бардачок в салоне, чтобы переложить вещи."),14,Aqua),5);
        if(C->InRoom())Add(Details,Label(TEXT("B рядом с другом — предложить вещь из руки. Друг тоже нажимает B."),13,Muted));
        Columns->AddSlot().FillWidth(1)
            [SNew(SBox).HeightOverride(337)[SAssignNew(StorageScroll,SScrollBox)+SScrollBox::Slot()[Details]]];
        Add(List,Columns,7);
        Add(List,Line(),1);
        Add(List,Label(TEXT("Быстрый доступ  1–5     ·     Перетащите значок на нужную клавишу"),11,Muted,true),4);
        auto Slots=SNew(SHorizontalBox);
        for(int32 I=0;I<5;++I)Append(Slots,SNew(SQuickTarget).Controller(C).Index(I).Visibility(EVisibility::Visible),true);
        Add(List,Slots,2);
    }
    void Map(AAlderController* C,const Column& List)
    {
        auto Tools=SNew(SHorizontalBox);
        Append(Tools,Button(TEXT("Рядом"),[this]{bWide=false;Dirty=true;},!bWide));
        Append(Tools,Button(TEXT("Вся трасса"),[this]{bWide=true;Dirty=true;},bWide));
        const auto Length=Num(C->WorldData,TEXT("ringLength"));
        Append(Tools,Label(Length>0?FString(TEXT("   Круг   "))+DistanceLabel(Length):FString(),14,Aqua),true);
        Append(Tools,Button(TEXT("Снять метку"),[C]{C->SetWaypoint(FString());},false,!C->WaypointId.IsEmpty()));
        Add(List,Tools,6);
        auto Columns=SNew(SHorizontalBox);
        Columns->AddSlot().FillWidth(1.65f).Padding(0,0,12,0)[SNew(SRouteMap).Controller(C).Wide(bWide)];
        auto Places=SNew(SVerticalBox);
        const J Player=Child(C->State,TEXT("player"));
        auto Sites=MapSites(C);
        Sites.StableSort([&](const J& A,const J& B){return Range(A,Player)<Range(B,Player);});
        for(const auto& S:Sites){
            const FString Id=Str(S,TEXT("id"));
            const float X=Num(S,TEXT("x"))-Num(Player,TEXT("x")),Z=Num(S,TEXT("z"))-Num(Player,TEXT("z"));
            const FString Text=DistanceLabel(Range(S,Player))+TEXT("    ")+Str(S,TEXT("name"));
            Add(Places,Button(Text,[C,Id,X,Z,this]{
                C->SetWaypoint(Id);
                if(FMath::Abs(X)>188.f||FMath::Abs(Z)>150.f)bWide=true;
                Dirty=true;
            },C->WaypointId==Id),2);
        }
        Columns->AddSlot().FillWidth(1)[SNew(SBox).HeightOverride(360)[SAssignNew(SubScroll,SScrollBox)+SScrollBox::Slot()[Places]]];
        Add(List,Columns,6);
        const auto Info=RouteInfo(C);
        Add(List,Label(Info.IsEmpty()?FString(TEXT("Выберите точку на карте или в списке. Расстояния указаны по прямой.")):
            Info,14,Info.IsEmpty()?Muted:Copper,true),2);
        Add(List,Label(C->InRoom()?TEXT("Зелёная стрелка — вы. Голубые точки — машины. Розовые крестики — друзья."):
            TEXT("Зелёная стрелка — вы. Голубые точки — машины. Оранжевый ромб — ваш ориентир."),12,Muted),1);
    }
    void Actions(AAlderController* C,const Column& List)
    {
        if(C->Actions.IsEmpty())Add(List,Label(TEXT("Подойдите ближе к объекту.")));
        bool Primary=true;
        const FString Kind=Str(C->Nearest,TEXT("kind"));
        const bool Shop=Kind==TEXT("camp")||Kind==TEXT("store")||Kind==TEXT("outfit");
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
        Row(List,TEXT("Во дворе"),TEXT("WASD — движение, мышь — обзор. Shift — бег, Space — прыжок, Ctrl или C — присесть. E выполняет действие под прицелом. Удерживайте E или нажмите J для дополнительных действий."));
        Row(List,TEXT("За рулём"),TEXT("W — газ, S — тормоз и задний ход, A / D — руль, Space — ручник. Q меняет камеру. L — фары, V — стёкла, H — гудок, J — радио, R — MP3. P возвращает застрявшую машину на дорогу."));
        Row(List,TEXT("Посадка и выход"),TEXT("Наведитесь на сиденье и нажмите E или выберите место через J. Для выхода остановитесь и нажмите J, затем «Выйти из машины»."));
        Row(List,TEXT("Карманы и карта"),TEXT("I или Tab — инвентарь, 1–5 — быстрый выбор. E или F — использовать, ПКМ — осмотреть, T — поставить, G — бросить. Откройте багажник или бардачок и нажмите I для выбора вещи. M — карта и метка направления."));
        Row(List,TEXT("В салоне"),TEXT("T кладёт небольшую вещь на пассажирское место. Опустите стекло клавишей V, чтобы выбросить её через окно клавишей G. Чтобы подобрать вещь с пола, нажмите I и выберите «Поднять»."));
        Row(List,TEXT("Радио"),TEXT("J в машине — включить «Радио двора». Снаружи лучше слышно с открытыми окнами. Клавиша R включает ваши MP3 только у вас. В телефоне K можно включить караоке и выбрать колонку."));
        Row(List,TEXT("За столом"),TEXT("ЛКМ и взмах мышью — удар. Вверх — накат, вниз — подрезка. A / D меняют направление. Чтобы выйти, нажмите J и выберите «Закончить игру»."));
        Row(List,TEXT("В бане"),TEXT("Пройдите в парилку. E у камней — поддать пару, E у полка — сесть или встать. В предбаннике можно опрокинуть ведро воды. Дополнительные действия доступны через J."));
        Row(List,TEXT("Предметы"),TEXT("E на ящике — достать бутылку, ещё раз — открыть, затем отпить. E на пачке — закурить, Z — стряхнуть пепел, X — потушить. Для передачи выберите вещь в руке и нажмите B рядом с другом. Он подтверждает передачу клавишей B."));
        Row(List,TEXT("На рыбалке"),TEXT("E или ЛКМ — начать заброс и подсечь. Подматывайте короткими нажатиями. Если натяжение растёт, дайте леске слабину."));
        Row(List,TEXT("Связь и фото"),TEXT("K — телефон и действия с друзьями. N — фото, Y — селфи, удерживайте U для голоса на Mac по LAN. В телефоне можно начать заезд и позвонить другу."));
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
        Append(Top,Button(C->bSoundOn?TEXT("Звук вкл."):TEXT("Звук выкл."),[C]{C->ToggleSound();}),true);
        Add(List,Top,5);
        const auto Settings=Child(C->State,TEXT("settings"));
        const auto Use=[C](FString Id){C->Perform(TEXT("setting"),Id);};
        Add(List,Label(Conditions(C),14,Aqua,true),5);
        if(Room)Add(List,Label(FString::Printf(TEXT("В комнате  %d / 4   ·   Пока открыто меню, игра продолжается."),PlayerCount(C)),13,Muted));
        if(Guest)Add(List,Label(TEXT("Время и погоду выбирает создатель комнаты."),13,Muted));
        else{
            if(Room)Add(List,Label(TEXT("Сообщите друзьям ваш адрес в локальной сети и порт 7777."),13,Muted));
            auto Option=[&](const Strip& Bar,const TCHAR* Caption,const TCHAR* Key,const TCHAR* Id){
                Append(Bar,Button(Caption,[Use,Id]{Use(Id);},Str(Settings,Key)==Id),true);
            };
            auto Time=SNew(SHorizontalBox);
            Option(Time,TEXT("День"),TEXT("clock"),TEXT("day"));
            Option(Time,TEXT("Вечер"),TEXT("clock"),TEXT("summer-evening"));
            Option(Time,TEXT("Ночь"),TEXT("clock"),TEXT("night"));
            Option(Time,TEXT("Сутки за 4 минуты"),TEXT("clock"),TEXT("clock"));
            Option(Time,TEXT("Зафиксировать сейчас"),TEXT("clock"),TEXT("freeze"));
            Add(List,Time);
            auto Weather=SNew(SHorizontalBox);
            Option(Weather,TEXT("Ясно"),TEXT("weather"),TEXT("clear"));
            Option(Weather,TEXT("Дождь"),TEXT("weather"),TEXT("rain"));
            Option(Weather,TEXT("Гроза"),TEXT("weather"),TEXT("storm"));
            Option(Weather,TEXT("Туман"),TEXT("weather"),TEXT("fog"));
            Option(Weather,TEXT("Снег"),TEXT("weather"),TEXT("snow"));
            Option(Weather,TEXT("Меняется"),TEXT("weather"),TEXT("auto-weather"));
            Add(List,Weather);
            auto Camera=SNew(SHorizontalBox);
            Append(Camera,Button(Flag(Settings,TEXT("bob"))?TEXT("Камера подвижная"):TEXT("Камера спокойная"),[Use]{Use(TEXT("camera-bob"));}),true);
            Append(Camera,Button(Flag(Settings,TEXT("effects"))?TEXT("Эффекты вкл."):TEXT("Эффекты выкл."),[Use]{Use(TEXT("effects"));}),true);
            Add(List,Camera);
        }
        auto Options=SNew(SHorizontalBox);
        Append(Options,Button(Flag(Child(C->State,TEXT("smoke")),TEXT("visible"))?TEXT("Скрыть дым"):TEXT("Показать дым"),
            [C]{C->ItemAction(TEXT("toggle-smoke"));}),true);
        Append(Options,Button(TEXT("30 FPS"),[Use]{Use(TEXT("fps30"));},Num(Settings,TEXT("fps"))==30.f),true);
        Append(Options,Button(TEXT("60 FPS"),[Use]{Use(TEXT("fps60"));},Num(Settings,TEXT("fps"))==60.f),true);
        Add(List,Options);
        Add(List,Line(),5);
        auto Audio=SNew(SHorizontalBox);
        Append(Audio,Button(FString::Printf(TEXT("Радио двора   %d%%"),C->StationLevel),[C]{C->CycleStationLevel();}),true);
        Append(Audio,Button(TEXT("Добавить MP3"),[C]{C->ImportMusic();}),true);
        Append(Audio,Button(TEXT("Папка Music"),[C]{C->OpenMusicFolder();}),true);
        Add(List,Audio);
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
