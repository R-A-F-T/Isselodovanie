#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AlderLandscape.generated.h"

class FJsonObject;
class FJsonValue;
class FAlderScenery;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class UPostProcessComponent;

/** Native first-person scenery for the fictional Ontario survey district. */
UCLASS()
class ALONGLIFE_API AAlderLandscape : public AActor
{
    GENERATED_BODY()
public:
    AAlderLandscape();
    virtual ~AAlderLandscape() override;
    void Build(const TSharedPtr<FJsonObject>& World,int32 Seed);
    void Sync(const TSharedPtr<FJsonObject>& State,float Dt);
#if WITH_EDITOR
    // Used by the asset baker on a transient preview actor, including when cooked meshes already exist.
    void PrepareLandmarksForEditor();
#endif
    // UE centimetres. X is geographic north, Y is east. Includes walkable ice and bridge deck.
    float GroundAt(float X,float Y) const;
    TArray<TSharedPtr<FJsonValue>> SolidObstacles() const;
    TSharedPtr<FJsonObject> UseTarget(const FVector& Eye,const FVector& Direction,const TSharedPtr<FJsonObject>& State) const;
private:
    friend class FAlderScenery;
    TSharedPtr<FAlderScenery> Scenery;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Grade;
};
