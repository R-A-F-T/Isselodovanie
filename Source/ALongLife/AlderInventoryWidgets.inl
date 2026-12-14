// One gesture operates on one host-assigned object, including half-empty
// bottles. Pointer capture is released before dispatching a click. A drag
// only dispatches at a valid destination and Esc can always cancel it.
class SBagEntry : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBagEntry) {}
        SLATE_ARGUMENT(FString, Uid)
        SLATE_ARGUMENT(FString, Store)
        SLATE_ARGUMENT(FString, Caption)
        SLATE_ARGUMENT(TFunction<void(bool)>, Pick)
        SLATE_ARGUMENT(TSharedPtr<SWidget>, Inner)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Uid=Args._Uid;Store=Args._Store;Caption=Args._Caption;Pick=Args._Pick;
        SetCursor(EMouseCursor::GrabHand);
        ChildSlot[SNew(SOverlay)
            +SOverlay::Slot()[Args._Inner.ToSharedRef()]
            +SOverlay::Slot()[SNew(SBorder).BorderImage(White()).Padding(0)
                .BorderBackgroundColor(RGB(122,190,224,28))
                .Visibility_Lambda([this]{return IsHovered()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
                [SNullWidget::NullWidget]]];
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if(E.GetEffectingButton()==EKeys::RightMouseButton){
            if(Store.IsEmpty())Pick(true);
            return FReply::Handled();
        }
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        return FReply::Handled().CaptureMouse(AsShared()).DetectDrag(AsShared(),EKeys::LeftMouseButton);
    }
    virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
    {
        if(!HasMouseCapture()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        if(G.IsUnderLocation(E.GetScreenSpacePosition()))Pick(false);
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual FReply OnDragDetected(const FGeometry&,const FPointerEvent&) override
    {
        return FReply::Handled().BeginDragDrop(FPocketDrag::New(Uid,Caption,Store));
    }
private:
    FString Uid,Caption,Store;
    TFunction<void(bool)> Pick;
};

class SBagDestination : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBagDestination) {}
        SLATE_ARGUMENT(TFunction<void(const FPocketDrag&)>, MoveItem)
        SLATE_ARGUMENT(TSharedPtr<SWidget>, Inner)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        MoveItem=Args._MoveItem;
        ChildSlot[Args._Inner.ToSharedRef()];
    }
    virtual FReply OnDrop(const FGeometry&,const FDragDropEvent& D) override
    {
        const auto Op=D.GetOperationAs<FPocketDrag>();
        if(!Op)return FReply::Unhandled();
        MoveItem(*Op);
        return FReply::Handled();
    }
private:
    TFunction<void(const FPocketDrag&)> MoveItem;
};

// A worn highway ticket behind the turntable. The deck, registration marks,
// perforations and paper grain are generated in one small Slate vertex batch.
class SBagProof : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBagProof) {} SLATE_END_ARGS()
    void Construct(const FArguments&){SetClipping(EWidgetClipping::ClipToBounds);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1,1);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        FAtlasPaint D(G,Out,Layer);
        const float W=D.Size.X,H=D.Size.Y;
        if(W<40||H<40)return Layer;
        const auto Slate=RGB(32,49,60),Blue=RGB(73,98,110,66),Hash=RGB(153,187,190,115);
        D.Rect({0,0},D.Size,Slate);
        for(int32 I=0;I<13;++I)D.Disc(D.Middle,H*(.92f-.057f*I),RGB(123,158,179,9),32);
        for(float X=6;X<W;X+=11)D.Rect({X,H-5},{6,1},Hash);
        for(float X=7;X<W;X+=17)D.Rect({X,0},{1,H-9},Blue);
        for(float Y=6;Y<H-9;Y+=17)D.Rect({0,Y},{W,1},Blue);
        for(int32 I=0;I<340;++I){
            const float X=(I*97%347)*(W/347.f),Y=(I*I*11%349)*(H/349.f);
            D.Rect({X,Y},{1.f+float(I%3),1},I%2?RGB(204,222,210,29):RGB(3,14,22,27));
        }
        // Offset crop marks and a simple scale along the right margin.
        for(float SX:{-1.f,1.f})for(float SY:{-1.f,1.f}){
            const auto Edge=D.Middle+FVector2f((D.Middle.X-10)*SX,(D.Middle.Y-11)*SY);
            D.Stroke(Edge,Edge-FVector2f(11*SX,0),1.5f,Hash);
            D.Stroke(Edge,Edge-FVector2f(0,11*SY),1.5f,Hash);
        }
        for(int32 I=0;I<17;++I)D.Rect({W-21,D.Middle.Y+(I-8)*6},{I%4?4.f:9.f,1},Hash);
        D.Flush();return D.Layer;
    }
};
