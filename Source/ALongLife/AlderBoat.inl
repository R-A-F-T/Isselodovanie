// Aluminium riveted launches. Local X = bow, local Y = starboard, Z = waterline.
struct FLaunch {
    UProceduralMeshComponent *Shell=nullptr,*Wash=nullptr,*Tiller=nullptr;
    bool Visible=false;
};
FLaunch Runabouts[5];
void ResetBoat(){for(auto& B:Runabouts)B=FLaunch{};}

void MakeLaunch(FLaunch& B,int Index){
    FBatch Hull;
    constexpr uint32 Paint[]={0x35646C,0xC0573C,0x3E6184,0x537953,0xBD8B3B};
    const auto Finish=Ink(Paint[Index]),Metal=Ink(0xB0B4B1),Dark=Ink(0x263336),Bench=Ink(0xAD7A46);
    struct FFrame {double X,Width,Height;};
    constexpr FFrame Stations[]={{-1.66,.552,.381},{-1.46,.63,.374},{-1.13,.685,.37},
        {-.66,.71,.366},{-.18,.724,.373},{.33,.719,.39},{.76,.66,.42},{1.09,.55,.457},
        {1.38,.396,.497},{1.57,.205,.525},{1.73,.024,.551}};
    constexpr int Count=sizeof(Stations)/sizeof(Stations[0]);
    auto Rib=[&](int I,double Side,int Row){
        const auto& R=Stations[I];
        const double Scale[]={0.,.78,.9,.933,1.};
        const double Height[]={-.24,-.102,.092,.153,R.Height};
        const double Rise=I<7?0.:(I-6)*.051*FMath::Max(0.,1.-Row*.25);
        return FVector(R.X,Side*R.Width*Scale[Row],Height[Row]+Rise);
    };
    for(const double Side:{-1.,1.}){
        for(int I=0;I<Count-1;I++){
            for(int J=0;J<4;J++){
                const auto A=Rib(I,Side,J),C=Rib(I+1,Side,J),D=Rib(I,Side,J+1),E=Rib(I+1,Side,J+1);
                const FVector Normal=(FVector::CrossProduct(C-A,D-A)*(-Side)).GetSafeNormal();
                Hull.Quad(J>1?Oxide:Zinc,A,C,E,D,Normal,J==2?Ink(0xEEE2BF):J==3?Finish:Ink(0x626C6C));
                const auto Offset=FVector(0,Side*-.016,.005);
                Hull.Quad(Zinc,A+Offset,C+Offset,E+Offset,D+Offset,-Normal,Ink(0x818C86));
            }
            const auto Upper=Rib(I,Side,4),Next=Rib(I+1,Side,4);
            Hull.Rod(Zinc,Upper,Next,.023,.023,8,Metal);
            Hull.Rod(Canvas,Upper-Lift(.036),Next-Lift(.036),.012,.012,6,Dark);
            for(int J=0;J<3;J++){
                const auto Rivet=FMath::Lerp(Upper,Next,(J+.2)/3.)-Lift(.102);
                Hull.Blob(Zinc,Rivet+FVector(0,-Side*.012,0),FVector(.005,.007,.005),Metal,6,4,0.);
            }
            if(I>0)Hull.Rod(Zinc,Rib(I,Side,1),Upper+FVector(0,-Side*.04,0),.018,.017,6,Metal);
        }
        // Curved forward deck and split bow trim.
        if(Side>0.)for(int I=7;I<Count-1;I++)Hull.Quad(Zinc,Rib(I,-1,4),Rib(I+1,-1,4),
            Rib(I+1,1,4),Rib(I,1,4),FVector::UpVector,Metal);
        for(double X:{-.61,.69}){
            Hull.Box(Board,FVector(X,Side*.47,.289),FVector(.22,.038,.36),Bench);
            Hull.Box(Zinc,FVector(X,Side*.49,.468),FVector(.288,.051,.035),Metal);
        }
        // Oars tied lengthwise against the inner gunwale.
        Hull.Rod(Board,FVector(-1.28,Side*.505,.342),FVector(1.02,Side*.492,.414),.017,.014,9,Bench);
        Hull.Blob(Board,FVector(-1.22,Side*.502,.343),FVector(.26,.021,.065),Bench,10,6,0.);
        Hull.Rod(Canvas,FVector(.93,Side*.492,.414),FVector(1.04,Side*.492,.418),.021,.021,9,Dark);
        Hull.Rod(Zinc,FVector(-1.44,.50*Side,.417),FVector(-1.25,.50*Side,.417),.018,.018,8,Metal);
        Hull.Box(Zinc,FVector(-1.34,.50*Side,.394),FVector(.08,.05,.054),Metal);
    }
    Hull.Box(Zinc,FVector(-1.64,0,.151),FVector(.054,1.08,.48),Ink(0x667074));
    for(int I=-3;I<=3;I++)Hull.Box(Board,FVector(-.137,.134*I,.064),FVector(2.84-.053*I*I,.123,.052),
                                      Ink(I%2?0x8B6D52:0x987C5F));
    for(double X:{-.61,.69}){
        for(int J=-1;J<=1;J++)Hull.Box(Board,FVector(X+J*.099,0,.486),FVector(.096,1.156,.04),Bench);
        for(double Y:{-.54,.54})for(int J=-1;J<=1;J++)
            Hull.Rod(Zinc,FVector(X+J*.099,Y,.506),FVector(X+J*.099,Y,.509),.009,.009,8,Metal);
    }
    Hull.Box(Zinc,FVector(1.44,0,.534),FVector(.061,.041,.09),Dark);
    Hull.Rod(Zinc,FVector(1.44,-.115,.581),FVector(1.44,.115,.581),.019,.019,10,Metal);
    // Spare line, coiled on the bow deck.
    for(int J=0;J<3;J++)for(int I=0;I<17;I++){
        auto Coil=[&](int K){
            const double A=K*2.*PI/17,R=.083+.014*J;
            return FVector(1.259+R*FMath::Cos(A),.155+R*FMath::Sin(A),.497+.018*FMath::Cos(A));
        };
        Hull.Rod(Canvas,Coil(I),Coil(I+1),.008,.008,6,Ink(0xBEA273));
    }
    FBatch Motor;
    Motor.Rod(Oxide,FVector(0,0,-.44),FVector(0,0,.388),.059,.099,9,Dark);
    Motor.Box(Oxide,FVector(0,0,.438),FVector(.284,.244,.268),Dark);
    Motor.Blob(Canvas,FVector(0,0,.548),FVector(.154,.13,.076),Ink(0xCB4332),12,6,0.);
    Motor.Box(Canvas,FVector(0,0,.452),FVector(.291,.25,.038),Ink(0xF5E9D1));
    Motor.Rod(Oxide,FVector(.052,.09,.439),FVector(.55,.23,.546),.016,.016,8,Metal);
    Motor.Rod(Canvas,FVector(.55,.23,.546),FVector(.72,.231,.55),.024,.024,8,Dark);
    Motor.Box(Oxide,FVector(-.075,0,-.383),FVector(.22,.087,.07),Metal);
    FBatch TrailFoam;
    for(double K:{-1.,1.})for(int I=0;I<13;I++){
        const double D=I*.31;
        TrailFoam.Blob(Foam,FVector(-1.6-D,K*(.54+D*.34+.062*(I%3)),.023),
            FVector(.23-.011*I,.059,.015),Ink(I%2?0xA6BEB8:0xCCDBCE),6,4,.09f);
    }
    B.Shell=Emit(Hull);B.Wash=Emit(TrailFoam);B.Tiller=Emit(Motor);
    for(auto* M:{B.Shell,B.Wash,B.Tiller}){
        M->SetCullDistance(20000.f);M->SetCastShadow(false);
    }
}
void UpdateBoat(const JPtr& State,float /*Dt*/){
    const auto& Boats=Array(State,TEXT("boats"));
    const auto Person=Obj(State,TEXT("player"));
    const double X=Num(Person,TEXT("x")),Z=Num(Person,TEXT("z")),Time=Num(State,TEXT("elapsed"));
    for(int I=0;I<5;I++){
        auto& B=Runabouts[I];
        const JPtr View=I<Boats.Num()?Boats[I]->AsObject():nullptr;
        const double East=Num(View,TEXT("x")),South=Num(View,TEXT("z"));
        const bool Show=View&&!Winter&&FMath::Square(X-East)+FMath::Square(Z-South)<200.*200.;
        if(!Show&&!B.Visible)continue;
        if(!B.Shell)MakeLaunch(B,I);
        if(Show!=B.Visible){B.Shell->SetHiddenInGame(!Show);B.Tiller->SetHiddenInGame(!Show);B.Visible=Show;}
        const double Speed=Num(View,TEXT("speed")),Input=Num(View,TEXT("rudder"));
        B.Wash->SetHiddenInGame(!Show||Speed<.72);
        if(!Show)continue;
        const double Drift=.027*FMath::Sin(Time*2.7+I);
        const double Heading=Num(View,TEXT("heading")),Yaw=FMath::RadiansToDegrees(Heading)-90.;
        const FRotator Rotation(.74*FMath::Sin(Time*1.72+I),Yaw,.93*FMath::Sin(Time*1.38)+.58*Speed*Input);
        const FVector Centre=Unreal(FVector(East,South,WaterLevel+Drift))*100.;
        B.Shell->SetRelativeLocationAndRotation(Centre,Rotation);
        const FVector Rear=Centre+FVector(175.*FMath::Cos(Heading),-175.*FMath::Sin(Heading),0);
        B.Tiller->SetRelativeLocationAndRotation(Rear,FRotator(0,Yaw+Input*27.,0));
        if(Speed>=.72){
            B.Wash->SetRelativeLocationAndRotation(Centre-Lift(Drift*100.),FRotator(0,Yaw,0));
            const double Pulse=1.+.055*FMath::Sin(Time*10.4);
            B.Wash->SetRelativeScale3D(FVector(Pulse,FMath::Clamp(.84+Speed*.031,.85,1.11),1.));
        }
    }
}
