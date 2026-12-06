// Imported parts have pivot-local vertices in UE centimetres; no procedural car-body replacement.
void FAlderScenery::Monument(FBatch& B,const FVector& P)
{
    const FLinearColor Stone=Ink(0xB6AD91),Shadow=Ink(0x99917A);
    B.Rod(Concrete,P-Lift(.1),P+Lift(.3),5.2,5.2,48,Ink(0x9D9F92));
    B.Box(Concrete,P+Lift(.65),FVector(5.6,4.2,1.3),Shadow);
    const FVector Origin=P+Lift(1.3);
    // Pleated wind-blown robe, built as a continuous sculptural surface.
    for(int R=0;R<16;R++)for(int I=0;I<48;I++){
        auto Q=[&](int Row,int Col){const double T=Row/16.,A=2*PI*Col/48.;
            const double Width=2.2*(1-T)+.73*T+.11*FMath::Sin(9*A+T*3);
            return Origin+FVector(FMath::Cos(A)*Width+T*.28,FMath::Sin(A)*Width*.65+(.6-T)*.32,7.0*T);};
        const FVector A=Q(R,I),D=Q(R+1,I),C=Q(R+1,I+1),E=Q(R,I+1);
        B.Quad(Concrete,A,E,C,D,FVector(FMath::Cos(2*PI*I/48.),FMath::Sin(2*PI*I/48.),.15),Stone*(.90+.10*(I%3)));
    }
    B.Blob(Concrete,Origin+FVector(.2,0,8.35),FVector(1.02,.58,1.75),Stone,24,16,.015);
    B.Rod(Concrete,Origin+FVector(.15,0,9.5),Origin+FVector(.05,-.08,10.6),.42,.34,16,Stone);
    B.Blob(Concrete,Origin+FVector(.0,-.05,11.3),FVector(.61,.55,.88),Stone,24,16,.01);
    B.Blob(Concrete,Origin+FVector(.0,-.57,11.25),FVector(.15,.19,.24),Stone,12,8,0);
    for(int I=0;I<7;I++)B.Rod(Concrete,Origin+FVector(-.45+.14*I,.24,11.85),Origin+FVector(-1.3+.16*I,.7,10.5),.16,.06,9,Shadow);
    const FVector Shoulder=Origin+FVector(-.75,0,9.55),Elbow=Origin+FVector(-2.2,.03,11.3),Hand=Origin+FVector(-3.1,-.05,13.4);
    B.Rod(Concrete,Shoulder,Elbow,.48,.34,16,Stone);B.Rod(Concrete,Elbow,Hand,.34,.24,16,Stone);
    B.Blob(Concrete,Hand,FVector(.29,.25,.40),Stone,16,10,.01);
    const FVector Right=Origin+FVector(1.,0,9.55),Fore=Origin+FVector(2.6,-.05,9.4),Palm=Origin+FVector(4.45,-.15,8.9);
    B.Rod(Concrete,Right,Fore,.46,.29,16,Stone);B.Rod(Concrete,Fore,Palm,.29,.12,16,Stone);
    for(int I=0;I<4;I++)B.Rod(Concrete,Palm+FVector(0,I*.065-.1,0),Palm+FVector(.45,I*.08-.12,-.14),.045,.02,6,Stone);
    const FVector Tip=Hand+FVector(2.1,0,6.1),Guard=Hand+FVector(.12,0,.4);
    B.Rod(Zinc,Hand-FVector(.15,0,.5),Guard,.10,.10,10,Shadow);
    B.Rod(Zinc,Guard+FVector(-.5,0,.18),Guard+FVector(.5,0,-.18),.08,.06,8,Stone);
    B.Rod(Zinc,Guard,Tip,.20,.012,4,Ink(0xC5BEA4));
    // Draped fabric crossing the torso and flowing to the left behind the leg.
    for(int I=0;I<12;I++){const double T=I/12.,N=(I+1)/12.;
        const FVector A=Origin+FVector(-1.9+2.7*T,-.57,3.0+6.8*T),D=Origin+FVector(-1.9+2.7*N,-.57,3.0+6.8*N);
        B.Quad(Concrete,A,D,D+FVector(.36,-.05,.35),A+FVector(.36,-.05,.35),FVector(0,-1,0),Stone*1.08);}
    Inscription(TEXT("РОДИНА-МАТЬ"),P+FVector(0,2.13,.77),FRotator(0,180,0),29);
    Inscription(TEXT("ТРОИЦК — ЧЕЛЯБИНСК"),P+FVector(0,2.13,.31),FRotator(0,180,0),15);
}

