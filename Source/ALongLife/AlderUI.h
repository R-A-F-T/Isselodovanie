#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AlderUI.generated.h"

namespace AlderUI { class SAlderShell; }
class UGameViewportClient;
class UTexture2D;

// Native desktop interface. The HUD only reads the simulation; mutations go to the controller.
UCLASS()
class ALONGLIFE_API AAlderHUD : public AHUD
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> MenuArt;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<AlderUI::SAlderShell> Shell;
};
