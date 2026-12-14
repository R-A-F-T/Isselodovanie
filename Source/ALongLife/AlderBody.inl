// Included inside FAlderScenery. UE centimetres. The eyes and interactive targets share the same seat positions.
struct FCabinLayout
{
    FVector Eye, Hub;
    double HalfLength, HalfWidth, WindBase, WindHeight, WindRake, Roof;
    bool Van=false, Niva=false, Tractor=false;
    double FloorHeight() const { return Tractor?96.:Van?58.:Niva?35.:Hub.Y>0.?22.:24.; }
    double CargoHeight() const { return Van||Niva?FloorHeight()+2.:54.; }
};
static FCabinLayout CabinLayout(const FString& Model)
{
#include "AlderFleetLayout.inl"
    if(Model==TEXT("tractor"))return {{-59,0,216},{-13,0,177},237.5,107.5,19.,145.,10.,252.,false,false,true};
    if(Model==TEXT("bike")||Model==TEXT("moped"))return {{-5,0,151},{42,0,108},91.,34.,58.,102.,0.,151.};
    if(Model==TEXT("camper"))return {{0,0,150},{55,0,105},210.,105.,153.,117.,12.,245.};
    if(Model==TEXT("uaz"))return {{104,-42,167},{151,-42,136},222.,97.,196.,136.,31.,205.,true,false};
    if(Model==TEXT("niva"))return {{18,-40,134},{65,-40,102},187.,86.,98.,112.,47.,162.,false,true};
    if(Model==TEXT("skyline"))return {{5,35,118},{42,35,86},222.,87.,85.,89.,51.,138.};
    return {{17,-32.5,116},{62.22,-32.53,81.07},209.,81.,94.,90.,32.,144.};
}

// Create a few reusable meshes per player. Gameplay never depends on a renderer object.
struct FAvatarLimb
{
    UProceduralMeshComponent *Thigh=nullptr,*Calf=nullptr,*Shoe=nullptr,*Contact=nullptr;
    UProceduralMeshComponent *Upper=nullptr,*Sleeve=nullptr,*Hand=nullptr;
    UProceduralMeshComponent *OpenPalm=nullptr,*Pointer=nullptr;
};
// Secondary motion during a stumble. Four end points, fixed substeps,
// unilateral reach constraints and contacts against the sampled ground.
struct FFallingLimb {
    FVector Point=FVector::ZeroVector,Speed=FVector::ZeroVector;
    bool Started=false;
    FVector Advance(FVector Rest,FVector Joint,FVector Throw,double Reach,double Floor,double Delta){
        if(!Started){Point=Rest;Speed=Throw;Started=true;}
        double Remaining=FMath::Clamp(Delta,0.,.09);
        while(Remaining>1.e-6){
            const double Step=FMath::Min(1./90.,Remaining);Remaining-=Step;
            Speed.Z-=981.*Step;
            Point+=Speed*Step;
            const FVector Offset=Point-Joint;
            if(Offset.SizeSquared()>Reach*Reach){
                const FVector Axis=Offset.GetSafeNormal();
                Point=Joint+Axis*Reach;
                Speed-=Axis*FMath::Max(0.,FVector::DotProduct(Axis,Speed));
            }
            if(Point.Z<Floor){
                Point.Z=Floor;
                Speed.Z=FMath::Abs(Speed.Z)*.19;
                Speed.X*=.81;Speed.Y*=.81;
            }
        }
        return Point;
    }
};
struct FAvatarPose
{
    FAvatarLimb Side[2];
    FFallingLimb Loose[4];
    TArray<UPrimitiveComponent*> Parts;
    UProceduralMeshComponent *Head=nullptr,*Jacket=nullptr,*Held=nullptr;
    UProceduralMeshComponent *Spark=nullptr,*Lighter=nullptr,*Ember=nullptr,*Ash=nullptr;
    UPointLightComponent* FlameLight=nullptr;
    UProceduralMeshComponent* MouthRoll=nullptr;
    TArray<UProceduralMeshComponent*> Smoke;
    FString Item,Vehicle;
    FVector Origin=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    double Stride=0.,Heading=0.,Walk=0.;
    int32 Count=-1;
    bool bOpen=false,bDrawn=false,bStarted=false;
} FirstPerson;
TMap<FString,int32> DropDetails;
struct FWetPrint{
    UProceduralMeshComponent* Mark=nullptr;
    double Born=0.;
};
FWetPrint Prints[40];
UProceduralMeshComponent* Fragments=nullptr;
int32 PrintIndex=0;
double WetUntil=-1.;
FVector LastPrintPos=FVector::ZeroVector;
UMaterialInstanceDynamic* Vapour=nullptr;
bool bVapourLoaded=false;

void ResetBody()
{
    FirstPerson=FAvatarPose{};
    DropDetails.Reset();Fragments=nullptr;
    for(auto& Stamp:Prints)Stamp=FWetPrint{};
    PrintIndex=0;WetUntil=-1.;LastPrintPos=FVector::ZeroVector;
    Vapour=nullptr;bVapourLoaded=false;
}

UMaterialInstanceDynamic* VapourMaterial()
{
    if(!bVapourLoaded){
        bVapourLoaded=true;
        const TCHAR* Path=TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour");
        if(auto* BaseMat=LoadObject<UMaterialInterface>(nullptr,Path,nullptr,LOAD_NoWarn))
            Vapour=UMaterialInstanceDynamic::Create(BaseMat,Owner);
        if(Vapour)Owner->RuntimeMaterials.Add(Vapour);
    }
    return Vapour;
}

// A radial gradient is cheaper than movable shadows on the laptop profile.
static void ContactPatch(FBatch& B,double Width,double Length)
{
    for(int I=0;I<16;I++){
        auto Rim=[&](int J){return FVector(Width*FMath::Cos(PI*J/8.),Length*FMath::Sin(PI*J/8.),0);};
        const FVector A=Rim(I),C=Rim(I+1);
        for(double K:{1.,.79,.57})
            B.Face(Canvas,FVector(0,0,.001),A*K,C*K,FVector::UpVector,Ink(0x090D11));
    }
}

