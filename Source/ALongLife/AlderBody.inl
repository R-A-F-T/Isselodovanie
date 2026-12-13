// Included inside FAlderScenery. UE centimetres. The eyes and interactive targets share the same seat positions.
struct FCabinLayout
{
    FVector Eye, Hub;
    double HalfLength, HalfWidth, WindBase, WindHeight, WindRake, Roof;
    bool Van=false, Niva=false;
    double FloorHeight() const { return Van?58.:Niva?35.:Hub.Y>0.?22.:24.; }
    double CargoHeight() const { return Van||Niva?FloorHeight()+2.:54.; }
};
static FCabinLayout CabinLayout(const FString& Model)
{
    if(Model==TEXT("uaz"))return {{104,-42,167},{151,-42,136},222.,97.,202.,139.,12.,205.,true,false};
    if(Model==TEXT("niva"))return {{18,-40,134},{65,-40,102},187.,86.,100.,105.,34.,162.,false,true};
    if(Model==TEXT("skyline"))return {{5,35,118},{42,35,86},222.,87.,85.,89.,51.,138.};
    return {{17,-32.5,116},{62.22,-32.53,81.07},209.,81.,94.,90.,32.,144.};
}

// Create a few reusable meshes per player. Gameplay never depends on a renderer object.
struct FAvatarLimb
{
    UProceduralMeshComponent *Thigh=nullptr,*Calf=nullptr,*Shoe=nullptr,*Contact=nullptr;
    UProceduralMeshComponent *Upper=nullptr,*Sleeve=nullptr,*Hand=nullptr;
};
struct FAvatarPose
{
    FAvatarLimb Side[2];
    TArray<UPrimitiveComponent*> Parts;
    UProceduralMeshComponent *Head=nullptr,*Jacket=nullptr,*Held=nullptr;
    UProceduralMeshComponent *Spark=nullptr,*Lighter=nullptr,*Ember=nullptr,*Ash=nullptr;
    UPointLightComponent* FlameLight=nullptr;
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
FWetPrint Prints[8];
int32 PrintIndex=0;
double WetUntil=-1.;
FVector LastPrintPos=FVector::ZeroVector;
UMaterialInstanceDynamic* Vapour=nullptr;
bool bVapourLoaded=false;

void ResetBody()
{
    FirstPerson=FAvatarPose{};
    DropDetails.Reset();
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
    auto& Stamp=Prints[PrintIndex];PrintIndex=(PrintIndex+1)%8;
    if(!Stamp.Mark){
        auto* Mist=VapourMaterial();if(!Mist)return;
        FBatch Sole;
        for(int I=0;I<2;I++){
            Sole.Blob(Canvas,{0,I==0?.02:-.10,0},{.05,I==0?.047:.079,.002},Ink(0x141C25),8,4,0.);
            for(int J=0;J<3;J++)Sole.Box(Canvas,{0,(I?.0:.10)-.021*J,0},{.087,.012,.001},Ink(0x141C25));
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
    const bool bInCar=Rig!=nullptr,bDriver=bInCar&&Str(Drive,TEXT("seat"))!=TEXT("passenger");
    const auto Tennis=Obj(Person,TEXT("tennis")),Bath=Obj(Person,TEXT("bath"));
    const bool bPlaying=Flag(Tennis,TEXT("active")),bBench=Flag(Bath,TEXT("seated"));
    const bool bCrouch=Flag(Person,TEXT("crouched"))&&!bBench&&!bInCar;
    JPtr Car;
    if(bInCar)for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Current=V->AsObject();
        if(Str(Current,TEXT("id"))==Ride){Car=Current;break;}
    }
    const double PX=-100.*Num(Player,TEXT("z")),PY=100.*Num(Player,TEXT("x"));
    const FVector Target(PX,PY,Owner->GroundAt(PX,PY));
    const double Yaw=bFirst&&View&&!bBench&&!bInCar?FMath::DegreesToRadians(View->GetActorRotation().Yaw):Num(Player,TEXT("heading"));
    const bool Snap=!Actor.bStarted||Actor.Vehicle!=Ride||FVector::DistSquared(Target,Actor.Origin)>40000.;
    const double Alpha=Snap||bFirst||bInCar?1.:1.-FMath::Exp(-16.*Dt);
    const FVector Change=Snap?FVector::ZeroVector:(Target-Actor.Origin)*Alpha;
    Actor.Origin=FMath::Lerp(Actor.Origin,Target,Alpha);
    Actor.Heading+=FMath::UnwindRadians(Yaw-Actor.Heading)*Alpha;
    Actor.Vehicle=Ride;Actor.bStarted=true;
    const FTransform Frame=bInCar?Rig->Root->GetComponentTransform():
        FTransform(FRotator(0,FMath::RadiansToDegrees(Actor.Heading),0),Actor.Origin);
    const FQuat Facing=Frame.GetRotation();
    const FVector Front=Facing.GetForwardVector(),Right=Facing.GetRightVector(),Up=Facing.GetUpVector();
    const FCabinLayout Layout=CabinLayout(Rig?Rig->Model:FString());
    FVector Seat=Layout.Eye;
    if(!bDriver)Seat.Y*=-1.;
    const double EyeHeight=bBench?123.:bCrouch?104.:bPlaying?153.:167.;
    const FVector Eyes=bFirst&&View?View->GetActorLocation():
        Frame.TransformPosition(bInCar?Seat:FVector(0,0,EyeHeight));
    if(bFirst){
        if(!Flag(Bath,TEXT("inside"))&&Weather==TEXT("rain")&&!bInCar)WetUntil=Time+5.;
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
    const FVector Centre=bInCar?Frame.TransformPosition(Seat):Actor.Origin+Up*(EyeHeight+Jump);
    const FVector Hips=Centre-Up*(bInCar?62.:bBench?61.:bCrouch?57.:74.)-Front*(bCrouch?23.:9.);
    const FVector Chest=Centre-Up*42.-Front*(bFirst?15.:8.);
    Actor.Jacket->SetWorldTransform(FTransform(Facing,Chest,FVector(.62,1.,bCrouch?.79:bInCar||bBench?.91:1.16)));
    if(Actor.Head)Actor.Head->SetWorldLocationAndRotation(Centre-Front*8.-Up*2.,Facing);

    const auto Smoke=Obj(Person,TEXT("smoke")),Gesture=Obj(Person,TEXT("gesture")),Hand=Obj(Person,TEXT("hand"));
    const FString Action=Str(Gesture,TEXT("kind"));
    const double T=FMath::Clamp((Time-Num(Gesture,TEXT("start")))/FMath::Max(.01,Num(Gesture,TEXT("duration"))),0.,1.);
    const double Pulse=Ease(.0,.37,T)*(1.-Ease(.68,1.,T));
    const bool bLit=Flag(Smoke,TEXT("lit")),bLight=Action==TEXT("light");
    FString Item=bPlaying?FString():Str(Person,TEXT("held"));
    if(bLit&&!bPlaying&&(Item.IsEmpty()||Item==TEXT("cigarettes")||Item==TEXT("lighter")||bLight||Action==TEXT("puff")))
        Item=TEXT("cigarette");
    const bool bSmoking=Item==TEXT("cigarette")&&bLit;
    const bool bCrate=Item==TEXT("beer_crate");
    const bool bDrink=Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9")||
        Item==TEXT("russian_standard")||Item==TEXT("five_lakes")||Item==TEXT("nemiroff")||Item==TEXT("water");
    const int32 Count=int32(Num(Hand,TEXT("left"),1));
    const bool bOpen=Flag(Hand,TEXT("open"));
    if(Actor.Item!=Item||Count!=Actor.Count||bOpen!=Actor.bOpen){
        Actor.Item=Item;Actor.Count=Count;Actor.bOpen=bOpen;
        if(Actor.Held){Owned.Remove(Actor.Held);Actor.Held->DestroyComponent();Actor.Held=nullptr;}
        if(!Item.IsEmpty())Actor.Held=ItemMesh(Item,Count,bOpen);
    }
    const double LiftHand=(Action==TEXT("puff")||bLight||Action==TEXT("drink"))?Pulse:0.;
    const double Ash=Action==TEXT("ash")?Pulse:0.;
    const double Bob=Actor.Walk*FMath::Sin(2.*Actor.Stride)*1.5;
    const double Pitch=bFirst&&View?FMath::Clamp(View->GetActorRotation().Pitch,-42.,20.):0.;
    const FVector Look=bInCar?Front:FRotator(Pitch,FMath::RadiansToDegrees(Actor.Heading),0).Vector();
    const FVector Mouth=Eyes+Front*6.-Up*7.;
    const FVector Low=Eyes+Look*(bInCar?27.:39.)+Right*(bInCar?19.:18.)+Up*((bDrink?-32.:-19.)+Bob);
    FVector Grip=Low,BasePos=Low;
    FQuat ItemRotation=Facing;
    if(bCrate){
        Grip=Centre+Front*(bInCar?24.:41.)-Up*(bInCar?47.:49.);
        BasePos=Grip-Up*16.;
    }else if(bDrink){
        ItemRotation=Facing*FRotator(104.*LiftHand,0.,0.).Quaternion();
        Grip=FMath::Lerp(Low,Mouth-ItemRotation.GetUpVector()*20.,LiftHand);
        BasePos=Grip-ItemRotation.GetUpVector()*11.;
    }else if(Item==TEXT("cigarette")){
        Grip=FMath::Lerp(Low,Mouth+Right*2.+Front*2.,LiftHand)-Up*Ash*4.;
        ItemRotation=Facing*FRotator(11.-41.*Ash,-18.+LiftHand*29.,0).Quaternion();
        BasePos=Grip;
    }else BasePos=Grip-Up*3.;
    const double CigaretteLength=bSmoking?.32+.68*Num(Smoke,TEXT("left")):1.;
    if(Actor.Held){
        // Keep a large crate clear of the wheel and windscreen.
        Actor.Held->SetHiddenInGame(bCrate&&bInCar);
        Actor.Held->SetWorldTransform(FTransform(ItemRotation,BasePos,FVector(CigaretteLength,1.,1.)));
    }
    const FVector Tip=bSmoking?Grip+ItemRotation.RotateVector(FVector(6.8*CigaretteLength,0,.4)):Mouth+Front*6.;
    const FVector Spark=Tip-Up*1.;
    const bool bIgnite=bLight&&bSmoking&&T>.15&&T<.78;
    for(int I=0;I<2;I++){
        const double Side=I?1.:-1.;
        FAvatarLimb& Limb=Actor.Side[I];
        const double Step=Actor.Walk*FMath::Sin(Actor.Stride)*Side;
        const double Rise=Actor.Walk*FMath::Max(0.,-FMath::Cos(Actor.Stride)*Side);
        const FVector Hip=Hips+Right*(Side*10.);
        FVector FootPos=Actor.Origin+Right*(Side*11.)+Actor.Velocity*(Step*(bRunning?32.:22.));
        const double FootGround=bInCar||bBench?0.:Owner->GroundAt(FootPos.X,FootPos.Y);
        FootPos.Z=FootGround+7.4+Rise*(bRunning?18.:11.)+Jump;
        double ToePitch=-Rise*14.;
        if(bBench)FootPos=Centre+Front*40.+Right*(Side*14.)-Up*115.;
        if(bInCar){
            const double Pedal=bDriver?Num(Car,I?TEXT("throttle"):TEXT("brake")):0.;
            FootPos=Centre+Front*(56.+3.*Pedal)+Right*(Side*12.)-Up*(Layout.Eye.Z-Layout.FloorHeight()-9.);
            ToePitch=27.-Pedal*23.;
        }
        const FVector Knee=BendJoint(Hip,FootPos,Front+Right*(Side*.14),43.,44.);
        PoseSegment(Limb.Thigh,Hip,Knee,Right);
        PoseSegment(Limb.Calf,Knee,FootPos,Right);
        const FQuat ShoeAngle=Facing*FRotator(ToePitch,Side*7.,0).Quaternion();
        Limb.Shoe->SetWorldLocationAndRotation(FootPos,ShoeAngle);
        if(Limb.Contact){
            Limb.Contact->SetHiddenInGame(bBench||bInCar);
            if(!bBench&&!bInCar){
                const FVector Grounded(FootPos.X,FootPos.Y,FootGround+.59);
                const double Width=FMath::Clamp(1.-Rise*.35-Jump*.01,.36,1.);
                Limb.Contact->SetWorldTransform(FTransform(Facing,Grounded+Front*5.,FVector(Width,Width,1.)));
                if(bFirst&&bWalking&&Jump<.1&&Rise<.05&&Step>.29)
                    WetFootprint(Grounded,ShoeAngle,Time);
            }
        }

        const FVector Shoulder=Chest+Right*(Side*18.)+Up*13.;
        FVector Palm=Shoulder+Right*(Side*9.)+Front*(10.-Step*20.)-Up*58.;
        if(bBench||bInCar||bCrouch)Palm=Centre+Right*(Side*18.)+Front*21.-Up*48.;
        if(bDriver){
            const double Angle=-1.05*Num(Car,TEXT("steer"));
            const double Height=Side*17.4*FMath::Sin(Angle)+2.;
            const FVector RimUp=Rig->Model==TEXT("lada")?FVector(.343741,0,.939064):FVector::UpVector;
            Palm=Frame.TransformPosition(Layout.Hub+FVector(-1.,Side*17.4*FMath::Cos(Angle),0)+RimUp*Height);
        }
        if(bCrate&&!bInCar)Palm=Grip+Right*(Side*21.);
        else if(I&&Actor.Held&&!bCrate)Palm=Grip+Right*(bDrink?3.:1.8)-Up*(Item==TEXT("cigarette")?2.:0.);
        else if(!I&&bIgnite)Palm=Spark-Up*5.-Right*2.;
        else if(!I&&Action==TEXT("open")&&bDrink)Palm=FMath::Lerp(Palm,Grip+Up*20.,Pulse);
        else if(I&&Action==TEXT("toss"))Palm+=Front*32.*Pulse+Up*30.*Pulse;
        else if(I&&Action==TEXT("place"))Palm=FMath::Lerp(Palm,Centre+Front*44.-Up*33.,Pulse);
        if(I&&bPlaying){
            if(const auto GripData=Obj(Tennis,TEXT("grip"))){
                const double X=-Num(GripData,TEXT("z"))*100.,Y=Num(GripData,TEXT("x"))*100.;
                Palm=FVector(X,Y,Owner->GroundAt(X,Y)+100*Num(GripData,TEXT("h")));
            }
        }
        const FVector Elbow=BendJoint(Shoulder,Palm,Right*(Side*.55)-Up,31.,34.);
        PoseSegment(Limb.Upper,Shoulder,Elbow,Right);
        PoseSegment(Limb.Sleeve,Elbow,Palm,Right);
        Limb.Hand->SetWorldLocationAndRotation(Palm,Facing*FRotator(0,Side*5.,0.).Quaternion());
    }
    UpdateCigarette(Actor,Smoke,Car,Time,Flag(Obj(State,TEXT("smoke")),TEXT("visible")),bSmoking,bIgnite,Tip,Spark,Mouth,Facing);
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
    const FVector Wind=Car?(Right-Front*.45)*Draft:FVector(4.,14.,0.);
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
    for(auto& Stamp:Prints)if(Stamp.Mark&&Clock-Stamp.Born>6.)Stamp.Mark->SetHiddenInGame(true);
    auto* PC=Owner->GetWorld()->GetFirstPlayerController();
    AActor* View=PC?PC->GetViewTarget():nullptr;
    const auto Person=Obj(State,TEXT("player"));
    const FVector Origin(-100.*Num(Person,TEXT("z")),100.*Num(Person,TEXT("x")),0);
    if(!View||Flag(State,TEXT("preview"))||Flag(State,TEXT("thirdPerson"))||(View->GetActorLocation()-Origin).Size2D()>250.){
        HideAvatar(FirstPerson);return;
    }
    PoseAvatar(FirstPerson,State,State,Dt,View,true,0);
}
