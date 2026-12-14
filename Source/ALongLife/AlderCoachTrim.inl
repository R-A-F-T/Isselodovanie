// Occupied cars have their own close-range details. The cheap NPC rig still
// uses the two axles and one body from the catalogue.
{
    const bool Touring=Site.Sub==TEXT("bmw")||Site.Sub==TEXT("e39");
    const bool Jzx=Site.Sub==TEXT("mark2")||Site.Sub==TEXT("chaser");
    const bool RallyCabin=Site.Sub==TEXT("impreza");
    const bool Sport=Touring||Jzx||bSky||RallyCabin;
    const auto Black=Ink(0x141619),Polished=Ink(0xBDC3BE),Leather=Ink(RallyCabin?0x29354A:Jzx?0x4C4036:0x28282A);
    const auto Walnut=Ink(Jzx?0x885B36:0x5D3927),Plastic=Ink(D.Van?0x43463D:0x383B3E);
    const auto Bright=Ink(0xE0D9C2),Bronze=Ink(0xBA7D34);
    FBatch Fascia;
    const double HubZ=D.Hub.Z*.01,HubY=-D.Hub.X*.01;
    if(!bImported||!bLada){
        // Sweep the dash towards the centre stack. Leave an actual glovebox
        // recess instead of placing a handle over a solid block.
        const double GloveX=-DY;
        // Respect the actual rake and wrap-around corners of each GLB.
        // The UAZ screen curves back above the outer air vents.
        const double DepthLimit=Touring?.207:D.Van?.218:D.Niva?.312:Site.Sub==TEXT("priora")?.263:.334;
        const double WidthLimit=W*(Touring||D.Van||Site.Sub==TEXT("priora")?1.56:1.64);
        Fascia.Box(Rust,{0,HubY-(DepthLimit+.117)*.5,HubZ+.059},{WidthLimit,DepthLimit-.117,.076},Plastic);
        Fascia.Box(Rust,{0,HubY-(D.Van?.236:.312),HubZ-.054},{WidthLimit,.054,.157},Black);
        Fascia.Box(Rust,{DY,HubY-.197,HubZ-.054},{.45,.186,.157},Plastic);
        Fascia.Box(Rust,{GloveX,HubY-.194,HubZ-.137},{.392,.20,.021},Black);
        for(double K:{-1.,1.}){
            Fascia.Box(Rust,{GloveX+K*.191,HubY-.194,HubZ-.048},{.012,.194,.161},Black);
            const double X=K*W*.737;
            Fascia.Box(Rust,{X,HubY-.156,HubZ+.004},{.124,.087,.118},Plastic);
            Fascia.Box(Rust,{X,HubY-.109,HubZ+.015},{.111,.012,.073},Black);
            for(int J=0;J<5;J++)
                Fascia.Box(Rust,{X,HubY-.10,HubZ-.01+J*.013},{.102,.015,.005},Trim);
        }
        // Ribbed instrument hood, with a thin brushed lip.
        for(int I=0;I<16;I++){
            auto Edge=[&](int N,double Reach){
                const double T=PI*N/16.;
                return FVector(DY+.146*FMath::Cos(T),HubY-Reach,HubZ+.017+.09*FMath::Sin(T));
            };
            const FVector Normal=(Edge(I,.074)+Edge(I+1,.074))*.5-FVector(DY,HubY-.074,HubZ+.017);
            for(const auto& Out:{Normal,-Normal})
                Fascia.Quad(Rust,Edge(I,.071),Edge(I+1,.071),Edge(I+1,.205),Edge(I,.205),Out,Black);
            Fascia.Rod(Rust,Edge(I,.071),Edge(I+1,.071),.004,.004,5,Leather);
        }
        const double Depth=HubY-.142;
        const bool Veneer=(Sport&&!RallyCabin)||Site.Sub==TEXT("w140")||Site.Sub==TEXT("gaz24")||Site.Sub==TEXT("vaz2106");
        Fascia.Box(Veneer?Board:Rust,{GloveX,Depth,HubZ+.052},{.412,.025,.048},Veneer?Walnut:Plastic);
        for(double K:{-.022,.022})
            Fascia.Box(Zinc,{GloveX,Depth+.014,HubZ+.052+K},{.412,.006,.003},Polished);
        for(int J=0;J<3;J++){
            const double Angle=.03*J;
            Fascia.Box(Paper,{GloveX+.042,HubY-.178,HubZ-.122+.006*J},{.19,.114,.006},J==2?Ink(0xB9AA7F):Bright,Angle);
        }
        Fascia.Box(Rust,{GloveX-.108,HubY-.158,HubZ-.101},{.072,.09,.052},Ink(0x6E2520));
        Fascia.Box(Paper,{GloveX-.108,HubY-.112,HubZ-.101},{.048,.002,.023},Bright);
        Fascia.Rod(Rust,{DY,HubY-.026,HubZ-.006},{DY,HubY-.14,HubZ-.051},.036,.047,12,Black);
        if(bSky&&bImported)
            Fascia.Rod(Rust,{DY-.078,HubY-.101,HubZ-.02},{DY+.078,HubY-.101,HubZ-.02},.029,.029,9,Black);
    }
    // A tilted rim with recesses, seam tabs, a horn pad and model-specific
    // spokes. Imported R34 and 2107 receive only their original moving rim.
    if(!Rig.Parts.Contains(TEXT("steering"))){
        FBatch Wheel;
        const double Radius=GripRadius(Site.Sub)*.01;
        const FVector Vertical=GripAxis(Site.Sub);
        const FVector Y(0.,-Vertical.X,Vertical.Z),Normal(0.,Vertical.Z,Vertical.X);
        const FVector X(1.,0.,0.);
        auto Rim=[&](int K,double Inset=0.){
            const double Phi=PI*K/20.;
            return (X*FMath::Cos(Phi)+Y*FMath::Sin(Phi))*(Radius-Inset);
        };
        for(int I=0;I<40;++I){
            const double R=Sport?.019:.015;
            Wheel.Rod(Rust,Rim(I),Rim(I+1),R,R,8,(I==9&&Touring)||(RallyCabin&&(I==9||I==10))?Bronze:Leather);
            if(Sport&&I%2==0)Wheel.Rod(Canvas,Rim(I,.011)+Normal*.015,Rim(I+1,.011)+Normal*.015,
                .0016,.0016,4,Jzx?Bronze:Ink(0x9E3F37));
        }
        for(double Side:{-1.,1.}){
            const FVector Arm=X*Side*Radius;
            Wheel.Rod(Rust,Arm*.25,Arm*.96-Y*.018,.034,.022,8,Leather);
            Wheel.Rod(Zinc,Arm*.38+Normal*.027,Arm*.82+Normal*.018-Y*.012,.007,.004,5,Sport?Polished:Trim);
            if(Jzx||Touring)Wheel.Rod(Rust,-Y*.041,-Y*(Radius-.021)+Arm*.42,.022,.017,6,Leather);
        }
        if(!Jzx&&!Touring)Wheel.Rod(Rust,-Y*.03,-Y*Radius,.025,.016,8,Leather);
        Wheel.Rod(Rust,-Normal*.038,Normal*.023,.069,.061,12,Black);
        Wheel.Rod(Rust,Normal*.023,Normal*.032,.057,.051,12,Leather);
        Wheel.Rod(Zinc,Normal*.032,Normal*.037,.023,.021,12,Polished);
        Wheel.Rod(Rust,Normal*.037,Normal*.039,.018,.018,12,Black);
        if(Touring)for(int Q=0;Q<4;++Q){
            const FVector Centre=Normal*.04;
            Wheel.Face(Glass,Centre,Centre+Rim(10*Q)*.083,Centre+Rim(10*Q+10)*.083,
                       Normal,Q%2?Ink(0x3477AF):Bright);
        }
        PartAt(TEXT("steering"),Wheel,D.Hub)->SetCullDistance(2000.f);
    }
    // Inner door cards are mounted to the actual imported hinge so the
    // grab handle and window switch follow a door all the way open.
    for(double Side:{-1.,1.}){
        auto* Door=Rig.Parts.FindRef(Side<0.?TEXT("door_fl"):TEXT("door_fr"));
        if(!Door)continue;
        const auto Hinge=Door->GetRelativeLocation();
        const double At=(Hinge.X-D.Eye.X-12.)*.01;
        const double Inside=(D.HalfWidth-FMath::Abs(Hinge.Y)-13.)*.01*Side;
        const double PadZ=(D.Eye.Z-43.-Hinge.Z)*.01;
        FBatch Pull;
        Pull.Box(Rust,{Inside,At,PadZ},{.084,.438,.073},Leather);
        Pull.Box(Sport?Board:Rust,{Inside-Side*.042,At,PadZ},{.008,.431,.027},Sport?Walnut:Plastic);
        Pull.Box(Rust,{Inside,At-.109,PadZ+.044},{.062,.105,.021},Black);
        for(double K:{-.021,.021})
            Pull.Box(Zinc,{Inside,At-.109+K,PadZ+.057},{.04,.032,.01},K<0?Trim:Steel);
        Pull.Rod(Rust,{Inside,At+.1,PadZ},{Inside+Side*.031,At-.062,PadZ+.121},.019,.026,8,Plastic);
        Pull.Box(Zinc,{Inside,At-.114,PadZ+.125},{.021,.096,.014},Polished);
        auto* Card=Emit(Pull,Door);Card->SetCullDistance(1450.f);Card->SetCastShadow(false);
    }
    // The gear stick partly disappears into nested leather gaiter folds.
    for(int K=0;K<5;++K){
        const double Height=.018*K;
        const FVector Foot(0,-DX-.25+.011*K,D.Eye.Z*.01-.653+Height);
        Fascia.Rod(Rust,Foot,Foot+FVector(0,.006,.022),.085-.011*K,.074-.011*K,10,K%2?Leather:Black);
    }
    if(!Fascia.Sections[Rust].P.IsEmpty()){
        auto* CabinTrim=Emit(Fascia,Rig.Root);
        CabinTrim->SetCullDistance(1800.f);CabinTrim->SetCastShadow(false);
    }
    FBatch Outside;
    if(Touring||Jzx){
        // Valance, recessed fog lamps and separate twin tailpipes.
        for(double Side:{-1.,1.}){
            const double X=Side*(Touring?.576:.534),Y=Touring?-2.271:-2.291;
            Outside.Box(Rust,{X,Y,.319},{.238,.057,.093},Black);
            Outside.Box(Zinc,{X,Y-.033,.319},{.199,.015,.067},Polished);
            Outside.Box(Glass,{X,Y-.044,.319},{.184,.011,.054},Ink(Touring?0xEBC581:0xD5D5C9));
            for(int K=-3;K<=3;K++)
                Outside.Box(Glass,{X+.022*K,Y-.051,.319},{.004,.004,.053},Steel);
            const double Pipe=-.456+.049*Side;
            Outside.Rod(Zinc,{Pipe,L-.38,.238},{Pipe,L+.009,.215},.041,.044,12,Steel);
            Outside.Rod(Rust,{Pipe,L+.009,.215},{Pipe,L+.011,.215},.036,.036,12,Black);
        }
        for(int I=0;I<4;I++)
            Outside.Box(Rust,{0.,Touring?-2.303:-2.36,.281+.021*I},{.762,.018,.012},Black);
    }
    if(Touring){
        // E34 trim is split by moving panels. The kidneys follow the bonnet.
        FBatch Grille;
        for(double Side:{-1.,1.}){
            const FVector Origin(Side*.102,-1.421,-.216);
            Grille.Box(Zinc,Origin,{.199,.022,.159},Polished);
            Grille.Box(Rust,Origin-FVector(0,.014,0),{.178,.012,.142},Black);
            for(int I=-3;I<=3;I++)Grille.Box(Zinc,Origin+FVector(I*.024,-.024,0),{.008,.009,.134},Trim);
            for(int I=0;I<2;I++){
                const double LensX=Side*(I?.692:.491),LensY=I?-2.24:-2.273;
                for(int K=0;K<18;K++){
                    auto Edge=[&](int N){return FVector(LensX+.086*FMath::Cos(N*PI/9.),LensY,.659+.086*FMath::Sin(N*PI/9.));};
                    Outside.Rod(Zinc,Edge(K),Edge(K+1),.005,.005,5,Polished);
                }
            }
            Outside.Box(Glass,{Side*.799,-2.236,.666},{.066,.028,.115},Ink(0xC86C28));
            Outside.Box(Rust,{Side*.85,-.83,.782},{.016,.093,.037},Black);
            Outside.Box(Glass,{Side*.86,-.83,.782},{.007,.081,.028},Ink(0xC6792D));
            Outside.Box(Rust,{Side*.842,.0,.286},{.062,1.976,.066},Trim);
            Outside.Box(Zinc,{Side*.873,.0,.297},{.008,1.953,.009},Steel);
            for(int Row=0;Row<2;Row++){
                const TCHAR* Key=Row?(Side<0.?TEXT("door_rl"):TEXT("door_rr")):(Side<0.?TEXT("door_fl"):TEXT("door_fr"));
                if(auto* Door=Rig.Parts.FindRef(Key)){
                    const auto Pivot=Door->GetRelativeLocation();
                    FBatch Seam;
                    const double X=Side*(.852-FMath::Abs(Pivot.Y)*.01),Z=.737-Pivot.Z*.01;
                    const double Extent=Row?.656:.94;
                    Seam.Box(Rust,{X,Extent,Z-.118},{.012,.008,.481},Black);
                    Seam.Box(Zinc,{X,Extent*.5,Z+.094},{.015,Extent,.013},Polished);
                    Seam.Box(Rust,{X,Extent-.136,Z},{.031,.186,.051},Black);
                    Seam.Box(Zinc,{X+Side*.02,Extent-.136,Z+.009},{.014,.134,.015},Steel);
                    auto* EdgeTrim=Emit(Seam,Door);EdgeTrim->SetCastShadow(false);EdgeTrim->SetCullDistance(3700.f);
                }
            }
        }
        Grille.Rod(Zinc,{0,-1.265,-.067},{0,-1.265,-.059},.041,.039,18,Polished);
        Grille.Rod(Rust,{0,-1.265,-.059},{0,-1.265,-.057},.033,.033,18,Black);
        for(int I=0;I<4;I++){
            const FVector Hub(0,-1.265,-.056);
            auto Pnt=[&](int J){return Hub+FVector(.025*FMath::Cos(PI*.5*J),.025*FMath::Sin(PI*.5*J),0);};
            Grille.Face(Glass,Hub,Pnt(I),Pnt(I+1),FVector::UpVector,I%2?Bright:Ink(0x3175B8));
        }
        if(auto* Hood=Rig.Parts.FindRef(TEXT("hood"))){
            auto* Insert=Emit(Grille,Hood);Insert->SetCastShadow(false);Insert->SetCullDistance(4300.f);
        }
        // Tilt-and-slide lid, runners, seals and a fabric interior blind.
        for(double Side:{-1.,1.}){
            Outside.Box(Rust,{Side*.391,.099,H+.004},{.026,.627,.019},Black);
            Outside.Box(Rust,{0,.099+Side*.306,H+.004},{.793,.018,.019},Black);
            Outside.Box(Zinc,{Side*.39,.241,H+.012},{.012,.875,.01},Steel);
        }
        if(auto* Lid=Rig.Parts.FindRef(TEXT("sunroof"))){
            FBatch Blind;
            Blind.Box(Canvas,{0,.294,-.017},{.757,.582,.012},Plastic);
            Blind.Box(Rust,{0,.063,-.027},{.14,.033,.014},Black);
            Emit(Blind,Lid)->SetCastShadow(false);
        }
    }else if(Jzx){
        for(int K=0;K<4;++K){
            const double Z=.655+.031*K;
            Outside.Rod(Zinc,{-.29,-2.298,Z},{0,-2.325,Z},.006,.006,5,Polished);
            Outside.Rod(Zinc,{0,-2.325,Z},{.29,-2.298,Z},.006,.006,5,Polished);
        }
        Outside.Rod(Zinc,{0,-2.316,.71},{0,-2.344,.71},.04,.033,6,Bronze);
        FBatch Lip;
        Lip.Box(Zinc,{0,.479,.054},{1.269,.105,.032},Ink(0xE5DFD0));
        Lip.Box(Glass,{0,.534,.055},{.357,.009,.017},Ink(0x90281A));
        for(double Side:{-1.,1.})
            Lip.Box(Zinc,{Side*.51,.462,.024},{.084,.074,.054},Ink(0xE5DFD0));
        if(auto* Lid=Rig.Parts.FindRef(TEXT("trunk")))Emit(Lip,Lid)->SetCastShadow(false);
    }else if(D.Niva||D.Van){
        // Steel recovery eyes, a low roof basket and bolted rain-gutter feet.
        const double BasketLength=D.Van?1.84:1.28,BasketX=D.Van?.721:.634;
        const double BasketY=D.Van?.21:.386;
        for(double Side:{-1.,1.}){
            for(double K:{-.43,.43}){
                const double Y=BasketY+K*BasketLength;
                Outside.Box(Rust,{Side*BasketX,Y,H+.004},{.057,.069,.148},Black);
                Outside.Rod(Zinc,{Side*BasketX,Y,H+.039},{Side*BasketX,Y,H+.141},.013,.013,6,Steel);
                Outside.Box(Zinc,{Side*BasketX,Y,H+.017},{.079,.104,.018},Steel);
            }
            for(double Z:{.07,.141}){
                Outside.Rod(Rust,{Side*BasketX,BasketY-BasketLength*.5,H+Z},
                    {Side*BasketX,BasketY+BasketLength*.5,H+Z},.017,.017,7,Trim);
                Outside.Rod(Rust,{-BasketX,BasketY+Side*BasketLength*.5,H+Z},
                    {BasketX,BasketY+Side*BasketLength*.5,H+Z},.017,.017,7,Trim);
            }
            for(double End:{-1.,1.}){
                const double Rise=D.Van?.546:.435;
                const FVector Start(Side*.31,(L-.134)*End,Rise),Eye(Side*.31,(L+.019)*End,Rise);
                Outside.Rod(Zinc,Start,Eye,.031,.023,7,Steel);
                Outside.Rod(Oxide,Eye,Eye+Lift(.042),.021,.021,7,Ink(0xA6432F));
            }
        }
        for(int K=-3;K<=3;K++)
            Outside.Box(Rust,{0,BasketY+K*BasketLength*.13,H+.063},{BasketX*2.,.032,.024},Trim);
    }
    if(!Outside.Sections[Rust].P.IsEmpty()){
        auto* Metalwork=Emit(Outside,Rig.Root);Metalwork->SetCullDistance(6600.f);Metalwork->SetCastShadow(false);
    }
    if(!D.Van){
        FBatch Bass;
        Bass.Box(Canvas,{0,0,.142},{.54,.259,.284},Black);
        Bass.Rod(Rust,{0,.125,.14},{0,.145,.14},.134,.129,20,Trim);
        Bass.Rod(Zinc,{0,.145,.14},{0,.148,.14},.126,.122,20,Steel);
        FBatch ConeMesh;
        ConeMesh.Rod(Rust,{0,.149,.14},{0,.16,.14},.111,.087,20,Black);
        ConeMesh.Rod(Canvas,{0,.158,.14},{0,.173,.14},.047,.031,14,Leather);
        PartAt(TEXT("woofer_cone"),ConeMesh,{74.-D.HalfLength,-30.,D.CargoHeight()+1.})->SetCullDistance(1300.f);
        Bass.Rod(Rust,{.195,.132,.14},{.195,.155,.14},.036,.031,10,Trim);
        Bass.Rod(Rust,{.195,.155,.14},{.195,.156,.14},.027,.027,10,Black);
        for(int I=0;I<6;I++){
            const double A=PI*I/3.;
            Bass.Rod(Zinc,{.119*FMath::Cos(A),.148,.14+.119*FMath::Sin(A)},
                          {.119*FMath::Cos(A),.153,.14+.119*FMath::Sin(A)},.005,.004,5,Steel);
        }
        PartAt(TEXT("subwoofer"),Bass,{74.-D.HalfLength,-30.,D.CargoHeight()+1.})->SetCullDistance(1300.f);
    }
}
