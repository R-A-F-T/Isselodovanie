// Second-floor furniture. Local axes match the 2.57 x 1.256 m cloth in club.js.
// The cloth, rail cushions, pockets, diamond inlays and ball paint are static.
struct FClubRig{
    UProceduralMeshComponent *Tables=nullptr,*Cue=nullptr,*Guide=nullptr;
    UProceduralMeshComponent *Balls[11]={};
    FVector Centre=FVector::ZeroVector;
    bool Viewing=false,Playing=false;
} ClubRooms[3];

void ResetClub(){for(auto& Hall:ClubRooms)Hall=FClubRig{};}

void BuildClub(int Parlor){
    auto& Club=ClubRooms[Parlor];
    const FVector Origin=Parlor?Foot(463.,Parlor==1?-104.:-98.,.03):
        FVector(105.,-98.72,SurfaceHeight(103.,-99.)+2.72);
    Club.Centre=Origin+Lift(.817);
    FBatch Room;
    const auto Finish=Ink(0x592F22),Velvet=Ink(Parlor==2?0x285A7D:0x146657),Brass=Ink(0xDBB97A);
    const auto Ebony=Ink(0x251919),Ivory=Ink(0xEBDEBC),Velour=Ink(0x195143);
    Room.Box(Board,Origin+Lift(.641),FVector(2.69,1.35,.20),Finish);
    Room.Box(Board,Origin+Lift(.575),FVector(2.711,1.37,.024),Ebony);
    Room.Box(Canvas,Origin+Lift(.755),FVector(2.57,1.256,.06),Velvet);
    for(double K:{-1.,1.}){
        Room.Box(Board,Origin+FVector(1.34*K,0,.769),FVector(.112,1.45,.102),Finish);
        Room.Box(Canvas,Origin+FVector(1.298*K,0,.801),FVector(.025,1.096,.036),Velour);
        Room.Box(Oxide,Origin+FVector(1.394*K,0,.775),FVector(.009,1.44,.015),Brass);
        Room.Box(Board,Origin+FVector(0,.676*K,.769),FVector(2.57,.097,.102),Finish);
        for(double J:{-1.,1.}){
            Room.Box(Canvas,Origin+FVector(.64*J,.64*K,.801),FVector(1.105,.024,.036),Velour);
            const FVector BasePoint=Origin+FVector(1.04*K,.47*J,.018);
            for(const double H:{.0,.078,.43,.489})
                Room.Rod(Board,BasePoint+Lift(H),BasePoint+Lift(H+.046),.091,.10,14,H==0.?Ebony:Finish);
            Room.Rod(Board,BasePoint+Lift(.042),BasePoint+Lift(.5),.068,.104,14,Finish);
            Room.Rod(Zinc,BasePoint+Lift(.119),BasePoint+Lift(.143),.087,.087,14,Brass);
            Room.Box(Board,BasePoint+Lift(.515),FVector(.265,.265,.12),Finish);
        }
        // Six pocket liners inset through the felt. A dark inner cap reads as depth.
        for(int I=-1;I<=1;I++){
            const FVector Hole=Origin+FVector(I*1.285,K*.628,.807);
            Room.Rod(Oxide,Hole-Lift(.026),Hole+Lift(.014),.087,.086,20,Brass);
            Room.Rod(Canvas,Hole+Lift(.014),Hole+Lift(.015),.075,.075,20,Ink(0x091513));
        }
        for(int I=-3;I<=3;I++)if(I)
            Room.Box(Paper,Origin+FVector(I*.321,.678*K,.821),FVector(.017,.017,.002),Ivory,.785);
        for(int I=-1;I<=1;I++)Room.Box(Paper,Origin+FVector(1.343*K,I*.316,.821),FVector(.017,.017,.002),Ivory,.785);
    }
    Room.Box(Canvas,Origin+FVector(-.73,0,.786),FVector(.003,1.25,.001),Ink(0x69A490));
    Room.Rod(Canvas,Origin+FVector(.55,0,.785),Origin+FVector(.55,0,.787),.012,.012,10,Ivory);
    // Folding card table with a deck, a fan of cards and ivory domino tiles.
    const FVector Desk=Origin+FVector(3.45,0,0);
    Room.Box(Board,Desk+Lift(.741),FVector(1.2,1.,.074),Finish);
    Room.Box(Canvas,Desk+Lift(.78),FVector(1.09,.89,.009),Ink(0x194339));
    for(double K:{-1.,1.})for(double J:{-1.,1.})
        Room.Box(Board,Desk+FVector(.50*K,.41*J,.36),FVector(.072,.072,.72),Finish);
    Room.Box(Paper,Desk+FVector(-.31,-.18,.797),FVector(.071,.098,.024),Ivory);
    Room.Box(Canvas,Desk+FVector(-.31,-.18,.810),FVector(.061,.088,.002),Ink(0x953533));
    for(int I=0;I<5;I++){
        const double Angle=(I-2)*.247;
        const FVector Card=Desk+FVector(-.22+I*.029,.11+.007*(I-2)*(I-2),.786+I*.002);
        Room.Box(Paper,Card,FVector(.069,.094,.0018),Ivory,Angle);
        Room.Box(Canvas,Card+Lift(.001),FVector(.061,.085,.001),Ink(0x843533),Angle);
    }
    for(int I=0;I<6;I++){
        const FVector Domino=Desk+FVector(.09+.057*I,.051*(I%3)-.08,.792);
        Room.Box(Paper,Domino,FVector(.034,.068,.015),Ivory);
        Room.Box(Canvas,Domino+Lift(.008),FVector(.031,.002,.001),Ebony);
        for(int J=0;J<6;J++)if(J<=I){
            const auto Dot=Domino+FVector(J%2?.007:-.007,(J/2)*.012-.028,.0081);
            Room.Rod(Canvas,Dot,Dot+Lift(.0008),.0026,.0026,6,Ebony);
        }
    }
    Club.Tables=Emit(Room);
    Club.Tables->SetCullDistance(7700.f);
    auto Part=[&](const FBatch& B){
        auto* Mesh=Emit(B);
        Mesh->SetCastShadow(false);Mesh->SetCullDistance(4300.f);Mesh->SetHiddenInGame(true);
        return Mesh;
    };
    constexpr uint32 Paint[]={0xFBF6E4,0xF9B227,0x355EA4,0xAD3938,0x803B94,0xEB6A25,
                               0x346953,0x88363D,0x171C1A,0xF6AF27,0x3458A0};
    for(int I=0;I<11;I++){
        FBatch Sphere;
        Sphere.Blob(Paper,FVector::ZeroVector,FVector(.032),Ink(Paint[I]),16,9,0);
        Sphere.Blob(Canvas,FVector(0,0,-.031),FVector(.034,.034,.001),Ink(0x103B32),10,4,0);
        if(I){
            Sphere.Blob(Paper,Lift(.030),FVector(.011,.011,.0027),Ivory,10,5,0);
            Sphere.Blob(Canvas,Lift(.0325),FVector(.003,.005,.0009),Ebony,8,4,0);
            if(I>8)for(double Side:{-1.,1.})
                Sphere.Blob(Paper,FVector(0,.022*Side,0),FVector(.022,.011,.022),Ivory,12,6,0);
        }
        Club.Balls[I]=Part(Sphere);
    }
    FBatch Cue,Guide;
    // Local positive X is east, converted by Unreal() into world positive Y.
    Cue.Rod(Board,FVector(-.966,0,.094),FVector(-.048,0,0),.012,.006,12,Ink(0xE2B783));
    Cue.Rod(Canvas,FVector(-.053,0,.001),FVector(-.044,0,0),.007,.007,10,Ink(0x496B81));
    Cue.Rod(Board,FVector(-1.403,0,.131),FVector(-.966,0,.094),.017,.012,12,Ebony);
    for(int I=1;I<15;I++){
        const double U=.067*I;
        Guide.Box(Paper,FVector(U,0,-.026),FVector(.028,.004,.002),Ink(0xDCEBD5));
    }
    Club.Cue=Part(Cue);Club.Guide=Part(Guide);
}