void WetFootprint(const FVector& Position,const FQuat& Angle,double Now)
{
    if(Now>WetUntil||FVector::DistSquared(Position,LastPrintPos)<2100.)return;
    LastPrintPos=Position;
    if(Winter){SnowFootprint(Position,Angle.GetForwardVector());return;}
    auto& Stamp=Prints[PrintIndex];PrintIndex=(PrintIndex+1)%40;
    if(!Stamp.Mark){
        auto* Mist=VapourMaterial();if(!Mist)return;
        FBatch Sole;
        for(int J=0;J<10;J++){
            if(J==6)continue;
            const double Width=J==0||J==9?.031:J>=5?.041:.052;
            for(double Side:{-1.,1.})Sole.Box(Canvas,{Side*Width*.52,-.168+.028*J,0},
                {Width,.019,.001},Ink(0x172537),Side*(J>6?-.24:.27));
        }
        Stamp.Mark=Emit(Sole);
        Stamp.Mark->SetMaterial(Canvas,Mist);Stamp.Mark->SetCastShadow(false);
    }
    Stamp.Born=Now;
    Stamp.Mark->SetWorldLocationAndRotation(Position,Angle);Stamp.Mark->SetHiddenInGame(false);
}

static void HideAvatar(FAvatarPose& Actor)
{
    if(!Actor.bDrawn)return;
    for(auto* M:Actor.Parts)M->SetHiddenInGame(true);
    if(Actor.Held)Actor.Held->SetHiddenInGame(true);
    if(Actor.FlameLight)Actor.FlameLight->SetVisibility(false);
    Actor.bDrawn=false;Actor.bStarted=false;
}

void BuildAvatar(FAvatarPose& Actor,bool bFirst,uint32 Variant)
{
    auto Mesh=[&](const FBatch& B){
        auto* M=Emit(B);M->SetCastShadow(false);Actor.Parts.Add(M);return M;
    };
    const FLinearColor Skin=Ink(0xDBA782),Dark=Ink(0x181E27),Trim=Ink(0xECE2C7);
    const uint32 Colours[]={0x283B58,0x744238,0x415444,0x61445F};
    const FLinearColor Track=Ink(Colours[Variant%4]);
    for(int I=0;I<2;I++){
        FAvatarLimb& Limb=Actor.Side[I];
        const double Sign=I?1.:-1.;
        // The local Z axis runs from the proximal to the distal joint.
        auto Segment=[&](double Top,double Bottom,bool Leg,bool Cuff){
            FBatch B;
            const auto Cloth=Leg?Dark:Track;
            B.Rod(Canvas,{0,0,-.013},{0,0,.40},Top,Bottom,10,Cloth);
            B.Blob(Canvas,{0,0,.39},{Bottom,Bottom,Bottom*.67},Cloth,9,4,.015);
            const double Band=Cuff?.35:.395;
            for(double A:{-.11,.11}){
                const double C=FMath::Cos(A),S=FMath::Sin(A);
                B.Rod(Canvas,{S*Top,C*Top*Sign,.005},{S*Bottom,C*Bottom*Sign,Band},.004,.0035,4,Trim);
            }
            if(Cuff)B.Rod(Canvas,{0,0,.347},{0,0,.4},Bottom+.006,Bottom+.002,9,Dark);
            return Mesh(B);
        };
        Limb.Thigh=Segment(.101,.077,true,false);Limb.Calf=Segment(.078,.050,true,true);
        Limb.Upper=Segment(.070,.053,false,false);Limb.Sleeve=Segment(.058,.034,false,true);
        FBatch Shoe;
        Shoe.Box(Canvas,{0,-.058,-.058},{.109,.23,.023},Trim);
        Shoe.Blob(Canvas,{0,-.147,-.053},{.055,.065,.016},Trim,10,5,0);
        Shoe.Blob(Canvas,{0,-.069,-.024},{.057,.136,.045},Dark,12,6,.007);
        Shoe.Blob(Canvas,{0,.003,0},{.056,.067,.057},Dark,10,5,.004);
        for(int J=0;J<4;J++){
            const double F=.05+.018*J;
            Shoe.Rod(Canvas,{-.026,-F,.023-.003*J},{.026,-F,.023-.003*J},.0028,.0028,5,Trim);
        }
        for(int J=0;J<2;J++)Shoe.Rod(Canvas,{.053*Sign,-.021-.028*J,.012},{.054*Sign,-.065-.028*J,-.035},.005,.005,5,Trim);
        Limb.Shoe=Mesh(Shoe);
        if(auto* Mist=VapourMaterial()){
            FBatch Contact;ContactPatch(Contact,.109,.21);
            Limb.Contact=Mesh(Contact);Limb.Contact->SetMaterial(Canvas,Mist);
        }
        FBatch Hand;
        Hand.Blob(Canvas,{.014*Sign,.009,0},{.028,.051,.041},Skin,10,6,.01);
        for(int J=0;J<4;J++){
            const double Z=.026-J*.016,Tip=.045-.002*J;
            const FVector BaseFinger(Sign*.022,-.013,Z),Knuckle(.01*Sign,-Tip,Z);
            Hand.Rod(Canvas,BaseFinger,Knuckle,.010,.008,7,Skin);
            Hand.Rod(Canvas,Knuckle,{-.024*Sign,-Tip+.009,Z-.002},.008,.007,7,Skin*.91f);
        }
        Hand.Rod(Canvas,{.011*Sign,.028,.021},{-.024*Sign,.002,.029},.014,.011,7,Skin);
        Limb.Hand=Mesh(Hand);
    }
    FBatch Coat;
    Coat.Rod(Canvas,{0,0,-.21},{0,0,.145},.148,.193,12,Track);
    Coat.Rod(Canvas,{0,0,-.23},{0,0,-.192},.152,.152,12,Dark);
    Coat.Rod(Canvas,{0,-.153,-.18},{0,-.196,.145},.004,.005,5,Trim);
    Actor.Jacket=Mesh(Coat);
    if(!bFirst){
        FBatch Face;
        Face.Rod(Canvas,{0,0,-.20},{0,0,.015},.065,.070,8,Skin);
        Face.Blob(Canvas,{0,0,0},{.089,.10,.118},Skin,14,9,.004);
        Face.Blob(Canvas,{0,0,.066},{.092,.105,.068},Dark,12,6,.01);
        Face.Blob(Canvas,{0,-.089,.061},{.092,.087,.013},Track,12,5,0);
        for(double K:{-1.,1.}){
            Face.Blob(Canvas,{K*.034,-.094,.018},{.011,.005,.006},Dark);
            Face.Blob(Canvas,{K*.087,0,.005},{.015,.022,.03},Skin);
        }
        Face.Blob(Canvas,{0,-.10,.002},{.013,.018,.021},Skin*.93f);
        Face.Rod(Canvas,{-.023,-.091,-.04},{.023,-.091,-.04},.003,.003,5,Ink(0x753D31));
        Actor.Head=Mesh(Face);
    }
    if(bFirst){
        Actor.FlameLight=Make<UPointLightComponent>();Actor.FlameLight->SetAttenuationRadius(43.f);
        Actor.FlameLight->SetLightColor(Ink(0xFF9235));Actor.FlameLight->SetCastShadows(false);
        Actor.FlameLight->SetIntensityUnits(ELightUnits::Candelas);
        Actor.FlameLight->SetVisibility(false);
    }
}

