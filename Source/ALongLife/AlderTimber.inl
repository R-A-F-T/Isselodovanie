// The distant silhouette is always there. A bounded set of movable meshes
// adds branchlets, hanging leaves and needle fans on the nearest trunks.
// All meshes are built once. Crossing a cell only changes transforms.
struct FCrownSpot {
    FVector BasePoint;
    double Height,Angle;
    bool Evergreen;
};
struct FCrownSlot {
    UProceduralMeshComponent* Mesh;
    int Target;
};
static constexpr int MaxCrowns=48;
TArray<FCrownSpot> CrownSpots;
TArray<FCrownSlot> CrownPool[2];
FVector LastGroveView=FVector(1.e6,1.e6,0);

void SpruceFans(FBatch& B,const FVector& Root,const FVector& Top,double H,double Az,bool Detail){
    const int Layers=Detail?9:5;
    const int Arms=Detail?7:5;
    for(int Layer=0;Layer<Layers;Layer++){
        const double Level=Detail?.235+.707*Layer/(Layers-1):.217+.652*Layer/(Layers-1);
        const double Radius=H*(1.-Level)*(.255+.015*FMath::Sin(3.*Layer));
        const FVector Origin=FMath::Lerp(Root,Top,Level);
        for(int I=0;I<Arms;I++){
            const double Phi=Az+2.*PI*I/Arms+Layer*2.39;
            const double Noise=FMath::Sin(3.83*Phi+2.17*I);
            const double Reach=Radius*(.97+.19*Noise);
            const FVector Along(FMath::Cos(Phi),FMath::Sin(Phi),0),S(-Along.Y,Along.X,0);
            const FVector Hub=Origin+Lift((Detail?.021:.033)*H*Noise);
            const FVector Ridge=Hub+Along*(Reach*.52)-Lift(Reach*.16);
            const FVector Tip=Hub+Along*Reach-Lift(Reach*(.49+.12*Noise));
            const FVector High=Hub+Lift(Detail?FMath::Min(.08*H,.82*Reach):FMath::Min(.147*H,1.07*Reach));
            const FVector Out=FVector::UpVector+Along*.84;
            const FLinearColor C=FMath::Lerp(Ink(0x1C3C32),Ink(0x588056),float(.17+.37*Level+.14*Noise));
            for(double Side:{-1.,1.}){
                const FVector Wing=Ridge+S*(Side*Reach*(Detail?.25:.43))-Lift(Reach*(.23+Side*.045));
                if(!Detail){
                    const FVector Edge=Wing+Along*(Reach*.12)-Lift(Reach*(.092+.073*Side));
                    B.Face(Pine,High,Edge,Tip,Out,C*float(.87+Side*.11));
                    if(I%2==Layer%2)B.Face(Pine,Edge,Ridge,Tip+S*(Side*Reach*.26)-Lift(Reach*.21),Out,C*.84f);
                    continue;
                }
                B.Face(Pine,High,Wing,Ridge,Out,C);
                B.Face(Pine,Ridge,Wing,Tip,Out,C*1.08f);
                for(int J=0;J<3;J++){
                    const double U=.27+.21*J;
                    const double Length=Reach*(.54-.09*J);
                    const FVector Start=Hub+Along*(Reach*U)-Lift(Reach*U*U*.49);
                    const FVector Mid=Start+(Along+S*(Side*1.26))*(Length*.37)-Lift(Length*.19);
                    const FVector End=Start+(Along+S*Side)*(.71*Length)-Lift(Length*(.7+Noise*.29));
                    B.Face(Pine,Start,Mid,End,Out,C*1.25f);
                    B.Face(Pine,Start+Along*(Length*.39)-Lift(Length*.21),Start,End,Out,C*.87f);
                    B.Face(Pine,Mid,End,End+Along*(Length*.28)+Lift(.13*Length),Out,C*.76f);
                }
            }
        }
    }
}
void WindbreakTree(FBatch& B,const FVector& Root,double H,FRandomStream& R,bool Evergreen,bool Near){
    const double Az=R.FRandRange(0.f,6.28f);
    const FVector Lean(FMath::Cos(Az)*.044*H,FMath::Sin(Az)*.044*H,0);
    const FVector Top=Root+Lift(H)+Lean;
    B.Rod(Evergreen?Bark:Birch,Root,FMath::Lerp(Root,Top,Evergreen?.985:.91),H*.014,.031,Near?5:3,
          Evergreen?Ink(0x5D493B):Ink(0xD6D3BE));
    CrownSpots.Add(FCrownSpot{Root,H,Az,Evergreen});
    if(Evergreen){
        // Keep the landscape seed and all existing collider coordinates.
        for(int Skip=0;Skip<(Near?36:20);Skip++)R.FRand();
        SpruceFans(B,Root,Top,H,Az,false);
        return;
    }
    const FLinearColor LeafTint=FMath::Lerp(Ink(0x476637),Ink(0x9CA851),float(.42+.33*FMath::Cos(Az)));
    if(Near){
        for(int I=1;I<5;I++){
            const double T=I*.093;
            const FVector Spot=FMath::Lerp(Root,Top,T);
            const double Radius=H*(.015-.011*T);
            B.Rod(Bark,Spot,Spot+Lift(.048+I*.009),Radius,Radius,4,Ink(0x43453A));
        }
    }
    for(int K=0;K<6;K++){
        const double Angle=K*2.39+Az,T=.342+.097*K;
        const FVector A=FMath::Lerp(Root,Top,T);
        const double Reach=H*(.232-.19*T);
        const FVector J=A+FVector(Reach*FMath::Cos(Angle),Reach*FMath::Sin(Angle),.166*H);
        if(Near)B.Rod(Birch,A,J,.052,.016,3,Ink(0xAEA991));
        LeafSpray(B,J,H*(.16-.062*T),Angle,LeafTint*(.83f+K*.04f),5,false);
    }
}
// At driving distance a forest needs mass, gaps and varied silhouettes.
// The existing crown pool adds the finer sprays when a trunk comes near.
void BackTree(FBatch& B,const FVector& Root,double H,double Angle,bool Evergreen){
    const FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0);
    const FVector Top=Root+Lift(H)+Axis*(.044*H);
    CrownSpots.Add(FCrownSpot{Root,H,Angle,Evergreen});
    const auto Trunk=FMath::Lerp(Root,Top,.76);
    const auto HueLeaf=Evergreen?FMath::Lerp(Ink(0x193D33),Ink(0x426440),float(.5+.48*Axis.X)):
                                  FMath::Lerp(Ink(0x496335),Ink(0x889844),float(.55+.35*Axis.Y));
    auto Ray=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0);};
    for(int I=0;I<3;++I){
        const auto U=Ray(Angle+I*2.*PI/3.),V=Ray(Angle+(I+1)*2.*PI/3.);
        B.Quad(Evergreen?Bark:Birch,Root+U*(H*.015),Root+V*(H*.015),Trunk+V*.042,Trunk+U*.042,
               U+V,Ink(Evergreen?0x503E33:0xC8C5AE));
    }
    const int Layers=Evergreen?4:3;
    for(int K=0;K<Layers;++K){
        const auto Q=FMath::Lerp(Root,Top,(Evergreen?.25:.43)+.163*K);
        const double Width=H*((Evergreen?.177:.158)-K*(Evergreen?.032:.019));
        const auto Peak=K==Layers-1?Top:Q+Lift(.283*H);
        for(int J=0;J<5;++J){
            const double A=Angle+K*2.39+J*2.*PI/5.;
            const FVector Along=Ray(A),Side(-Along.Y,Along.X,0);
            const FVector Tip=Q+Along*Width-Lift(Width*(.39+.32*FMath::Sin(3.*A)));
            const auto Span=Side*Width*(Evergreen?.53:.66);
            const auto Shade=HueLeaf*float(.72+.14*K+.11*FMath::Cos(A));
            const auto Upper=Tip+Span+Lift(Width*.31);
            const auto Lower=Tip-Span+Lift(.12*Width);
            if(Evergreen){
                const auto Needle=Tip+Along*(Width*.21)-Lift(Width*(.23+.14*FMath::Cos(7.*A)));
                B.Face(Pine,Peak,Lower,Needle,Along+FVector::UpVector,Shade);
                B.Face(Pine,Peak,Needle,Upper,Along+FVector::UpVector,Shade*.81f);
            }else{
                B.Face(Alder,Peak,Lower,Upper,Along+FVector::UpVector,Shade);
                B.Face(Alder,Lower,Upper,Tip-Lift(.93*Width),Along,Shade*.91f);
            }
        }
    }
}
void BuildCrownPool(){
    for(int Type=0;Type<2;Type++){
        for(int Slot=0;Slot<(Type?MaxCrowns:32);Slot++){
            FBatch B;
            const FVector End(.44,0,10.);
            const double Delta=.16*Slot;
            if(Type){
                SpruceFans(B,FVector::ZeroVector,End,10.,Delta+.42,true);
            }else{
                const FLinearColor Tint=FMath::Lerp(Ink(0x49652D),Ink(0x89A84B),float(.51+.28*FMath::Cos(Delta)));
                for(int K=0;K<15;K++){
                    const double A=Delta+K*2.395,T=.328+.038*K;
                    const FVector Hub=End*T;
                    const double Reach=(2.76-2.24*T)*(.87+.16*FMath::Cos(K*1.54));
                    const FVector Node=Hub+FVector(Reach*FMath::Cos(A),Reach*FMath::Sin(A),1.33);
                    B.Rod(Birch,Hub,Node,.062,.015,3,Ink(0xB1AE9E));
                    LeafSpray(B,Node,1.36-.61*T,A,Tint*(.81f+K*.021f),8,true);
                }
            }
            auto* Mesh=Emit(B);
            Mesh->SetVisibility(false);Mesh->SetCastShadow(true);
            if(!Type)BirchGroves.Add(Mesh);
            CrownPool[Type].Add(FCrownSlot{Mesh,-1});
        }
    }
}
void UpdateCrowns(const FVector& Position){
    if((Position-LastGroveView).SizeSquared()<16.)return;
    LastGroveView=Position;
    // Keep an ordered prefix of the nearest trunks for each species. Reuse
    // the same mesh on an existing tree so branch shape remains stable.
    for(int Type=0;Type<2;Type++){
        auto& Pool=CrownPool[Type];
        if(Pool.IsEmpty())continue;
        int Picks[MaxCrowns],Count=0;
        double Distances[MaxCrowns];
        for(int I=0;I<CrownSpots.Num();I++){
            const auto& Spot=CrownSpots[I];
            if(Spot.Evergreen!=(Type!=0))continue;
            const double Dist=(Position-Spot.BasePoint).SizeSquared();
            if(Dist>8100.||(Count==Pool.Num()&&Dist>=Distances[Count-1]))continue;
            if(Count<Pool.Num())Count++;
            int J=Count-1;
            while(J>0&&Distances[J-1]>Dist){Picks[J]=Picks[J-1];Distances[J]=Distances[J-1];--J;}
            Picks[J]=I;Distances[J]=Dist;
        }
        for(auto& Slot:Pool)if(Slot.Target>=0){
            bool Keep=false;
            for(int K=0;K<Count;K++)if(Picks[K]==Slot.Target){Picks[K]=-1;Keep=true;break;}
            if(!Keep)Slot.Target=-1;
        }
        int Next=0;
        for(auto& Slot:Pool)if(Slot.Target<0){
            while(Next<Count&&Picks[Next]<0)Next++;
            if(Next>=Count){
                if(Slot.Mesh->IsVisible())Slot.Mesh->SetVisibility(false);
                continue;
            }
            Slot.Target=Picks[Next++];
            const auto& Spot=CrownSpots[Slot.Target];
            const double S=Spot.Height*.1;
            Slot.Mesh->SetRelativeScale3D(FVector(S,S,S));
            Slot.Mesh->SetRelativeLocationAndRotation(Unreal(Spot.BasePoint)*100.,FRotator(0,FMath::RadiansToDegrees(Spot.Angle),0));
            Slot.Mesh->SetVisibility(true);
        }
    }
}
// Lay narrow tufts, seed heads, low mountain ash and saplings in uneven
// islands. Keep them out of the swim ladder and the swept path of the car.
// The same patches are silhouettes from both sides, with no alpha sorting.
void Sedge(FBatch& B,const FVector& Root,FRandomStream& R,double H,int Blades){
    const FLinearColor Grass=FMath::Lerp(Ink(0x465D32),Ink(0xB0AC59),R.FRand());
    const double Az=R.FRandRange(0.f,6.28f);
    for(int K=0;K<Blades;K++){
        const double A=Az+2.39*K;
        const FVector Axis(FMath::Cos(A),FMath::Sin(A),0),S(-Axis.Y,Axis.X,0);
        const double Reach=H*R.FRandRange(.48f,1.05f);
        const FVector BasePoint=Root+Axis*(Reach*.22);
        const FVector Tip=BasePoint+Axis*(Reach*.59)+Lift(H*R.FRandRange(.62f,1.19f));
        const FVector Half=S*(.021+.042*H);
        B.Face(Reeds,BasePoint-Half,BasePoint+Half,Tip,Axis+FVector::UpVector,Grass*R.FRandRange(.74f,1.16f));
        if(!K&&H>.38){
            const FVector Hull=Tip+Axis*.044+Lift(H*.23);
            B.Face(Reeds,Tip-Half*.47,Tip+Half*.47,Hull,Axis+FVector::UpVector,Ink(0xB4A670));
        }
    }
}
void Thicket(FBatch& B,const FVector& Root,FRandomStream& R,int Patches){
    for(int K=0;K<Patches;K++){
        const double A=R.FRandRange(0.f,6.28f),Range=R.FRandRange(.44f,6.63f);
        const double X=Root.X+Range*FMath::Cos(A),Y=Root.Y+Range*FMath::Sin(A);
        if(!CanGrow(X,Y,.58,true))continue;
        const FVector P=Foot(X,Y,-.065);
        const double H=R.FRandRange(.24f,.72f);
        if(K==0||K==7){
            const double Height=H*R.FRandRange(1.6f,3.56f);
            const FLinearColor Tint=FMath::Lerp(Ink(0x3A5935),Ink(0x7F983F),R.FRand());
            const FVector E=P+Lift(Height*.67);
            B.Rod(Bark,P,E,.039,.014,3,Ink(0x594634));
            for(int J=0;J<4;J++){
                const FVector Arm(FMath::Cos(A+J*2.39),FMath::Sin(A+J*2.39),0);
                LeafSpray(B,E+Arm*(Height*.31)+Lift(Height*(.19*J-.34)),Height*.45,A+J,Tint*(.81f+J*.104f),5,false);
            }
        }
        Sedge(B,P,R,H,6);
        for(int J=0;J<3;J++){
            const double Phi=J*2.04+A;
            Sedge(B,P+FVector(.52*FMath::Cos(Phi),.52*FMath::Sin(Phi),0),R,H*.69,5);
        }
    }
}
void RoadGrass(FBatch& B,FVector2D Centre,FVector2D Side,FRandomStream& R){
    const FVector2D Axis(Side.Y,-Side.X);
    for(double Sign:{-1.,1.})for(int I=0;I<32;I++){
        const FVector2D V=Centre+Axis*R.FRandRange(-18.f,18.f)+Side*(Sign*R.FRandRange(5.58f,10.45f));
        if(!CanGrow(V.X,V.Y,.28,true))continue;
        const FVector Root(V.X,V.Y,SurfaceHeight(V.X,V.Y)-.014);
        const double H=R.FRandRange(.13f,.64f);
        const FLinearColor Colour=FMath::Lerp(Ink(0x627746),Ink(0xB49E63),R.FRand());
        for(int J=0;J<4;J++){
            const double A=J*2.385+I*.59;
            const FVector F(FMath::Cos(A),FMath::Sin(A),0),S(-F.Y,F.X,0);
            const FVector BasePoint=Root+F*.16;
            const FVector Tip=BasePoint+F*(H*.52)+Lift(H*(.78+.07*J));
            B.Face(Reeds,BasePoint-S*.052,BasePoint+S*.052,Tip,F+FVector::UpVector,Colour*(.84f+.04f*J));
        }
    }
}
void RoadsideLakes(){
    for(int L=2;L<5;L++){
        const auto& Shore=Shores[L];
        FBatch B;
        FRandomStream R(Seed^(L*3271)),Shrubs(Seed^(L*7483));
        const FVector Origin(Shore.X,Shore.Y,WaterLevel);
        const FVector Out=L==2?FVector(0,-1,0):L==3?FVector(-1,0,0):FVector(0,1,0);
        const FVector Edge=Origin+Out*(L==3?Shore.RX:Shore.RY);
        auto BoardPoint=[&](double D,double Across){
            const auto XY=Edge+Out*D+FVector(-Out.Y,Out.X,0)*Across;
            return FVector(XY.X,XY.Y,SurfaceHeight(XY.X,XY.Y)+.054);
        };
        for(int K=0;K<59;K++){
            const double D=1.6+K*.24;
            B.Quad(Board,BoardPoint(D,-1.),BoardPoint(D,1.),BoardPoint(D+.226,1.),
                   BoardPoint(D+.226,-1.),FVector::UpVector,Hue(Board,.77f+.055f*(K%5)));
            if(K%7==0)for(double Sign:{-1.,1.}){
                const FVector Post=BoardPoint(D,Sign*.95);
                B.Rod(Wood,Post-Lift(.22),Post+Lift(.29),.075,.068,7,Ink(0x80766A));
            }
        }
        for(int J=0;J<480;J++){
            const double T=J*2.*PI/480.;
            if(FMath::Sin(7.*T+L)<-.27)continue;
            const FVector Point=Origin+FVector(FMath::Cos(T)*Shore.RX,FMath::Sin(T)*Shore.RY,0)*R.FRandRange(.95f,1.01f);
            if((Point-Edge).SizeSquared()<81.)continue;
            const double H=R.FRandRange(.42f,1.43f);
            for(int I=0;I<5;I++){
                const FVector Arm(FMath::Cos(I*2.4),FMath::Sin(I*2.4),0);
                const FVector BasePoint=Point+Arm*.17-Lift(.24);
                const FVector Across(-Arm.Y*.038,Arm.X*.038,0);
                B.Face(Reeds,BasePoint-Across,BasePoint+Across,BasePoint+Arm*.15+Lift(H),Arm+FVector::UpVector,Ink(0x778140));
            }
            if(J%5==1){
                B.Rod(Reeds,Point-Lift(.12),Point+Lift(H),.016,.009,3,Ink(0x697543));
                B.Rod(Wood,Point+Lift(H*.84),Point+Lift(H),.038,.033,5,Ink(0x6B4834));
            }
        }
        for(int K=0;K<130;K++){
            const double T=R.FRandRange(0.f,6.28f);
            const auto P=Origin+FVector(Shore.RX*FMath::Cos(T),Shore.RY*FMath::Sin(T),0)*R.FRandRange(1.13f,1.5f);
            if(!CanGrow(P.X,P.Y,2.1))continue;
            const double H=R.FRandRange(7.5f,15.f);
            WindbreakTree(B,Foot(P.X,P.Y,-.16),H,R,K%3!=L%3,K%4==0);
            Thicket(B,P,Shrubs,4);
            SolidTrees.Add(FVector(P.X,P.Y,.014*H));
        }
        auto* Bank=Emit(B);Bank->SetCullDistance(67000.f);Bank->SetCastShadow(false);
        if(!B.Sections[Alder].I.IsEmpty())BirchGroves.Add(Bank);
    }
}

