#pragma once
#include "CoreMinimal.h"
#if PLATFORM_MAC
namespace AlderMacRadio {
    void* Create();
    void Destroy(void*& Handle);
    bool Open(void* Handle,const FString& File,float Volume);
    void SetPlaying(void* Handle,bool Enabled);
    bool IsPlaying(void* Handle);
    bool Finished(void* Handle);
    double Position(void* Handle);
}
#endif