void BuildSmokeParts(FAvatarPose& Actor)
{
    auto Detail=[&](uint32 RGB,FVector Size){
        FBatch B;B.Blob(Canvas,FVector::ZeroVector,Size,Ink(RGB),8,5,0);
        auto* M=Emit(B);M->SetCastShadow(false);Actor.Parts.Add(M);return M;
    };
    if(Actor.Head){
        Actor.MouthRoll=ItemMesh(TEXT("cigarette"),1,false);
        Actor.MouthRoll->SetHiddenInGame(true);
        Actor.Parts.Add(Actor.MouthRoll);
    }
    Actor.Lighter=ItemMesh(TEXT("lighter"),1,false);Actor.Parts.Add(Actor.Lighter);
    Actor.Spark=Detail(0xFFDF76,{.005,.005,.014});
    Actor.Ember=Detail(0xFF5929,{.004,.005,.004});
    Actor.Ash=Detail(0x878478,{.004,.008,.004});
    // One shared translucent material. Hide the plumes on a stale cook rather
    // than drawing solid opaque balls in the middle of the driver's view.
    if(auto* Mist=VapourMaterial())for(int I=0;I<10;I++){
        auto* Cloud=Detail(0xB3C1CD,{.012,.013,.018});
        Cloud->SetMaterial(Canvas,Mist);Actor.Smoke.Add(Cloud);
    }
}

// Only build alternate hand poses when a gesture requests them. Palms lie
// in the local YZ plane, so clapping can bring their flat surfaces together.
UProceduralMeshComponent* SocialHand(FAvatarPose& Actor,bool bPoint,double Side)
{
    const FLinearColor Skin=Ink(0xDBA782);
    FBatch Hand;
    Hand.Blob(Canvas,{.004*Side,0,0},{.043,.021,.051},Skin,10,5,.01);
    for(int I=0;I<4;I++){
        const double X=Side*(.029-.019*I);
        const FVector BaseFinger(X,0,.027);
        if(bPoint&&I!=0){
            Hand.Blob(Canvas,{X,-.015,.026},{.012,.019,.023},Skin,7,5,.01);
        }else{
            const FVector Knuckle(X*1.14,-.003,.071);
            Hand.Rod(Canvas,BaseFinger,Knuckle,.011,.009,7,Skin);
            Hand.Rod(Canvas,Knuckle,{X*1.34,-.006,.108-.006*FMath::Abs(I-1.)},.009,.006,7,Skin*.97f);
        }
    }
    Hand.Rod(Canvas,{.024*Side,0,-.013},{.057*Side,-.012,.018},.018,.011,7,Skin);
    auto* M=Emit(Hand);M->SetCastShadow(false);Actor.Parts.Add(M);return M;
}

// Solve the joint from the two fixed lengths and a preferred bend direction.
// A reach beyond arm length straightens the limb instead of flipping the elbow.
static FVector BendJoint(FVector A,FVector B,FVector Pole,double First,double Second)
{
    const FVector Ray=B-A;
    const double Distance=FMath::Max(1.,Ray.Size());
    const FVector Axis=Ray/Distance,Bend=(Pole-FVector::DotProduct(Pole,Axis)*Axis).GetSafeNormal();
    const double Along=FMath::Clamp((Distance*Distance+First*First-Second*Second)/(2.*Distance),.0,Distance);
    return A+Axis*Along+Bend*FMath::Sqrt(FMath::Max(0.,First*First-Along*Along));
}
static void PoseSegment(USceneComponent* Part,FVector Start,FVector End,FVector SideAxis)
{
    const FVector Shaft=End-Start;
    const FQuat Rotation=FRotationMatrix::MakeFromZY(Shaft,SideAxis).ToQuat();
    Part->SetWorldTransform(FTransform(Rotation,Start,FVector(1.,1.,Shaft.Size()/40.)));
}

