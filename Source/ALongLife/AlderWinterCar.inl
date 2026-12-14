// Built after the door, window and bonnet pivots are known. Roof and hood
// deposits are shallow contoured caps rather than a second painted chassis.
{
    auto& SnowLayer=Extra.Glasswork;
    constexpr auto FogPath=TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour");
    SnowLayer.Flakes=VehicleMaterial(FogPath);
    SnowLayer.Frost=VehicleMaterial(FogPath);
    FRandomStream Freeze(0x714A);
    SnowLayer.TopGlass=D.Roof-GlassHeader;
    if(SnowLayer.Flakes&&GlassSpan>30.){
        // Share grid vertices across adjacent triangles. There are two
        // orientations so observers outside can see the same cleared arcs.
        auto& Sheet=SnowLayer.Pane;
        constexpr int Cols=76, Rows=32;
        const FVector Exterior=FVector(PaneRise,0,D.WindRake).GetSafeNormal();
        for(int J=0;J<=Rows;++J)for(int I=0;I<=Cols;++I){
            const double U=I/double(Cols),V=J/double(Rows);
            const double Across=(2.*U-1.)*(bFreight?
                (Site.Sub==TEXT("zil130")?93.:Site.Sub==TEXT("gazelle")?88.:114.)-1.9*V:
                D.HalfWidth*(.921-.126*V));
            const double Height=GlassSpan;
            const double Grain=Freeze.FRandRange(0.f,1.f);
            const auto Node=AlderWiper::Sample(U,V,Across,Height,D.HalfWidth,Grain);
            SnowLayer.Field.Add(FVector(Node.FirstPass,Node.Frost,Node.Pack));
            SnowLayer.Stroke.Add(FVector2D(-100.,0.));
            SnowLayer.Noise.Add(float(Node.Noise));
            const FColor FrostTint=Ink(Grain>.72?0xF5F9FF:Grain>.38?0xC9D9E7:0x9FBACE).ToFColor(false);
            for(int Side=0;Side<2;++Side){
                const double Delta=Side==0?-1.:1.;
                const int32 K=Sheet.P.Num();
                const FVector At(D.WindBase-2.-V*Height*D.WindRake/PaneLength,Across,
                    D.WindHeight+1.+V*Height*PaneRise/PaneLength);
                Sheet.P.Add(At+Exterior*(Delta*.085));
                Sheet.N.Add(Exterior*Delta);Sheet.UV.Add(FVector2D(U,V));
                Sheet.C.Add(FrostTint);Sheet.T.Add(FProcMeshTangent(FVector::RightVector,false));
                if(I==0||J==0)continue;
                const int32 Prev=K-2*(Cols+1);
                const int32 B=Side?K-2:Prev,C=Side?Prev:K-2;
                Sheet.I.Add(Prev-2);Sheet.I.Add(B);Sheet.I.Add(K);
                Sheet.I.Add(Prev-2);Sheet.I.Add(K);Sheet.I.Add(C);
            }
        }
        auto* Film=Make<UProceduralMeshComponent>(Rig.Root);
        Film->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Film->CreateMeshSection(0,Sheet.P,Sheet.I,Sheet.N,Sheet.UV,Sheet.C,Sheet.T,false);
        Film->SetMaterial(0,SnowLayer.Flakes);Film->SetCastShadow(false);
        Film->SetCullDistance(5500.f);Film->SetVisibility(false);
        SnowLayer.Flakes->SetScalarParameterValue(TEXT("Opacity"),1.f);
        SnowLayer.Film=Film;
    }
    // Side frost moves down with the glass and swings with the door.
    if(SnowLayer.Frost)for(int K=0;K<4;++K){
        const bool Left=(K&1)==0,Back=K>=2;
        const double Sign=Left?-1.:1.;
        const TCHAR* Key=Back?(Left?TEXT("window_rl"):TEXT("window_rr")):(Left?TEXT("window_fl"):TEXT("window_fr"));
        auto* const* WindowPart=Rig.Parts.Find(Key);
        const auto* Anchor=Rig.Pivots.Find(Key);
        if(!WindowPart||!Anchor)continue;
        const auto* Rear=Rig.Pivots.Find(Left?TEXT("window_rl"):TEXT("window_rr"));
        const double Span=bFreight?Front-(Site.Sub==TEXT("paz")?2.092:D.CabRear*.01+.11):
            Back?.76:Rear?(Anchor->X-Rear->X)*.01:bSky?1.22:1.04;
        if(Span<.45)continue;
        FBatch Rime;
        auto SidePoint=[&](double U,double V){
            const double TopInset=Back?0.:FMath::Min(Span*.43,D.WindRake*.007);
            const double Start=.05+TopInset*V;
            const double End=Span-.05-(Back?.05:.01)*V;
            return FVector(Sign*(-.015-V*(D.Van||D.Niva?.004:.079)),Start+(End-Start)*U,
                (D.WindHeight-Anchor->Z+V*(PaneRise-FMath::Max(GlassHeader,6.)))*.01);
        };
        for(int J=0;J<10;++J)for(int I=0;I<19;++I){
            const double U=I/19.,V=J*.1;
            const double Fringe=FMath::Max(FMath::Abs((U+.026)*2.-1.),FMath::Abs((V+.05)*2.-1.));
            const auto Tint=Ink(Freeze.FRandRange(0,1)<.45f?0xACCADA:0xD4E1EC);
            const auto Start=Rime.Sections[Glass].C.Num();
            for(double Out:{Sign,-Sign})
                Rime.Quad(Glass,SidePoint(U,V),SidePoint(U+1./19,V),SidePoint(U+1./19,V+.1),SidePoint(U,V+.1),{Out,0,0},Tint);
            auto& Colours=Rime.Sections[Glass].C;
            for(int32 N=Start;N<Colours.Num();++N)
                Colours[N].A=uint8(12.+235.*Ease(.42,.93,Fringe)*Freeze.FRandRange(.32f,1.f));
        }
        auto* Crystals=Emit(Rime,*WindowPart);
        Crystals->SetCastShadow(false);Crystals->SetCullDistance(3900.f);
        Crystals->SetMaterial(Glass,SnowLayer.Frost);Crystals->SetVisibility(false);
        SnowLayer.Side[K]=Crystals;
    }
    const bool LongHood=Site.Sub==TEXT("zil130");
    const double DropAtNose=LongHood?.298:Site.Sub==TEXT("gazelle")?.222:.062;
    auto SnowCap=[&](USceneComponent* Parent,double A,double B,double HalfSpan,double Crown,bool Bonnet){
        FBatch Sheet;
        // A wind-scoured lip, ridges across the centre and a roll at the
        // windscreen seal. Car paint remains visible at the rounded edge.
        auto DriftPoint=[&](int I,int J){
            const double U=(I-7)/7.,V=J*.1;
            const double Seam=FMath::Square(FMath::Square(U))*FMath::Abs(U);
            const double X=A+(B-A)*V;
            const double Edge=Ease(.83,1.,FMath::Abs(U))+Ease(.91,1.,FMath::Abs(V*2.-1.));
            const double Curl=Bonnet?.024*Ease(.79,1.,1.-V):0.;
            const double Depth=Bonnet?.047:.079;
            const double Micro=.004*FMath::Sin(I*3.1+J*2.7)+.004*FMath::Cos(I*.86-J*4.1);
            return FVector(U*HalfSpan*(.98-.064*FMath::Square(2.*V-1.)),-X,
                Depth+Micro+Curl-Crown*Seam-Edge*Depth*.69-(Bonnet?DropAtNose*V:0.));
        };
        for(int I=0;I<14;++I)for(int J=0;J<10;++J){
            const FVector A0=DriftPoint(I,J),A1=DriftPoint(I+1,J),A2=DriftPoint(I+1,J+1),A3=DriftPoint(I,J+1);
            const auto IvorySnow=Ink(Bonnet?0xE2E9F1:0xEAF1F8)*Freeze.FRandRange(.92f,1.f);
            Sheet.Quad(Canvas,A0,A1,A2,A3,FVector::UpVector,IvorySnow);
            auto Skirt=[&](FVector Q,FVector R,FVector Normal){
                Sheet.Quad(Canvas,Q,R,R-Lift(.038),Q-Lift(.038),Normal,Ink(0x9BAFC4));
            };
            if(!I)Skirt(A0,A3,{-1,0,0});
            if(I==13)Skirt(A1,A2,{1,0,0});
            if(!J)Skirt(A0,A1,{0,1,0});
            if(J==9)Skirt(A3,A2,{0,-1,0});
        }
        auto* Layer=Emit(Sheet,Parent);Layer->SetCullDistance(12000.f);
        Layer->SetCastShadow(false);Layer->SetVisibility(false);
        return Layer;
    };
    const double BackEdge=D.CabRear>0.?D.CabRear*.01+.03:Site.Sub==TEXT("niva21213")?-1.31:
        Site.Sub==TEXT("oka")?-1.16:Site.Sub==TEXT("w140")?-1.07:Site.Sub==TEXT("impreza")?-.79:
        Site.Sub==TEXT("chaser")?-.81:D.Van||D.Niva?-L+.18:bSky?-.71:-.91;
    SnowLayer.Roof=SnowCap(Rig.Root,BackEdge,Front-D.WindRake*.01-.052,LongHood?.965:W-.111,.038,false);
    if(auto* const* HoodPart=Rig.Parts.Find(TEXT("hood"))){
        const double Span=L-.062-Rig.Pivots.FindChecked(TEXT("hood")).X*.01;
        if(Span>.29)SnowLayer.Bonnet=SnowCap(*HoodPart,.017,Span,LongHood?.539:W-.11,.016,true);
    }
}
