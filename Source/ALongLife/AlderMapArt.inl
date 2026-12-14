// Flat vector artwork. A single batch carries terrain, roads, route and badges.
// Clip the actual polygons to a round aperture. A rectangular Slate scissor
// alone would still leave road ends and buildings visible beyond the rim.
struct FAtlasPaint
{
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 Layer;
    FVector2f Size,Middle;
    float Radius=0;
    TArray<FSlateVertex> Verts;
    TArray<SlateIndex> Indices;
    static constexpr int32 Planes=56;
    FVector2f Normals[Planes];

    FAtlasPaint(const FGeometry& Geometry,FSlateWindowElementList& Elements,int32 Level)
        :G(Geometry),Out(Elements),Layer(Level),Size(G.GetLocalSize()),Middle(Size*.5f){}
    static FVector2f Unit(float Angle){return {FMath::Cos(Angle),FMath::Sin(Angle)};}
    void RoundClip(float R)
    {
        Radius=R;
        for(int32 I=0;I<Planes;++I)Normals[I]=Unit(I*(6.2831853f/Planes));
    }
    void Flush()
    {
        if(Verts.IsEmpty())return;
        const auto Resource=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White(),Size,1.f);
        FSlateDrawElement::MakeCustomVerts(Out,Layer++,Resource,Verts,Indices,nullptr,0,0,ESlateDrawEffect::None);
        Verts.Reset();Indices.Reset();
    }
    void Fill(const FVector2f* Points,int32 N,FLinearColor Tint)
    {
        if(N<3)return;
        if(Verts.Num()+N>48000)Flush();
        const int32 Base=Verts.Num();
        const auto Color=Tint.ToFColor(true);
        for(int32 I=0;I<N;++I){
            Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),
                Points[I],FVector2f(.5f,.5f),Color,FColor::White));
            if(I<2)continue;
            Indices.Add(SlateIndex(Base));Indices.Add(SlateIndex(Base+I-1));Indices.Add(SlateIndex(Base+I));
        }
    }
    void Polygon(const FVector2f* Points,int32 N,FLinearColor Tint)
    {
        if(Radius<=0){Fill(Points,N,Tint);return;}
        bool Inside=true;
        for(int32 I=0;I<N;++I)if((Points[I]-Middle).SizeSquared()>Radius*Radius){Inside=false;break;}
        if(Inside){Fill(Points,N,Tint);return;}
        // Convex input has at most 64 vertices. A half-plane adds at most one.
        FVector2f A[64+Planes],B[64+Planes];
        for(int32 I=0;I<N;++I)A[I]=Points[I];
        FVector2f* Src=A;
        FVector2f* Dst=B;
        for(const auto Normal:Normals){
            auto Offset=[&](FVector2f P){const auto V=P-Middle;return V.X*Normal.X+V.Y*Normal.Y-Radius;};
            int32 Count=0;
            auto Last=Src[N-1];
            float Prev=Offset(Last);
            for(int32 I=0;I<N;++I){
                const auto Current=Src[I];
                const float Value=Offset(Current);
                if((Prev<=0)!=(Value<=0))Dst[Count++]=Last+(Current-Last)*(Prev/(Prev-Value));
                if(Value<=0)Dst[Count++]=Current;
                Prev=Value;Last=Current;
            }
            if(Count<3)return;
            N=Count;std::swap(Src,Dst);
        }
        Fill(Src,N,Tint);
    }
    void Poly(std::initializer_list<FVector2f> P,FLinearColor Tint){Polygon(P.begin(),int32(P.size()),Tint);}
    void Rect(FVector2f At,FVector2f Extent,FLinearColor Tint)
    {
        Poly({At,At+FVector2f(Extent.X,0),At+Extent,At+FVector2f(0,Extent.Y)},Tint);
    }
    bool Visible(FVector2f P,float Margin) const
    {
        if(Radius>0)return (P-Middle).SizeSquared()<(Radius+Margin)*(Radius+Margin);
        return P.X>=-Margin&&P.Y>=-Margin&&P.X<Size.X+Margin&&P.Y<Size.Y+Margin;
    }
    void Disc(FVector2f At,float R,FLinearColor Tint,int32 N=24)
    {
        if(!Visible(At,R))return;
        FVector2f Points[64];
        N=FMath::Clamp(N,3,64);
        for(int32 I=0;I<N;++I)Points[I]=At+Unit(I*(6.2831853f/N))*R;
        Polygon(Points,N,Tint);
    }
    bool SegmentVisible(FVector2f A,FVector2f B,float Width) const
    {
        if(FMath::Max(A.X,B.X)<-Width||FMath::Max(A.Y,B.Y)<-Width||
           FMath::Min(A.X,B.X)>Size.X+Width||FMath::Min(A.Y,B.Y)>Size.Y+Width)return false;
        return Radius<=0||Visible(AtlasPoint(AlderRoad::project(Metres(Middle),Metres(A),Metres(B))),Width);
    }
    void Stroke(FVector2f A,FVector2f B,float Width,FLinearColor Tint)
    {
        if(!SegmentVisible(A,B,Width))return;
        const auto D=B-A;
        const float Len=D.Size();
        if(Len<.01f)return;
        const FVector2f Perp=FVector2f(-D.Y,D.X)*(.5f*Width/Len);
        Poly({A+Perp,B+Perp,B-Perp,A-Perp},Tint);
    }
    void Badge(FVector2f At,EPlace Group,float R,EArt Art)
    {
        const auto Deep=RGB(17,35,41);
        Disc(At,R+1.6f,Deep);
        Disc(At,R,AtlasTint(Group));
        auto P=[&](float X,float Y){return At+FVector2f(X,Y)*R;};
        auto Line=[&](float X,float Y,float U,float V){Stroke(P(X,Y),P(U,V),R*.2f,Deep);};
        if(Art==EArt::Rink){
            Line(.42f,-.64f,-.11f,.36f);Line(-.04f,.36f,-.62f,.36f);
            Disc(P(.35f,.48f),R*.16f,Deep,10);return;
        }
        if(Art==EArt::Drift){
            for(float S:{-.25f,.25f}){
                Line(S+.2f,-.58f,S-.09f,-.06f);Line(S-.09f,-.09f,S+.12f,.25f);Line(S+.12f,.2f,S-.08f,.58f);
            }
            return;
        }
        if(Art==EArt::Tube){
            Disc(At,R*.59f,Deep);Disc(At,R*.28f,AtlasTint(Group));
            Line(-.45f,.37f,-.69f,.59f);return;
        }
        if(Art==EArt::Kiosk){
            Poly({P(-.52f,-.26f),P(.52f,-.26f),P(.28f,.61f),P(-.28f,.61f)},Deep);
            for(float X:{-.28f,0.f,.28f})Disc(P(X,-.47f),R*.16f,Deep,8);
            Stroke(P(-.35f,.04f),P(.35f,.04f),.16f*R,AtlasTint(Group));return;
        }
        switch(Group){
            case EPlace::Fun:
                if(Art==EArt::Home||Art==EArt::Bath){
                    Poly({P(-.65f,-.04f),P(0,-.61f),P(.65f,-.04f)},Deep);
                    Rect(P(-.44f,-.08f),FVector2f(.88f,.58f)*R,Deep);
                    Rect(P(-.13f,.08f),FVector2f(.26f,.42f)*R,AtlasTint(Group));
                    break;
                }
                if(Art==EArt::Race){
                    Line(-.42f,-.58f,-.42f,.6f);
                    Poly({P(-.37f,-.58f),P(.58f,-.58f),P(.28f,-.25f),P(-.37f,-.25f)},Deep);
                    Poly({P(-.37f,-.25f),P(.28f,-.25f),P(.58f,.08f),P(-.37f,.08f)},Deep);
                    break;
                }
                if(Art==EArt::Shore||Art==EArt::Pool||Art==EArt::Beach){
                    Disc(P(.16f,-.29f),R*.3f,Deep,12);
                    Line(-.64f,.34f,-.22f,.13f);Line(-.22f,.13f,.16f,.34f);Line(.16f,.34f,.59f,.13f);
                    break;
                }
                if(Art==EArt::Court||Art==EArt::Tennis||Art==EArt::Football){
                    Disc(At,R*.59f,Deep,16);
                    Disc(At,R*.4f,AtlasTint(Group),16);
                    Line(-.5f,-.22f,.5f,.22f);Line(-.22f,.5f,.22f,-.5f);
                    break;
                }
                // Five-point star, built as ten triangles.
                for(int32 I=0;I<10;++I){
                    auto Star=[&](int32 Pt){return At+Unit(-1.571f+Pt*.6283185f)*(R*(Pt%2?.32f:.7f));};
                    Poly({At,Star(I),Star(I+1)},Deep);
                }break;
            case EPlace::Lake:
                for(float Y:{-.21f,.2f}){
                    Line(-.6f,Y+.12f,-.2f,Y-.08f);Line(-.2f,Y-.08f,.2f,Y+.12f);
                    Line(.2f,Y+.12f,.6f,Y-.08f);
                }break;
            case EPlace::Service:
                Poly({P(-.56f,-.25f),P(.56f,-.25f),P(.42f,.5f),P(-.42f,.5f)},Deep);
                Line(-.27f,-.25f,-.15f,-.56f);Line(.27f,-.25f,.15f,-.56f);Line(-.2f,-.56f,.2f,-.56f);break;
            case EPlace::Ride:
                Poly({P(-.63f,.28f),P(-.63f,-.09f),P(-.36f,-.46f),P(.36f,-.46f),P(.63f,-.09f),P(.63f,.28f)},Deep);
                Stroke(P(-.28f,-.2f),P(.28f,-.2f),R*.16f,AtlasTint(Group));
                Line(-.43f,.22f,-.43f,.52f);Line(.43f,.22f,.43f,.52f);break;
            case EPlace::Saved:
                Poly({P(-.44f,-.55f),P(.44f,-.55f),P(.44f,.14f),P(-.44f,.14f)},Deep);
                Poly({P(-.44f,.12f),P(0,.12f),P(-.44f,.6f)},Deep);
                Poly({P(.44f,.12f),P(0,.12f),P(.44f,.6f)},Deep);break;
            default:
                Poly({P(-.69f,.38f),P(-.11f,-.55f),P(.5f,.38f)},Deep);
                Poly({P(.03f,.38f),P(.39f,-.22f),P(.73f,.38f)},Deep);break;
        }
    }
};

