#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AlderLandmarkBaker.generated.h"

/** Editor-side conversion of the two stationary landmarks to cookable Static Mesh assets. */
UCLASS()
class ALDERTOOLS_API UAlderLandmarkBaker : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Alder")
    static bool BakeLandmarks();
};
