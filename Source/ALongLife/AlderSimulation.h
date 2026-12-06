#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

// One game-thread-owned VM per controller. It only receives packaged rule files and typed input.
class FAlderSimulation
{
public:
    FAlderSimulation();
    ~FAlderSimulation();
    FAlderSimulation(const FAlderSimulation&) = delete;
    FAlderSimulation& operator=(const FAlderSimulation&) = delete;
    bool Init(FString& Error);
    TSharedPtr<FJsonObject> Call(const FString& Name, const TArray<TSharedPtr<FJsonValue>>& Args = {});
private:
    struct FImpl;
    TUniquePtr<FImpl> Impl;
};