void UpdateClub(const JPtr& State,float /*Dt*/){
    for(int I=0;I<3;++I)UpdateClubRoom(State,I);
}
void UpdateClubRoom(const JPtr& State,int Parlor){
    auto& Club=ClubRooms[Parlor];
    const auto PlayerData=Obj(State,TEXT("player"));
    const double CX=Parlor?463.:105.,CY=Parlor?(Parlor==1?-104.:-98.):-98.72;
    const bool Close=FMath::Square(Num(PlayerData,TEXT("x"))-CX)+FMath::Square(Num(PlayerData,TEXT("z"))-CY)<1600.;
    if(!Close&&!Club.Viewing)return;
    if(!Club.Tables)BuildClub(Parlor);
    Club.Viewing=Close;
    auto Game=Obj(Obj(State,TEXT("club")),TEXT("table"));
    if(Game&&int(Num(Game,TEXT("parlor")))!=Parlor)Game=nullptr;
    const bool Local=Game.IsValid();
    if(!Game)for(const auto& Entry:Array(State,TEXT("friends"))){
        Game=Obj(Entry->AsObject(),TEXT("pool"));
        if(Game&&int(Num(Game,TEXT("parlor")))==Parlor)break;
        Game=nullptr;
    }
    const auto& Balls=Array(Game,TEXT("balls"));
    const bool During=Game&&Balls.Num()==11;
    for(int I=0;I<11;I++){
        auto* Sphere=Club.Balls[I];
        const JPtr Data=During?Balls[I]->AsObject():nullptr;
        const bool Show=Close&&(!During||!Flag(Data,TEXT("out")));
        Sphere->SetHiddenInGame(!Show);
        if(!Show)continue;
        if(!During&&Club.Playing==false&&Sphere->GetRelativeLocation().SizeSquared()>1.)continue;
        const int Row=I<2?0:I<4?1:I<7?2:3;
        const int Index=I-1-Row*(Row+1)/2;
        const double X=During?Num(Data,TEXT("x")):I?.55+Row*.032*1.76:-.73;
        const double Z=During?Num(Data,TEXT("z")):I?(Index-Row*.5)*.032*2.03:0.;
        Sphere->SetRelativeLocation(Unreal(Club.Centre+FVector(X,Z,0))*100.);
    }
    Club.Playing=During;
    const bool Aiming=Close&&During&&!Flag(Game,TEXT("moving"));
    Club.Cue->SetHiddenInGame(!Aiming);Club.Guide->SetHiddenInGame(!Aiming||!Local);
    if(!Aiming)return;
    const auto White=Balls[0]->AsObject();
    const double X=Num(White,TEXT("x")),Z=Num(White,TEXT("z"));
    const double Angle=Num(Game,TEXT("angle")),DX=FMath::Cos(Angle),DZ=FMath::Sin(Angle);
    const double Back=Num(Game,TEXT("power"))*.15;
    const FRotator Yaw(0,FMath::RadiansToDegrees(Angle),0);
    Club.Cue->SetRelativeRotation(Yaw);
    Club.Cue->SetRelativeLocation(Unreal(Club.Centre+FVector(X-DX*Back,Z-DZ*Back,0))*100.);
    if(!Local)return;
    double Length=2.7;
    // Stop the guide at the first ball or cushion.
    if(FMath::Abs(DX)>.0001)Length=FMath::Min(Length,((DX>0?1.253:-1.253)-X)/DX);
    if(FMath::Abs(DZ)>.0001)Length=FMath::Min(Length,((DZ>0?.596:-.596)-Z)/DZ);
    for(int I=1;I<11;I++){
        const auto Other=Balls[I]->AsObject();
        if(Flag(Other,TEXT("out")))continue;
        const double AX=Num(Other,TEXT("x"))-X,AZ=Num(Other,TEXT("z"))-Z;
        const double Depth=DX*AX+DZ*AZ,Miss=DX*AZ-DZ*AX;
        if(Depth>0.&&FMath::Abs(Miss)<.064)Length=FMath::Min(Length,Depth-FMath::Sqrt(.064*.064-Miss*Miss));
    }
    Club.Guide->SetRelativeLocation(Unreal(Club.Centre+FVector(X,Z,0))*100.);
    Club.Guide->SetRelativeRotation(Yaw);
    Club.Guide->SetRelativeScale3D(FVector(1,FMath::Clamp(Length,.02,3.),1));
}
