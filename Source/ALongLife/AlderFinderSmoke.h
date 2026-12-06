#pragma once
#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_MAC
#include "CoreMinimal.h"

// Enabled only for a marked Development build copy in the temporary QA layout.
namespace AlderFinderSmoke
{
    const FString& Directory();
    void Start();
}
#endif