void PoseAvatar(FAvatarPose& Actor,const JPtr& State,const JPtr& Person,float Dt,
                AActor* View,bool bFirst,uint32 Variant)
{
    const auto Player=Obj(Person,TEXT("player")),Drive=Obj(Person,TEXT("drive"));
    if(!Player){HideAvatar(Actor);return;}
    const double Time=Num(State,TEXT("elapsed"));
    const FString Ride=Str(Drive,TEXT("id"));
    const auto* Rig=Rigs.Find(Ride);
    const bool bRider=Rig&&(Rig->Model==TEXT("bike")||Rig->Model==TEXT("moped")||Rig->Model==TEXT("quad"));
    const bool bInCar=Rig!=nullptr,bDriver=bInCar&&Str(Drive,TEXT("seat"))==TEXT("driver");
    const bool bBoot=bInCar&&Str(Drive,TEXT("seat"))==TEXT("boot");
    const auto Tennis=Obj(Person,TEXT("tennis")),Bath=Obj(Person,TEXT("bath"));
    const FString Activity=Str(Player,TEXT("leisure"));
    const bool bTower=Activity==TEXT("climb")||Activity==TEXT("top")||Activity==TEXT("jump")||Activity==TEXT("dip");
    const bool bJet=Activity==TEXT("jet");
    const double KickAge=Time-Num(Player,TEXT("kickAt"),-1.);
    const double ShotAge=Time-Num(Player,TEXT("shotAt"),-1.);
    const double RollAge=Time-Num(Player,TEXT("rollAt"),-1.);
    const bool bTubing=!Str(Player,TEXT("tube")).IsEmpty();
    const bool bRelaxing=bTubing||!Str(Player,TEXT("relax")).IsEmpty()||!Str(Player,TEXT("leisureSeat")).IsEmpty()||!Str(Player,TEXT("perch")).IsEmpty()||Num(Player,TEXT("bus"))>0.,bSwimming=Flag(Player,TEXT("swimming"))||Activity==TEXT("dip");
    const bool bBoat=!Str(Player,TEXT("boat")).IsEmpty()||Flag(Player,TEXT("onLake"));
    const bool bPlaying=Flag(Tennis,TEXT("active")),bBench=Flag(Bath,TEXT("seated"))||bRelaxing||(bBoat&&!bTower);
    const double FloorOffset=bInCar?0.:100.*Num(Player,TEXT("lift"));
    const bool bCrouch=Flag(Person,TEXT("crouched"))&&!bBench&&!bInCar&&!bSwimming&&!Flag(Player,TEXT("upstairs"));
    JPtr Car;
    if(bInCar)for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Current=V->AsObject();
        if(Str(Current,TEXT("id"))==Ride){Car=Current;break;}
    }
    const double PX=-100.*Num(Player,TEXT("z")),PY=100.*Num(Player,TEXT("x"));
    const FVector Target(PX,PY,(bBoat?-60.f:Owner->GroundAt(PX,PY))+FloorOffset);
    const double Yaw=bFirst&&View&&!bBench&&!bInCar?FMath::DegreesToRadians(View->GetActorRotation().Yaw):Num(Player,TEXT("heading"));
    const bool Snap=!Actor.bStarted||Actor.Vehicle!=Ride||FVector::DistSquared(Target,Actor.Origin)>40000.;
    const double Alpha=Snap||bFirst||bInCar?1.:1.-FMath::Exp(-16.*Dt);
    const FVector Change=Snap?FVector::ZeroVector:(Target-Actor.Origin)*Alpha;
    Actor.Origin=FMath::Lerp(Actor.Origin,Target,Alpha);
    Actor.Heading+=FMath::UnwindRadians(Yaw-Actor.Heading)*Alpha;
    Actor.Vehicle=Ride;Actor.bStarted=true;
    const FTransform Frame=bInCar?Rig->Root->GetComponentTransform():
        FTransform(FRotator(0,FMath::RadiansToDegrees(Actor.Heading),0),Actor.Origin);
    const FQuat Facing=bBoot?Frame.GetRotation()*FQuat(FVector::UpVector,PI):Frame.GetRotation();
    const FVector Front=Facing.GetForwardVector(),Right=Facing.GetRightVector(),Up=Facing.GetUpVector();
    const FCabinLayout Layout=CabinLayout(Rig?Rig->Model:FString());
    FVector Seat=Layout.Eye;
    if(!bDriver)Seat.Y*=-1.;
    if(bBoot)Seat=FVector(40.-Layout.HalfLength,0.,Layout.CargoHeight()+62.);
    const double EyeHeight=bRelaxing?118.:bBench?123.:bCrouch?104.:bPlaying?153.:167.;
    const FVector Eyes=bFirst&&View?View->GetActorLocation():
        Frame.TransformPosition(bInCar?Seat:FVector(0,0,EyeHeight));
    if(bFirst){
        if(!Flag(Bath,TEXT("inside"))&&(Winter||Weather==TEXT("rain")||Weather==TEXT("storm"))&&!bInCar&&Str(Player,TEXT("flat")).IsEmpty())WetUntil=Time+5.;
        const double WetFeet=Num(Bath,TEXT("wetFeet"));
        if(WetFeet>0.)WetUntil=FMath::Max(WetUntil,Time+WetFeet);
    }
    const double Jump=bInCar||bBench||!bFirst?0.:FMath::Max(0.,Eyes.Z-Target.Z-EyeHeight-1.6);
    const bool bWalking=!bInCar&&!bBench&&Flag(Player,TEXT("moving"));
    const bool bRunning=bWalking&&Flag(Player,TEXT("sprinting"));
    const double Blend=1.-FMath::Exp(-17.*Dt);
    Actor.Walk+=(double(bWalking)-Actor.Walk)*Blend;
    const double Travel=Change.Size2D();
    if(Travel>.001&&!bInCar){
        Actor.Velocity=FMath::Lerp(Actor.Velocity,FVector(Change.X/Travel,Change.Y/Travel,0.),Blend);
        Actor.Stride=FMath::Fmod(Actor.Stride+2.*PI*Travel/(bRunning?205.:156.),2.*PI);
    }
    if(!Actor.Jacket)BuildAvatar(Actor,bFirst,Variant);
    if(!Actor.bDrawn){
        for(auto* M:Actor.Parts)M->SetHiddenInGame(false);
        Actor.bDrawn=true;
    }
    const auto Smoke=Obj(Person,TEXT("smoke")),Gesture=Obj(Person,TEXT("gesture")),Hand=Obj(Person,TEXT("hand"));
    const FString Action=Str(Gesture,TEXT("kind"));
    const double Age=Time-Num(Gesture,TEXT("start"));
    const double T=FMath::Clamp(Age/FMath::Max(.01,Num(Gesture,TEXT("duration"))),0.,1.);
    const double Pulse=Ease(.0,.37,T)*(1.-Ease(.68,1.,T));
    const bool bPiggyback=Flag(Player,TEXT("riding"))&&!bInCar;
    const bool bGesture=!bDriver&&!bSwimming&&!bPlaying&&!bBench&&!bPiggyback&&
        !Flag(Obj(Person,TEXT("fishing")),TEXT("active"))&&
        !Action.IsEmpty()&&Action==Str(Player,TEXT("emote"))&&T>0.&&T<1.;
    const bool bFall=bGesture&&!bInCar&&Action==TEXT("slip");
    if(!bFall)for(auto& Bone:Actor.Loose)Bone.Started=false;
    const bool bDance=bGesture&&!bInCar&&Action==TEXT("dance");
    const bool bWave=bGesture&&Action==TEXT("wave"),bPoint=bGesture&&Action==TEXT("point");
    const bool bToast=bGesture&&Action==TEXT("cheers"),bClap=bGesture&&Action==TEXT("clap");
    const double BlendPose=bGesture?Ease(.0,.16,T)*(1.-Ease(.78,1.,T)):0.;
    const double Beat=Age*PI*1.60;
    const double Groove=bDance?BlendPose:0.;
    const double Shuffle=Groove*FMath::Sin(Beat);
    // Stagger, kick the heels out, settle on the back, then tuck to stand.
    const double Fall=bFall?Ease(.08,.31,T)*(1.-Ease(.57,.84,T)):0.;
    const double Rock=bFall?FMath::Sin(PI*Ease(.29,.50,T)):0.;
    const double Tuck=bFall?FMath::Sin(PI*Ease(.62,.95,T)):0.;
    const FQuat CoatAngle=Facing*FRotator(81.*Fall-12.*Rock-27.*Tuck,
        14.*Shuffle,6.*Shuffle+7.*Rock).Quaternion();
    const FQuat HeadAngle=CoatAngle*FRotator(-6.*Groove*FMath::Cos(Beat*2.)-18.*Fall,
        bWave?7.*BlendPose:0.,-5.*Shuffle).Quaternion();
    const FVector TorsoUp=CoatAngle.GetUpVector(),TorsoFront=CoatAngle.GetForwardVector(),TorsoRight=CoatAngle.GetRightVector();
    const FVector Centre=bInCar?Frame.TransformPosition(Seat):Actor.Origin+Up*(EyeHeight+Jump);
    const FVector Hips=Centre-Up*(bInCar?62.:bBench?61.:bCrouch?57.:74.)-Front*(bCrouch?23.:9.)
        +Right*(Shuffle*10.+2.*Rock)-Front*(20.*Fall-13.*Tuck)
        -Up*(73.*Fall+26.*Tuck+Groove*(7.+5.*FMath::Sin(2.*Beat)));
    const FVector Neck=Hips+TorsoUp*(bInCar?62.:bBench?61.:bCrouch?57.:74.)+TorsoFront*(bCrouch?23.:9.);
    const FVector Chest=Neck-TorsoUp*42.-TorsoFront*(bFirst?15.:8.);
    const FVector HeadPos=Neck-TorsoFront*8.-TorsoUp*2.;
    Actor.Jacket->SetWorldTransform(FTransform(CoatAngle,Chest,FVector(.62,1.,bCrouch?.79:bInCar||bBench?.91:1.16)));
    if(Actor.Head)Actor.Head->SetWorldLocationAndRotation(HeadPos,HeadAngle);

    const bool bLit=Flag(Smoke,TEXT("lit")),bLight=Action==TEXT("light");
    FString Item=bPlaying||bSwimming?FString():Str(Person,TEXT("held"));
    if(bLit&&!bSwimming&&!bPlaying&&(Item.IsEmpty()||Item==TEXT("cigarettes")||Item==TEXT("lighter")||bLight||Action==TEXT("puff")))
        Item=TEXT("cigarette");
    const bool bFishing=Flag(Obj(Person,TEXT("fishing")),TEXT("active"))&&!bInCar&&!bPlaying;
    if(bFishing)Item.Reset();
    // A lit cigarette stays with the mouth while both hands are occupied.
    // Reuse a single mesh so the object in the player's hand remains intact.
    const bool bHandsFree=bWave||bPoint||bDance||bClap||bFall;
    const bool bMouth=bLit&&!bSwimming&&!bLight&&Action!=TEXT("puff")&&
        (bHandsFree||bFishing||bDriver||bPlaying||(!Item.IsEmpty()&&Item!=TEXT("cigarette")));
    if(bMouth&&!Actor.Ember)BuildSmokeParts(Actor);
    const bool bSmoking=Item==TEXT("cigarette")&&bLit&&!bMouth;
    const bool bCrate=Item==TEXT("beer_crate")||Item==TEXT("spare")||Item==TEXT("folding_grill");
    const bool bDrink=Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9")||
        Item==TEXT("russian_standard")||Item==TEXT("five_lakes")||Item==TEXT("nemiroff")||Item==TEXT("water")||Item==TEXT("tarkhun");
    const int32 Count=int32(Num(Hand,TEXT("left"),1));
    const bool bOpen=Flag(Hand,TEXT("open"));
    if(Actor.Item!=Item||Count!=Actor.Count||bOpen!=Actor.bOpen){
        Actor.Item=Item;Actor.Count=Count;Actor.bOpen=bOpen;
        if(Actor.Held){Owned.Remove(Actor.Held);Actor.Held->DestroyComponent();Actor.Held=nullptr;}
        if(!Item.IsEmpty())Actor.Held=ItemMesh(Item,Count,bOpen);
        if(bFirst&&Actor.Held)Actor.Held->ComponentTags.AddUnique(FName(TEXT("InspectSource")));
    }
    const double LiftHand=(Action==TEXT("puff")||bLight||Action==TEXT("drink"))?Pulse:0.;
    const double Ash=Action==TEXT("ash")?Pulse:0.;
    const double Bob=Actor.Walk*FMath::Sin(2.*Actor.Stride)*1.5;
    const double Pitch=bFirst&&View?FMath::Clamp(View->GetActorRotation().Pitch,-42.,20.):0.;
    const FVector Look=bInCar?Front:FRotator(Pitch,FMath::RadiansToDegrees(Actor.Heading),0).Vector();
    const FVector Mouth=bFirst?Eyes+Front*6.-Up*7.:
        HeadPos+HeadAngle.RotateVector(FVector(9.55,1.3,-4.42));
    const FVector Low=Eyes+Look*(bInCar?27.:39.)+Right*(bInCar?19.:18.)+Up*((bDrink?-32.:-19.)+Bob);
    FVector Grip=Low,BasePos=Low;
    FQuat ItemRotation=Facing;
    if(bCrate){
        Grip=Centre+Front*(bInCar?24.:41.)-Up*(bInCar?47.:49.);
        BasePos=Grip-Up*16.;
    }else if(bDrink){
        ItemRotation=Facing*FRotator(104.*LiftHand,0.,0.).Quaternion();
        Grip=FMath::Lerp(Low,Mouth-ItemRotation.GetUpVector()*20.,LiftHand);
        if(Action==TEXT("edge")){
            const double Drop=19.*Ease(.35,.52,T)*(1.-Ease(.56,.76,T));
            const FVector Edge=Actor.Origin+Front*FMath::Min(67.,100.*Num(Gesture,TEXT("reach")))+Up*(100.*Num(Gesture,TEXT("h"))-Drop);
            Grip=FMath::Lerp(Grip,Edge,Pulse);
        }
        BasePos=Grip-ItemRotation.GetUpVector()*11.;
    }else if(Item==TEXT("shawarma")){
        const double Bite=Action==TEXT("eat")?Pulse:0.;
        ItemRotation=Facing*FRotator(12.+38.*Bite,0.,-9.).Quaternion();
        Grip=FMath::Lerp(Low-Up*5.,Mouth-ItemRotation.GetUpVector()*(4.+Count*5.),Bite);
        BasePos=Grip-ItemRotation.GetUpVector()*5.6;
    }else if(Item==TEXT("cigarette")){
        Grip=FMath::Lerp(Low,Mouth+Right*2.+Front*2.,LiftHand)-Up*Ash*4.;
        ItemRotation=Facing*FRotator(11.-41.*Ash,-18.+LiftHand*29.,0).Quaternion();
        BasePos=Grip;
    }else BasePos=Grip-Up*3.;
    if(bToast&&!bCrate){
        const FVector Raised=Neck+Front*(bInCar?21.:41.)+Right*24.+Up*(bInCar?-12.:1.+3.*FMath::Sin(T*PI*4.));
        Grip=FMath::Lerp(Grip,Raised,BlendPose);
        BasePos=Grip-Up*(bDrink?11.:3.);
    }
    const double CigaretteLength=bLit?.32+.68*Num(Smoke,TEXT("left")):1.;
    if(Actor.Held){
        // Keep a large crate clear of the wheel and windscreen.
        Actor.Held->SetHiddenInGame((bCrate&&bInCar)||bHandsFree||(bMouth&&Item==TEXT("cigarette")));
        Actor.Held->SetWorldTransform(FTransform(ItemRotation,BasePos,FVector(bSmoking?CigaretteLength:1.,1.,1.)));
    }
    const FQuat MouthAngle=HeadAngle*FRotator(-9.,13.,0.).Quaternion();
    const FVector Filter=Mouth+MouthAngle.GetForwardVector()*(1.22*CigaretteLength);
    if(Actor.MouthRoll){
        Actor.MouthRoll->SetHiddenInGame(!bMouth);
        if(bMouth)Actor.MouthRoll->SetWorldTransform(FTransform(MouthAngle,Filter,FVector(CigaretteLength,1.,1.)));
    }
    const FVector Tip=bMouth?Filter+MouthAngle.RotateVector(FVector(6.8*CigaretteLength,0,.4)):
        bSmoking?Grip+ItemRotation.RotateVector(FVector(6.8*CigaretteLength,0,.4)):Mouth+Front*6.;
    const FVector Spark=Tip-Up*1.;
    const bool bIgnite=bLight&&bSmoking&&T>.15&&T<.78;
    for(int I=0;I<2;I++){
        const double Side=I?1.:-1.;
        FAvatarLimb& Limb=Actor.Side[I];
        const double Step=Actor.Walk*FMath::Sin(Actor.Stride)*Side;
        const double Rise=Actor.Walk*FMath::Max(0.,-FMath::Cos(Actor.Stride)*Side);
        const FVector Hip=Hips+Right*(Side*10.);
        FVector FootPos=Actor.Origin+Right*(Side*11.)+Actor.Velocity*(Step*(bRunning?32.:22.));
        const double FootGround=bInCar||bBench?0.:bTower?Actor.Origin.Z:Owner->GroundAt(FootPos.X,FootPos.Y)+FloorOffset;
        FootPos.Z=FootGround+7.4+Rise*(bRunning?18.:11.)+Jump;
        double ToePitch=-Rise*14.;
        if(Activity==TEXT("jump")){
            FootPos+=Front*9.+Up*7.;ToePitch=-24.;
        }
        if(I&&KickAge>=0.&&KickAge<.42&&!bInCar&&!bBench){
            const double Reach=FMath::Sin(PI*FMath::Sqrt(KickAge/.42));
            FootPos+=Front*(49.*Reach)+Up*(29.*Reach);ToePitch-=12.*Reach;
        }
        if(bBench)FootPos=Centre+Front*40.+Right*(Side*14.)-Up*(bRelaxing?109.:115.);
        if(bTubing)FootPos=Centre+Front*71.+Right*(Side*17.)-Up*65.;
        if(bJet)FootPos=Actor.Origin+Front*31.+Right*(Side*31.)+Up*17.;
        if(Activity==TEXT("raft"))FootPos=Actor.Origin+Front*72.+Right*(Side*16.)+Up*62.;
        if(bSwimming){
            FootPos=Hip-Front*(46.+18.*Step)-Up*(52.-18.*Step);
            ToePitch=-52.;
        }
        if(bInCar){
            const double Pedal=bDriver?Num(Car,I?TEXT("throttle"):TEXT("brake")):0.;
            FootPos=Centre+Front*(56.+3.*Pedal)+Right*(Side*12.)-Up*(Layout.Eye.Z-Layout.FloorHeight()-9.);
            ToePitch=27.-Pedal*23.;
            if(bBoot){
                FootPos=Centre+Front*54.+Right*(Side*13.)-Up*FMath::Min(101.,Seat.Z-8.);
                ToePitch=-13.;
            }
            if(bRider){
                const bool bBike=Rig->Model==TEXT("bike");
                const double Crank=Num(Car,TEXT("wheelAngle"))+I*PI;
                const double Run=bBike?15.:0.;
                FootPos=Frame.TransformPosition({8.+Run*FMath::Cos(Crank),Side*(bBike?14.:18.),41.+Run*FMath::Sin(Crank)});
                ToePitch=bBike?6.*FMath::Cos(Crank):0.;
            }
        }
        if(bPiggyback){
            FootPos=Hip+Front*24.+Right*(Side*19.)-Up*64.;
            ToePitch=-12.;
        }
        if(bDance){
            const double K=Groove*FMath::Max(0.,-Side*FMath::Sin(Beat));
            FootPos+=Front*(15.*K)+Right*(Side*13.*K)+Up*(19.*K);
            ToePitch+=12.*K;
        }
        if(bFall){
            const FVector LooseFoot=Actor.Loose[I].Advance(FootPos,Hip,Right*(Side*60.)+Front*177.+Up*(212.+Side*46.),86.,FootGround+7.,Dt);
            FootPos=FMath::Lerp(FootPos,LooseFoot,Fall);
            ToePitch+=Fall*69.;
        }
        const FVector Knee=BendJoint(Hip,FootPos,Front+Right*(Side*.14)+Up*Fall,43.,44.);
        PoseSegment(Limb.Thigh,Hip,Knee,Right);
        PoseSegment(Limb.Calf,Knee,FootPos,Right);
        const FQuat ShoeAngle=Facing*FRotator(ToePitch,Side*7.,0).Quaternion();
        Limb.Shoe->SetWorldLocationAndRotation(FootPos,ShoeAngle);
        if(Limb.Contact){
            Limb.Contact->SetHiddenInGame(bTower||bBench||bInCar||bSwimming||bPiggyback||Fall>.1);
            if(!bTower&&!bBench&&!bInCar&&!bSwimming&&!bPiggyback&&Fall<=.1){
                const FVector Grounded(FootPos.X,FootPos.Y,FootGround+.59);
                const double Width=FMath::Clamp(1.-Rise*.35-Jump*.01,.36,1.);
                Limb.Contact->SetWorldTransform(FTransform(Facing,Grounded+Front*5.,FVector(Width,Width,1.)));
                if(bFirst&&bWalking&&Jump<.1&&Rise<.05&&Step>.29)
                    WetFootprint(Grounded,ShoeAngle,Time);
            }
        }

        const FVector Shoulder=Chest+TorsoRight*(Side*18.)+TorsoUp*13.;
        FVector Palm=Shoulder+Right*(Side*9.)+Front*(10.-Step*20.)-Up*58.;
        if(bBench||bInCar||bCrouch)Palm=Centre+Right*(Side*18.)+Front*21.-Up*48.;
        if(bDriver){
            const double Angle=-1.05*Num(Car,TEXT("steer"));
            const double Height=Side*17.4*FMath::Sin(Angle)+2.;
            const FVector RimUp=Rig->Model==TEXT("lada")?FVector(.343741,0,.939064):FVector::UpVector;
            Palm=Frame.TransformPosition(Layout.Hub+FVector(-1.,Side*17.4*FMath::Cos(Angle),0)+RimUp*Height);
            if(bRider){
                const double Handle=Num(Car,TEXT("steer"))*.44;
                Palm=Frame.TransformPosition(Layout.Hub+FVector(-Side*29.*FMath::Sin(Handle),Side*29.*FMath::Cos(Handle),0.));
            }
        }
        if(bTubing)Palm=Centre+Right*(Side*38.)+Front*10.-Up*41.;
        if(bCrate&&!bInCar)Palm=Grip+Right*(Side*21.);
        else if(I&&Actor.Held&&!bCrate)Palm=Grip+Right*(bDrink?3.:1.8)-Up*(Item==TEXT("cigarette")?2.:0.);
        else if(!I&&bIgnite)Palm=Spark-Up*5.-Right*2.;
        else if(!I&&(Action==TEXT("open")||Action==TEXT("edge"))&&bDrink)Palm=FMath::Lerp(Palm,Grip+Up*20.,Pulse);
        else if(I&&Action==TEXT("toss"))Palm+=Front*32.*Pulse+Up*30.*Pulse;
        else if(I&&Action==TEXT("place"))Palm=FMath::Lerp(Palm,Centre+Front*44.-Up*33.,Pulse);
        if(I&&bPlaying){
            if(const auto GripData=Obj(Tennis,TEXT("grip"))){
                const double X=-Num(GripData,TEXT("z"))*100.,Y=Num(GripData,TEXT("x"))*100.;
                Palm=FVector(X,Y,Owner->GroundAt(X,Y)+100*Num(GripData,TEXT("h")));
            }
        }
        if(ShotAge>=0.&&ShotAge<.49&&Item.IsEmpty()&&!bInCar)
            Palm=FMath::Lerp(Palm,Shoulder+Right*(Side*3.)+Front*41.+Up*39.,1.-Ease(.08,.49,ShotAge));
        if(I&&RollAge>=0.&&RollAge<.57&&Item.IsEmpty()&&Activity==TEXT("aim"))
            Palm=FMath::Lerp(Palm,Shoulder+Right*5.+Front*(53.*FMath::Sin(PI*RollAge/.57))
                -Up*(56.*FMath::Cos(PI*RollAge/.57)),1.-Ease(.32,.57,RollAge));
        if(bJet&&Item.IsEmpty())Palm=Actor.Origin+Front*59.+Right*(Side*29.)+Up*(82.+Num(Player,TEXT("jetSpeed"))*.28);
        if(Activity==TEXT("jump"))Palm=Shoulder+Right*(Side*45.)+Front*25.+Up*23.;
        if(I&&Flag(Player,TEXT("dribbling"))&&Item.IsEmpty())
            Palm=Actor.Origin+Front*31.+Right*34.+Up*(91.+25.*FMath::Abs(FMath::Sin(Time*5.25)));
        if(bSwimming){
            const double Phase=Time*4.8;
            Palm=Shoulder+Right*(Side*(17.+14.*FMath::Sin(Phase)))+
                Front*(26.+21.*FMath::Cos(Phase))-Up*(8.+6.*FMath::Sin(Phase));
        }
        if(bInCar&&!bBoot&&!bRider&&Flag(Drive,TEXT("armOut"))&&Flag(Car,TEXT("windows"))&&(((bDriver?Layout.Eye.Y:-Layout.Eye.Y)>0.)==(I!=0)))
            Palm=Frame.TransformPosition(FVector(Layout.Eye.X+19.,Side*(Layout.HalfWidth+9.),Layout.Eye.Z-31.+FMath::Sin(Time*2.)*1.9));
        if(bFishing)Palm=FishingHand(Person,I!=0);
        double PalmRoll=0.,PalmYaw=0.;
        bool bFlat=false,bFinger=false;
        if(bGesture){
            FVector Goal=Palm;
            if(bPoint&&I){
                Goal=Shoulder+Front*63.-Right*5.+Up*7.;
                bFinger=true;
            }else if(bWave&&I){
                const double Swish=FMath::Sin(3.*PI*T*2.);
                Goal=Shoulder+Front*28.+Right*(15.+13.*Swish)+Up*(bFirst?28.:39.);
                PalmRoll=25.*Swish;bFlat=true;
            }else if(bClap){
                const double Open=.5+.5*FMath::Cos(T*PI*12.);
                Goal=Chest+Front*47.+Right*(Side*(2.1+23.*Open))+Up*(24.-5.*Open);
                PalmYaw=Side*90.;bFlat=true;
            }else if(bDance){
                Goal=Shoulder+Front*(19.+13.*Side*FMath::Cos(Beat))+Right*(Side*26.)+
                    Up*(10.+26.*Side*FMath::Sin(Beat));
            }else if(bFall){
                Goal=Actor.Loose[I+2].Advance(Palm,Shoulder,Right*(Side*153.)-Front*115.+Up*292.,64.,FootGround+5.,Dt);
                bFlat=true;
            }else if(bToast&&I&&!bCrate)Goal=Grip;
            if(bHandsFree&&!(bPoint&&I)&&!(bWave&&I)&&!bClap&&!bDance&&!bFall)
                Goal=Shoulder+Right*(Side*8.)+Front*8.-Up*58.;
            Palm=FMath::Lerp(Palm,Goal,BlendPose);
        }
        bFlat=bFlat&&BlendPose>.36;bFinger=bFinger&&BlendPose>.36;
        if(bFlat&&!Limb.OpenPalm)Limb.OpenPalm=SocialHand(Actor,false,Side);
        if(bFinger&&!Limb.Pointer)Limb.Pointer=SocialHand(Actor,true,Side);
        Limb.Hand->SetHiddenInGame(bFlat||bFinger);
        if(Limb.OpenPalm)Limb.OpenPalm->SetHiddenInGame(!bFlat);
        if(Limb.Pointer)Limb.Pointer->SetHiddenInGame(!bFinger);
        if(bFlat)Limb.OpenPalm->SetWorldLocationAndRotation(Palm,Facing*FRotator(0,PalmYaw,PalmRoll).Quaternion());
        if(bFinger)Limb.Pointer->SetWorldLocationAndRotation(Palm,Facing*FRotator(-84.,0,0).Quaternion());
        const FVector Elbow=BendJoint(Shoulder,Palm,Right*(Side*.55)-Up,31.,34.);
        PoseSegment(Limb.Upper,Shoulder,Elbow,Right);
        PoseSegment(Limb.Sleeve,Elbow,Palm,Right);
        Limb.Hand->SetWorldLocationAndRotation(Palm,Facing*FRotator(0,Side*5.,0.).Quaternion());
    }
    UpdateCigarette(Actor,Smoke,Car,Time,Flag(Obj(State,TEXT("smoke")),TEXT("visible")),bSmoking||(!bFirst&&bMouth),bIgnite,Tip,Spark,Mouth,Facing);
}

