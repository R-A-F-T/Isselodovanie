// Ambient townsfolk. A map contains only their walking routes and occupations.
// Nearby people have articulated legs, shoulders and hands and share the world
// clock. Each rig is built at most once and hidden outside its district.
struct FResident {
    FString Job;
    int SignalIndex=-1;
    FVector2D Start=FVector2D(0.,0.),Path=FVector2D(0.,0.);
    double Facing=0.,Length=0.,Delay=0.,LastTime=-1.;
    double Open=0.,Close=24.,Again=0.,Until=0.;
    UProceduralMeshComponent* Parcel=nullptr;
    UProceduralMeshComponent* DogLeg[4]={};
    UProceduralMeshComponent* DogTail=nullptr;
    USceneComponent* Pivot=nullptr;
    UProceduralMeshComponent* Face=nullptr;
    UProceduralMeshComponent* Thigh[2]={};
    UProceduralMeshComponent* Shin[2]={};
    UProceduralMeshComponent* Arm[2]={};
    UProceduralMeshComponent* Forearm[2]={};
    bool Visible=false;
};
TArray<FResident> Residents;
UProceduralMeshComponent* Checkpoint=nullptr;
FVector2D LastCheckpoint=FVector2D(0.,0.);
void ReadResidents(const JPtr& World){
    ReadCity(World);
    Residents.Reset();
    for(int I=0;I<Crosswalks.Num();I++){
        const auto& Site=Crosswalks[I];
        FResident Person;
        Person.SignalIndex=I;
        Person.Job=TEXT("pedestrian");
        Person.Path=Site.Horizontal?FVector2D(0.,12.84):FVector2D(12.84,0.);
        Person.Start=FVector2D(Site.X,Site.Y)-Person.Path*.5;
        Person.Length=Person.Path.Size();
        Residents.Add(Person);
    }
    for(const auto& V:Array(World,TEXT("residents"))){
        const auto J=V->AsObject();
        if(!J)continue;
        FResident Person;
        Person.Start=FVector2D(Num(J,TEXT("x")),Num(J,TEXT("z")));
        Person.Path=FVector2D(Num(J,TEXT("dx")),Num(J,TEXT("dz")));
        Person.Length=Person.Path.Size();
        Person.Facing=Num(J,TEXT("heading"));
        Person.Job=Str(J,TEXT("role"));
        Person.Open=Num(J,TEXT("start"));Person.Close=Num(J,TEXT("end"));
        Person.Again=Num(J,TEXT("again"));Person.Until=Num(J,TEXT("until"));
        if(Person.Close<=Person.Open)Person.Close=24.;
        Residents.Add(Person);
    }
}
bool OnFootpath(double X,double Y,double M)const{
    for(const FResident& C:Residents){
        const auto End=C.Start+C.Path;
        if(X<FMath::Min(C.Start.X,End.X)-M||X>FMath::Max(C.Start.X,End.X)+M||
           Y<FMath::Min(C.Start.Y,End.Y)-M||Y>FMath::Max(C.Start.Y,End.Y)+M)continue;
        if(C.Length<.001){
            if(FMath::Square(X-C.Start.X)+FMath::Square(Y-C.Start.Y)<M*M)return true;
        }else if(SegDist(FVector2D(X,Y),C.Start,End)<M)return true;
    }
    return false;
}
// This smaller street dog follows its handler, including on the turn at the
// end of a footpath. The leash is in the same frame as the hand and collar.
void StreetDog(FResident& C,int Index){
    FBatch Coat;
    const auto Hide=Ink(Index%2?0xB8804B:0x815338),Saddle=Ink(0x463529);
    const auto White=Ink(0xD5BD94),Black=Ink(0x302721);
    const FVector Centre(.74,-.31,-.425);
    Coat.Blob(Canvas,{0,.063,0},{.16,.389,.166},Hide,10,6,.037);
    Coat.Blob(Canvas,{0,.073,.056},{.151,.249,.133},Saddle,10,6,.055);
    Coat.Blob(Canvas,{0,-.238,.066},{.138,.15,.167},White,10,6,.033);
    Coat.Rod(Canvas,{0,-.205,.09},{0,-.398,.267},.139,.101,8,Hide);
    Coat.Rod(Canvas,{0,-.26,.146},{0,-.309,.192},.146,.128,9,Ink(0x46688A));
    Coat.Blob(Canvas,{0,-.414,.255},{.128,.162,.135},Hide,10,6,.024);
    Coat.Blob(Canvas,{0,-.544,.223},{.084,.143,.068},White,9,6,.016);
    Coat.Blob(Canvas,{0,-.67,.24},{.048,.033,.031},Black,8,4,.02);
    for(double S:{-1.,1.}){
        Coat.Blob(Canvas,{S*.078,-.531,.278},{.015,.016,.018},Black,6,4,.02);
        Coat.Rod(Canvas,{S*.09,-.395,.321},{S*.124,-.342,.487},.072,.009,6,Saddle);
    }
    const FVector Grip(-.497,.259,.26);
    Coat.Rod(Canvas,Grip,{-.26,.01,.095},.009,.008,5,Black);
    Coat.Rod(Canvas,{-.26,.01,.095},{0,-.26,.18},.008,.009,5,Black);
    auto* Dog=Emit(Coat,C.Pivot,Centre);Dog->SetCastShadow(false);
    for(int K=0;K<4;K++){
        const double Sign=(K%2)?1.:-1.;
        const double Bend=K<2?.035:-.064;
        FBatch Limb;
        Limb.Rod(Canvas,{0,0,.033},{0,Bend,-.198},.055,.043,7,Hide);
        Limb.Rod(Canvas,{0,Bend,-.197},{0,0,-.368},.038,.027,6,White);
        Limb.Blob(Canvas,{0,-.032,-.377},{.046,.072,.036},White,7,4,.04);
        C.DogLeg[K]=Emit(Limb,Dog,{Sign*.102,K<2?-.162:.273,0});
        C.DogLeg[K]->SetCastShadow(false);
    }
    FBatch Tail;
    Tail.Rod(Canvas,{0,0,0},{0,.214,.097},.042,.033,7,Hide);
    Tail.Rod(Canvas,{0,.214,.097},{0,.336,.225},.034,.009,7,White);
    C.DogTail=Emit(Tail,Dog,{0,.342,.053});C.DogTail->SetCastShadow(false);
}
void DressResident(FResident& C,int Index){
    const bool Fishing=C.Job==TEXT("angler"),Work=C.Job==TEXT("mechanic"),Seated=C.Job==TEXT("bench");
    const bool Sweeper=C.Job==TEXT("sweeper");
    const bool Kerchief=Seated&&Index%2==0;
    constexpr uint32 Coats[]={0x6E5365,0x76504A,0x3B506A,0xA77839,0x627674,0x54604C,0x554458};
    constexpr uint32 Hairs[]={0x6A4232,0x584036,0x2F292A,0x946549};
    const auto Coat=Ink(Sweeper?0xD46121:Work?0x395E76:Fishing?0x626044:Coats[Index%7]);
    const auto Boots=Ink(0x28272A),Trim=Ink(0xE2D9CA),Skin=Ink(Index%2?0xCA9273:0xDFAB82);
    const auto Hair=Ink(Seated?0xB5AAA0:Hairs[Index%4]),Pants=Ink(Work?0x314254:Fishing?0x434832:0x31343F);
    const auto Accent=Ink(Work?0xD39B4D:Fishing?0x948356:Kerchief?0xB44D42:0x9C9C95);
    auto Part=[&](const FBatch& B,USceneComponent* Parent,FVector Centre){
        auto* M=Emit(B,Parent,Centre);M->SetCastShadow(false);return M;
    };
    FBatch Body;
    // Origin at hip level. Sleeve seams, cuffs, pockets and collars carry
    // different colours so people remain readable against the low evening sun.
    Body.Rod(Canvas,{0,0,-.074},{0,0,.225},.187,.158,10,Coat);
    Body.Blob(Canvas,{0,0,.315},{.217,.15,.235},Coat,10,6,.019);
    Body.Rod(Canvas,{0,0,.453},{0,0,.547},.124,.106,9,Accent);
    Body.Rod(Canvas,{0,0,.503},{0,0,.596},.078,.070,8,Skin);
    Body.Box(Canvas,{0,-.16,.172},{.018,.017,.452},Accent);
    for(double S:{-1.,1.}){
        Body.Box(Canvas,{S*.091,-.127,.33},{.105,.035,.086},Accent);
        Body.Box(Canvas,{S*.091,-.15,.366},{.111,.015,.021},Coat);
    }
    if(Kerchief){
        Body.Rod(Canvas,{0,0,-.24},{0,0,.035},.219,.164,12,Coat);
        Body.Rod(Canvas,{0,0,-.23},{0,0,-.21},.222,.219,12,Accent);
    }
    if(Sweeper){
        for(double Z:{.07,.15})Body.Rod(Canvas,{0,0,Z},{0,0,Z+.044},.196,.195,11,Trim);
    }
    if(Work||Fishing||Sweeper){
        Body.Rod(Canvas,{0,0,.004},{0,0,.059},.194,.19,10,Boots);
        Body.Box(Canvas,{0,-.192,.031},{.084,.019,.05},Accent);
        Body.Box(Canvas,{-.145,.105,.039},{.115,.11,.15},Boots);
    }
    if(!Work&&!Fishing&&!Seated&&Index%2==0){
        Body.Blob(Canvas,{.02,.16,.23},{.185,.143,.213},Boots,9,5,.013);
        Body.Blob(Canvas,{.02,.262,.155},{.139,.068,.107},Accent,7,5,.015);
        for(double S:{-1.,1.})Body.Rod(Canvas,{S*.145,.03,.20},{S*.121,-.04,.475},.025,.024,6,Boots);
    }
    C.Pivot=Part(Body,nullptr,FVector::ZeroVector);
    if(C.Job==TEXT("dog"))StreetDog(C,Index);
    if(C.Job==TEXT("shopper")){
        FBatch Bag;
        Bag.Box(Paper,{.295,0,-.31},{.157,.279,.292},Ink(0xDECD9F));
        Bag.Box(Paper,{.378,0,-.31},{.012,.224,.098},Ink(0x488159));
        for(double K:{-.101,.101})Bag.Rod(Paper,{.3,K,-.178},{.248,0,-.103},.014,.016,5,Ink(0xCAAD82));
        C.Parcel=Part(Bag,C.Pivot,FVector::ZeroVector);
    }
    FBatch Head;
    Head.Blob(Canvas,{0,0,.114},{.111,.115,.141},Skin,12,8,.012);
    Head.Blob(Canvas,{0,.025,.165},{.119,.116,.113},Hair,11,6,.028);
    Head.Blob(Canvas,{0,-.105,.111},{.023,.031,.034},Skin,7,4,.015);
    Head.Box(Canvas,{0,-.106,.068},{.064,.009,.009},Ink(0x965D4C));
    for(double S:{-1.,1.}){
        Head.Blob(Canvas,{.11*S,.004,.107},{.021,.014,.032},Skin,7,4,.01);
        Head.Box(Canvas,{S*.046,-.104,.13},{.025,.009,.012},Boots);
        Head.Box(Canvas,{S*.046,-.10,.153},{.043,.013,.012},Hair);
        if(Seated){
            Head.Box(Canvas,{S*.047,-.113,.13},{.069,.01,.049},Ink(0x514847));
            Head.Box(Canvas,{S*.047,-.119,.13},{.058,.003,.038},Ink(0x736D69));
        }
    }
    if(Kerchief){
        Head.Blob(Canvas,{0,.036,.166},{.131,.134,.127},Accent,11,6,.033);
        for(double S:{-1.,1.}){
            Head.Rod(Canvas,{S*.103,.012,.17},{S*.04,-.09,.009},.043,.025,7,Accent);
            Head.Rod(Canvas,{S*.014,-.092,.014},{S*.051,-.144,-.062},.024,.012,6,Accent);
        }
        for(int I=0;I<6;I++)Head.Blob(Canvas,{.122*FMath::Cos(I*1.04),.028+.127*FMath::Sin(I*1.04),.184},{.012,.013,.012},Trim,5,3,.01);
    }else if(Work||Fishing||Sweeper||Index%3==0){
        Head.Blob(Canvas,{0,.003,.212},{.132,.134,.083},Coat,11,5,.016);
        Head.Blob(Canvas,{0,-.105,.194},{.132,.092,.014},Accent,9,4,.01);
        Head.Box(Canvas,{0,-.125,.227},{.058,.017,.027},Trim);
        Head.Blob(Canvas,{0,-.103,.083},{.05,.014,.013},Hair,8,4,.01);
    }
    C.Face=Part(Head,C.Pivot,{0,0,.515});
    for(int K=0;K<2;K++){
        const double S=K?1.:-1.;
        FBatch UpperLeg,LowerLeg,UpperArm,LowerArm;
        UpperLeg.Rod(Canvas,{0,0,.02},{0,0,-.421},.101,.078,8,Pants);
        UpperLeg.Blob(Canvas,{0,0,-.404},{.083,.084,.085},Pants,8,5,.014);
        LowerLeg.Rod(Canvas,{0,0,.013},{0,0,-.402},.078,.051,8,Pants);
        LowerLeg.Blob(Canvas,{0,-.056,-.393},{.067,.141,.064},Boots,9,5,.012);
        LowerLeg.Box(Canvas,{0,-.059,-.435},{.119,.233,.025},Fishing?Boots:Trim);
        if(Fishing)LowerLeg.Rod(Canvas,{0,0,-.39},{0,0,-.125},.059,.082,8,Boots);
        UpperArm.Blob(Canvas,{0,0,0},{.083,.089,.092},Coat,8,5,.014);
        UpperArm.Rod(Canvas,{0,0,.002},{0,0,-.282},.08,.059,8,Coat);
        UpperArm.Rod(Canvas,{0,0,-.084},{0,0,-.115},.079,.077,8,Accent);
        LowerArm.Blob(Canvas,{0,0,0},{.061,.059,.069},Coat,8,4,.01);
        LowerArm.Rod(Canvas,{0,0,0},{0,0,-.213},.061,.041,8,Coat);
        LowerArm.Rod(Canvas,{0,0,-.209},{0,0,-.237},.044,.041,8,Accent);
        LowerArm.Blob(Canvas,{0,0,-.283},{.046,.048,.077},Skin,8,5,.01);
        LowerArm.Blob(Canvas,{-S*.031,-.032,-.27},{.018,.019,.042},Skin,6,4,.01);
        if(Sweeper&&K==1){
            LowerArm.Rod(Wood,{0,0,.117},{0,0,-1.035},.019,.022,7,Ink(0xAA784D));
            LowerArm.Box(Zinc,{0,0,-1.025},{.451,.052,.273},Ink(0x738896));
            LowerArm.Box(Oxide,{0,-.071,-1.154},{.469,.19,.021},Boots);
            for(double A:{-.169,0.,.169})LowerArm.Box(Zinc,{A,.03,-1.033},{.016,.027,.221},Trim);
        }
        if(Fishing&&K==1){
            // Authored in the forearm frame. The rod has a cork handle,
            // a reel and a tapered glass-fibre shaft.
            const FVector Handle(0,0,-.28),Tip(0,.71,-3.09);
            LowerArm.Rod(Wood,Handle+FVector(0,-.059,.25),Handle+FVector(0,.05,-.21),.029,.025,8,Ink(0x926A45));
            LowerArm.Rod(Zinc,Handle,Tip,.018,.004,6,Ink(0x374542));
            LowerArm.Rod(Zinc,{-.04,-.079,-.26},{.045,-.079,-.26},.055,.055,9,Ink(0xA29B80));
            for(int I=1;I<6;I++){
                const auto Point=FMath::Lerp(Handle,Tip,I/6.);
                LowerArm.Rod(Canvas,Point,Point+FVector(0,.009,-.029),.019,.016,5,Ink(0xB0563C));
            }
        }
        C.Thigh[K]=Part(UpperLeg,C.Pivot,{.096*S,0,0});
        C.Shin[K]=Part(LowerLeg,C.Thigh[K],{0,0,-.403});
        C.Arm[K]=Part(UpperArm,C.Pivot,{S*.203,0,.407});
        C.Forearm[K]=Part(LowerArm,C.Arm[K],{0,0,-.271});
    }
}
void TownLife(const JPtr& State,const FVector& Player,double Time){
    int Shown=0;
    const auto& Phases=Array(Obj(State,TEXT("town")),TEXT("signals"));
    const auto& Vehicles=Array(State,TEXT("vehicles"));
    const double Hour=Num(State,TEXT("hour"));
    // Give the nearest occupied street precedence over distant routes earlier
    // in the map. A small hysteresis keeps the boundary rigs from flashing.
    for(int Pass=0;Pass<2;Pass++)for(int I=0;I<Residents.Num();I++){
        FResident& C=Residents[I];
        const double Reach=44.+C.Length*.5;
        const bool Foreground=FMath::Square(C.Start.X+C.Path.X*.5-Player.X)+
            FMath::Square(C.Start.Y+C.Path.Y*.5-Player.Y)<Reach*Reach;
        if(Foreground!=(Pass==0))continue;
        const bool Sweeper=C.Job==TEXT("sweeper");
        if((Sweeper&&!Winter)||!((Hour>=C.Open&&Hour<C.Close)||(Hour>=C.Again&&Hour<C.Until))){
            if(C.Visible){C.Pivot->SetVisibility(false,true);C.Visible=false;}
            C.LastTime=-1.;continue;
        }
        const bool Walking=C.Length>.01,Waiting=C.Job==TEXT("wait");
        const bool Sitting=Waiting||C.Job==TEXT("bench"),Fishing=C.Job==TEXT("angler");
        const double Travel=C.Length/(1.03+(I%4)*.078);
        const double T=FMath::Fmod(Time+I*3.47-C.Delay,2.*Travel+4.);
        bool Return=T>Travel+1.;
        bool Moving=Walking&&((T<Travel)||(T>Travel+2.&&T<2.*Travel+2.));
        double U=0.,Yaw=C.Facing;
        if(Walking){
            U=FMath::Clamp(T/Travel,0.,1.)-FMath::Clamp((T-Travel-2.)/Travel,0.,1.);
            Yaw=FMath::Atan2(C.Path.X,-C.Path.Y)+PI*(Ease(Travel+.52,Travel+1.48,T)+Ease(2.*Travel+2.52,2.*Travel+3.48,T));
        }
        if(C.SignalIndex>=0&&C.SignalIndex<Phases.Num()){
            const auto Signal=Phases[C.SignalIndex]->AsObject();
            U=Num(Signal,TEXT("p"));Moving=Flag(Signal,TEXT("walk"));
            Return=Moving?Flag(Signal,TEXT("from")):U>.5;
            Yaw=FMath::Atan2(C.Path.X,-C.Path.Y)+(Return?PI:0.);
        }
        const FVector2D Spot=C.Start+C.Path*U;
        const double D2=FMath::Square(Spot.X-Player.X)+FMath::Square(Spot.Y-Player.Y);
        const bool Nearby=D2<FMath::Square(C.Visible?113.:104.)&&Shown<11;
        if(!Nearby){
            if(C.Visible){C.Pivot->SetVisibility(false,true);C.Visible=false;}
            C.LastTime=-1.;continue;
        }
        ++Shown;
        if(!C.Pivot)DressResident(C,I);
        if(!C.Visible){C.Pivot->SetVisibility(true,true);C.Visible=true;}
        bool Stopped=false;
        if(Moving&&C.SignalIndex<0&&C.LastTime>=0.&&Time>=C.LastTime&&Time-C.LastTime<.5){
            const auto Next=Spot+C.Path*((Return?-1.:1.)*.61/C.Length);
            for(const auto& V:Vehicles){
                const auto Car=V->AsObject();
                if(FMath::Square(Next.X-Num(Car,TEXT("x")))+FMath::Square(Next.Y-Num(Car,TEXT("z")))<5.76){
                    C.Delay+=Time-C.LastTime;Stopped=true;break;
                }
            }
        }
        C.LastTime=Time;
        const double WalkPhase=(Return?1.-U:U)*C.Length*PI/.67;
        const double Swing=Moving&&!Stopped?FMath::Sin(WalkPhase):0.;
        const double Idle=FMath::Sin(I*3.36+Time*1.41);
        if(C.Parcel)C.Parcel->SetVisibility(Return);
        if(C.DogTail){
            const double Bound=Moving&&!Stopped?FMath::Sin(WalkPhase*1.72):0.;
            for(int K=0;K<4;K++)C.DogLeg[K]->SetRelativeRotation(FRotator((K==1||K==2?1.:-1.)*Bound*27.,0,0));
            C.DogTail->SetRelativeRotation(FRotator(Idle*8.,FMath::Sin(Time*6.4+I)*21.,0));
        }
        const double Floor=Ground(Spot.X,Spot.Y,Winter)+RoadHeight(Spot.X,Spot.Y);
        const double H=Sitting?(Waiting?.643:.544):.845+.024*(1.-FMath::Abs(Swing));
        const auto Origin=Unreal(FVector(Spot.X,Spot.Y,Floor+H+Idle*.006))*100.;
        C.Pivot->SetRelativeLocationAndRotation(Origin,FRotator(Sitting?-4.:0.,FMath::RadiansToDegrees(Yaw),0));
        C.Face->SetRelativeRotation(FRotator((Fishing?-13.:-2.)+Idle*3.,FMath::Sin(Time*.71+I)*15.,0));
        for(int K=0;K<2;K++){
            const double S=K?1.:-1.;
            const double SwingK=Swing*S;
            const double Knee=Moving&&!Stopped?FMath::Max(0.,-S*FMath::Cos(WalkPhase)):0.;
            C.Thigh[K]->SetRelativeRotation(FRotator(Sitting?84.:SwingK*24.+Knee*8.,0,0));
            C.Shin[K]->SetRelativeRotation(FRotator(Sitting?-84.:-4.-Knee*33.,0,0));
            const double Raise=Sweeper&&K?8.+5.*Idle:K&&(C.DogTail||C.Parcel)?4.:Fishing?(K?40.:15.):Sitting?22.+Idle*3.:-SwingK*21.-6.;
            const double Bend=Sweeper&&K?16.+3.*Idle:K&&(C.DogTail||C.Parcel)?26.:Fishing?(K?49.+Idle*3.:67.):Sitting?48.+Idle*4.:12.+Idle*2.;
            C.Arm[K]->SetRelativeRotation(FRotator(Raise,0,-S*4.));
            C.Forearm[K]->SetRelativeRotation(FRotator(Bend,0,S*(Fishing?12.:4.)));
        }
    }
}

