#pragma once
#include "CoreMinimal.h"
#if PLATFORM_MAC
namespace AlderTalk {
    FString Start(void*& Session);
    bool Read(void* Session,TArray<uint8>& Packet);
    void Stop(void*& Session);
}
#endif
