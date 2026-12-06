#include "AlderGameMode.h"
#include "AlderController.h"
#include "AlderUI.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/World.h"

AAlderGameMode::AAlderGameMode()
{
    PlayerControllerClass = AAlderController::StaticClass();
    HUDClass = AAlderHUD::StaticClass();
    // The logical pawn has no engine movement or collision. The deterministic model
    // owns movement, and the controller places a separate camera on its sampled ground.
    DefaultPawnClass = APawn::StaticClass();
}

AActor* AAlderGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (AActor* Start = Super::ChoosePlayerStart_Implementation(Player)) return Start;
    // A project may start from the engine's empty Entry map. Give RestartPlayer
    // a real start even when there are no hand-placed actors.
    return GetWorld()->SpawnActor<APlayerStart>();
}