// Start/finish are personal hints. Keep the route marker outside collision
// geometry and lock its rotation to the nearest road only when it moves.
void RaceArch(const JPtr& State){
    const auto Target=Obj(State,TEXT("race"));
    if(!Target){
        if(Checkpoint&&Checkpoint->IsVisible())Checkpoint->SetVisibility(false);
        return;
    }
    const FVector2D Pin(Num(Target,TEXT("x")),Num(Target,TEXT("z")));
    if(!Checkpoint){
        FBatch Gate;
        for(double Side:{-1.,1.}){
            const auto GroundPost=FVector(7.5*Side,0,-1.8);
            Gate.Rod(Oxide,GroundPost,GroundPost+Lift(8.7),.12,.083,8,Ink(0xE2B748));
            for(int K=0;K<9;K++)Gate.Box(Canvas,{Side*7.5,0,.32+K*.59},{.36,.34,.54},Ink(K%2?0x233434:0xEEE6CC));
            Gate.Box(Oxide,{Side*7.5,0,.29},{.65,.53,.63},Ink(0xBA5334));
            for(int I=0;I<2;I++){
                const double Z=2.8+I*.84;
                for(double J:{-1.,1.}){
                    const FVector Tip(Side*6.66,0,Z);
                    const FVector A(Side*7.17,0,Z+J*.35);
                    Gate.Rod(Paper,Tip,A,.102,.102,5,Ink(0xF5C958));
                }
            }
        }
        Gate.Box(Oxide,{0,0,6.23},{15.15,.22,1.31},Ink(0xDFAC43));
        for(int I=0;I<40;I++)for(int Row=0;Row<3;Row++){
            const double X=(I-19.5)*.375,Z=6.23+(Row-1)*.375;
            Gate.Box(Canvas,{X,0,Z},{.375,.242,.375},Ink((I+Row)%2?0xF1EEDD:0x263344));
        }
        Checkpoint=Emit(Gate);
        Checkpoint->SetCastShadow(false);
        Checkpoint->SetVisibility(false);
    }
    if(Checkpoint->IsVisible()&&(Pin-LastCheckpoint).SizeSquared()<.0001)return;
    LastCheckpoint=Pin;
    double Best=1.e10,Yaw=0.;
    for(const auto& Street:Roads){
        const double D=SegDist(Pin,Street.A,Street.B);
        if(D<Best){
            Best=D;
            Yaw=FMath::Atan2(Street.B.X-Street.A.X,Street.A.Y-Street.B.Y);
        }
    }
    const double Z=Ground(Pin.X,Pin.Y,Winter)+RoadHeight(Pin.X,Pin.Y);
    Checkpoint->SetRelativeLocationAndRotation(Unreal(FVector(Pin.X,Pin.Y,Z))*100.,FRotator(0,FMath::RadiansToDegrees(Yaw),0));
    Checkpoint->SetVisibility(true);
}
