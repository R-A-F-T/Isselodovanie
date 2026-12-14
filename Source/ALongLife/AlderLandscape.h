#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AlderLandscape.generated.h"

class UMaterialInstanceDynamic;
class UMediaPlayer;
class UMediaTexture;
class UMediaSoundComponent;
class UFileMediaSource;
class FJsonObject;
class FJsonValue;
class FAlderScenery;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class UPostProcessComponent;

/** Native first-person scenery for the South Ural road district. */
UCLASS()
class ALONGLIFE_API AAlderLandscape : public AActor
{
    GENERATED_BODY()
public:
    AAlderLandscape();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual ~AAlderLandscape() override;
    void SetIndieLook(bool bEnabled);
    void Build(const TSharedPtr<FJsonObject>& World,int32 Seed);
    void Sync(const TSharedPtr<FJsonObject>& State,float Dt);
#if WITH_EDITOR
    // Used by the asset baker on a transient preview actor, including when cooked meshes already exist.
    void PrepareLandmarksForEditor();
#endif
    // UE centimetres. X is geographic north, Y is east. Includes walkable ice and bridge deck.
    FVector SeatPosition(const FString& Model,bool Boot,bool Passenger) const;
    float GroundAt(float X,float Y) const;
    TArray<TSharedPtr<FJsonValue>> SolidObstacles() const;
    TSharedPtr<FJsonObject> UseTarget(const FVector& Eye,const FVector& Direction,const TSharedPtr<FJsonObject>& State,TArray<FVector>* Markers=nullptr) const;
private:
    friend class FAlderScenery;
    bool bIndieLook=true, bLookApplied=false, bSkyProbe=false;
    UPROPERTY(Transient) TObjectPtr<UMediaPlayer> EstatePlayer;
    UPROPERTY(Transient) TObjectPtr<UMediaTexture> EstateVideo;
    UPROPERTY(Transient) TObjectPtr<UFileMediaSource> EstateSource;
    UPROPERTY(Transient) TObjectPtr<UMediaSoundComponent> EstateAudio;
    // FAlderScenery itself is not a UObject. Keep even the currently unused
    // palette entries alive across GC until the next complete scene rebuild.
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> RuntimeMaterials;
    TSharedPtr<FAlderScenery> Scenery;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Grade;
};