void UpdateCigarette(FAvatarPose& Actor,const JPtr& Smoke,const JPtr& Car,double Time,
                     bool bVisible,bool bSmoking,bool bIgnite,FVector Tip,FVector Spark,FVector Mouth,FQuat Facing)
{
    const bool bLit=Flag(Smoke,TEXT("lit"));
    const double Exhale=Num(Smoke,TEXT("exhale")),Air=Num(Smoke,TEXT("air")),Puff=Num(Smoke,TEXT("puff"));
    if(!Actor.Ember){
        if(!bLit&&Exhale<=0.&&Air<.02)return;
        BuildSmokeParts(Actor);
    }
    const FVector Up=Facing.GetUpVector(),Front=Facing.GetForwardVector(),Right=Facing.GetRightVector();
    Actor.Lighter->SetHiddenInGame(!bIgnite);
    Actor.Spark->SetHiddenInGame(!bIgnite);
    Actor.Ember->SetHiddenInGame(!bSmoking);
    Actor.Ash->SetHiddenInGame(!bSmoking||Num(Smoke,TEXT("ash"))<.05);
    if(bIgnite){
        Actor.Lighter->SetWorldLocationAndRotation(Spark-Up*8.,Facing);
        Actor.Spark->SetWorldTransform(FTransform(Facing,Spark,FVector(1.,1.,.85+.22*FMath::Sin(48.*Time))));
    }
    if(bSmoking){
        Actor.Ember->SetWorldTransform(FTransform(Facing,Tip,FVector(.82+.48*Puff)));
        Actor.Ash->SetWorldTransform(FTransform(Facing,Tip+Front*.55,FVector(Num(Smoke,TEXT("ash")),.96,.96)));
    }
    if(Actor.FlameLight){
        Actor.FlameLight->SetVisibility(bIgnite||bSmoking);
        if(bIgnite||bSmoking){
            Actor.FlameLight->SetWorldLocation(Tip+Up);
            Actor.FlameLight->SetIntensity(bIgnite?.38f:float(.005+.025*Puff));
        }
    }
    const bool Open=Car&&Flag(Car,TEXT("windows"));
    const double Draft=Open?12.+FMath::Abs(Num(Car,TEXT("speed")))*1.8:0.;
    const FVector Wind=Car?(Right-Front*.45)*Draft:FVector(5.+7.*FMath::Sin(Time*.32),13.+8.*FMath::Sin(Time*.12),0.);
    for(int I=0;I<Actor.Smoke.Num();I++){
        auto* Cloud=Actor.Smoke[I];
        const bool bStream=I<5,bBreath=I>=5&&I<9;
        const double Strength=bStream?(bLit?1.:0.):bBreath?Exhale:Air;
        Cloud->SetHiddenInGame(!bVisible||Strength<.02);
        if(!bVisible||Strength<.02)continue;
        const double Age=FMath::Frac(Time*(bStream?.78:.62)+I*(bStream?.20:.25));
        const double Alpha=FMath::Sin(PI*Age);
        const double Width=Strength*Alpha*(bStream?(.55+1.9*Age):bBreath?(2.+4.*Age):9.);
        FVector Pos=bStream?Tip:Mouth+Front*(11.+Age*37.)-Right*7.;
        if(!bStream&&!bBreath)Pos=Mouth+Front*31.+Right*25.;
        Pos+=Wind*Age+Up*(Age*(bStream?31.:18.))+Right*(FMath::Sin(4.*Time-6.*Age)*2.);
        Cloud->SetWorldTransform(FTransform(Facing,Pos,FVector(Width)));
    }
}

