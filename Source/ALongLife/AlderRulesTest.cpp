#if WITH_DEV_AUTOMATION_TESTS
#include "AlderSimulation.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlderRulesBootTest, "ALongLife.Native.GameRules",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAlderRulesBootTest::RunTest(const FString& Parameters)
{
    FAlderSimulation Rules;
    FString Error;
    if (!Rules.Init(Error)) { AddError(Error); return false; }
    TSharedPtr<FJsonObject> Map = Rules.Call(TEXT("lifeStart"));
    if (!Map.IsValid()) { AddError(TEXT("Missing world")); return false; }
    const auto World = Map->GetObjectField(TEXT("value"));
    TestTrue(TEXT("Garage, bath, table and road landmarks"), World->GetArrayField(TEXT("sites")).Num() >= 18);
    for(const auto& Site:World->GetArrayField(TEXT("sites")))
        TestNotEqual(TEXT("No story collectibles in free play"),Site->AsObject()->GetStringField(TEXT("kind")),FString(TEXT("lore")));
    auto State = Rules.Call(TEXT("lifeSnapshot"))->GetObjectField(TEXT("value"))->GetObjectField(TEXT("state"));
    TestEqual(TEXT("New game starts in winter"),State->GetStringField(TEXT("season")),FString(TEXT("winter")));
    const auto& Vehicles=State->GetArrayField(TEXT("vehicles"));
    TSet<FString> VehicleIds;
    for(const auto& Vehicle:Vehicles)VehicleIds.Add(Vehicle->AsObject()->GetStringField(TEXT("id")));
    TestEqual(TEXT("Player fleet including the second Oka, barn and exchange"),Vehicles.Num(),35);
    TestEqual(TEXT("Each physical vehicle has one identifier"),VehicleIds.Num(),Vehicles.Num());
    for(const TCHAR* RequiredId:{TEXT("car-barn"),TEXT("car-ural"),TEXT("car-oka"),TEXT("car-oka-two"),TEXT("car-paz")})
        TestTrue(RequiredId,VehicleIds.Contains(FString(RequiredId)));
    TestEqual(TEXT("Normal traffic density"),State->GetArrayField(TEXT("traffic")).Num(),48);
    TestTrue(TEXT("Initial blue hour"),FMath::Abs(State->GetNumberField(TEXT("hour"))-17.7)<.001);
    const double Initial = State->GetNumberField(TEXT("elapsed"));
    TArray<TSharedPtr<FJsonValue>> Args;
    Args.Add(MakeShared<FJsonValueNumber>(1.)); Args.Add(MakeShared<FJsonValueNumber>(0.));
    Args.Add(MakeShared<FJsonValueNumber>(0.)); Args.Add(MakeShared<FJsonValueBoolean>(false));
    Args.Add(MakeShared<FJsonValueBoolean>(false));
    Args.Add(MakeShared<FJsonValueNumber>(.25));
    Rules.Call(TEXT("lifeTick"), Args);
    State = Rules.Call(TEXT("lifeSnapshot"))->GetObjectField(TEXT("value"))->GetObjectField(TEXT("state"));
    TestTrue(TEXT("Active time advances"), State->GetNumberField(TEXT("elapsed")) > Initial);
    const FString Save = Rules.Call(TEXT("lifeSave"))->GetStringField(TEXT("value"));
    const auto Resume = Rules.Call(TEXT("lifeCanContinue"), { MakeShared<FJsonValueString>(Save) });
    TestTrue(TEXT("Round-trip the current save"), Resume.IsValid() && Resume->GetBoolField(TEXT("value")));
    TestEqual(TEXT("Bridge is open in free play"),State->GetStringField(TEXT("gate")),FString(TEXT("open")));
    return true;
}
#endif