// Plant the station road and the approaches to the three fishing areas.
// Distinct clusters give the animal home ranges cover and leave openings
// towards the water instead of running a uniform wall along the road.
void CountryGroves(){
    constexpr double Clusters[][3]={
        {-1507,-103,26},{-1528,-67,22},{-1490,11,45},{-1276,-186,31},
        {594,752,32},{734,742,33},{621,1026,35},{760,1011,38},
        {1178,-531,45},{1296,-530,32},{1203,-850,45},{1403,-629,29},
        {-560,642,68},{-466,713,89},{-551,575,78},{-509,503,101},
        {-544,15,54},{-498,-57,76},{-554,-114,69},{-499,-178,62},
        {-555,-819,66},{-499,-842,70},{-477,-765,70},{-582,-722,66}
    };
    FRandomStream R(Seed^0x2995ED3),Shrubs(Seed^0x3071B);
    for(const auto& Stand:Clusters){
        FBatch Grove;
        for(int I=0;I<86;I++){
            const double Phi=I*2.39996,T=Stand[2]*FMath::Sqrt((.5+I)/86.);
            const double X=Stand[0]+T*FMath::Cos(Phi)+R.FRandRange(-1.5f,1.5f);
            const double Y=Stand[1]+T*FMath::Sin(Phi)+R.FRandRange(-1.5f,1.5f);
            if(!CanGrow(X,Y,1.3))continue;
            const double H=R.FRandRange(6.f,14.4f);
            const FVector BasePoint(X,Y,SurfaceHeight(X,Y)-.15);
            if(I%4==0)WindbreakTree(Grove,BasePoint,H,R,I%3!=0,I%8==0);
            else BackTree(Grove,BasePoint,H,Phi,I%3!=0);
            if(I%3==0)Thicket(Grove,BasePoint,Shrubs,6);
            SolidTrees.Add(FVector(X,Y,.014*H));
            if(I%2==0){
                const double U=X+1.,V=Y+.15;
                GroundPlant(Grove,FVector(U,V,SurfaceHeight(U,V)-.012),R,true);
            }
            if(I%9==0){
                // Small clusters of folded hazel leaves. No alpha blending.
                LeafSpray(Grove,BasePoint+FVector(-.7,.3,.72),.76,Phi,Ink(0x566F36),8,true);
            }
        }
        if(Grove.Sections[Birch].I.IsEmpty()&&Grove.Sections[Bark].I.IsEmpty())continue;
        auto* StandMesh=Emit(Grove);StandMesh->SetCullDistance(44000.f);
        StandMesh->SetCastShadow(false);
        if(!Grove.Sections[Alder].I.IsEmpty())BirchGroves.Add(StandMesh);
    }
    // Hand-tended islands in front of the five-storey blocks and a row of
    // birches along the lane. The clearance in CanGrow protects these yards
    // from random placements, so use explicit positions for the residents.
    const FVector2D Planters[]={{-31,76},{-27,76},{-10,76},{-9,90},{-14,90},{-25,90},{-36,71},
        {20,59.7},{27,60.1},{31,59.7},{38,59.7},{19,79},{24,81},{26,77},{-7,53},{-24,55},
        {92,-50},{101,-51},{76,-77},{73,-89},{47,-72},{40,-68}};
    FBatch Park;
    for(const FVector2D& Slot:Planters){
        const auto Root=Foot(Slot.X,Slot.Y,-.06);
        // Keep young birches under the kitchen windows and balcony. Use the
        // same number of draws so the rest of the planted row stays put.
        const bool BelowBalcony=Slot.X>=19.&&Slot.X<=32.&&Slot.Y>59.&&Slot.Y<61.;
        const double Height=BelowBalcony?R.FRandRange(3.1f,4.1f):R.FRandRange(5.5f,10.5f);
        PaperBirch(Park,Root,Height,R,true);
        SolidTrees.Add(FVector(Slot.X,Slot.Y,.15));
        for(int K=0;K<12;K++){
            const double Az=2.*PI*K/12.;
            const FVector Plant=Root+FVector(.59*FMath::Cos(Az),.59*FMath::Sin(Az),.045);
            GroundPlant(Park,Plant,R,K%4==0);
            if(K%4==1)LeafSpray(Park,Plant+Lift(.34),.31,Az,Ink(0x607D3B),7,true);
            for(int Blade=0;Blade<7;Blade++){
                const double Reach=Shrubs.FRandRange(.38f,(Slot.Y<61.&&Slot.Y>59.)?.57f:1.76f),A=Az+Blade*.087;
                const FVector Tuft=Root+FVector(Reach*FMath::Cos(A),Reach*FMath::Sin(A),.034);
                Sedge(Park,Tuft,Shrubs,Shrubs.FRandRange(.12f,.33f),6);
            }
        }
    }
    auto* Plot=Emit(Park);Plot->SetCullDistance(29500.f);
    BirchGroves.Add(Plot);
}