void UpdateBody(const JPtr& State,float Dt)
{
    const double Clock=Num(State,TEXT("elapsed"));
    const auto Broken=Obj(State,TEXT("shatter"));
    if(Broken){
        if(!Fragments){
            FBatch Shards;FRandomStream R(95);
            for(int32 I=0;I<19;++I){
                const FVector P(R.FRandRange(-.49f,.49f),R.FRandRange(-.36f,.42f),.006);
                Shards.Face(Glass,P,P+FVector(.048,.011,.019),P+FVector(-.015,.035,0.),FVector::UpVector,Ink(I%2?0x77633F:0xA7AE8E));
            }
            Fragments=Emit(Shards);Fragments->SetCastShadow(false);
        }
        const double X=100.*Num(Broken,TEXT("x")),Z=-100.*Num(Broken,TEXT("z"));
        Fragments->SetWorldLocation(FVector(Z,X,Owner->GroundAt(Z,X)+100.*Num(Broken,TEXT("h"))+1.));
    }
    if(Fragments)Fragments->SetVisibility(Broken.IsValid());
    for(auto& Stamp:Prints)if(Stamp.Mark&&(Winter||Clock-Stamp.Born>6.))Stamp.Mark->SetHiddenInGame(true);
    auto* PC=Owner->GetWorld()->GetFirstPlayerController();
    AActor* View=PC?PC->GetViewTarget():nullptr;
    const auto Person=Obj(State,TEXT("player"));
    const FVector Origin(-100.*Num(Person,TEXT("z")),100.*Num(Person,TEXT("x")),0);
    if(!View||Flag(State,TEXT("preview"))||Flag(State,TEXT("thirdPerson"))||(View->GetActorLocation()-Origin).Size2D()>250.){
        HideAvatar(FirstPerson);return;
    }
    PoseAvatar(FirstPerson,State,State,Dt,View,true,0);
}