bool FAlderScenery::ImportVehicle(const FSite& Site,const FVector& P)
{
    if(Site.Sub!=TEXT("lada")&&Site.Sub!=TEXT("skyline"))return false;
    FString Raw;JPtr Config;
    if(!FFileHelper::LoadFileToString(Raw,*(FPaths::ProjectContentDir()/TEXT("Rules/vehicle_assets.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Config))return false;
    const JPtr Model=Obj(Config,*Site.Sub);if(!Model)return false;
    FVehicleRig Rig;Rig.Model=Site.Sub;Rig.Root=Make<USceneComponent>();Rig.Root->SetRelativeLocation(Unreal(P)*100.);
    for(const auto& V:Array(Model,TEXT("parts"))){
        const auto Part=V->AsObject();const FString Id=Str(Part,TEXT("id")),Name=Str(Part,TEXT("mesh"));
        const FString Path=FString::Printf(TEXT("/Game/Alder/Vehicles/%s/%s.%s"),*Site.Sub,*Name,*Name);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);if(!Asset){UE_LOG(LogTemp,Error,TEXT("Missing vehicle part %s"),*Path);continue;}
        const auto& A=Array(Part,TEXT("pivot"));if(A.Num()!=3)continue;
        const FVector Pivot(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());
        auto* Mesh=Make<UStaticMeshComponent>(Rig.Root);Mesh->bDisallowNanite=true;Mesh->SetStaticMesh(Asset);Mesh->SetRelativeLocation(Pivot);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
        Rig.Parts.Add(Id,Mesh);Rig.Pivots.Add(Id,Pivot);
    }
    if(Site.Sub==TEXT("skyline")){
        FBatch Dash,Steer;
        Dash.Box(Rust,FVector(.0,-.70,.83),FVector(1.38,.22,.20),Ink(0x22252A));
        Dash.Box(Glass,FVector(.35,-.565,.88),FVector(.38,.02,.14),Ink(0x273945));
        Emit(Dash,Rig.Root)->SetCastShadow(false);
        // Right-hand-drive Skyline: a small added cockpit wheel, separate from the imported body.
        for(int I=0;I<24;I++){const double A=2*PI*I/24,B=2*PI*(I+1)/24;
            Steer.Rod(Rust,FVector(FMath::Cos(A)*.18,0,FMath::Sin(A)*.18),FVector(FMath::Cos(B)*.18,0,FMath::Sin(B)*.18),.018,.018,6,Ink(0x17191D));}
        for(double A:{0.,2.094,4.188})Steer.Rod(Zinc,FVector::ZeroVector,FVector(FMath::Cos(A)*.17,0,FMath::Sin(A)*.17),.018,.018,6,Ink(0x35383B));
        auto* SteeringMesh=Emit(Steer,Rig.Root);SteeringMesh->SetRelativeLocation(FVector(42,35,86));SteeringMesh->SetCastShadow(false);
        Rig.Parts.Add(TEXT("steering"),SteeringMesh);Rig.Pivots.Add(TEXT("steering"),FVector(42,35,86));
    }
    FBatch Glove;Glove.Box(Rust,FVector::ZeroVector,FVector(.38,.035,.16),Ink(0x202126));
    auto* Lid=Emit(Glove,Rig.Root);const FVector GlovePivot(72,Site.Sub==TEXT("skyline")?-32:32,74);
    Lid->SetRelativeLocation(GlovePivot);Lid->SetCastShadow(false);Rig.Parts.Add(TEXT("glove"),Lid);Rig.Pivots.Add(TEXT("glove"),GlovePivot);
    for(double Side:{-1.,1.}){
        auto* Light=Make<USpotLightComponent>(Rig.Root);Light->SetRelativeLocation(FVector(Site.Sub==TEXT("skyline")?216:198,Side*54,68));
        Light->SetRelativeRotation(FRotator(-4,0,0));Light->SetAttenuationRadius(6500);Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(7000);Light->SetInnerConeAngle(15);Light->SetOuterConeAngle(29);Light->SetLightColor(FLinearColor(1,.93,.76));Light->SetCastShadows(false);Light->SetVisibility(false);Rig.Lamps.Add(Light);
    }
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}

void FAlderScenery::UpdateVehicles(const JPtr& State,float Dt)
{
    for(const auto& V:Array(State,TEXT("vehicles"))){
        const auto Car=V->AsObject();auto* Rig=Rigs.Find(Str(Car,TEXT("id")));if(!Rig)continue;
        const double X=Num(Car,TEXT("x")),Z=Num(Car,TEXT("z")),Yaw=FMath::RadiansToDegrees(Num(Car,TEXT("heading")));
        Rig->Root->SetRelativeLocation(FVector(-Z*100,X*100,Owner->GroundAt(-Z*100,X*100)));
        Rig->Root->SetRelativeRotation(FRotator(0,Yaw,FMath::Clamp(-Num(Car,TEXT("slip"))*.45,-4.,4.)));
        for(const auto& It:Rig->Parts){
            const FString& Id=It.Key;USceneComponent* Part=It.Value;FQuat Rotation=FQuat::Identity;FVector Location=Rig->Pivots[Id];
            const double Steering=Num(Car,TEXT("steer"));
            if(Id.StartsWith(TEXT("wheel_"))){
                const double Turn=Id.StartsWith(TEXT("wheel_f"))?Steering*28.:0.;
                Rotation=FRotator(0,Turn,0).Quaternion()*FQuat(FVector::RightVector,Num(Car,TEXT("wheelAngle")));
            }else if(Id==TEXT("steering"))Rotation=FQuat(Rig->Model==TEXT("lada")?FVector(.939064,0,-.343741):FVector::ForwardVector,FMath::DegreesToRadians(-270*Steering));
            else if(Id.StartsWith(TEXT("door_"))||Id.StartsWith(TEXT("window_"))){
                const FString Door=Id.Replace(TEXT("window_"),TEXT("door_"));
                const double Angle=Flag(Car,*Door)?(Id.EndsWith(TEXT("l"))?68.:-68.):0.;
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),FRotator(0,Angle,0).Quaternion(),Dt,7);
                if(Id.StartsWith(TEXT("window_")))Location.Z-=Flag(Car,TEXT("windows"))?36:0;
            }else if(Id==TEXT("trunk")||Id==TEXT("hood")){
                const double Damage=Id==TEXT("hood")?Num(Car,TEXT("damage"))*.16:0;
                Rotation=FMath::QInterpTo(Part->GetRelativeRotation().Quaternion(),FRotator(Flag(Car,*Id)?(Id==TEXT("trunk")?-64:64):Damage,0,0).Quaternion(),Dt,6);
                if(Id==TEXT("hood"))Location.X-=Num(Car,TEXT("damage"))*.12;
            }else if(Id==TEXT("glove"))Rotation=FRotator(Flag(Car,TEXT("glove"))?74:0,0,0).Quaternion();
            Part->SetRelativeLocationAndRotation(Location,Rotation);
        }
        for(auto* Headlight:Rig->Lamps)Headlight->SetVisibility(Flag(Car,TEXT("lights")));
    }
}

UProceduralMeshComponent* FAlderScenery::ItemMesh(const FString& Item,USceneComponent* Parent)
{
    FBatch B;
    if(Item==TEXT("beer_crate")){
        B.Box(Canvas,FVector(0,0,.13),FVector(.47,.32,.26),Ink(0x31582B));
        for(int X=0;X<4;X++)for(int Y=0;Y<3;Y++)B.Rod(Glass,FVector((X-1.5)*.10,(Y-1)*.09,.24),FVector((X-1.5)*.10,(Y-1)*.09,.39),.035,.021,8,Ink(0x4C3D21));
    }else if(Item==TEXT("cigarettes")){B.Box(Paper,FVector(0,0,.045),FVector(.06,.025,.09),Ink(0xE2DFD1));B.Box(Oxide,FVector(0,-.014,.06),FVector(.06,.004,.03),Ink(0xA13D32));}
    else{
        const bool Beer=Item==TEXT("okhota")||Item==TEXT("garage_lemon")||Item==TEXT("baltika9");
        const auto Color=Beer?Ink(0x4D3921):Ink(0x9CCAC3);
        B.Rod(Glass,FVector(0,0,.02),FVector(0,0,.22),.043,.043,12,Color);
        B.Rod(Glass,FVector(0,0,.22),FVector(0,0,.27),.043,.017,12,Color);
        B.Rod(Glass,FVector(0,0,.27),FVector(0,0,.34),.017,.017,10,Color);
        B.Rod(Zinc,FVector(0,0,.33),FVector(0,0,.35),.019,.019,10,Ink(0xB8B8A8));
        B.Rod(Paper,FVector(0,0,.085),FVector(0,0,.17),.044,.044,12,Beer?Ink(0xBAA14A):Ink(0xE7E8DE));
    }
    auto* Mesh=Emit(B,Parent);Mesh->SetCastShadow(false);return Mesh;
}

void FAlderScenery::UpdateItems(const JPtr& State)
{
    TSet<FString> Live;
    for(const auto& V:Array(State,TEXT("drops"))){const auto D=V->AsObject();const FString Id=Str(D,TEXT("id"));Live.Add(Id);
        auto*& Mesh=LooseItems.FindOrAdd(Id);if(!Mesh)Mesh=ItemMesh(Str(D,TEXT("item")));
        const double X=Num(D,TEXT("x")),Z=Num(D,TEXT("z"));Mesh->SetRelativeLocation(FVector(-Z*100,X*100,Owner->GroundAt(-Z*100,X*100)+Num(D,TEXT("h"))*100));}
    for(auto It=LooseItems.CreateIterator();It;++It)if(!Live.Contains(It.Key())){Owned.Remove(It.Value());It.Value()->DestroyComponent();It.RemoveCurrent();}
    FString Item=Str(State,TEXT("held"));if(Num(Obj(State,TEXT("inventory")),*Item)<=0)Item.Reset();
    if(Item!=HeldType){if(HeldItem){Owned.Remove(HeldItem);HeldItem->DestroyComponent();HeldItem=nullptr;}HeldType=Item;if(!Item.IsEmpty())HeldItem=ItemMesh(Item);}
    if(HeldItem){auto* PC=Owner->GetWorld()->GetFirstPlayerController();AActor* View=PC?PC->GetViewTarget():nullptr;
        if(View){HeldItem->SetWorldLocation(View->GetActorLocation()+View->GetActorRotation().RotateVector(FVector(47,25,-40)));HeldItem->SetWorldRotation(View->GetActorRotation());}}
}

TArray<TSharedPtr<FJsonValue>> AAlderLandscape::SolidObstacles() const
{
    TArray<TSharedPtr<FJsonValue>> Out;if(!Scenery)return Out;
    for(const FVector& T:Scenery->SolidTrees){auto J=MakeShared<FJsonObject>();J->SetNumberField(TEXT("x"),T.X);J->SetNumberField(TEXT("z"),T.Y);J->SetNumberField(TEXT("radius"),T.Z);Out.Add(MakeShared<FJsonValueObject>(J));}
    return Out;
}

TSharedPtr<FJsonObject> AAlderLandscape::UseTarget(const FVector& Eye,const FVector& Direction,const JPtr& State) const
{
    JPtr Best;double Score=1e9;if(!Scenery)return Best;
    auto Candidate=[&](const FString& Id,const FString& Action,const FString& Label,const FVector& P,double Range){
        const FVector D=P-Eye;const double Dist=D.Size();if(Dist>Range||Dist<1)return;
        const double Facing=FVector::DotProduct(D/Dist,Direction);if(Facing<.88)return;
        const double Value=(1-Facing)*1800+Dist*.15;if(Value>=Score)return;Score=Value;
        Best=MakeShared<FJsonObject>();Best->SetStringField(TEXT("id"),Id);Best->SetStringField(TEXT("action"),Action);Best->SetStringField(TEXT("label"),Label);
    };
    for(const auto& V:Array(State,TEXT("vehicles"))){const auto Car=V->AsObject();const FString Id=Str(Car,TEXT("id"));const auto* Rig=Scenery->Rigs.Find(Id);if(!Rig)continue;
        const bool Driving=Str(Obj(State,TEXT("drive")),TEXT("id"))==Id;
        auto C=[&](const TCHAR* A,const TCHAR* Label,FVector P){Candidate(Id,A,Label,Rig->Root->GetComponentTransform().TransformPosition(P),Driving?190:330);};
        C(TEXT("door_fl"),Flag(Car,TEXT("door_fl"))?TEXT("Закрыть дверь"):TEXT("Открыть дверь"),FVector(20,-83,95));
        C(TEXT("door_fr"),Flag(Car,TEXT("door_fr"))?TEXT("Закрыть дверь"):TEXT("Открыть дверь"),FVector(20,83,95));
        if(!Driving&&Rig->Model==TEXT("lada")){
            C(TEXT("door_rl"),TEXT("Открыть / закрыть заднюю дверь"),FVector(-58,-80,95));
            C(TEXT("door_rr"),TEXT("Открыть / закрыть заднюю дверь"),FVector(-58,80,95));
        }
        C(TEXT("seat"),Driving?TEXT("Выйти из машины"):TEXT("Сесть за руль"),FVector(0,Rig->Model==TEXT("skyline")?35:-35,110));
        C(TEXT("trunk"),Flag(Car,TEXT("trunk"))?TEXT("Закрыть багажник"):TEXT("Открыть багажник"),FVector(-193,0,100));
        C(TEXT("hood"),Flag(Car,TEXT("hood"))?TEXT("Закрыть капот"):TEXT("Открыть капот"),FVector(174,0,90));
        if(Flag(Car,TEXT("trunk")))C(TEXT("cargo"),TEXT("Багажник: положить / взять"),FVector(-158,0,55));
        if(Driving){C(TEXT("glove"),TEXT("Открыть / закрыть бардачок"),FVector(72,Rig->Model==TEXT("skyline")?-32:32,82));
            if(Flag(Car,TEXT("glove")))C(TEXT("glovebox"),TEXT("Бардачок: положить / взять"),FVector(86,Rig->Model==TEXT("skyline")?-32:32,72));}
    }
    for(const auto& V:Array(State,TEXT("drops"))){const auto D=V->AsObject();const double X=Num(D,TEXT("x")),Z=Num(D,TEXT("z"));
        Candidate(Str(D,TEXT("id")),TEXT("pickup"),TEXT("Поднять предмет"),FVector(-Z*100,X*100,GroundAt(-Z*100,X*100)+Num(D,TEXT("h"))*100+18),300);}
    return Best;
}
