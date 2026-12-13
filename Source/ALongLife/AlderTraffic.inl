// Inside FAlderScenery. The bodywork is lofted in authoring metres. All six
// silhouettes use the same axle locations, widths and lengths as traffic AI.
struct FPassingVehicle
{
    USceneComponent* Root=nullptr;
    UProceduralMeshComponent *Shell=nullptr,*Headlights=nullptr,*Brake=nullptr,*Amber=nullptr;
    UProceduralMeshComponent* Axle[2]={nullptr,nullptr};
    USpotLightComponent* Beam=nullptr;
    bool Shown=false;
};
TMap<FString,FPassingVehicle> Vans;

void TrafficCoachwork(const JPtr& Car,int Index,FPassingVehicle& Rig)
{
    const FString Model=Str(Car,TEXT("model"));
    const bool Bus=Model==TEXT("minibus"),BoxTruck=Model==TEXT("van"),Cargo=Model==TEXT("pickup"),
               Estate=Model==TEXT("wagon"),Hatch=Model==TEXT("hatch"),Tall=Bus||BoxTruck;
    const double L=Num(Car,TEXT("d"))*.5,W=Num(Car,TEXT("w"))*.5;
    const double Radius=Tall?.348:Cargo?.352:.307;
    const double FrontAxle=-L+(Tall?.78:.84),RearAxle=L-(Hatch?.70:Cargo?.91:1.);
    const double Belt=Tall?1.19:Cargo?1.07:Hatch?.91:.94;
    const double Cabin=Tall?2.16:Cargo?1.74:Estate?1.54:Hatch?1.435:1.47;
    const double Screen=Tall?-L+.40:-L+(Cargo?1.31:Hatch?1.13:1.29);
    const double Pillar=Screen+(Tall?.30:Cargo?.46:Hatch?.62:.55);
    const double Back=BoxTruck?-.62:Cargo?.33:Bus?L-.11:Estate?L-.19:Hatch?L-.22:L-.71;
    const double End=Back-(Tall||Cargo?.1:Estate?.21:Hatch?.37:.55);
    const double Crown=W*(Tall?.92:Cargo?.86:.80),Shoulder=W*.956;
    constexpr uint32 Colours[]={0xE2D9CB,0x405850,0xC5AC76,0x437CA0,0x9D3A35,0x676E79,0xD5DBDB,0x3D4662,0xE0B057};
    const FLinearColor Paint=Ink(Colours[(Index*7+Index/6)%9]),Steel=Ink(0xB6BAB6),Rubber=Ink(0x202327),
                       Black=Ink(0x101419),Glaze=Ink(0x314955),Cloud=Ink(0x61818D);
    FBatch B,Heads,Red,Signals;
    Rig.Root=Make<USceneComponent>();
    auto Output=[&](const FBatch& Data){
        auto* Part=Emit(Data,Rig.Root);
        Part->SetCastShadow(false);
        return Part;
    };
    // Eight points round a cross section. Tapered sills, shoulders, and
    // five successive bonnet sections give each car a distinct side profile.
    struct FSlice{double Y,Width,Height;};
    const FSlice Stations[]={{-L,W*.89,Belt-.10},{-L+.12,W*.97,Belt-.075},
        {Screen,W,Belt},{Back,W,Belt},{L-.075,W*.985,Belt-.034},{L,W*.935,Belt-.085}};
    const double Bottom=Tall?.385:Cargo?.355:.293;
    auto Point=[&](int Row,int Column){
        const FSlice& S=Stations[Row];
        const double H=S.Height;
        const double X[]={.78,.842,.87,.87,.905,.94,.883,0.};
        const double Z[]={Bottom,Bottom+.08,H-.24,H-.12,H-.058,H-.032,H-.012,H};
        return FVector(S.Width*X[Column],S.Y,Z[Column]);
    };
    for(double Side:{-1.,1.}){
        auto P=[&](int Row,int Col){
            const auto Q=Point(Row,Col);
            return FVector(Side*Q.X,Q.Y,Q.Z);
        };
        for(int J=0;J<5;J++)for(int K=0;K<7;K++){
            B.Quad(Zinc,P(J,K),P(J+1,K),P(J+1,K+1),P(J,K+1),
                {Side,0,K>=4?1.:0.},Paint*(K<2?.68f:K>4?1.05f:.89f));
        }
        // Single continuous wing surface with flared arch lips and dark inner liners.
        double LastY=-L+.025,LastHeight=Bottom;
        auto Wing=[&](double Y,double H,bool Arch){
            const double Width=Side*W;
            auto Eave=[&](double Z){
                if(Z>=Screen)return Belt-.075;
                const double U=(Z+L)/(Screen+L);
                return Belt-.125+.05*U;
            };
            const FVector A(Width,LastY,LastHeight),C(Width,Y,H);
            B.Quad(Zinc,A,C,{Width,Y,Eave(Y)},{Width,LastY,Eave(LastY)},{Side,0,0},Paint);
            B.Quad(Zinc,{Width,LastY,Eave(LastY)},{Width,Y,Eave(Y)},{Width*.91,Y,Eave(Y)+.028},
                 {Width*.91,LastY,Eave(LastY)+.028},{Side,0,1.},Paint*1.07f);
            if(Arch){
                B.Rod(Rust,A,C,.019,.019,5,Rubber);
                B.Quad(Rust,A,C,{Width*.747,Y,H},{Width*.747,LastY,LastHeight},{0,0,-1},Black);
            }
            LastY=Y;LastHeight=H;
        };
        for(double Axle:{FrontAxle,RearAxle}){
            const double Arc=Radius+.074;
            Wing(Axle-Arc,Bottom,false);
            for(int K=0;K<=12;K++){
                const double T=K*PI/12.;
                Wing(Axle-Arc*FMath::Cos(T),Radius+.026+Arc*FMath::Sin(T),true);
            }
            Wing(Axle+Arc,Bottom,true);
        }
        Wing(L-.025,Bottom,false);
        B.Box(Rust,{Side*(W+.009),0,Bottom+(Tall?.49:.401)},
            {.023,2*L-.078,.047},Rubber);
        B.Box(Zinc,{Side*(W+.022),0,Bottom+(Tall?.50:.41)},
            {.009,2*L-.124,.011},Steel);
        if(Tall||Cargo)for(double Marker:{FrontAxle-.55,RearAxle+.544})
            B.Box(Glass,{Side*(W+.023),Marker,Bottom+.252},{.034,.095,.044},Ink(0xE9A34F));
        B.Box(Rust,{Side*W,(FrontAxle+RearAxle)*.5,Bottom+.036},
            {.044,RearAxle-FrontAxle-2*Radius-.16,.084},Rubber);
        // Coloured pillars, separate glass panes, fine chrome belt and quarterlights.
        const int Panels=Bus?4:BoxTruck||Cargo?1:Estate?3:2;
        for(int J=0;J<Panels;J++){
            const double U=double(J)/Panels,V=double(J+1)/Panels;
            auto Pane=[&](double K,double H){
                return FVector(Side*(Shoulder+(Crown-Shoulder)*H),
                    (Screen+(Back-Screen)*K)*(1-H)+(Pillar+(End-Pillar)*K)*H,Belt+H*(Cabin-Belt));
            };
            B.Quad(Glass,Pane(U,0),Pane(V,0),Pane(V,1),Pane(U,1),{Side,0,0},Glaze);
            B.Quad(Glass,Pane(U,.81)+FVector(.003*Side,0,0),Pane(V,.81)+FVector(.003*Side,0,0),
                Pane(V,.962)+FVector(.003*Side,0,0),Pane(U,.962)+FVector(.003*Side,0,0),{Side,0,0},Cloud);
            B.Rod(Zinc,Pane(U,0),Pane(U,1),.036,.033,6,J==0?Paint:Rubber);
            if(J+1==Panels)B.Rod(Zinc,Pane(V,0),Pane(V,1),.055,.046,7,Paint);
            if(J<2||Bus){
                const double Seam=Pane(V,0).Y-.04;
                B.Box(Rust,{Side*(W+.003),Seam,(Belt+Bottom)*.5},{.011,.013,Belt-Bottom-.157},Rubber);
                B.Box(Zinc,{Side*(W+.015),Seam-.125,Belt-.152},{.03,.15,.025},Steel);
            }
        }
        B.Rod(Zinc,{Side*Shoulder,Screen,Belt},{Side*Shoulder,Back,Belt},.012,.013,6,Steel);
        const FVector Mirror(Side*W*1.13,Screen+.26,Belt+.143);
        B.Rod(Rust,Mirror,{Side*Shoulder,Screen+.22,Belt+.045},.022,.028,5,Rubber);
        B.Blob(Rust,Mirror,{.115,.067,Tall?.135:.07},Rubber,9,5,.01);
        B.Box(Glass,Mirror+FVector(0,.052,0),{.168,.017,Tall?.19:.096},Cloud);
        if(Estate||Bus)B.Rod(Rust,{Side*Crown*.81,Pillar+.105,Cabin+.072},{Side*Crown*.81,End-.152,Cabin+.072},.022,.024,6,Rubber);
        if(Side>0.)for(double Y:{-L,L}){
            const double Sign=Y<0?-1.:1.;
            B.Box(Zinc,{0,Y-Sign*.017,(Bottom+Belt-.099)*.5},{W*1.93,.066,Belt-Bottom-.10},Paint);
            B.Box(Rust,{0,Y+Sign*.022,Bottom+.086},{W*1.963,.094,.142},Rubber);
            B.Box(Zinc,{0,Y+Sign*.072,Bottom+.124},{W*1.87,.012,.026},Steel);
            B.Box(Paper,{0,Y+Sign*.077,Bottom+.067},{.46,.019,.096},Ink(0xE2E0CC));
            for(int J=-3;J<=3;J++)
                B.Box(Rust,{.052*J,Y+Sign*.088,Bottom+.067},{J%2?.022:.032,.007,.054},Black);

        }
        const double Lens=Belt-.257;
        B.Box(Rust,{Side*W*.715,-L-.046,Lens},{.379,.07,.155},Rubber);
        if(Cargo||(!Tall&&!Estate&&!Hatch)){
            for(double Pair:{-.085,.085}){
                const FVector LampPos(Side*W*.715+Pair,-L-.08,Lens);
                B.Rod(Zinc,LampPos,LampPos+FVector(0,-.015,0),.077,.077,12,Steel);
                B.Rod(Glass,LampPos,LampPos+FVector(0,-.018,0),.064,.064,12,Ink(0xDED8B3));
                Heads.Rod(Glass,LampPos,LampPos+FVector(0,-.024,0),.064,.064,12,Ink(0xFFF9E8));
            }
        }else{
            B.Box(Glass,{Side*W*.715,-L-.087,Lens},{.347,.018,.137},Ink(0xDADACE));
            Heads.Box(Glass,{Side*W*.715,-L-.102,Lens},{.34,.011,.133},Ink(0xFFF6D6));
        }
        B.Box(Glass,{Side*W*.895,-L-.10,Lens},{.07,.031,.13},Ink(0xC16327));
        Signals.Box(Glass,{Side*W*.895,-L-.126,Lens},{.07,.023,.13},Ink(0xFFAE2A));
        B.Box(Glass,{Side*W*.808,L+.027,Lens},{.245,.049,.18},Ink(0x8B2821));
        B.Box(Glass,{Side*W*.808,L+.054,Lens+.048},{.23,.019,.058},Ink(0xCC7925));
        Red.Box(Glass,{Side*W*.808,L+.069,Lens-.043},{.232,.013,.079},Ink(0xFF4431));
        Signals.Box(Glass,{Side*W*.808,L+.069,Lens+.048},{.232,.013,.054},Ink(0xFFAE2A));
    }
    B.Box(Rust,{0,-L-.046,Belt-.279},{W*.995,.064,.209},Black);
    for(int K=-2;K<=2;K++)B.Box(Zinc,{0,-L-.079,Belt-.279+K*.038},{W*.93,.014,.011},Steel);
    B.Box(Zinc,{0,-L-.102,Belt-.26},{.095,.035,.075},Ink(0x818B93));
    for(double Sign:{-1.,1.}){
        const double A=Sign<0.?Screen:Back,C=Sign<0.?Pillar:End;
        auto Spot=[&](double H,double F){
            return FVector(F*(Shoulder+(Crown-Shoulder)*H),A+(C-A)*H,Belt+(Cabin-Belt)*H);
        };
        for(int J=0;J<4;J++){
            const double Step[]={0.,.34,.67,.91,1.};
            B.Quad(Glass,Spot(Step[J],-1),Spot(Step[J],1),Spot(Step[J+1],1),Spot(Step[J+1],-1),
                {0,Sign,.43},J==3?Rubber:Glaze*float(1.+J*.36));
        }
        B.Rod(Rust,Spot(0,-1),Spot(0,1),.021,.021,6,Rubber);
        if(Sign<0)for(double Side:{-1.,1.})B.Rod(Rust,Spot(.035,Side*.4-.21),Spot(.14,Side*.4+.31),.009,.008,5,Black);
    }
    // A continuous deck closes the shoulder seams over the hood and boot.
    for(double Side:{-1.,1.}){
        for(int J=0;J<5;J++){
            auto Edge=[&](int Row){const double Y=Stations[Row].Y;return FVector(Side*W*.91,Y,Belt-.047-(Y<Screen?.05*(Screen-Y)/(Screen+L):0));};
            B.Quad(Zinc,Edge(J),Edge(J+1),
                {Side*Shoulder,Stations[J+1].Y,Stations[J+1].Height+.005},
                {Side*Shoulder,Stations[J].Y,Stations[J].Height+.005},{Side,0,1.},Paint);
            B.Quad(Zinc,{Side*Shoulder,Stations[J].Y,Stations[J].Height+.005},
                {Side*Shoulder,Stations[J+1].Y,Stations[J+1].Height+.005},
                {0,Stations[J+1].Y,Stations[J+1].Height+.011},
                {0,Stations[J].Y,Stations[J].Height+.011},{0,0,1.},Paint);
        }
        B.Rod(Zinc,{Side*Crown,Pillar-.023,Cabin+.007},{Side*Crown,End+.023,Cabin+.007},.034,.034,7,Paint);
    }
    // Crown the roof instead of projecting a flat cuboid over the greenhouse.
    for(int K=0;K<8;K++){
        auto Skin=[&](int I,double Y){
            const double U=I*.25-1.;
            return FVector((Crown+.036)*U,Y,Cabin+.012+.05*(1.-U*U));
        };
        B.Quad(Zinc,Skin(K,Pillar-.045),Skin(K,End+.046),Skin(K+1,End+.046),Skin(K+1,Pillar-.045),FVector::UpVector,Paint);
    }
    for(double Y:{Pillar,End})B.Box(Zinc,{0,Y,Cabin+.028},{2*Crown,.088,.085},Paint);
    if(BoxTruck){
        const auto White=Ink(0xDFE0D3);
        B.Box(Zinc,{0,(L-.56)*.5,1.745},{W*2-.006,L+.56,1.65},White);
        for(double Side:{-1.,1.}){
            for(int K=0;K<15;K++)B.Box(Zinc,{(W+.007)*Side,-.51+K*.197,1.879},{.014,.016,1.32},Steel);
            B.Box(Zinc,{(W+.016)*Side,.825,1.66},{.012,2.77,.28},Paint);
            B.Box(Zinc,{(W+.016)*Side,.825,1.447},{.012,2.77,.047},Paint);
            B.Box(Zinc,{Side*.091,L+.035,1.68},{.034,.048,1.68},Rubber);
            for(double H:{1.23,1.98})B.Box(Rust,{Side*.85,L+.035,H},{.17,.063,.078},Steel);
        }
    }else if(Cargo){
        B.Box(Rust,{0,(Back+L)*.5,Belt+.005},{W*1.77,L-Back,.025},Black);
        for(double Side:{-1.,1.}){
            B.Box(Zinc,{Side*(W-.05),(Back+L)*.5,Belt+.091},{.12,L-Back,.192},Paint);
            B.Rod(Zinc,{Side*.68,Back+.16,Belt+.093},{Side*.68,Back+.16,Cabin+.041},.044,.044,8,Steel);
        }
        B.Rod(Zinc,{-.68,Back+.16,Cabin+.041},{.68,Back+.16,Cabin+.041},.044,.044,8,Steel);
        B.Box(Zinc,{0,L-.025,Belt+.091},{W*1.91,.083,.192},Paint);
    }else if(Bus){
        for(double Side:{-1.,1.}){
            B.Box(Zinc,{Side*(W+.016),.02,Belt-.22},{.026,4.35,.124},Ink(0xECB842));
            B.Box(Zinc,{Side*(W+.016),.02,Belt-.119},{.026,4.35,.026},Ink(0xECB842));
        }
        B.Box(Rust,{0,Screen+.25,Cabin-.139},{.736,.047,.19},Black);
        B.Box(Paper,{0,Screen+.222,Cabin-.14},{.68,.016,.149},Ink(0xF9BC27));
    }
    for(int K=0;K<2;K++){
        FBatch Wheel;
        for(double Side:{-1.,1.}){
            const auto X=Side*(W-.105);
            Wheel.Rod(Rust,{X-.104,0,0},{X+.104,0,0},Radius,Radius,20,Rubber);
            Wheel.Rod(Zinc,{X-.112,0,0},{X+.112,0,0},Radius*.644,Radius*.644,18,Steel);
            const FVector Hub(X+Side*.118,0,0);
            Wheel.Rod(Rust,Hub,Hub+FVector(Side*.011,0,0),Radius*.524,Radius*.524,15,Black);
            for(int J=0;J<7;J++){
                const double T=J*PI*2./7.;
                Wheel.Rod(Zinc,Hub+FVector(Side*.014,0,0),
                    Hub+FVector(Side*.014,Radius*.53*FMath::Cos(T),Radius*.53*FMath::Sin(T)),.039,.019,5,Steel);
            }
            Wheel.Rod(Rust,Hub,Hub+FVector(Side*.033,0,0),Radius*.17,Radius*.17,10,Steel);
        }
        Rig.Axle[K]=Output(Wheel);
        Rig.Axle[K]->SetRelativeLocation(FVector((K==0?-FrontAxle:-RearAxle)*100.,0,Radius*100));
    }
    Rig.Shell=Output(B);
    Rig.Headlights=Output(Heads);
    Rig.Brake=Output(Red);
    Rig.Amber=Output(Signals);
    if(auto* Mist=VapourMaterial()){
        FBatch Shadow;
        ContactPatch(Shadow,W*1.12,L*1.04);
        auto* Patch=Output(Shadow);
        Patch->SetMaterial(Canvas,Mist);
        Patch->SetRelativeLocation({0.,0.,1.9});
    }
    Rig.Beam=Make<USpotLightComponent>(Rig.Root);
    Rig.Beam->SetRelativeLocation({L*100.+9.,0.,Belt*100.-25.});
    Rig.Beam->SetRelativeRotation(FRotator(-6.,0.,0.));
    Rig.Beam->SetAttenuationRadius(3650.f);Rig.Beam->SetCastShadows(false);
    Rig.Beam->SetIntensityUnits(ELightUnits::Candelas);
    Rig.Beam->SetIntensity(2400.f);Rig.Beam->SetLightColor(Ink(0xFFE2B3));
    Rig.Beam->SetInnerConeAngle(13.f);Rig.Beam->SetOuterConeAngle(32.f);
    Rig.Beam->SetVisibility(false);
}
void UpdateTrafficFleet(const JPtr& State,const FVector& Position,bool Lit)
{
    int Index=0,Beams=0;
    const double Time=Num(State,TEXT("elapsed"));
    for(const auto& V:Array(State,TEXT("traffic"))){
        ++Index;
        const JPtr Car=V->AsObject();
        const double X=Num(Car,TEXT("x")),Y=Num(Car,TEXT("z")),Heading=Num(Car,TEXT("heading"));
        const double Distance2=FMath::Square(X-Position.X)+FMath::Square(Y-Position.Y);
        const bool Nearby=Distance2<FMath::Square(405.);
        auto& Rig=Vans.FindOrAdd(Str(Car,TEXT("id")));
        if(!Nearby){if(Rig.Root&&Rig.Shown){Rig.Root->SetVisibility(false,true);Rig.Shown=false;}continue;}
        if(!Rig.Root)TrafficCoachwork(Car,Index,Rig);
        if(!Rig.Shown){Rig.Root->SetVisibility(true,true);Rig.Shown=true;}
        const FVector2D Axis(FMath::Sin(Heading),-FMath::Cos(Heading));
        const double Rise=SurfaceHeight(X+Axis.X,Y+Axis.Y)-SurfaceHeight(X-Axis.X,Y-Axis.Y);
        const double Bank=SurfaceHeight(X-Axis.Y,Y+Axis.X)-SurfaceHeight(X+Axis.Y,Y-Axis.X);
        Rig.Root->SetRelativeLocationAndRotation(Unreal(FVector(X,Y,SurfaceHeight(X,Y)+.063))*100.,
            FRotator(FMath::RadiansToDegrees(FMath::Atan(Rise*.5)),FMath::RadiansToDegrees(Heading),-FMath::RadiansToDegrees(FMath::Atan(Bank*.5))));
        const double Dent=Num(Car,TEXT("dent"));
        const bool Braking=Flag(Car,TEXT("braking"));
        Rig.Shell->SetRelativeLocationAndRotation({0.,0.,-Dent*2.},FRotator((Braking?-.85:0.)-Dent*.96,0.,0.));
        Rig.Shell->SetRelativeScale3D(FVector(1.-Dent*.036,1.,1.-Dent*.014));
        if(Distance2<FMath::Square(110.)){
            const bool Tall=Rig.Axle[0]->GetRelativeLocation().Z>33.;
            const double Angle=Num(Car,TEXT("direction"))*Num(Car,TEXT("path"))/(Tall?.35:.307);
            for(auto* Axle:Rig.Axle)Axle->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(FMath::Fmod(Angle,2.*PI)),0,0));
        }
        Rig.Headlights->SetVisibility(Lit);Rig.Brake->SetVisibility(Braking);
        Rig.Amber->SetVisibility(Num(Car,TEXT("shock"))>.05&&FMath::Frac(Time*1.4)<.52);
        const bool On=Lit&&Distance2<FMath::Square(85.)&&Beams<3;
        if(On)Beams++;
        Rig.Beam->SetVisibility(On);
    }
}
