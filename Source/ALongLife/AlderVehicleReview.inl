// Deterministic rendered QA; enabled only in development, with isolated save slots.
void AAlderController::ReviewVehicle(const FString& Id)
{
    FObj Snapshot;const FVal Save=Call(TEXT("lifeSave"));
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Save->AsString()),Snapshot);
    for(const auto& V:Array(Field(Snapshot,TEXT("vehicles")))){const auto Car=AsObject(V);if(String(Car,TEXT("id"))==Id){Car->SetNumberField(TEXT("x"),124);Car->SetNumberField(TEXT("z"),70);Car->SetNumberField(TEXT("heading"),0);Car->SetNumberField(TEXT("speed"),0);}else if(String(Car,TEXT("id"))==TEXT("car-lada")){Car->SetNumberField(TEXT("x"),118);Car->SetNumberField(TEXT("z"),76);}}
    Child(Snapshot,TEXT("drive"))->SetStringField(TEXT("id"),Id);Child(Snapshot,TEXT("player"))->SetNumberField(TEXT("x"),124);Child(Snapshot,TEXT("player"))->SetNumberField(TEXT("z"),70);
    FString Raw;FJsonSerializer::Serialize(Snapshot.ToSharedRef(),TJsonWriterFactory<>::Create(&Raw));
    LoadLife(Raw);CameraVehicleId.Reset();PositionCamera(0);Landscape->Sync(State,.1f);
}
void AAlderController::ReviewTick(float Dt)
{
    Landscape->Sync(State,Dt);
    if(FScreenshotRequest::IsScreenshotRequested()||FPlatformTime::Seconds()-ReviewClock<2)return;
    ReviewClock=FPlatformTime::Seconds();
    auto Picture=[&](const TCHAR* Name){const FString Path=FPaths::ProjectSavedDir()/TEXT("VehicleReview")/Name;FScreenshotRequest::RequestScreenshot(Path,false,false,false);UE_LOG(LogTemp,Display,TEXT("FLEET_REVIEW %s camera=%s"),Name,*ExpeditionCamera->GetActorLocation().ToString());};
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
        default:UE_LOG(LogTemp,Display,TEXT("FLEET_REVIEW_COMPLETE"));bVehicleReview=false;FPlatformMisc::RequestExit(false);break;
    }
}