struct FTrailTurn { double X,Y;bool Begin; };
inline static constexpr FTrailTurn WoodlandTurns[]={
    {-1530,-76,true},{-1520,-62,false},{-1529,-49,false},{-1512,-30,false},{-1511,-14,false},{-1492,8,false},
    {-1497,23,false},{-1513,33,false},{-1524,53,false},{-1542,54,false},{-1566,63,false},
    {-522,498,true},{-548,504,false},{-568,519,false},{-568,542,false},{-579,556,false},{-564,592,false},
    {-569,618,false},{-551,641,false},{-562,674,false},{-546,705,false},{-522,709,false},
    {-518,-181,true},{-491,-169,false},{-477,-156,false},{-485,-143,false},{-481,-118,false},
    {-462,-103,false},{-462,-85,false},{-491,-62,false},{-518,-57,false},
    {1234,-474,true},{1248,-492,false},{1257,-507,false},{1283,-507,false},{1294,-527,false},{1313,-530,false},{1322,-548,false},
    {663,748,true},{683,733,false},{696,740,false},{716,733,false},{742,745,false},{763,744,false},{779,761,false},{785,789,false},
    {0,533,true},{-9,566,false},{-46,583,false},{-54,600,false},{-81,597,false},{-103,624,false},{-125,623,false},{-140,645,false}
};
static bool WoodlandPath(double X,double Y,double M){
    const double D=M+.82;
    for(int I=1;I<int(sizeof(WoodlandTurns)/sizeof(WoodlandTurns[0]));++I){
        const auto& A=WoodlandTurns[I-1];const auto& B=WoodlandTurns[I];
        if(B.Begin||X<FMath::Min(A.X,B.X)-D||X>FMath::Max(A.X,B.X)+D||
           Y<FMath::Min(A.Y,B.Y)-D||Y>FMath::Max(A.Y,B.Y)+D)continue;
        if(SegDist({X,Y},{A.X,A.Y},{B.X,B.Y})<D)return true;
    }
    return false;
}
void Deadwood(FBatch& B,const FVector& Root,FRandomStream& Random){
    const double H=Random.FRandRange(.27f,.58f),Radius=Random.FRandRange(.156f,.308f);
    B.Rod(Bark,Root-Lift(.14),Root+Lift(H),Radius*1.35,Radius,9,Ink(0x514132));
    B.Rod(Wood,Root+Lift(H),Root+Lift(H+.012),Radius*.85,Radius*.85,9,Ink(0xCC9B65));
    B.Rod(Wood,Root+Lift(H+.012),Root+Lift(H+.016),Radius*.56,Radius*.56,9,Ink(0x956947));
    SolidTrees.Add(FVector(Root.X,Root.Y,Radius));
    for(int I=0;I<5;++I){
        const double A=I*1.25+H;
        const auto Tip=Foot(Root.X+Radius*2.7*FMath::Cos(A),Root.Y+Radius*2.7*FMath::Sin(A),-.03);
        B.Rod(Bark,Root+Lift(.13),Tip,.088,.017,4,Ink(0x564738));
    }
    if(Random.FRand()>.58f)return;
    const double Az=Random.FRandRange(0.f,6.28f);
    const auto Axis=FVector(FMath::Cos(Az),FMath::Sin(Az),0);
    auto At=[&](double D){return Foot(Root.X+Axis.X*D,Root.Y+Axis.Y*D,.123);};
    for(int I=1;I<7;++I){
        const auto P=At(I*.66);
        if(!CanGrow(P.X,P.Y,.51))return;
    }
    const auto A=At(.51),C=At(4.);
    B.Rod(Bark,A,C,.153,.106,8,Ink(0x665342));
    B.Rod(Wood,A-Axis*.009,A,.122,.122,8,Ink(0xB48D5E));
    for(int K=0;K<5;++K){
        const auto P=FMath::Lerp(A,C,.16+K*.18);
        const double Side=K%2?.25:-.3;
        B.Rod(Bark,P,P+FVector(-Axis.Y*Side,Axis.X*Side,.244)+Axis*.18,.055,.012,4,Ink(0x655240));
    }
}
static constexpr int TurfCells=9;
UProceduralMeshComponent* Meadow[TurfCells][TurfCells]={};
void ForestFloor(){
    FRandomStream R(Seed^0x21C8E62);
    FBatch Woodlot;
    auto Finish=[&](){
        if(Woodlot.Sections[Trail].I.IsEmpty())return;
        auto* TrailMesh=Emit(Woodlot);TrailMesh->SetCullDistance(27000.f);
        Woodlot=FBatch();
    };
    constexpr int Count=int(sizeof(WoodlandTurns)/sizeof(WoodlandTurns[0]));
    for(int I=1;I<Count;++I){
        const auto& A=WoodlandTurns[I-1];const auto& C=WoodlandTurns[I];
        if(C.Begin){Finish();continue;}
        const FVector2D V(C.X-A.X,C.Y-A.Y);
        const int N=FMath::CeilToInt(V.Size()/1.32);
        auto Side=[](const FTrailTurn& P,const FTrailTurn& Q){
            return FVector2D(P.Y-Q.Y,Q.X-P.X).GetSafeNormal();
        };
        const auto Across=Side(A,C);
        const auto U=A.Begin?Across:Miter(Side(WoodlandTurns[I-2],A),Across);
        const auto W=I+1==Count||WoodlandTurns[I+1].Begin?Across:Miter(Across,Side(C,WoodlandTurns[I+1]));
        auto At=[&](int K,double D,double DZ){
            const double T=double(K)/N;
            const auto XY=FVector2D(A.X,A.Y)+V*T+FMath::Lerp(U,W,T)*(D*(.94+.14*FMath::Sin((I+T)*8.34)));
            return Foot(XY.X,XY.Y,DZ);
        };
        for(int K=0;K<N;++K){
            const auto P=At(K,0.,0.);
            if(RoadHeight(P.X,P.Y)>.028||LakeRadius(P.X,P.Y)<1.02)continue;
            Woodlot.Quad(Trail,At(K,-.53,.036),At(K,.53,.036),At(K+1,.53,.036),At(K+1,-.53,.036),
                         FVector::UpVector,Ink(0x896847)*R.FRandRange(.84f,1.08f));
            const double Sign=R.FRand()<.5f?-1.:1.;
            const auto Q=At(K,Sign*R.FRandRange(1.42f,2.77f),-.022);
            if(!CanGrow(Q.X,Q.Y,.24))continue;
            GroundPlant(Woodlot,Q,R,true);
            if(K%5==1)Sedge(Woodlot,Q,R,.43,9);
            if(K==2||K==10)Deadwood(Woodlot,Q,R);
        }
    }
    Finish();
    // A fixed pool of opaque grass clumps follows the nearest grid cells.
    // Re-entering a cell restores exactly the same blade placement.
    for(int I=0;I<TurfCells;++I)for(int J=0;J<TurfCells;++J){
        FBatch Tufts;
        for(int K=0;K<92;++K){
            const auto Root=FVector(R.FRandRange(-1.95f,1.95f),R.FRandRange(-1.95f,1.95f),-.054);
            const double H=R.FRandRange(.14f,.48f);
            if(K%31==1)GroundPlant(Tufts,Root,R,true);
            else Sedge(Tufts,Root,R,H,5);
        }
        auto* Cell=Emit(Tufts);
        Cell->SetVisibility(false);Cell->SetCastShadow(false);
        Meadow[I][J]=Cell;
    }
}
void MeadowAround(const FVector& Position){
    const int U=FMath::FloorToInt(Position.X/4.),V=FMath::FloorToInt(Position.Y/4.);
    for(int I=U-4;I<=U+4;++I)for(int J=V-4;J<=V+4;++J){
        const int A=(I+TurfCells*100)%TurfCells,D=(J+TurfCells*100)%TurfCells;
        auto* Cell=Meadow[A][D];if(!Cell)continue;
        const double X=I*4.+2.,Y=J*4.+2.;
        const bool Show=!Winter&&CanGrow(X,Y,1.81,true);
        if(Cell->IsVisible()!=Show)Cell->SetVisibility(Show);
        if(!Show)continue;
        const double Dx=SurfaceHeight(X+2.,Y)-SurfaceHeight(X-2.,Y);
        const double Dy=SurfaceHeight(X,Y-2.)-SurfaceHeight(X,Y+2.);
        Cell->SetRelativeLocationAndRotation(Unreal(Foot(X,Y))*100.,
            FRotator(FMath::RadiansToDegrees(FMath::Atan(Dy/4.)),0.,-FMath::RadiansToDegrees(FMath::Atan(Dx/4.))));
    }
}
