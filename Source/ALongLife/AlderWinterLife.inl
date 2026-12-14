// Shared with the listen server in winterlife.js. Meshes are allocated only
// on approach or first use, then reused. Static decorations share one batch.
struct FSnowGames {
    using M=UProceduralMeshComponent;
    M *Court=nullptr,*Puck=nullptr,*Oval=nullptr,*Stick[4]={},*Ball[12]={};
    static constexpr int MaxTrail=80+2*26;
    M *Ring[4]={},*Rope[4]={},*Strip[MaxTrail]={};
    FVector Stamp[MaxTrail]={};
    bool Drawn[MaxTrail]={};
    UPointLightComponent* Flood[2]={};
    int Used=0;
} SnowGames;
void MakeIceCourt(){
    FBatch B;
    FLeisureSet S{B,FVector(40,71,1.65)};
    constexpr uint32 Red=0x9E3D36,Blue=0x446FA3;
    S.Block(Ice,0,0,.048,20.72,12.41,.024,0xBDD4DC);
    S.Block(Canvas,0,0,.061,.092,12.1,.005,Red);
    S.Band(Canvas,FVector(0,0,.064),1.72,.021,Blue);
    S.Band(Canvas,FVector(0,0,.064),.17,.029,Blue,14);
    for(double K:{-1.,1.}){
        S.Block(Canvas,3.54*K,0,.062,.105,12.,.004,Blue);
        S.Block(Canvas,9.98*K,0,.062,.063,12.,.004,Red);
        for(double Side:{-1.,1.}){
            const FVector Dot(6.32*K,3.1*Side,.064);
            S.Band(Canvas,Dot,1.34,.019,Red,24);
            S.Band(Canvas,Dot,.11,.036,Red,12);
            for(double Offset:{-.55,.55})S.Block(Canvas,Dot.X+Offset,Dot.Y,.064,.24,.055,.006,Red);
            S.Pipe(Canvas,{9.97*K,Side*1.6,.062},{9.97*K,Side*1.6,1.29},.035,Red);
        }
        S.Pipe(Canvas,{9.97*K,-1.6,1.29},{9.97*K,1.6,1.29},.035,Red);
        // Faint skate arcs between the circles catch low evening light.
        for(int I=0;I<36;++I){
            const double A=I*.79, X=K*(.8+1.24*(I%6)),Y=-4.5+1.64*(I/6);
            for(int J=0;J<3;++J){
                auto Cut=[&](double D){return FVector(X+1.06*FMath::Cos(A+D),Y+1.06*FMath::Sin(A+D),.061);};
                S.Pipe(Canvas,Cut(.195*J),Cut(.195*(J+1)),.005,0xE2E9EC,3);
            }
        }
    }
    SnowGames.Court=LeisureMesh(B);
    FBatch Disc;
    Disc.Rod(Canvas,Lift(.002),Lift(.048),.083,.081,20,Ink(0x171C22));
    Disc.Rod(Canvas,Lift(.016),Lift(.027),.084,.084,20,Ink(0x34383E));
    Disc.Rod(Canvas,Lift(.048),Lift(.049),.038,.038,16,Ink(0xC68A46));
    SnowGames.Puck=LeisureMesh(Disc,8800.);
}
void MakeDriftOval(){
    FBatch B;
    FLeisureSet Set{B,{660.,880.,WaterLevel+.055}};
    for(int I=0;I<8;++I){
        const double A=I*PI/4.;
        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.),Along(-Out.Y,Out.X,0.);
        for(double Side:{-1.,1.}){
            const auto P=Out*(46.+Side*10.);
            const uint32 Paint=I==0?0xF47D1D:0xDA4838;
            Set.Pipe(Canvas,P,P+Lift(.13),.38,0x272731,12);
            Set.Pipe(Canvas,P+Lift(.13),P+Lift(.26),.34,0x383B42,12);
            Set.Pipe(Canvas,P+Lift(.26),P+Lift(2.34),.066,Paint);
            for(int J=0;J<3;++J)Set.Pipe(Canvas,P+Lift(.52+.48*J),P+Lift(.72+.48*J),.069,0xE9E9DF);
            const auto Top=Set.O+P+Lift(2.29);
            B.Face(Canvas,Top,Top-Lift(.53),Top+Out*(Side*.93)-Lift(.19),Along,Ink(I?0xE55234:0xFFAF21));
            B.Face(Canvas,Top,Top-Lift(.53),Top+Out*(Side*.93)-Lift(.19),-Along,Ink(I?0xE55234:0xFFAF21));
        }
        if(I==0||I==4){
            const FVector Mast=Out*61.;
            Set.Pipe(Zinc,Mast,Mast+Lift(5.2),.09,0x5E6261);
            Set.Pipe(Zinc,Mast+Lift(5.),Mast+Lift(5.5)-Out*1.25,.069,0x78797C);
            const auto P=Mast+Lift(5.5)-Out*1.27;
            Set.Block(Canvas,P.X,P.Y,P.Z,.73,1.05,.26,0x383D49);
            Set.Block(Glass,P.X,P.Y,P.Z-.13,.62,.97,.05,0xFFDAA1);
            SnowGames.Flood[I/4]=LeisureLamp(Set.O+P-Lift(.35),2570.f,0xFFD59B,430.f);
        }
        // Low rubber markers sit outside the scoring lane, leaving two
        // access gaps for players driving in from the shore.
        for(int J=1;J<6;++J)for(double Radius:{33.,59.}){
            if(Radius>40.&&I%4==1)continue;
            const double T=A+J*PI/24.;
            const FVector P(Radius*FMath::Cos(T),Radius*FMath::Sin(T),0.);
            Set.Pipe(Canvas,P,P+Lift(.23),.391,0x27282C,12);
            Set.Pipe(Canvas,P+Lift(.224),P+Lift(.261),.38,J%2?0xE4E6DD:0xC95141,12);
            Set.Pipe(Canvas,P+Lift(.26),P+Lift(.265),.228,0x31343A,12);
        }
    }
    SnowGames.Oval=LeisureMesh(B,30000.);
}
UProceduralMeshComponent* InflateTube(int Index){
    FBatch B;
    const auto Vinyl=Ink(Index%2?0xD54E38:0x397FB1),SeamTint=Ink(0x283241);
    auto Skin=[](int I,int J){
        const double A=I*PI/12.,Phi=J*PI/5.,R=.394+.179*FMath::Cos(Phi);
        return FVector(R*FMath::Cos(A),R*FMath::Sin(A),.18+.158*FMath::Sin(Phi));
    };
    for(int I=0;I<24;++I)for(int J=0;J<10;++J){
        const FVector From=Skin(I,J),To=Skin(I,J+1);
        const double A=(I+.5)*PI/12.,Phi=(J+.5)*PI/5.;
        const FVector N(FMath::Cos(A)*FMath::Cos(Phi),FMath::Sin(A)*FMath::Cos(Phi),FMath::Sin(Phi));
        B.Quad(Canvas,From,Skin(I+1,J),Skin(I+1,J+1),To,N,J>=5?SeamTint:I%6<2?Ink(0xF4B833):Vinyl);
        if(J<5&&I%2==0)B.Rod(Canvas,From,To,.004,.004,4,SeamTint);
    }
    B.Rod(Canvas,Lift(.03),Lift(.12),.36,.295,20,SeamTint);
    for(int I:{0,12}){
        const FVector A=Skin(I-1,2),D=Skin(I+1,2);
        B.Rod(Canvas,A,A+Lift(.064),.019,.019,6,SeamTint);
        B.Rod(Canvas,D,D+Lift(.064),.019,.019,6,SeamTint);
        B.Rod(Canvas,A+Lift(.064),D+Lift(.064),.019,.019,6,SeamTint);
    }
    return LeisureMesh(B);
}
void UpdateSnowGames(const JPtr& State){
    auto& G=SnowGames;
    const auto Data=Obj(State,TEXT("winterLife")),P=Obj(State,TEXT("player"));
    const double X=Num(P,TEXT("x")),Z=Num(P,TEXT("z")),Time=Num(State,TEXT("elapsed"));
    const bool Skating=Winter&&Data&&FMath::Abs(X-40.)<108.&&FMath::Abs(Z-71.)<108.;
    const bool Circuit=Winter&&Data&&FMath::Abs(X-660.)<230.&&FMath::Abs(Z-880.)<230.;
    if(Skating&&!G.Court)MakeIceCourt();
    if(Circuit&&!G.Oval)MakeDriftOval();
    if(G.Court)G.Court->SetHiddenInGame(!Skating);
    if(G.Oval)G.Oval->SetHiddenInGame(!Circuit);
    for(auto* L:G.Flood)if(L)L->SetVisibility(Circuit&&(SkyClock>16.5||SkyClock<7.));
    if(G.Puck)G.Puck->SetHiddenInGame(!Skating);
    int UsedSticks=0;
    if(Skating){
        const auto Disc=Obj(Data,TEXT("puck"));
        G.Puck->SetWorldLocation(Unreal({Num(Disc,TEXT("x")),Num(Disc,TEXT("z")),1.712})*100.);
        const auto Teams=Obj(Data,TEXT("team"));
        auto Hockey=[&](const JPtr& Person){
            const auto Skater=Obj(Person,TEXT("player"));
            if(UsedSticks>=4||Num(Teams,*Str(Skater,TEXT("id")),-1.)<0.)return;
            auto*& Stick=G.Stick[UsedSticks++];
            if(!Stick){
                FBatch B;
                B.Rod(Canvas,{.24,-.31,1.28},{.27,-1.18,.123},.021,.017,6,Ink(0x292831));
                B.Rod(Canvas,{.24,-.31,1.28},{.243,-.397,1.164},.024,.023,7,Ink(0xDFE1D2));
                B.Box(Canvas,{.107,-1.18,.114},{.356,.033,.089},Ink(0xB38D5E));
                for(int J=0;J<7;++J)B.Box(Canvas,{-.051+J*.032,-1.18,.114},{.028,.036,.092},Ink(0x353639));
                Stick=LeisureMesh(B);
            }
            const double Since=Time-Num(Skater,TEXT("swingAt"),-30.);
            const double Sweep=Since>=0.&&Since<.45?FMath::Sin(Since*PI/.45)*63.:0.;
            Stick->SetHiddenInGame(false);
            Stick->SetWorldLocationAndRotation(Unreal({Num(Skater,TEXT("x")),Num(Skater,TEXT("z")),1.65})*100.,
                FRotator(0.,FMath::RadiansToDegrees(Num(Skater,TEXT("heading")))-Sweep,0.).Quaternion());
        };
        Hockey(State);for(const auto& FriendData:Array(State,TEXT("friends")))Hockey(FriendData->AsObject());
    }
    for(int I=UsedSticks;I<4;++I)if(G.Stick[I])G.Stick[I]->SetHiddenInGame(true);
    auto Pos=[&](double E,double S,double H){
        return FVector(-S*100.,E*100.,Owner->GroundAt(-100.*S,100.*E)+H*100.);
    };
    if(!Data)return;
    const auto& Balls=Array(Data,TEXT("snowballs"));
    for(int I=0;I<12;++I){
        auto*& M=G.Ball[I];
        if(!Winter||I>=Balls.Num()){if(M)M->SetHiddenInGame(true);continue;}
        if(!M){FBatch B;B.Blob(Canvas,FVector::ZeroVector,{.073,.07,.068},Ink(0xECF5FB),9,5,.12);M=LeisureMesh(B);}
        const auto V=Balls[I]->AsObject();
        M->SetHiddenInGame(false);M->SetWorldLocation(Pos(Num(V,TEXT("x")),Num(V,TEXT("z")),Num(V,TEXT("h"))));
    }
    const auto& Tubes=Array(Data,TEXT("tubes"));
    for(int I=0;I<4;++I){
        auto*& Ring=G.Ring[I];auto*& Rope=G.Rope[I];
        if(!Winter||I>=Tubes.Num()){
            if(Ring){Ring->SetHiddenInGame(true);Rope->SetHiddenInGame(true);}continue;
        }
        const auto Tube=Tubes[I]->AsObject();
        if(!Ring){
            Ring=InflateTube(I);
            FBatch B;B.Rod(Canvas,FVector::ZeroVector,{0,-1.,0.},.014,.014,6,Ink(0xE29A32));Rope=LeisureMesh(B);
        }
        const auto* Rig=Rigs.Find(Str(Tube,TEXT("car")));
        if(!Rig){Ring->SetHiddenInGame(true);Rope->SetHiddenInGame(true);continue;}
        const auto Centre=Pos(Num(Tube,TEXT("x")),Num(Tube,TEXT("z")),Num(Tube,TEXT("h")));
        const auto Hook=Rig->Root->GetComponentTransform().TransformPosition({-208.,0.,39.});
        const FVector Start=Centre+Lift(18.),Delta=Hook-Start;
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Delta.Z,Delta.Size2D()));
        Ring->SetHiddenInGame(false);Rope->SetHiddenInGame(false);
        Ring->SetWorldLocationAndRotation(Centre,FRotator(0,Yaw,0).Quaternion());
        Rope->SetWorldTransform(FTransform(FRotator(Pitch,Yaw,0).Quaternion(),Start,FVector(.01*Delta.Size(),1.,1.)));
    }
    const auto& Tracks=Array(Data,TEXT("tracks"));
    const int Count=Winter?FMath::Min(FSnowGames::MaxTrail,Tracks.Num()):0;
    for(int I=0;I<Count;++I){
        auto*& Mesh=G.Strip[I];
        const auto Q=Tracks[I]->AsObject();
        const double E=Num(Q,TEXT("x")),S=Num(Q,TEXT("z"));
        if(FMath::Abs(X-E)>92.||FMath::Abs(Z-S)>92.){if(G.Drawn[I]){Mesh->SetHiddenInGame(true);G.Drawn[I]=false;}continue;}
        const double Heading=Num(Q,TEXT("yaw"));
        if(G.Drawn[I]&&G.Stamp[I].X==E&&G.Stamp[I].Y==S&&G.Stamp[I].Z==Heading)continue;
        G.Stamp[I]=FVector(E,S,Heading);
        G.Drawn[I]=true;
        if(!Mesh){
            FBatch B;B.Box(Canvas,{0,0,.009},{3.11,1.58,.018},Ink(0x929EAA));
            for(double K:{-1.,1.})for(int J=0;J<3;++J)
                B.Blob(Canvas,{K*(1.56+.04*J),-.5+J*.51,.061},{.21,.47,.136+.029*J},Ink(0xD4DDE3),7,3,.18);
            Mesh=LeisureMesh(B);
        }
        Mesh->SetHiddenInGame(false);
        Mesh->SetWorldLocationAndRotation(Pos(E,S,.012),FRotator(0,FMath::RadiansToDegrees(Heading),0).Quaternion());
    }
    for(int I=Count;I<G.Used;++I)if(G.Strip[I]){G.Strip[I]->SetHiddenInGame(true);G.Drawn[I]=false;}
    G.Used=Count;
}
