// Deterministic rendered QA; enabled only in development, with isolated save slots.
void AAlderController::ReviewVehicle(const FString& Id)
{
    FObj Snapshot;
    const FVal Save=Call(TEXT("lifeSave"));
    if(!Save || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Save->AsString()),Snapshot)){
        FPlatformMisc::RequestExitWithStatus(false,1);return;
    }
    // Restore every other model at its own default parking spot.
    TArray<FVal> Demonstration;
    for(const auto& V:Array(Field(Snapshot,TEXT("vehicles")))){
        const auto Car=AsObject(V);
        if(String(Car,TEXT("id"))!=Id)continue;
        Car->SetNumberField(TEXT("x"),124.);Car->SetNumberField(TEXT("z"),70.);
        Car->SetNumberField(TEXT("heading"),0.);Car->SetNumberField(TEXT("speed"),0.);
        Demonstration.Add(V);
    }
    Snapshot->SetArrayField(TEXT("vehicles"),Demonstration);
    Child(Snapshot,TEXT("drive"))->SetStringField(TEXT("id"),Id);Child(Snapshot,TEXT("player"))->SetNumberField(TEXT("x"),124);Child(Snapshot,TEXT("player"))->SetNumberField(TEXT("z"),70);
    FString Raw;FJsonSerializer::Serialize(Snapshot.ToSharedRef(),TJsonWriterFactory<>::Create(&Raw));
    LoadLife(Raw);CameraVehicleId.Reset();PositionCamera(0);Landscape->Sync(State,.1f);
}
void AAlderController::ReviewTick(float Dt)
{
    Landscape->Sync(State,Dt);
    // Use regular scene ticks and the engine's deferred GC. Switch back to
    // rain after unused palette entries have had a chance to be collected.
    if(ReviewStage>=22&&ReviewStage<52&&!FScreenshotRequest::IsScreenshotRequested()){
        const TCHAR* Fronts[]={TEXT("clear"),TEXT("rain"),TEXT("storm"),TEXT("fog"),TEXT("snow")};
        const int32 Index=ReviewStage++-22;
        if(!Index){
            if(!Bool(Perform(TEXT("interact"),TEXT("tennis-quit")),TEXT("ok"))){
                FPlatformMisc::RequestExitWithStatus(false,1);return;
            }
            ReviewVehicle(TEXT("car-lada"));
        }
        const TCHAR* Front=Fronts[Index%5];
        const auto Answer=AsObject(Call(TEXT("lifeAction"),{Str(TEXT("setting")),Str(Front)}));
        if(!Bool(Answer,TEXT("ok"))||!Refresh()||String(State,TEXT("weather"))!=Front){
            UE_LOG(LogTemp,Error,TEXT("FLEET_REVIEW_WEATHER_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false,1);return;
        }
        Landscape->Sync(State,0.f);
        if(Index%5==0&&GEngine)GEngine->ForceGarbageCollection(true);
        ReviewClock=FPlatformTime::Seconds();
        return;
    }
    if(FScreenshotRequest::IsScreenshotRequested()||FPlatformTime::Seconds()-ReviewClock<2)return;
    ReviewClock=FPlatformTime::Seconds();
    auto Picture=[&](const TCHAR* Name){const FString Path=FPaths::ProjectSavedDir()/TEXT("VehicleReview")/Name;FScreenshotRequest::RequestScreenshot(Path,false,false,false);UE_LOG(LogTemp,Display,TEXT("FLEET_REVIEW %s camera=%s"),Name,*ExpeditionCamera->GetActorLocation().ToString());};
    auto InterfaceShot=[&](const TCHAR* Name){
        const FString Path=FPaths::ProjectSavedDir()/TEXT("VehicleReview")/Name;
        FScreenshotRequest::RequestScreenshot(Path,true,false,false);
        UE_LOG(LogTemp,Display,TEXT("FLEET_REVIEW %s"),Name);
    };
    // Route the activity scenes through the same save loader, proximity tests
    // and interaction handlers as a regular game. Fail if a control stopped working.
    auto WalkTo=[this](double X,double Z,double Yaw,double ViewPitch){
        FObj Snapshot;
        const FVal Save=Call(TEXT("lifeSave"));
        if(!Save || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Save->AsString()),Snapshot))return false;
        Child(Snapshot,TEXT("drive"))->SetStringField(TEXT("id"),TEXT(""));
        const auto Person=Child(Snapshot,TEXT("player"));
        Person->SetNumberField(TEXT("x"),X);
        Person->SetNumberField(TEXT("z"),Z);
        Person->SetNumberField(TEXT("heading"),Yaw);
        FString Raw;
        FJsonSerializer::Serialize(Snapshot.ToSharedRef(),TJsonWriterFactory<>::Create(&Raw));
        if(!LoadLife(Raw))return false;
        Heading=Yaw;Pitch=ViewPitch;
        PositionCamera(0);
        Landscape->Sync(State,.1f);
        return true;
    };
    auto Check=[](bool bOK){
        if(!bOK){
            UE_LOG(LogTemp,Error,TEXT("FLEET_REVIEW_INTERACTION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
    };
    if(ReviewStage>=81&&ReviewStage<97){
        static const TCHAR* Models[]={TEXT("niva"),TEXT("uaz"),TEXT("vaz2109"),TEXT("vaz2114"),
            TEXT("priora"),TEXT("bmw"),TEXT("mark2"),TEXT("tractor")};
        const int32 FrameIndex=ReviewStage++-81;
        const FString ModelName=Models[FrameIndex/2];
        if(FrameIndex%2==0){
            if(FrameIndex==0){
                Check(Bool(Perform(TEXT("setting"),TEXT("summer")),TEXT("ok")));
                Check(Bool(Perform(TEXT("setting"),TEXT("day")),TEXT("ok")));
            }
            ReviewVehicle(FString(TEXT("car-"))+ModelName);
            VehicleCameraKey();
        }else Picture(*FString::Printf(TEXT("%02d-%s-exterior.png"),27+FrameIndex/2,*ModelName));
        return;
    }
    switch(ReviewStage++){
        case 0:Picture(TEXT("01-lada-cockpit.png"));break;
        case 1:Call(TEXT("lifeTick"),{Num(0),Num(1),Num(0),Flag(false),Flag(false),Num(.25)});Refresh();Landscape->Sync(State,.1f);Picture(TEXT("02-lada-steering.png"));break;
        case 2:VehicleCameraKey();DirectVehicle(TEXT("car-lada"),TEXT("door_fl"));DirectVehicle(TEXT("car-lada"),TEXT("trunk"));DirectVehicle(TEXT("car-lada"),TEXT("lights"));break;
        case 3:Picture(TEXT("03-lada-exterior.png"));break;
        case 4:ReviewVehicle(TEXT("car-skyline"));break;
        case 5:Picture(TEXT("04-skyline-cockpit.png"));break;
        case 6:VehicleCameraKey();DirectVehicle(TEXT("car-skyline"),TEXT("door_fr"));DirectVehicle(TEXT("car-skyline"),TEXT("trunk"));break;
        case 7:Picture(TEXT("05-skyline-exterior.png"));break;
        case 8:{const FVector Look(-10500,6500,Landscape->GroundAt(-10500,6500)+1000);const FVector Eye(-12800,6700,Landscape->GroundAt(-12800,6700)+1400);ExpeditionCamera->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());break;}
        case 9:Picture(TEXT("06-road-monument.png"));break;
        case 10: ReviewVehicle(TEXT("car-niva"));break;
        case 11: Picture(TEXT("07-niva-cockpit.png"));break;
        case 12: ReviewVehicle(TEXT("car-uaz"));break;
        case 13: Picture(TEXT("08-uaz-cockpit.png"));break;
        case 14: Check(WalkTo(0.,73.,.55,-71.));break;
        case 15: Picture(TEXT("09-first-person.png"));break;
        case 16:
            ItemAction(TEXT("pickup"),TEXT("spawn-smokes"));
            ItemAction(TEXT("use"));
            Pitch=-15.;
            for(int32 I=0;I<5;I++)Call(TEXT("lifeTick"),{Num(0),Num(0),Num(.55),Flag(false),Flag(false),Num(.2)});
            Refresh();PositionCamera(0);
            Check(Bool(Child(State,TEXT("smoke")),TEXT("lit")));
            break;
        case 17: Picture(TEXT("10-smoke.png"));break;
        case 18:
            ItemAction(TEXT("stub"));
            Check(WalkTo(103.,-99.,PI/2.,-12.)&&Bool(Perform(TEXT("interact"),TEXT("steam")),TEXT("ok"))
                &&Bool(Perform(TEXT("interact"),TEXT("bath-sit")),TEXT("ok")));
            break;
        case 19: Picture(TEXT("11-steam.png"));break;
        case 20:
            Check(Bool(Perform(TEXT("interact"),TEXT("bath-up")),TEXT("ok"))&&WalkTo(76.,-96.,PI/2.,-12.)
                &&Bool(Perform(TEXT("interact"),TEXT("tennis-short")),TEXT("ok"))&&AtTable());
            break;
        case 21: Picture(TEXT("12-table.png"));break;
        case 52: Check(Bool(Perform(TEXT("setting"),TEXT("rain")),TEXT("ok")));break;
        case 53: Picture(TEXT("13-rain.png"));break;
        case 54: VehicleCameraKey();Check(Bool(Perform(TEXT("setting"),TEXT("storm")),TEXT("ok")));break;
        case 55: Picture(TEXT("14-storm.png"));break;
        case 56:
            Check(WalkTo(103.,-94.5,0.,-9.)&&Bool(Perform(TEXT("setting"),TEXT("snow")),TEXT("ok")));
            break;
        case 57: Picture(TEXT("15-bath-yard.png"));break;
        case 58: Check(Bool(Perform(TEXT("setting"),TEXT("clear")),TEXT("ok")));break;
        case 59:
            Check(WalkTo(0.,73.,.55,-25.));
            ItemAction(TEXT("pickup"),TEXT("spawn-crate"));
            BeginUse();EndUse();
            Check(String(State,TEXT("held"))==TEXT("okhota"));
            BeginUse();EndUse();
            Check(Bool(Child(State,TEXT("hand")),TEXT("open")));
            BeginUse();EndUse();
            Check(Number(Child(State,TEXT("hand")),TEXT("left"))==3.);
            OpenPanel(TEXT("Bag"));break;
        case 60: InterfaceShot(TEXT("16-bag.png"));break;
        case 61: OpenPanel(TEXT("Map"));break;
        case 62: InterfaceShot(TEXT("17-atlas.png"));break;
        case 63: OpenPanel(TEXT("Play"));ActionsKey();break;
        case 64: InterfaceShot(TEXT("18-actions.png"));break;
        case 65: OpenPanel(TEXT("Play"));Check(WalkTo(150.,-63.,.4,-12.));break;
        case 66: InterfaceShot(TEXT("19-market.png"));break;
        case 67: Check(WalkTo(24.,-116.,0.,-8.));break;
        case 68: Picture(TEXT("20-club.png"));break;
        case 69:
            Check(Bool(Perform(TEXT("setting"),TEXT("snow")),TEXT("ok"))&&WalkTo(-19.,71.,0.,-7.));
            Check(Bool(Perform(TEXT("interact"),TEXT("town-take-shawarma")),TEXT("ok")));
            break;
        case 70: InterfaceShot(TEXT("21-kiosk.png"));break;
        case 71: ItemAction(TEXT("use"));Check(Number(Child(State,TEXT("hand")),TEXT("left"))==2.);OpenPanel(TEXT("Bag"));break;
        case 72: InterfaceShot(TEXT("22-bite.png"));break;
        case 73: OpenPanel(TEXT("Play"));ItemAction(TEXT("stash"));Check(WalkTo(39.,71.,PI/2.,-28.));break;
        case 74: InterfaceShot(TEXT("23-rink.png"));break;
        case 75: Check(WalkTo(706.,873.,PI,-10.));break;
        case 76: Picture(TEXT("24-lake.png"));break;
        case 77: Check(WalkTo(165.,-63.,.34,-5.));break;
        case 78: Picture(TEXT("25-crossing.png"));break;
        case 79: ReviewVehicle(TEXT("car-lada"));Check(Bool(Perform(TEXT("setting"),TEXT("blizzard")),TEXT("ok")));break;
        case 80: InterfaceShot(TEXT("26-blizzard.png"));break;
        default:UE_LOG(LogTemp,Display,TEXT("FLEET_REVIEW_COMPLETE"));bVehicleReview=false;FPlatformMisc::RequestExit(false);break;
    }
}
