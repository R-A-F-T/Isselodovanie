// Parked rigs share exact dimensions with the solid footprints in tract.js.
// The two rows face a common manoeuvring aisle, with alternate empty bays.
void ParkedLorry(FBatch& B,const FVector& Root){
    const int Variant=FMath::FloorToInt(FMath::Abs(Root.X)+Root.Y*.41+200.)%5;
    const double Sign=(Root.Y>(Root.X<-1000.?-186.:349.))?1.:-1.;
    const FVector P=Root+Lift(.038);
    auto Q=[&](double X,double Y,double Z){return P+FVector(X,Y*Sign,Z);};
    auto Block=[&](int Mat,double X,double Y,double Z,double W,double D,double H,uint32 RGB){
        B.Box(Mat,Q(X,Y,Z),FVector(W,D,H),Ink(RGB));
    };
    constexpr uint32 Paint[]={0xC24E33,0x457A98,0xF5E9CE,0x317569,0xBF7F29};
    const uint32 C=Paint[Variant];
    Block(Zinc,0,0,.81,2.18,15.92,.34,0x2E3230);
    Block(Oxide,0,-6.52,1.97,2.46,2.92,1.94,C);
    Block(Oxide,0,-6.27,3.04,2.42,2.51,1.27,C);
    Block(Oxide,0,-6.01,3.73,2.34,1.97,.30,C);
    Block(Glass,0,-7.82,2.71,2.21,.074,1.02,0x2B4144);
    Block(Zinc,0,-7.95,3.28,2.43,.31,.14,0x424746);
    Block(Zinc,0,-8.015,1.64,1.89,.108,.83,0x262F32);
    Block(Zinc,0,-8.052,.83,2.48,.15,.4,0x44484B);
    for(int K=0;K<5;++K)Block(Zinc,0,-8.078,1.26+K*.18,1.82,.035,.038,0x898E89);
    Block(Canvas,0,.35,1.13,2.47,11.67,.27,0xBBB19E);
    if(Variant==3){
        B.Rod(Zinc,Q(0,-5.18,2.48),Q(0,6.12,2.48),1.2,1.2,16,Ink(0xDBD7C8));
        for(double Y:{-4.9,-1.7,1.6,5.7})B.Rod(Oxide,Q(0,Y,2.48),Q(0,Y+.15,2.48),1.22,1.22,16,Ink(C));
        Block(Zinc,0,0,3.78,1.01,10.26,.15,0x666E6B);
    }else{
        const uint32 T=Variant==0?0xD5D4C7:Variant==1?0x376380:Variant==2?0xAF4B3A:0x5D825F;
        Block(Canvas,0,1.48,2.57,2.5,13.19,2.65,T);
        Block(Zinc,0,1.48,3.92,2.5,13.24,.08,0xCCC3B5);
        for(double S:{-1.,1.}){
            Block(Zinc,S*1.257,1.48,1.42,.041,13.2,.093,0xC9C6B4);
            for(int J=0;J<19;J++){
                const double Y=-4.92+J*.71;
                Block(Oxide,S*1.26,Y,2.60,.022,.035,2.49,T);
                Block(Zinc,S*1.27,Y,1.54,.034,.063,.17,0x484742);
            }
            Block(Zinc,S*.52,8.107,2.58,.039,.079,2.38,0xBBBBAC);
        }
    }
    for(double S:{-1.,1.}){
        Block(Glass,S*1.231,-6.87,2.65,.066,1.46,.89,0x34565D);
        Block(Glass,S*.96,-8.134,.93,.49,.055,.17,0xFAD69E);
        Block(Oxide,S*.83,8.03,.86,.54,.093,.22,0xAE3829);
        Block(Zinc,S*1.32,-7.45,2.84,.41,.062,.054,0x252A2C);
        Block(Zinc,S*1.51,-7.43,2.62,.21,.23,.48,0x2C3031);
        Block(Zinc,S*.91,-2.36,.91,.53,1.86,.56,0x9E9B93);
        for(double Y:{-6.57,-4.36,4.52,5.85,7.18}){
            B.Rod(Rust,Q(S*.82,Y,.51),Q(S*1.22,Y,.51),.512,.512,12,Ink(0x252527));
            B.Rod(Zinc,Q(S*1.218,Y,.51),Q(S*1.242,Y,.51),.321,.321,10,Ink(0x979994));
            B.Rod(Zinc,Q(S*1.24,Y,.51),Q(S*1.255,Y,.51),.161,.161,8,Ink(0x414442));
        }
    }
}
void TruckParking(){
    for(const auto& Yard:TruckYards){
        FBatch Rest;
        const double X=Yard[0],Y=Yard[1];
        const FVector C=Foot(X-30.5,Y);
        Rest.Box(Asphalt,C+Lift(.004),FVector(41.,62.,.068),Ink(0x67625A));
        for(double S:{-1.,1.}){
            for(double L=24.;L<=48.;L+=6.)
                Rest.Box(Paper,C+FVector(30.5-L,16.*S,.045),FVector(.114,17.1,.011),Ink(0xD1BE8D));
            const auto Sign=Foot(X-7.5,Y+S*54.);
            if(CanGrow(Sign.X,Sign.Y,.24)){
                Rest.Rod(Zinc,Sign,Sign+Lift(3.),.062,.054,5,Ink(0x78797B));
                Rest.Box(Paper,Sign+Lift(2.83),FVector(1.44,.076,1.49),Ink(0xE2DFD1));
                Rest.Box(Oxide,Sign+Lift(2.83),FVector(1.36,.081,1.41),Ink(0x235E97));
                Inscription(TEXT("P"),Sign+FVector(0,S*.05,2.9),FRotator(0,S>0?180:0,0),87.);
                SolidTrees.Add(FVector(Sign.X,Sign.Y,.065));
            }
        }
        Emit(Rest)->SetCullDistance(41400.f);
    }
}
void RoadService(){
    for(const auto& H:Buildings){
        if(H.Type!=TEXT("roadworks"))continue;
        FBatch Repair;
        // Project the existing works onto the closest highway shoulder.
        double Best=300.;
        FVector2D Axis(0.,1.),Centre(H.X,H.Y);
        for(int I:NearbyRoads(H.X,H.Y)){
            const auto& R=Roads[I];if(!R.Ring)continue;
            const auto F=(R.B-R.A).GetSafeNormal();
            const auto Q=R.A+F*FMath::Clamp(FVector2D::DotProduct(F,FVector2D(H.X,H.Y)-R.A),0.,(R.B-R.A).Size());
            const double Gap=(Q-FVector2D(H.X,H.Y)).SizeSquared();
            if(Gap<Best){Axis=F;Best=Gap;Centre=Q;}
        }
        if(Best>=300.)continue;
        auto Side=FVector2D(-Axis.Y,Axis.X);
        if(FVector2D::DotProduct(Side,FVector2D(H.X,H.Y)-Centre)<0.)Side=Side*(-1.);
        auto At=[&](double D,double L,double Extra=.0){
            const auto V=Centre+Axis*D+Side*L;
            return Foot(V.X,V.Y,RoadHeight(V.X,V.Y)+Extra);
        };
        for(int K=-8;K<8;++K){
            const double U=K*1.85,V=U+1.85;
            Repair.Quad(Asphalt,At(U,2.63,.011),At(V,2.63,.011),At(V,4.65,.01),At(U,4.65,.01),
                        FVector::UpVector,Ink(K%3?0x373637:0x403E3D));
            const auto C=At(U,3.91+.64*FMath::Abs(K)*.125);
            Repair.Box(Rust,C+Lift(.03),FVector(.49,.49,.067),Ink(0x272828));
            Repair.Rod(Oxide,C,C+Lift(.82),.211,.047,8,Ink(0xE96229));
            Repair.Rod(Paper,C+Lift(.36),C+Lift(.53),.151,.116,8,Ink(0xFFEBCC));
            SolidTrees.Add(FVector(C.X,C.Y,.165));
        }
        for(double End:{-1.,1.}){
            const auto Q=At(End*32.,5.72);
            if(!CanGrow(Q.X,Q.Y,.31))continue;
            const auto S=FVector(Side.X,Side.Y,0);
            Repair.Rod(Zinc,Q,Q+Lift(2.5),.055,.052,6,Ink(0x8B8C86));
            for(double Face:{-1.,1.}){
                const auto Normal=FVector(Axis.X,Axis.Y,0)*Face;
                const auto C=Q+Lift(2.1)+Normal*.072;
                Repair.Face(Oxide,C+Lift(.93),C-S*.82-Lift(.45),C+S*.82-Lift(.45),Normal,Ink(0xD23E20));
                const auto P=C+Normal*.013;
                Repair.Face(Paper,P+Lift(.73),P-S*.64-Lift(.36),P+S*.64-Lift(.36),Normal,Ink(0xEBBC45));
                const auto Dot=P+Normal*.015;
                Repair.Rod(Zinc,Dot-Lift(.086),Dot+Lift(.35),.052,.085,6,Ink(0x212324));
                Repair.Rod(Zinc,Dot-Lift(.256),Dot-Lift(.164),.067,.067,6,Ink(0x212324));
            }
            SolidTrees.Add(FVector(Q.X,Q.Y,.063));
        }
        Emit(Repair)->SetCullDistance(31600.f);
    }
}
// The high-voltage line crosses the highway, unlike the small parallel
// feeders. Each tapering tower uses diagonal bracing and offset insulators.
void PowerLine(double X,double Y,double DX,double DY,int Count){
    const double Length=FMath::Sqrt(DX*DX+DY*DY);
    const FVector Side(-DY/Length,DX/Length,0),Axis(DX/Length,DY/Length,0);
    FVector Last=FVector::ZeroVector;
    const auto Steel=Ink(0x666C69);
    for(int K=0;K<Count;++K){
        const auto Point=Foot(X+K*DX,Y+K*DY);
        if(!CanGrow(Point.X,Point.Y,3.8))continue;
        FBatch Wire;
        auto Joint=[&](int Level,int I){
            const double Span=.48+2.32*FMath::Square(1.-Level/8.);
            return Point+Side*((I==0||I==3?-1.:1.)*Span)+Axis*((I<2?-1.:1.)*Span)+Lift(3.65*Level);
        };
        for(int I=0;I<4;++I){
            const auto P=Joint(0,I);
            Wire.Box(Concrete,P,FVector(1.08,1.08,1.52),Ink(0x9E9688));
            SolidTrees.Add(FVector(P.X,P.Y,.51));
            for(int J=0;J<8;++J){
                const auto A=Joint(J,I),B=Joint(J+1,I),C=Joint(J,(I+1)%4),D=Joint(J+1,(I+1)%4);
                Wire.Rod(Zinc,A,B,.12,.099,3,Steel);
                Wire.Rod(Zinc,A,D,.049,.049,3,Steel);Wire.Rod(Zinc,C,B,.049,.049,3,Steel);
                Wire.Rod(Zinc,B,D,.06,.06,3,Steel);
            }
        }
        for(int L=0;L<3;++L)for(double S:{-1.,1.}){
            const FVector Offset=Side*((L==1?6.24:4.74)*S)+Lift(17.92+L*4.68);
            const auto Tip=Point+Offset+Lift(1.6);
            const auto Neck=Point+Lift(Offset.Z);
            Wire.Rod(Zinc,Neck+Lift(1.6),Tip,.18,.115,4,Steel);
            Wire.Rod(Zinc,Neck-Lift(.43),Tip,.096,.073,4,Steel);
            Wire.Rod(Zinc,Point+Offset,Tip,.058,.058,4,Steel);
            for(int N=0;N<6;++N)
                Wire.Rod(Glass,Tip-Lift(.21*N+.18),Tip-Lift(.21*N+.30),.135,.19,7,Ink(0x57817B));
            if(!Last.IsZero()&&(Point-Last).SizeSquared()<FMath::Square(Length*1.6)){
                auto Line=[&](double T){return FMath::Lerp(Last,Point,T)+Offset-Lift(19.*T*(1.-T));};
                for(int N=0;N<12;++N)Wire.Rod(Zinc,Line(N/12.),Line((N+1)/12.),.042,.042,3,Ink(0x3B4244));
            }
        }
        auto* Grid=Emit(Wire);Grid->SetCullDistance(97000.f);Grid->SetCastShadow(false);
        Last=Point;
    }
}
void Transformer(FBatch& B,const FVector& P,const FVector& Across){
    const double Yaw=FMath::Atan2(Across.Y,Across.X);
    for(double S:{-1.,1.}){
        const FVector Leg=P+Across*(1.17*S);
        B.Rod(Concrete,Leg-Lift(.5),Leg+Lift(5.5),.172,.119,6,Ink(0xA39F8D));
        SolidTrees.Add(FVector(Leg.X,Leg.Y,.166));
    }
    B.Box(Zinc,P+Lift(3.04),FVector(3.02,1.45,.19),Ink(0x5B6563),Yaw);
    B.Box(Zinc,P+Lift(3.9),FVector(1.9,1.11,1.6),Ink(0x5A7674),Yaw);
    B.Box(Zinc,P+Lift(4.79),FVector(2.,1.34,.14),Ink(0x445C57),Yaw);
    for(int J=-7;J<=7;++J)B.Box(Zinc,P+Across*(J*.11)+Lift(3.94),FVector(.041,1.44,1.19),Ink(0x749185),Yaw);
    for(double D:{-1.42,0.,1.42}){
        const auto A=P+Across*D+Lift(8.93),C=P+Across*(D*.48)+Lift(5.2);
        B.Rod(Glass,C-Lift(.41),C,.085,.054,7,Ink(0xA8A697));
        const auto Bend=FMath::Lerp(A,C,.45)+FVector(-Across.Y,Across.X,0)*.62;
        B.Rod(Zinc,A,Bend,.035,.035,4,Ink(0x394345));B.Rod(Zinc,Bend,C,.035,.035,4,Ink(0x394345));
    }
}
void RadioMast(double X,double Y){
    if(!CanGrow(X,Y,3.))return;
    FBatch Tower;
    const FVector P=Foot(X,Y);
    for(int J=0;J<11;++J){
        const auto Top=P+Lift((J+1)*3.27);
        Tower.Rod(Oxide,Top-Lift(3.27),Top,.53-J*.032,.498-J*.032,8,Ink(J%2?0xF0EAD3:0xB44330));
    }
    SolidTrees.Add(FVector(X,Y,.54));
    for(int J=0;J<3;++J){
        const double A=2.*PI*J/3.;
        const auto Axis=FVector(FMath::Cos(A),FMath::Sin(A),0);
        const auto Tip=P+Axis*1.34+Lift(34.15);
        Tower.Rod(Zinc,P+Lift(30.68),Tip-Lift(3.47),.076,.076,4,Ink(0x646D6B));
        for(double H:{-.69,.69})Tower.Rod(Zinc,P+Lift(34.15+H),Tip+Lift(H),.063,.063,5,Ink(0x727674));
        Tower.Box(Concrete,Tip,FVector(.29,.48,2.61),Ink(0xE2DFCF),A);
        Tower.Rod(Paper,Tip-Lift(3.47),Tip-Lift(3.47)+Axis*.46,.68,.53,12,Ink(0xCCCEBE));
    }
    Tower.Rod(Glass,P+Lift(35.97),P+Lift(36.4),.15,.15,7,Ink(0xE54F2B));
    Emit(Tower)->SetCullDistance(102000.f);
}
void RuralDistrict(){
    Cropland();TruckParking();RoadService();ForestFloor();
    PowerLine(-490.,536.,155.,12.,7);
    PowerLine(-1737.,-333.,136.,19.,8);
    PowerLine(-1205.,846.,128.,7.,8);
    RadioMast(56.,352.);RadioMast(-1540.,348.);RadioMast(-593.,-429.);
    RadioMast(-489.,1044.);RadioMast(1571.,-848.);
}
