#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlderVisualAssetsTest, "ALongLife.Native.VisualAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAlderVisualAssetsTest::RunTest(const FString& Parameters)
{
    auto* Art = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Alder/MenuKey.MenuKey"));
    if (TestNotNull(TEXT("Main menu texture loads"), Art))
    {
        // The editor can expose placeholder platform dimensions while compiling or under NullRHI.
        // This asset contract concerns the imported image used by the cooker.
        const FIntPoint Size = Art->GetImportedSize();
        TestTrue(TEXT("Main menu texture has valid source data"), Art->Source.IsValid());
        TestTrue(FString::Printf(TEXT("Wide, high-resolution main menu art (%d x %d)"), Size.X, Size.Y),
            Size.X >= 1280 && Size.Y >= 720 && Size.X > Size.Y);
        TestTrue(TEXT("Menu art belongs to the UI texture group"), Art->LODGroup == TEXTUREGROUP_UI);
        TestTrue(TEXT("Menu art is always resident"), Art->NeverStream);
    }
    for (const TCHAR* Name : {TEXT("Stone"),TEXT("Soil"),TEXT("Bark"),TEXT("Timber"),TEXT("Steel"),
        TEXT("Leaf"),TEXT("Water"),TEXT("Ice"),TEXT("Canvas"),TEXT("Glass"),TEXT("Foam")})
    {
        FString Path = FString::Printf(TEXT("/Game/Alder/Surfaces/M_Alder_%s.M_Alder_%s"),Name,Name);
        TestNotNull(*Path, LoadObject<UMaterialInterface>(nullptr,*Path));
    }
    for (const TCHAR* Name : {TEXT("Trestle"),TEXT("Headworks")})
    {
        FString Path = FString::Printf(TEXT("/Game/Alder/Landmarks/SM_%s.SM_%s"),Name,Name);
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,*Path);
        if (!TestNotNull(*Path,Mesh)) continue;
        TestTrue(TEXT("Stationary structure has building-scale geometry"),Mesh->GetBounds().SphereRadius > 500.f);
        TestTrue(TEXT("Material groups preserved from authored sections"), Mesh->GetStaticMaterials().Num() >= 3);
    }
    auto* Car=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Alder/Vehicles/Lada2107/SM_LadaBody.SM_LadaBody"));
    if(TestNotNull(TEXT("Imported Lada body"),Car)){
        TestTrue(TEXT("Lada is approximately 4.2 metres long"),FMath::IsNearlyEqual(Car->GetBoundingBox().GetSize().X,417.f,4.f));
        TestEqual(TEXT("Original body materials retained without steering wheel"),Car->GetStaticMaterials().Num(),34);
    }
    auto* Wheel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Alder/Vehicles/Lada2107/SM_LadaSteering.SM_LadaSteering"));
    if(TestNotNull(TEXT("Separate original steering wheel"),Wheel)){
        TestTrue(TEXT("Steering wheel diameter about 38 cm"),FMath::IsNearlyEqual(Wheel->GetBoundingBox().GetSize().Y,38.18f,1.f));
        TestEqual(TEXT("Steering material retained"),Wheel->GetStaticMaterials().Num(),1);
    }
    for(const TCHAR* Model:{TEXT("niva"),TEXT("uaz"),TEXT("bmw"),TEXT("mark2"),TEXT("priora"),TEXT("vaz2109"),TEXT("vaz2114")}){
        for(const TCHAR* Part:{TEXT("traffic"),TEXT("axle_f"),TEXT("axle_r")}){
            const FString Path=FString::Printf(TEXT("/Game/Alder/Vehicles/%s/SM_%s_%s.SM_%s_%s"),Model,Model,Part,Model,Part);
            const auto* Imported=LoadObject<UStaticMesh>(nullptr,*Path);
            if(TestNotNull(*Path,Imported)){
                TestTrue(TEXT("Traffic mesh has full geometry and paint"),Imported->GetBounds().SphereRadius>1.f&&Imported->GetStaticMaterials().Num()>0);
            }
        }
    }
    for(const TCHAR* Model:{TEXT("lada"),TEXT("skyline"),TEXT("niva"),TEXT("uaz"),TEXT("bmw"),TEXT("mark2"),TEXT("priora"),TEXT("vaz2109"),TEXT("vaz2114")}){
        for(const TCHAR* Part:{TEXT("body"),TEXT("door_fl"),TEXT("door_fr"),TEXT("hood"),TEXT("trunk"),TEXT("window_fl"),TEXT("window_fr"),TEXT("wheel_fl"),TEXT("wheel_fr"),TEXT("wheel_rl"),TEXT("wheel_rr")}){
            const FString Path=FString::Printf(TEXT("/Game/Alder/Vehicles/%s/SM_%s_%s.SM_%s_%s"),Model,Model,Part,Model,Part);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(TestNotNull(*Path,Mesh)){
                TestTrue(TEXT("Vehicle part has nonempty geometry"),Mesh->GetBounds().SphereRadius>1.f);
                TestTrue(TEXT("Vehicle part retains materials"),Mesh->GetStaticMaterials().Num()>0);
                if(FString(Part)==TEXT("body"))TestTrue(TEXT("Vehicle body is full-scale"),Mesh->GetBoundingBox().GetSize().X>350.f&&Mesh->GetBoundingBox().GetSize().X<520.f);
            }
        }
    }
    return true;
}
#endif
