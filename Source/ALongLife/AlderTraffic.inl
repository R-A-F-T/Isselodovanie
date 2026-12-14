#include "AlderWorkshop.inl"
// Inside FAlderScenery. The bodywork is lofted in authoring metres. All
// silhouettes use the same axle locations, widths and lengths as traffic AI.
struct FPassingVehicle
{
    FCrashView Crash;
    USceneComponent* Root=nullptr;
    USceneComponent *Shell=nullptr,*Axle[3]={};
    UProceduralMeshComponent *Headlights=nullptr,*Brake=nullptr,*Amber[2]={},*Frost=nullptr,*Beacon=nullptr;
    double Radius=.307;
    USpotLightComponent* Beam[2]={};
    bool Shown=false;
};
TMap<FString,FPassingVehicle> Vans;
int ActiveRoster=0;
#include "AlderRoadImports.inl"
#include "AlderFreight.inl"

void TrafficCoachwork(const JPtr& Car,int Index,FPassingVehicle& Rig)
{
    const FString Model=Str(Car,TEXT("model"));
    const bool Heavy=Model==TEXT("haul")||Model==TEXT("tanker")||Model==TEXT("plough");
    const bool Bus=Model==TEXT("minibus"),BoxTruck=Model==TEXT("van"),Cargo=Model==TEXT("pickup"),
               Estate=Model==TEXT("wagon"),Hatch=Model==TEXT("hatch"),Tall=Bus||BoxTruck||Heavy;
    const double L=Num(Car,TEXT("d"))*.5,W=Num(Car,TEXT("w"))*.5;
    const bool Taxi=!Tall&&!Cargo&&!Hatch&&!Estate&&((Index/6)%3==0);
    const bool Rack=Estate||(Hatch&&((Index/6)%2==0));
    const double Radius=Heavy?.47:Tall?.348:Cargo?.352:.307;
    const double FrontAxle=-L+(Heavy?1.245:Tall?.78:.84),RearAxle=L-(Heavy?1.08:Hatch?.70:Cargo?.91:1.);
    const double Belt=Tall?1.19:Cargo?1.07:Hatch?.91:.94;
    const double Cabin=Tall?2.16:Cargo?1.74:Estate?1.54:Hatch?1.435:1.47;
    const double Screen=Tall?-L+.40:-L+(Cargo?1.31:Hatch?1.13:1.29);
    const double Pillar=Screen+(Tall?.30:Cargo?.46:Hatch?.62:.55);
    const double Back=BoxTruck?-.62:Cargo?.33:Bus?L-.11:Estate?L-.19:Hatch?L-.22:L-.71;
    const double End=Back-(Tall||Cargo?.1:Estate?.21:Hatch?.37:.55);
    const double Crown=W*(Tall?.92:Cargo?.86:.80),Shoulder=W*.956;
    constexpr uint32 Colours[]={0xE2D9CB,0x405850,0xC5AC76,0x437CA0,0x9D3A35,0x676E79,0xD5DBDB,0x3D4662,0xE0B057};
    const FLinearColor Paint=Ink(Taxi?0xE2B442:Colours[(Index*7+Index/6)%9]),Steel=Ink(0xB6BAB6),Rubber=Ink(0x202327),
                       Black=Ink(0x101419),Glaze=Ink(0x314955),Cloud=Ink(0x61818D);
    FBatch B,Heads,Red,Signals[2],Snow,Beacon;
    Rig.Root=Make<USceneComponent>();
    auto Output=[&](const FBatch& Data){
        auto* Part=Emit(Data,Rig.Root);
        Part->SetCastShadow(false);
        return Part;
    };
    const double Bottom=Heavy?.51:Tall?.385:Cargo?.355:.293;
    double HeadX=Heavy?L+.18:L+.11,HeadY=W*.715,HeadZ=Heavy?.821:Belt-.257;
    // Calibrated against the imported lenses. Each fallback retains the
    // requested footprint when raw assets have not yet been baked.
    const FLenses* Socket=VehicleLenses(Model);
    const bool Imported=Socket&&ImportedNPC(Model,Rig,W,L);
    if(Imported){
        HeadX=Socket->Front+.033;HeadY=Socket->Side;HeadZ=Socket->Height;
        for(double Side:{-1.,1.}){
            Heads.Box(Glass,{Side*HeadY,-HeadX,HeadZ},{.196,.042,.083},Ink(0xFFF9E8));
            Red.Box(Glass,{Side*W*.759,Socket->Rear+.012,Socket->Tail},{.193,.061,.084},Ink(0xEC3432));
            auto& Flash=Signals[Side>0.?1:0];
            Flash.Box(Glass,{Side*(HeadY+.157),-HeadX+.018,HeadZ},{.096,.051,.089},Ink(0xF9BA33));
            Flash.Box(Glass,{Side*W*.869,Socket->Rear+.009,Socket->Tail+.069},{.074,.042,.071},Ink(0xFFAE2A));
        }
        Snow.Box(Canvas,{0.,.17,Socket->Roof+.009},{1.13,Model==TEXT("uaz")?2.45:1.04,.046},Ink(0xD5DFE2));
    }else if(Heavy){
        FreightCoachwork(B,Heads,Red,Signals,Snow,Beacon,Model,W,L,Paint);
    }else{
        // Family-specific luggage, working accessories and two-tone coachlines
        // are part of the shell batch. They don't add per-car scene components.
        if(Taxi){
            B.Box(Rust,{0.,Pillar+.29,Cabin+.091},{.56,.189,.074},Black);
            B.Box(Glass,{0.,Pillar+.29,Cabin+.176},{.51,.165,.135},Ink(0xF9B131));
            for(int I=-3;I<=3;I++)B.Box(Rust,{I*.062,Pillar+.201,Cabin+.176+(I%2?.023:-.023)},{.054,.015,.045},Black);
        }
        if(Rack){
            for(double K:{-.38,.40}){
                const double Along=(Pillar+End)*.5+K;
                B.Box(Zinc,{0,Along,Cabin+.098},{1.59,.036,.027},Steel);
                for(double Side:{-1.,1.})B.Box(Rust,{Side*.628,Along,Cabin+.069},{.074,.095,.082},Rubber);
            }
            if(Estate){
                B.Blob(Canvas,{0,(Pillar+End)*.5,Cabin+.206},{.492,.765,.179},Ink(0x384950),12,5,.018);
                for(double Y:{-.36,.36})B.Rod(Rust,{-.487,.31+Y,Cabin+.228},{.487,.31+Y,Cabin+.228},.014,.014,5,Black);
            }else{
                for(int I=-2;I<=2;I++)B.Box(Board,{.116*I,(Pillar+End)*.5,Cabin+.157},{.112,2.095+.075*I,.077},Ink(I%2?0xBD9566:0x9D7855));
                for(double Y:{-.38,.4})B.Box(Rust,{0.,(Pillar+End)*.5+Y,Cabin+.169},{.603,.035,.092},Black);
            }
        }
        // Eight points round a cross section. Tapered sills, shoulders, and
        // five successive bonnet sections give each car a distinct side profile.
        struct FSlice{double Y,Width,Height;};
        const FSlice Stations[]={{-L,W*.89,Belt-.10},{-L+.12,W*.97,Belt-.075},
            {Screen,W,Belt},{Back,W,Belt},{L-.075,W*.985,Belt-.034},{L,W*.935,Belt-.085}};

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
            B.Box(Rust,{Side*(W-.11),RearAxle+Radius+.101,Bottom-.053},{.21,.026,.257},Rubber);
            if(Taxi)for(int Check=0;Check<14;Check++)
                B.Box(Rust,{Side*(W+.01),Check*.127-.878,Belt-.246+(Check%2?.055:-.055)},{.024,.121,.106},Black);
            if(Hatch||Estate)B.Rod(Rust,{Side*Crown*.78,End-.027,Cabin+.05},{Side*Crown*.78,End+.259,Cabin+.316},.011,.005,5,Black);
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
                // Small sloping sky band and silhouettes below the sun-strip.
                if(J==0||Bus){
                    const double Mid=U+(V-U)*.49;
                    const FVector Shift(Side*.004,0,0);
                    const auto Silhouette=Ink(J==0?0x21343E:0x293F47);
                    B.Quad(Glass,Pane(U+.14*(V-U),.033)+Shift,Pane(V-.167*(V-U),.033)+Shift,
                        Pane(Mid+.135*(V-U),.31)+Shift,Pane(Mid-.13*(V-U),.31)+Shift,{Side,0,0},Silhouette);
                    for(int Step=0;Step<10;Step++){
                        auto Head=[&](int K){
                            const double Angle=K*PI*.2;
                            return Pane(Mid+(V-U)*.103*FMath::Cos(Angle),.44+.207*FMath::Sin(Angle))+Shift;
                        };
                        B.Face(Glass,Head(Step),Head(Step+1),Pane(Mid,.44)+Shift,{Side,0,0},Silhouette);
                    }
                }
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
                B.Box(Rust,{-Sign*.122,Y+Sign*.088,Bottom+.067},{.005,.006,.094},Black);

            }
            const double Lens=Belt-.257;
            B.Box(Rust,{Side*W*.715,-L-.046,Lens},{.379,.07,.155},Rubber);
            if(Cargo||(!Tall&&!Estate&&!Hatch&&!Taxi)){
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
            Signals[Side>0.?1:0].Box(Glass,{Side*W*.895,-L-.126,Lens},{.07,.023,.13},Ink(0xFFAE2A));
            B.Box(Glass,{Side*W*.808,L+.027,Lens},{.245,.049,.18},Ink(0x8B2821));
            B.Box(Glass,{Side*W*.808,L+.054,Lens+.048},{.23,.019,.058},Ink(0xCC7925));
            Red.Box(Glass,{Side*W*.808,L+.069,Lens-.043},{.232,.013,.079},Ink(0xFF4431));
            Signals[Side>0.?1:0].Box(Glass,{Side*W*.808,L+.069,Lens+.048},{.232,.013,.054},Ink(0xFFAE2A));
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
        if(Hatch){
            B.Box(Zinc,{0.,End+.08,Cabin+.036},{2.*Crown,.158,.061},Paint);
            B.Box(Glass,{0.,End+.164,Cabin+.025},{.372,.016,.028},Ink(0xA83221));
        }
        if(BoxTruck){
            const auto White=Ink(0xDFE0D3);
            B.Box(Zinc,{0,(L-.56)*.5,1.745},{W*2-.006,L+.56,1.65},White);
            for(double Side:{-1.,1.}){
                for(int K=0;K<15;K++)B.Box(Zinc,{(W+.007)*Side,-.51+K*.197,1.879},{.014,.016,1.32},Steel);
                B.Box(Zinc,{(W+.016)*Side,.825,1.66},{.012,2.77,.28},Paint);
                B.Box(Zinc,{(W+.016)*Side,.825,1.447},{.012,2.77,.047},Paint);
                B.Box(Zinc,{Side*.091,L+.035,1.68},{.034,.048,1.68},Rubber);
                for(int I=0;I<3;I++){
                    const FVector Mark(Side*(W+.033),.29+I*.377,1.77);
                    B.Face(Zinc,Mark+Lift(.19),Mark+FVector(0,.27,-.11),Mark+FVector(0,-.27,-.11),{Side,0,0},Ink(I==0?0xF6AF32:0xE6DBC4));
                }
                B.Box(Rust,{Side*(W-.153),L+.049,.986},{.187,.034,.047},Ink(0xD85832));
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
    Snow.Box(Canvas,{0.,(Pillar+End)*.5,Cabin+.054},{1.7*Crown,End-Pillar-.06,.063},Ink(0xDAE3E4));
    }
    Rig.Frost=Output(Snow);
    if(Model==TEXT("plough"))Rig.Beacon=Output(Beacon);
    if(Imported){
        Rig.Radius=FMath::Max(.15,Rig.Axle[0]->GetRelativeLocation().Z*.01);
    }else{
        Rig.Radius=Radius;
        for(int K=0;K<(Heavy?3:2);K++){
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
            Rig.Axle[K]->SetRelativeLocation(FVector((K==0?-FrontAxle:K==1?-RearAxle:-RearAxle+1.14)*100.,0,Radius*100));
        }
        Rig.Shell=Output(B);
        for(double Sign:{-1.,1.}){
            auto* Plate=Make<UTextRenderComponent>(Rig.Root);
            Plate->SetHorizontalAlignment(EHTA_Center);Plate->SetVerticalAlignment(EVRTA_TextCenter);
            Plate->SetRelativeLocation({-Sign*(L+(Heavy?.153:.095))*100.,0.,(Bottom+.068)*100.});
            Plate->SetRelativeRotation(FRotator(0.,Sign>0.?180.:0.,0.));
            Plate->SetWorldSize(7.46f);Plate->SetCullDistance(2600.f);
            Plate->SetTextRenderColor(FColor(21,27,32,255));Plate->SetCastShadow(false);
            Plate->SetText(FText::FromString(FString::Printf(TEXT("M%03dКТ  %d"),(Index*47)%899+101,Index%2?74:174)));
        }
    }
    Rig.Headlights=Output(Heads);
    Rig.Brake=Output(Red);
    for(int I=0;I<2;++I)Rig.Amber[I]=Output(Signals[I]);
    if(auto* Dyn=LampGlass(HeadGlow,FLinearColor(10.f,8.5f,6.45f,1.f)))Rig.Headlights->SetMaterial(Glass,Dyn);
    if(auto* Dyn=LampGlass(TailGlow,FLinearColor(4.5f,1.8f,1.2f,1.f)))Rig.Brake->SetMaterial(Glass,Dyn);
    if(auto* Dyn=LampGlass(AmberGlow,FLinearColor(5.f,3.2f,1.3f,1.f))){
        for(auto* Flash:Rig.Amber)Flash->SetMaterial(Glass,Dyn);
        if(Rig.Beacon)Rig.Beacon->SetMaterial(Glass,Dyn);
    }
    if(auto* Mist=VapourMaterial()){
        FBatch Shadow;
        ContactPatch(Shadow,W*1.12,L*1.04);
        auto* Patch=Output(Shadow);
        Patch->SetMaterial(Canvas,Mist);
        Patch->SetRelativeLocation({0.,0.,1.9});
    }
    for(int I=0;I<2;I++){
        auto* Beam=Make<USpotLightComponent>(Rig.Root);
        const double Side=I?1.:-1.;
        Beam->SetRelativeLocation({HeadX*100.,Side*HeadY*100.,HeadZ*100.});
        Beam->SetRelativeRotation(FRotator(-4.,3.*Side,0.));
        Beam->SetAttenuationRadius(4250.f);Beam->SetCastShadows(false);
        Beam->SetIntensityUnits(ELightUnits::Candelas);
        Beam->SetIntensity(3200.f);Beam->SetLightColor(Ink(0xFFE2B3));
        Beam->SetSourceRadius(5.5f);Beam->SetInnerConeAngle(12.f);Beam->SetOuterConeAngle(29.f);
        Beam->SetVisibility(false);Rig.Beam[I]=Beam;
    }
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
        auto FloorAt=[&](double A,double B){return SurfaceHeight(A,B)+RoadHeight(A,B);};
        const double Rise=FloorAt(X+Axis.X,Y+Axis.Y)-FloorAt(X-Axis.X,Y-Axis.Y);
        const double Bank=FloorAt(X-Axis.Y,Y+Axis.X)-FloorAt(X+Axis.Y,Y-Axis.X);
        Rig.Root->SetRelativeLocationAndRotation(Unreal(FVector(X,Y,SurfaceHeight(X,Y)+RoadHeight(X,Y)))*100.,
            FRotator(FMath::RadiansToDegrees(FMath::Atan(Rise*.5)),FMath::RadiansToDegrees(Heading),-FMath::RadiansToDegrees(FMath::Atan(Bank*.5))));
        const double Dent=Num(Car,TEXT("dent"));
        const bool Braking=Flag(Car,TEXT("braking"));
        const double ImpactEnd=Num(Car,TEXT("impactEnd")),ImpactSide=Num(Car,TEXT("impactSide"));
        const double Len=Num(Car,TEXT("d"))*50.,Width=Num(Car,TEXT("w"))*50.;
        const double Shorten=Dent*FMath::Abs(ImpactEnd)*.049,Narrow=Dent*FMath::Abs(ImpactSide)*.042;
        Rig.Shell->SetRelativeLocationAndRotation({-ImpactEnd*Len*Shorten,-ImpactSide*Width*Narrow,-Dent*2.},
            FRotator((Braking?-.85:0.)-ImpactEnd*Dent*1.35,0.,ImpactSide*Dent*1.46));
        Rig.Shell->SetRelativeScale3D(FVector(1.-Shorten,1.-Narrow,1.-Dent*.014));
        if(Dent>.001||Rig.Crash.Fold)
            ImpactView(Rig.Crash,Rig.Root,Car,Time,Len*(1.-2.*Shorten),Width*(1.-2.*Narrow),Dent,Distance2<70.*70.);
        if(Distance2<FMath::Square(110.)){
            const double Angle=Num(Car,TEXT("direction"))*Num(Car,TEXT("path"))/Rig.Radius;
            for(auto* Axle:Rig.Axle)if(Axle)Axle->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(FMath::Fmod(Angle,2.*PI)),0,0));
        }
        const bool LampFailure=ImpactEnd>0.&&Dent>.31;
        const bool Flashing=Num(Car,TEXT("flash"))>Time;
        Rig.Headlights->SetVisibility((Lit||Flashing)&&!LampFailure);
        Rig.Brake->SetVisibility(Braking&&(ImpactEnd>=0.||Dent<.46));
        Rig.Frost->SetVisibility(Winter);
        const double Signal=Num(Car,TEXT("signal"));
        const bool Hazard=Num(Car,TEXT("shock"))>.05||Num(Car,TEXT("waiting"))>.01||
            Num(Car,TEXT("thank"))>Time||Flag(Car,TEXT("assist"))||Flag(Car,TEXT("helper"));
        const bool Blink=FMath::Frac(Time*1.41+Index*.23)<.52;
        Rig.Amber[0]->SetVisibility(Blink&&(Hazard||Signal<0));
        Rig.Amber[1]->SetVisibility(Blink&&(Hazard||Signal>0));
        if(Rig.Beacon)Rig.Beacon->SetVisibility(FMath::Frac(Time*2.7+Index*.13)<.61);
        const bool On=(Lit||Flashing)&&Distance2<FMath::Square(85.)&&Beams<3;
        if(On)Beams++;
        for(int I=0;I<2;I++){
            const bool Damaged=LampFailure&&(Dent>.63||(I==0?ImpactSide<=0.:ImpactSide>=0.));
            if(On)Rig.Beam[I]->SetIntensity(Flashing?12800.f:3200.f);
            Rig.Beam[I]->SetVisibility(On&&!Damaged);
        }
    }
    // Lower density takes effect without a map reload. Keep the spare
    // components for later reuse, but never leave ghost vehicles on the road.
    for(int I=Index;I<ActiveRoster;++I){
        auto* Lost=Vans.Find(FString::Printf(TEXT("traffic-%d"),I));
        if(Lost&&Lost->Root&&Lost->Shown){Lost->Root->SetVisibility(false,true);Lost->Shown=false;}
    }
    ActiveRoster=Index;
}
