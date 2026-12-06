#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AlderGameMode.generated.h"

UCLASS()
class ALONGLIFE_API AAlderGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAlderGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