class SAtlasCard : public SLeafWidget
{
    EArt Art=EArt::Town;
public:
    SLATE_BEGIN_ARGS(SAtlasCard){} SLATE_ARGUMENT(EArt, Art) SLATE_END_ARGS()
    void Construct(const FArguments& Args){Art=Args._Art;SetClipping(EWidgetClipping::ClipToBounds);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(92,74);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        FAtlasPaint D(G,Out,Layer);
        const auto Shade=RGB(24,52,61),Gold=RGB(255,215,145),Brick=RGB(220,103,71);
        const bool Blue=Art==EArt::Beach||Art==EArt::Shore||Art==EArt::Pool||Art==EArt::Home||Art==EArt::Shop;
        const auto Leaf=RGB(45,99,94);
        D.Rect({0,0},D.Size,Blue?RGB(122,201,204):RGB(240,162,112));
        D.Disc({66,17},10,Gold);
        D.Poly({{0,31},{33,10},{73,39},{0,46}},Blue?RGB(96,157,154):RGB(180,116,94));
        D.Poly({{19,45},{70,23},{93,35},{93,48}},Leaf);
        D.Rect({0,40},{94,36},Leaf);
        auto Tree=[&](float X,float Y,float H){
            D.Poly({{X-H*.24f,Y},{X,Y-H},{X+H*.24f,Y}},Shade);
            D.Rect({X-1,Y-3},{2,6},Shade);
        };
        Tree(6,48,29);Tree(14,48,36);Tree(21,46,22);Tree(87,48,26);
        switch(Art){
            case EArt::Rink:
                D.Rect({0,43},{94,34},RGB(167,212,223));D.Rect({0,43},{94,3},Brick);
                D.Rect({20,25},{51,23},Paper);D.Rect({19,24},{53,3},Brick);
                for(float X:{19.f,70.f})D.Rect({X,25},{3,25},Brick);
                for(int32 I=0;I<8;++I)D.Rect({25+I*6.f,27},{1,20},Muted);
                for(float Y:{32.f,38.f,44.f})D.Rect({22,Y},{48,1},Muted);
                D.Stroke({74,11},{51,57},4,Shade);D.Stroke({53,56},{28,56},6,Shade);
                D.Disc({59,64},5,Shade,14);D.Rect({56,61},{5,1},Muted);break;
            case EArt::Drift:
                D.Rect({0,43},{94,34},RGB(196,220,224));
                for(float X:{9.f,76.f}){
                    D.Poly({{X,55},{X+4,41},{X+8,55}},Brick);D.Rect({X+2,49},{4,2},Paper);
                }
                D.Poly({{16,75},{45,54},{51,54},{26,75}},Muted);
                D.Poly({{53,75},{63,54},{68,54},{63,75}},Muted);
                D.Poly({{22,41},{36,26},{55,26},{69,41}},Shade);
                D.Poly({{29,39},{38,29},{54,29},{63,39}},Aqua);
                D.Rect({15,40},{62,15},Brick);D.Rect({20,54},{10,5},Shade);D.Rect({59,54},{10,5},Shade);
                D.Rect({20,43},{11,5},Gold);D.Rect({61,43},{11,5},Gold);D.Rect({35,43},{21,5},Shade);
                D.Rect({40,50},{12,4},Paper);break;
            case EArt::Tube:
                D.Poly({{0,26},{94,53},{94,75},{0,75}},RGB(175,213,225));
                D.Stroke({14,30},{36,49},1.6f,Shade);
                D.Stroke({51,55},{79,62},3,Paper);
                D.Disc({43,47},21,Brick);D.Disc({43,46},16,Gold);D.Disc({43,46},10,Shade);
                D.Stroke({28,33},{36,40},4,Paper);D.Stroke({49,53},{57,61},4,Paper);
                D.Disc({16,65},4,Paper);D.Disc({10,58},3,Paper);D.Disc({23,61},2,Paper);break;
            case EArt::Kiosk:
                D.Rect({0,47},{94,28},RGB(174,199,209));D.Rect({12,18},{68,48},Shade);
                D.Rect({18,26},{56,23},Gold);D.Rect({9,13},{74,9},Brick);
                for(int32 I=0;I<6;++I)D.Rect({12+I*12.f,13},{6,9},Paper);
                D.Rect({53,26},{3,22},Shade);D.Rect({16,48},{60,3},Brick);
                D.Rect({52,52},{15,11},Brick);D.Rect({55,55},{9,2},Paper);
                D.Poly({{23,31},{43,31},{39,46},{26,46}},RGB(152,72,37));D.Rect({32,26},{2,23},Shade);
                for(float Y:{34.f,37.f,40.f,43.f})D.Rect({27,Y},{12,1},Copper);
                for(float X:{58.f,64.f}){D.Rect({X,36},{3,11},Leaf);D.Rect({X,40},{3,3},Paper);}
                break;
            case EArt::Beach:
            case EArt::Pool:
            case EArt::Shore:
                D.Rect({0,44},{94,31},RGB(43,123,150));
                for(int32 I=0;I<9;++I)D.Rect({float((I*47)%85),float(46+(I*7)%27)},{11,1.3f},RGB(132,208,206));
                if(Art==EArt::Pool){
                    for(float X:{23.f,50.f}){
                        D.Stroke({X,61},{X,28},3,Paper);D.Stroke({X,28},{X-6,32},3,Paper);
                    }
                    for(float Y:{38.f,45.f,52.f})D.Stroke({23,Y},{50,Y},2,Paper);
                }else if(Art==EArt::Beach){
                    D.Poly({{0,52},{12,52},{92,67},{92,75},{0,75}},Gold);
                    D.Stroke({30,62},{42,27},2.4f,Shade);
                    D.Poly({{11,33},{29,21},{44,21},{57,29},{67,48}},Brick);
                    D.Poly({{26,37},{43,21},{44,42}},Paper);
                }else{
                    D.Poly({{22,49},{72,49},{60,58},{30,58}},Brick);
                    D.Rect({22,48},{50,2},Paper);D.Rect({25,41},{7,8},Shade);
                    D.Stroke({30,35},{57,59},2,Gold);
                }break;
            case EArt::Camp:
                D.Rect({0,51},{94,25},Shade);
                D.Poly({{32,57},{43,21},{59,57}},Brick);
                D.Poly({{39,57},{53,30},{55,57}},Gold);
                D.Stroke({26,54},{64,63},4,Paper);D.Stroke({26,63},{65,54},4,Paper);break;
            case EArt::Bowling:
                D.Poly({{27,35},{68,35},{88,75},{6,75}},Gold);
                for(float X:{38.f,54.f,46.f}){
                    const float Off=X==46.f?5.f:0.f;
                    D.Disc({X,22+Off},4.6f,Paper);
                    D.Rect({X-3,23+Off},{6,15},Paper);
                    D.Rect({X-3,27+Off},{6,3},Brick);
                    D.Disc({X,37+Off},6,Paper);
                }
                D.Disc({49,57},13,Brick);
                for(auto At:{FVector2f(48,50),FVector2f(53,53),FVector2f(47,56)})D.Disc(At,1.7f,Shade,10);
                break;
            case EArt::Football:
                D.Rect({22,27},{47,24},Paper);
                D.Rect({25,30},{41,21},Leaf);
                for(float X:{30,38,46,54,62})D.Rect({X,29},{1,22},Paper);
                D.Disc({50,49},17,Shade);D.Disc({50,49},15.5f,Paper);
                D.Disc({50,49},7,Shade,5);
                for(int32 I=0;I<5;++I){
                    const auto V=D.Unit(I*1.256637f);
                    D.Stroke(FVector2f(50,49)+V*6,FVector2f(50,49)+V*16,2,Shade);
                }
                break;
            case EArt::Tennis:
                D.Poly({{12,38},{78,38},{89,65},{3,65}},RGB(41,106,155));
                D.Stroke({9,47},{82,47},2,Paper);
                D.Stroke({44,41},{25,60},7,Gold);
                D.Disc({49,35},17,Shade);D.Disc({49,35},15,Brick);
                D.Disc({69,49},5,Paper);
                break;
            case EArt::Table:
            case EArt::Court:
                D.Poly({{15,39},{73,39},{89,65},{3,65}},Shade);
                D.Poly({{18,41},{71,41},{83,62},{8,62}},RGB(51,146,127));
                if(Art==EArt::Table){
                    D.Stroke({4,19},{49,57},2,Gold);
                    D.Disc({54,53},4,Paper);D.Disc({65,49},4,Brick);D.Disc({41,48},4,Gold);
                }else{
                    D.Disc({50,38},19,Shade);D.Disc({50,38},17,Brick);
                    D.Stroke({34,31},{66,45},2,Shade);D.Stroke({43,54},{57,22},2,Shade);
                    D.Stroke({36,47},{54,39},1.6f,Shade);D.Stroke({54,39},{60,26},1.6f,Shade);
                }break;
            case EArt::Auto:
            case EArt::Race:
                D.Rect({0,48},{94,27},Shade);D.Rect({0,65},{32,2},Gold);D.Rect({59,65},{34,2},Gold);
                D.Poly({{17,44},{32,29},{56,29},{73,44}},Paper);
                D.Poly({{24,42},{33,32},{55,32},{65,42}},Shade);
                D.Rect({45,31},{3,12},Paper);D.Rect({12,43},{68,12},Art==EArt::Race?Brick:Gold);
                for(float X:{26.f,66.f}){D.Disc({X,55},7,Ink);D.Disc({X,55},3,Paper);}
                D.Rect({74,45},{6,4},Paper);break;
            case EArt::Photo:
                D.Rect({18,33},{56,30},Shade);D.Rect({34,26},{24,8},Shade);
                D.Disc({46,48},12,Paper);D.Disc({46,48},9,Leaf);D.Disc({43,45},4,Shade);break;
            default:{
                const bool Retail=Art==EArt::Shop||Art==EArt::Service;
                if(Art==EArt::Town){
                    D.Rect({63,15},{10,44},Shade);D.Rect({60,12},{16,9},Brick);D.Rect({62,13},{12,2},Paper);
                }
                D.Rect({21,32},{48,27},Art==EArt::Bath?Brick:Gold);
                if(Retail){
                    D.Rect({17,26},{56,10},Brick);
                    for(int32 I=0;I<4;++I)D.Rect({17+I*14.f,26},{7,10},Paper);
                }else{
                    D.Rect({29,17},{6,17},Shade);
                    D.Poly({{14,34},{45,15},{76,34}},Shade);
                }
                D.Rect({30,40},{11,11},Leaf);D.Rect({50,39},{11,20},Shade);
                D.Rect({35,40},{1,11},Paper);D.Rect({30,45},{11,1},Paper);
                D.Poly({{50,59},{61,59},{72,75},{37,75}},RGB(191,159,115));
                if(Art==EArt::Bath){D.Disc({32,12},4,Paper);D.Disc({36,7},3,Paper);}
                if(Art==EArt::Trail){Tree(24,63,44);Tree(67,66,34);}
                break;
            }
        }
        D.Flush();return D.Layer;
    }
};
