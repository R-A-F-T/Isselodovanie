// Presentation and contact use one road profile, in metres. Only segments
// overlapping this 64 m bucket participate in tyre and vegetation queries.
static constexpr int RoadBins=60;
TArray<int> RoadGrid[RoadBins*RoadBins];
TArray<double> RoadStations;
TArray<FVector2D> DualApproach;
static int RoadCell(double X){
    return FMath::Max(0,FMath::Min(RoadBins-1,RoadBins/2+FMath::FloorToInt(X/64.)));
}
const TArray<int>& NearbyRoads(double X,double Y)const{
    return RoadGrid[RoadCell(X)*RoadBins+RoadCell(Y)];
}
void IndexRoads(){
    for(auto& Bucket:RoadGrid)Bucket.Reset();
    RoadStations.Reset();DualApproach.Reset();
    double Run=0.,PassRun=0.;
    for(int I=0;I<Roads.Num();++I){
        const auto& R=Roads[I];
        RoadStations.Add(R.W==9.75?PassRun:Run);
        if(R.W==9.75)PassRun+=(R.B-R.A).Size();
        DualApproach.Add(FVector2D(0.,0.));
        if(R.Ring)Run+=(R.B-R.A).Size();
        const int X0=RoadCell(FMath::Min(R.A.X,R.B.X)-16.),X1=RoadCell(FMath::Max(R.A.X,R.B.X)+16.);
        const int Y0=RoadCell(FMath::Min(R.A.Y,R.B.Y)-16.),Y1=RoadCell(FMath::Max(R.A.Y,R.B.Y)+16.);
        for(int X=X0;X<=X1;++X)for(int Y=Y0;Y<=Y1;++Y)RoadGrid[X*RoadBins+Y].Add(I);
    }
    // Distances measured in asphalt metres, identical to the AI's back/ahead.
    double Before=0.,After=0.;
    for(int I=0;I<Roads.Num();++I){
        const int J=Roads.Num()-1-I;
        DualApproach[I].X=Before;DualApproach[J].Y=After;
        Before=Roads[I].W==16.?Before+(Roads[I].B-Roads[I].A).Size():0.;
        After=Roads[J].W==16.?After+(Roads[J].B-Roads[J].A).Size():0.;
    }
}
double ExtraLane(int I,double S,double Length)const{
    if(Roads[I].W!=16.)return 0.;
    return 3.6*Ease(0.,42.,FMath::Min(DualApproach[I].X+S,DualApproach[I].Y+Length-S));
}
struct FRoadScar {
    double Along,Side,Length,Width,Rise;
    double Extent(double S,double L)const{
        return FMath::Square((S-Along)/Length)+FMath::Square((L-Side)/Width);
    }
};
static FRoadScar Scar(double S){
    // See the suspension sample in fleet.js. A repaired patch, frost heave
    // and two broken surfaces alternate, with different offsets in each lane.
    const int I=FMath::FloorToInt(S/69.);
    const bool Patch=I%4==0,Heave=I%4==1;
    return {I*69.+24.+9.*FMath::Sin(I*1.83),(I%2?-1.:1.)*(I%3?2.45:1.12),
            Patch?2.16:Heave?1.86:1.04,Patch?1.04:Heave?1.50:.80,Patch?.035:Heave?.075:-.089};
}
static bool DragStrip(const FRoad& R){
    return R.W==14.&&R.A.Y== -148.&&R.B.Y== -148.;
}
static double RoadProfile(const FRoad& R,double S,double L,double X,double Y,double Extra){
    const double D=FMath::Abs(L);
    if(DragStrip(R))return .058;
    if(R.W<9.){
        if(TruckApron(X,Y)>0.)return .027;
        const double Wheel=FMath::Abs(D-FMath::Min(.88,R.W*.17));
        const double Rut=.022*(1.-Ease(.08,.31,Wheel));
        const double Rattle=.011*FMath::Sin(1.32*X+.83*Y)+.008*FMath::Sin(.82*X-1.42*Y);
        return (.066+Rattle-Rut)*Ease(R.W*.39+.24,R.W*.39-.19,D);
    }
    const double Ripple=.009*FMath::Sin(X*.39+Y*.64)+.005*FMath::Cos(X*.72-Y*.38);
    const double Crown=(R.Ring?.17:.103)-.016*FMath::Min(D,3.6);
    const FRoadScar Fault=Scar(S);
    const double Damage=(R.Ring||R.W==9.75)?Fault.Rise*FMath::Square(FMath::Max(0.,1.-Fault.Extent(S,L))):0.;
    const bool BridgeDeck=R.A.X== -520.&&R.A.Y==740.;
    const double Deck=BridgeDeck?FMath::Max(0.,KamenkaDeck-SurfaceHeight(X,Y))*Ease(39.,23.,FMath::Abs(Y-804.)):0.;
    return (Crown+Ripple+Damage)*Ease(5.36+Extra,3.59+Extra,D)+Deck*Ease(5.36,4.24,D);
}
double RoadHeight(double X,double Y)const{
    if(X>=35.&&X<=43.&&Y>=-53.&&Y<=-29.)return 0.;
    const FVector2D Q(X,Y);
    double Height=TruckApron(X,Y);
    for(const int I:NearbyRoads(X,Y)){
        const auto& R=Roads[I];
        if(DragStrip(R)){
            if(X>=R.A.X&&X<=R.B.X&&FMath::Abs(Y-R.A.Y)<=7.)return .058;
            continue;
        }
        const double Width=R.W==16.?8.96:R.W>=9.?5.36:R.W*.39+.24;
        const FVector2D V=R.B-R.A;
        const double Length=V.Size();
        if(Length<.001)continue;
        const FVector2D Dir=V/Length;
        const double S=FMath::Clamp(FVector2D::DotProduct(Q-R.A,Dir),0.,Length);
        const FVector2D Delta=Q-R.A-Dir*S;
        const double D=Delta.Size();
        if(D<Width)Height=FMath::Max(Height,RoadProfile(R,RoadStations[I]+S,Dir.X*Delta.Y<Dir.Y*Delta.X?-D:D,X,Y,ExtraLane(I,S,Length)));
    }
    return Height;
}
bool AtJunction(const FVector2D& At,int Index)const{
    for(int I:NearbyRoads(At.X,At.Y)){
        const auto& Other=Roads[I];
        if(I==Index||(Roads[Index].Ring&&Other.Ring)||(Roads[Index].W==9.75&&Other.W==9.75))continue;
        if(SegDist(At,Other.A,Other.B)<Other.W*.43+.35)return true;
    }
    return false;
}
TArray<UProceduralMeshComponent*> WetVerge[3];
double LastRain=-1000.;
void AddRoadWater(FBatch& B,int Tier){
    if(B.Sections[Water].I.IsEmpty())return;
    auto* Shine=Emit(B);
    Shine->SetVisibility(false);Shine->SetCastShadow(false);Shine->SetCullDistance(14000.f);
    WetVerge[Tier].Add(Shine);
    B=FBatch();
}
void RoadWater(bool Raining,double Elapsed){
    if(Raining)LastRain=Elapsed;
    if(Elapsed<LastRain||Winter)LastRain=-1000.;
    for(int Tier=0;Tier<3;Tier++){
        const bool Show=Elapsed-LastRain<12.+Tier*18.;
        for(auto* Pool:WetVerge[Tier])if(IsValid(Pool)&&Show!=Pool->IsVisible())Pool->SetVisibility(Show);
    }
}
#include "AlderTractSigns.inl"
void TractRoads(){
    BuildRail();Kamenka();Infirmary();RoadsideLakes();CountryGroves();RuralDistrict();BuildCrownPool();
    BuildPassStops();
    FBatch Road,Verge,Wet,RoutedSnow;
    FRandomStream Random(Seed^0x3801CF20),Wear(Seed^0x18682);
    LastPylon=FVector::ZeroVector;
    const int First=Roads.IndexOfByPredicate([](const FRoad& R){return R.Ring;});
    int Last=Roads.Num()-1;
    while(Last>=0&&!Roads[Last].Ring)--Last;
    const int Head=Roads.IndexOfByPredicate([](const FRoad& R){return R.W==9.75;});
    int Tail=Roads.Num()-1;
    while(Tail>=0&&Roads[Tail].W!=9.75)--Tail;
    int Marker=0,Section=0;
    double PassKm=1000.,PassPost=49.,NextGuide=73.;
    double BatchLength=0,NextMarker=10.,NextKm=1000.;
    auto Flush=[&](){
        if(BatchLength<=0)return;
        auto* Strip=Emit(Road);Strip->SetCastShadow(false);Strip->SetCullDistance(119000.f);
        if(!Verge.Sections[Concrete].I.IsEmpty()||!Verge.Sections[Alder].I.IsEmpty()||
           !Verge.Sections[Pine].I.IsEmpty()||!Verge.Sections[Reeds].I.IsEmpty()){
            auto* Mesh=Emit(Verge);Mesh->SetCullDistance(45400.f);Mesh->SetCastShadow(false);
            if(!Verge.Sections[Alder].I.IsEmpty())BirchGroves.Add(Mesh);
        }
        if(!RoutedSnow.Sections[Canvas].I.IsEmpty()){
            auto* Crust=Emit(RoutedSnow);
            Crust->SetCullDistance(16800.f);Crust->SetCastShadow(false);
            Crust->SetVisibility(false);Banks.Add(Crust);RoutedSnow=FBatch();
        }
        AddRoadWater(Wet,Section++%3);
        Road=FBatch();Verge=FBatch();BatchLength=0;
    };
    for(int I=0;I<Roads.Num();++I){
        const FRoad& R=Roads[I];
        if(DragStrip(R))continue; // its slabs, kerbs and timing lines are in AlderLeisure
        if(I>0&&(Roads[I-1].B-R.A).SizeSquared()>FMath::Square(235.))Flush();
        const FVector2D V=R.B-R.A,Side=TractSide(R);
        const double Length=V.Size();
        if(Length<.001)continue;
        const bool RidgeRoute=R.W==9.75,OnRoute=R.Ring||RidgeRoute;
        const int Beginning=RidgeRoute?Head:First,EndIndex=RidgeRoute?Tail:Last;
        const FVector2D Left=OnRoute?Miter(TractSide(Roads[I==Beginning?EndIndex:I-1]),Side):Side;
        const FVector2D Right=OnRoute?Miter(Side,TractSide(Roads[I==EndIndex?Beginning:I+1])):Side;
        const bool Village=FMath::Max(FMath::Abs(R.A.X),FMath::Abs(R.A.Y))<145.;
        const bool Paved=R.W>=9.;
        const double Start=OnRoute?RoadStations[I]:0.;
        auto Place=[&](double D,double L){
            const double T=D/Length;
            return R.A+V*T+FMath::Lerp(Left,Right,T)*L;
        };
        auto Point=[&](double D,double L,double DZ=0.){
            const FVector2D C=Place(D,L);
            const double Z=(C.X>=35&&C.X<=43&&C.Y>=-57.5&&C.Y<=-24.5)?
                    Ground(C.X,C.Y,false):SurfaceHeight(C.X,C.Y);
            return FVector(C.X,C.Y,Z+RoadProfile(R,Start+D,L,C.X,C.Y,ExtraLane(I,D,Length))+DZ);
        };
        if(RidgeRoute&&I==Head){
            // Mile zero is on the road itself, clear of the market parking.
            for(int K=-8;K<8;++K){
                const double L=K*.4;
                Road.Quad(Paper,Point(0.,L,.032),Point(.41,L,.032),
                    Point(.41,L+.39,.032),Point(0.,L+.39,.032),FVector::UpVector,
                    Ink(K%3==0?0xC4BEAB:0xF5EFE1));
            }
            for(double SideSign:{-1.,1.}){
                const auto P=Point(.36,SideSign*5.25);
                Verge.Rod(Concrete,P,P+Lift(2.49),.056,.049,6,Ink(0xACA59C));
                Verge.Box(Zinc,P+Lift(2.13),{.08,1.4,.74},Ink(0x285174));
                Inscription(TEXT("Р-17"),P+FVector(-.052,0,2.13),FRotator(0,-90,0),31.);
            }
        }
        if(OnRoute){
            const auto Following=TractSide(Roads[I==EndIndex?Beginning:I+1]);
            const double Bend=Side.X*Following.Y-Side.Y*Following.X;
            if(R.W==16.&&DualApproach[I].X==0.)SurveyMarker(Verge,Place(.1,0.),Side,9.95,0,0.,1);
            if(R.W==16.&&DualApproach[I].Y==0.)SurveyMarker(Verge,Place(Length-.1,0.),Side,9.95,0,0.,-1);
            if(FMath::Abs(Bend)>.217&&I%2&&FMath::Max(FMath::Abs(R.A.X),FMath::Abs(R.A.Y))>240.)
                SurveyMarker(Verge,Place(Length*.6,0.),Side,R.W==16.?9.84:6.14,0,Bend,0);
        }
        if(!OnRoute){
            // A rounded apron fills the outside wedge of a turn and
            // leaves both incident strips responsible for the wheel ruts.
            for(const auto& End:{R.A,R.B}){
                if((End.X>=35.&&End.X<=43.&&End.Y>=-58.&&End.Y<=-24.)||
                   LakeRadius(End.X,End.Y)<1.02||TruckApron(End.X,End.Y)>0.)continue;
                const double Width=Paved?3.6:R.W*.39;
                auto Rim=[&](int K){
                    const double Angle=K*PI/6.;
                    return Foot(End.X+Width*FMath::Cos(Angle),End.Y+Width*FMath::Sin(Angle),Paved?.038:.015);
                };
                for(int K=0;K<12;++K)
                    Road.Face(Paved?Asphalt:Trail,Foot(End.X,End.Y,Paved?.048:.027),Rim(K),Rim(K+1),FVector::UpVector,
                              Ink(Paved?0x4A4947:0x927951));
            }
        }
        // One piece of worn paint or a repaired surface per strip, sampled
        // on the same triangles as the camber. Shorten spans around a hole.
        for(double A=0.,D=0.;A<Length-.00001;A=D){
            const double S=Start+A;
            const auto Fault=Scar(S);
            const bool Detail=OnRoute&&FMath::Abs(S-Fault.Along)<Fault.Length+.24;
            double Step=Detail?(RidgeRoute?.39:.245):Village?1.08:RidgeRoute?3.92:R.Ring?2.96:1.78;
            if(OnRoute&&S<Fault.Along-Fault.Length-.16)
                Step=FMath::Min(Step,Fault.Along-Fault.Length-.14-S);
            D=FMath::Min(Length,A+Step);
            const double M=.5*(A+D);
            const FVector2D Mid=Place(M,0.);
            if((Mid.X>34&&Mid.X<44&&Mid.Y< -29&&Mid.Y> -53)||LakeRadius(Mid.X,Mid.Y)<.985)continue;
            BatchLength+=D-A;
            auto Band=[&](int Mat,double Lo,double Hi,FLinearColor Tint,double DZ=0.){
                Road.Quad(Mat,Point(A,Lo,DZ),Point(A,Hi,DZ),Point(D,Hi,DZ),Point(D,Lo,DZ),FVector::UpVector,Tint);
            };
            auto Pool=[&](double Offset,double Long,double Wide){
                auto Rim=[&](int K){
                    const double Phi=K*PI/6.,Warp=1.+.11*FMath::Sin(Phi*3.+M)+.058*FMath::Sin(Phi*5.+I);
                    return Point(M+Long*Warp*FMath::Sin(Phi),Offset+Wide*Warp*FMath::Cos(Phi),.012);
                };
                const auto Centre=Point(M,Offset,.016);
                for(int K=0;K<12;++K)
                    Wet.Face(Water,Centre,Rim(K),Rim(K+1),FVector::UpVector,Ink(0x53646B));
            };
            // The hilly road uses fewer bands outside damage zones. Share
            // all six boundary heights instead of resampling across strips.
            if(RidgeRoute&&!Detail){
                const bool Crossing=AtJunction(Mid,I);
                for(double Sign:{-1.,1.}){
                    const auto A0=Point(A,0.),A1=Point(A,Sign*3.59),A2=Point(A,Sign*5.24,-.014);
                    const auto B0=Point(D,0.),B1=Point(D,Sign*3.59),B2=Point(D,Sign*5.24,-.014);
                    const float Fade=float(.92+.047*FMath::Cos(S*.14));
                    Road.Quad(Rock,A1,A2,B2,B1,FVector::UpVector,Ink(0x877A67)*Fade);
                    Road.Quad(Asphalt,A0,A1,B1,B0,FVector::UpVector,Ink(0x4F504F)*Fade);
                    if(!Crossing&&Wear.FRand()>.058f){
                        auto Mark=[&](double L,double H,uint32 Tint){
                            Road.Quad(Paper,FMath::Lerp(A0,A1,L)+Lift(.012),FMath::Lerp(A0,A1,H)+Lift(.012),
                                FMath::Lerp(B0,B1,H)+Lift(.012),FMath::Lerp(B0,B1,L)+Lift(.012),FVector::UpVector,
                                Ink(Tint)*Wear.FRandRange(.65f,.91f));
                        };
                        Mark(.902,.936,0xC8C5B9);
                        if(Sign>0&&FMath::Fmod(S,12.)<4.)Mark(-.017,.017,0xE2DFCF);
                    }
                }
                if(Start+D>=PassKm){
                    SurveyMarker(Verge,Mid,Side,6.35,FMath::FloorToInt(PassKm/1000.),0.,0);
                    PassKm+=1000.;
                }
                // Small blue chevrons guide the optional clockwise loop.
                // Snow can cover the paint, so repeat the shape on a post.
                if(Start+D>=NextGuide&&!Crossing&&D-A>2.6){
                    const auto Base=Place(M,5.97);
                    if(CanGrow(Base.X,Base.Y,.19)){
                        const auto P=Foot(Base.X,Base.Y);
                        const FVector Axis(Side.Y,-Side.X,0.),Across(Side.X,Side.Y,0.);
                        auto Arrow=[&](double X,double Y,double DZ){
                            return P+Across*X+Lift(1.34+Y)-Axis*DZ;
                        };
                        Verge.Rod(Concrete,P,P+Lift(1.49),.046,.043,5,Ink(0x737576));
                        Verge.Quad(Oxide,Arrow(-.32,-.32,.05),Arrow(.32,-.32,.05),Arrow(.32,.32,.05),
                            Arrow(-.32,.32,.05),-Axis,Ink(0x255875));
                        for(double Sgn:{-1.,1.}){
                            Verge.Quad(Paper,Arrow(0.,.24,.058),Arrow(Sgn*.236,-.09,.058),
                                Arrow(Sgn*.182,-.159,.058),Arrow(0.,.081,.058),-Axis,Ink(0xF9E8BF));
                            Road.Quad(Paper,Point(M+1.23,1.56,.022),Point(M-.61,1.56+Sgn*.547,.022),
                                Point(M-.86,1.56+Sgn*.456,.022),Point(M+.73,1.56,.022),
                                FVector::UpVector,Ink(0x87B2BD));
                        }
                        SolidTrees.Add(FVector(P.X,P.Y,.057));
                        NextGuide=Start+D+266.;
                    }
                }
                if(Start+D>=PassPost){
                    RoadEdge(Verge,Mid,Side,Marker++,Random,0.);
                    PassPost+=88.;
                }
            }else if(Paved){
                const double Age=.5+.3*FMath::Sin(S*.061)+.19*FMath::Sin(S*.37);
                auto Paint=[&](double Offset,double EndShift=0.){
                    const double Width=Wear.FRandRange(.048f,.078f);
                    const bool Chipped=Wear.FRand()<Age*.44;
                    if(Chipped&&Wear.FRand()<.24f)return;
                    const float Fade=float(1.03-.36*Age)*Wear.FRandRange(.91f,1.04f);
                    const auto Tint=Ink(0xE2DFCF)*Fade;
                    auto Stroke=[&](double From,double To,double L,double H){
                        Road.Quad(Paper,Point(From,Offset-L,.012),Point(From,Offset+Width,.012),
                            Point(To,Offset+EndShift+H,.012),Point(To,Offset+EndShift-Width,.012),FVector::UpVector,Tint);
                    };
                    if(Chipped){
                        Stroke(A,A+(D-A)*.48,Width*.81,Width*.24);
                        Stroke(A+(D-A)*.56,D,Width*.25,Width);
                    }else Stroke(A,D,Width,Width);
                };
                for(double Sign:{-1.,1.}){
                    const double Add=ExtraLane(I,A,Length),More=ExtraLane(I,D,Length);
                    const double Outside=Sign*(5.34+Add+.23*FMath::Sin(S*.81+Sign));
                    Road.Quad(Rock,Point(A,(3.6+Add)*Sign),Point(A,Outside,-.026),
                              Point(D,Sign*(5.34+More+.23*FMath::Sin((Start+D)*.81+Sign)),-.026),
                              Point(D,(3.6+More)*Sign),FVector::UpVector,Ink(0x908679)*Wear.FRandRange(.87f,1.04f));
                    // Two dark wheel tracks, paler oxidised aggregate between.
                    const double Cuts[]={0.,.77,1.37,2.14,2.77,3.6};
                    for(int K=0;K<5;++K){
                        const double Lo=Cuts[K]*Sign,Hi=Cuts[K+1]*Sign;
                        const int N=Detail&&Sign*Fault.Side>0?3:1;
                        for(int J=0;J<N;++J){
                            const double L=FMath::Lerp(Lo,Hi,double(J)/N),H=FMath::Lerp(Lo,Hi,double(J+1)/N);
                            const double Dist=Fault.Extent(Start+M,(L+H)*.5);
                            FLinearColor AsphaltTint=Ink(K%2?0x464646:0x50504E)*float(.89+.14*Age);
                            if(Detail&&Dist<1.){
                                if(Fault.Rise<0.)AsphaltTint=Ink(Dist<.48?0x282825:0x674F3F);
                                else if(Fault.Rise<.05)AsphaltTint=Ink(Dist<.81?0x343638:0x303032);
                                else AsphaltTint=Ink(0x5E5C55);
                            }
                            Band(Asphalt,L,H,AsphaltTint);
                        }
                    }
                    if(R.W==16.){
                        for(int K=0;K<5;++K){
                            auto LanePoint=[&](double Run,double Added,int J){
                                return Point(Run,Sign*(3.6+Added*Cuts[J]/3.6));
                            };
                            Road.Quad(Asphalt,LanePoint(A,Add,K),LanePoint(A,Add,K+1),
                                LanePoint(D,More,K+1),LanePoint(D,More,K),FVector::UpVector,
                                Ink(K%2?0x474648:0x51514D)*float(.89+.14*Age));
                        }
                        if(Add>2.&&FMath::Fmod(Start+M,10.)<3.6&&!AtJunction(Place(M,Sign*3.6),I))Paint(Sign*3.6);
                    }
                    if(!AtJunction(Place(M,Sign*(3.4+Add)),I))Paint(Sign*(3.35+Add),Sign*(More-Add));
                    if(!Detail&&Wear.FRand()<.086f)Pool(Sign*(4.04+Add),.42,.18);
                    if(!Detail&&R.Ring&&!Village){
                        // Ragged edge aggregate with occasional pale chips.
                        const double T=Wear.FRandRange(.04f,.93f);
                        const auto G=Point(A+(D-A)*T,Sign*(Add+Wear.FRandRange(3.69f,4.87f)),.015);
                        const double Size=Wear.FRandRange(.039f,.154f);
                        Road.Face(Rock,G-FVector(Size,.038,0),G+FVector(Size,-.037,.018),G+FVector(-.015,.09,0),
                            FVector::UpVector,Ink(Wear.FRand()>.51f?0x5D605C:0xABA9A1));
                    }
                }
                if(R.W==16.&&!AtJunction(Mid,I)){Paint(-.13);Paint(.13);}
                else if(FMath::Fmod(Start+M,12.)<3.96&&!AtJunction(Mid,I))Paint(0.);
                if(Detail&&S<=Fault.Along&&Start+D>Fault.Along){
                    if(Fault.Rise<0.){
                        Pool(Fault.Side,.58,.41);
                        // Spalled aggregate, crumbling into the low side of the cavity.
                        for(int K=0;K<13;++K){
                            const double Phi=K*2.39,Scale=Wear.FRandRange(.67f,1.08f);
                            const auto Chip=Point(M+Scale*Fault.Length*FMath::Cos(Phi),
                                Fault.Side+Scale*Fault.Width*FMath::Sin(Phi),.012);
                            Road.Face(Rock,Chip,Chip+FVector(-.073,-.044,.004),Chip+FVector(.087,-.091,.011),
                                FVector::UpVector,Ink(K%3?0x282926:0x7B7061));
                        }
                    }
                    // Thin tar seams radiate from a crumbling edge.
                    for(int K=0;K<4;++K){
                        const double Angle=K*1.63+I*.44;
                        for(int J=0;J<3;++J){
                            auto Crack=[&](int N,double Offset){
                                const double T=.64+.18*N;
                                return Point(M+Fault.Length*T*FMath::Cos(Angle)+Offset,
                                  Fault.Side+Fault.Width*T*FMath::Sin(Angle)+.047*FMath::Cos(N*3.2)+Offset,.008);
                            };
                            Road.Quad(Asphalt,Crack(J,-.009),Crack(J,.009),Crack(J+1,.011),Crack(J+1,-.011),
                                      FVector::UpVector,Ink(0x272623));
                        }
                    }
                }
                if(R.Ring&&S>=NextKm){
                    SurveyMarker(Verge,Mid,Side,R.W==16.?9.92:6.27,FMath::FloorToInt(NextKm/1000.),0.,0);
                    NextKm+=1000.;
                }
                if(R.Ring&&S>=NextMarker){
                    if(FMath::Max(FMath::Abs(Mid.X),FMath::Abs(Mid.Y))>155.)RoadEdge(Verge,Mid,Side,Marker,Random,ExtraLane(I,M,Length));
                    NextMarker+=49.+6.*FMath::Sin(Marker*1.713);++Marker;
                }
            }else{
                const double W=R.W*.39,T=FMath::Min(.88,R.W*.17);

                const bool Farm=FMath::Abs(Mid.X)>143.||FMath::Abs(Mid.Y)>143.;
                for(double Sign:{-1.,1.}){
                    const double L=(T-.21)*Sign,H=(T+.21)*Sign;
                    Band(Trail,0.,L,Ink(Farm?0x96845D:0xAC916F));
                    Band(Trail,L,H,Ink(0x775D47)*Wear.FRandRange(.85f,1.06f));
                    Band(Trail,H,Sign*(W-.19),Ink(0xA28966));
                    Band(Trail,Sign*(W-.19),Sign*(W+.24),Ink(0x8B775A),-.009);
                    if(Farm&&Wear.FRand()<.12f)Pool(Sign*T,.63,.17);
                }
            }
#include "AlderSnowRuts.inl"
            if(BatchLength>218.)Flush();
        }
    }
    Flush();
}
