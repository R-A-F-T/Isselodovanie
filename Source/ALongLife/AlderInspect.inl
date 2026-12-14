// Project the actual hand mesh into Slate. Copy vertex data once per panel,
// never hold a UProceduralMeshComponent after a pickup or a level transition.
class SObjectTurntable : public SLeafWidget
{
    struct FFace {
        FVector Points[3];
        FVector Normal;
        FLinearColor Tint;
    };
    TArray<FFace> Faces;
    FVector Centre=FVector::ZeroVector;
    double Diameter=1.,Yaw=23.,Pitch=-18.;
public:
    SLATE_BEGIN_ARGS(SObjectTurntable) {}
        SLATE_ARGUMENT(AAlderController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        SetClipping(EWidgetClipping::ClipToBounds);
        SetCursor(EMouseCursor::GrabHand);
        auto* C=Args._Controller;
        auto* Land=C?UGameplayStatics::GetActorOfClass(C,AAlderLandscape::StaticClass()):nullptr;
        if(!Land)return;
        FBox Bounds(ForceInit);
        const auto Sources=Land->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),FName(TEXT("InspectSource")));
        for(auto* Component:Sources){
            auto* Mesh=Cast<UProceduralMeshComponent>(Component);
            if(!IsValid(Mesh))continue;
            for(int32 Part=0;Part<Mesh->GetNumSections();Part++){
                const auto* Section=Mesh->GetProcMeshSection(Part);
                if(!Section)continue;
                const auto& V=Section->ProcVertexBuffer;
                const auto& Indices=Section->ProcIndexBuffer;
                for(int32 I=0;I+2<Indices.Num()&&Faces.Num()<12000;I+=3){
                    FFace Face;
                    for(int32 K=0;K<3;K++){
                        const auto& Vertex=V[Indices[I+K]];
                        Face.Points[K]=Vertex.Position;
                        Bounds+=Vertex.Position;
                    }
                    Face.Normal=V[Indices[I]].Normal;
                    const auto Color=V[Indices[I]].Color;
                    Face.Tint=FLinearColor(Color.R/255.f,Color.G/255.f,Color.B/255.f,1.f);
                    Faces.Add(Face);
                }
            }
            if(!Faces.IsEmpty())break;
        }
        if(!Faces.IsEmpty()){
            Centre=Bounds.GetCenter();
            Diameter=FMath::Max(1.,Bounds.GetSize().Size());
        }
    }
    bool HasModel() const { return !Faces.IsEmpty(); }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(360,270);}
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        return FReply::Handled().CaptureMouse(AsShared());
    }
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if(!HasMouseCapture()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
    {
        if(!HasMouseCapture())return FReply::Unhandled();
        Yaw=FMath::UnwindDegrees(Yaw+E.GetCursorDelta().X*.72);
        Pitch=FMath::Clamp(Pitch-E.GetCursorDelta().Y*.55,-85.,85.);
        Invalidate(EInvalidateWidgetReason::Paint);
        return FReply::Handled();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        if(Faces.IsEmpty())return Layer;
        const FVector2f Size(G.GetLocalSize());
        const float Zoom=.92f*FMath::Min(Size.X,Size.Y)/float(Diameter);
        const FQuat Rotation=FRotator(Pitch,0.,0.).Quaternion()*FRotator(0.,Yaw,0.).Quaternion();
        struct FProjected {FVector2f Points[3];float Depth;FColor Tint;};
        TArray<FProjected> List;
        List.Reserve(Faces.Num());
        for(const auto& Face:Faces){
            const auto Axis=Rotation.RotateVector(Face.Normal);
            if(Axis.X>.05)continue;
            FProjected Tri;
            Tri.Depth=0;
            for(int32 K=0;K<3;K++){
                const auto P=Rotation.RotateVector(Face.Points[K]-Centre);
                Tri.Points[K]=Size*.5f+FVector2f(float(P.Y),float(-P.Z))*Zoom;
                Tri.Depth+=float(P.X);
            }
            // The light stays fixed while the object turns. A cold rim on
            // the right keeps dark rubber and glass readable against the road.
            const float Sun=float(FMath::Max(0.,-.56*Axis.X-.46*Axis.Y+.67*Axis.Z));
            const float Rim=float(FMath::Max(0.,.31*Axis.X+.84*Axis.Y+.44*Axis.Z));
            FLinearColor Shade=Face.Tint*(.43f+Sun*.88f);
            Shade.R+=Rim*.05f;Shade.G+=Rim*.095f;Shade.B+=Rim*.16f;
            Shade.A=1.f;Tri.Tint=Shade.ToFColor(true);
            List.Add(Tri);
        }
        List.StableSort([](const FProjected& A,const FProjected& B){return A.Depth>B.Depth;});
        TArray<FSlateVertex> Verts;
        TArray<SlateIndex> Indices;
        Verts.Reserve(List.Num()*3);Indices.Reserve(List.Num()*3);
        for(const auto& Tri:List)for(const auto& Pt:Tri.Points){
            Indices.Add(SlateIndex(Verts.Num()));
            Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),
                Pt,FVector2f(.5f,.5f),Tri.Tint,FColor::White));
        }
        if(!Verts.IsEmpty()){
            const auto Resource=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White(),Size,1.f);
            FSlateDrawElement::MakeCustomVerts(Out,Layer,Resource,Verts,Indices,nullptr,0,0,ESlateDrawEffect::None);
        }
        return Layer;
    }
};

// The photographic viewfinder follows viewport dimensions, including Retina scaling.
class SPhotoFrame : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPhotoFrame) {} SLATE_END_ARGS()
    void Construct(const FArguments&){}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(360,270);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f Size(G.GetLocalSize()),Centre=Size*.5f;
        const float R=FMath::Min(Size.X,Size.Y)*.12f;
        TArray<FVector2f> Ring;
        for(int32 I=0;I<=80;I++){
            const float Angle=I*.078539816f;
            Ring.Add(Centre+FVector2f(FMath::Cos(Angle),FMath::Sin(Angle))*R);
        }
        FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Ring),ESlateDrawEffect::None,RGB(246,239,210,166),true,1.f);
        for(float X:{-1.f,1.f})for(float Y:{-1.f,1.f}){
            const auto Corner=Centre+FVector2f(Size.X*.39f*X,Size.Y*.38f*Y);
            TArray<FVector2f> Marks={Corner-FVector2f(32*X,0),Corner,Corner-FVector2f(0,32*Y)};
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Marks),ESlateDrawEffect::None,Paper,true,2.f);
        }
        return Layer;
    }
};
