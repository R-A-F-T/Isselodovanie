#include "AlderRadioMac.h"
#if PLATFORM_MAC
#include "Mac/MacSystemIncludes.h"
#import <AVFoundation/AVFoundation.h>
#include <atomic>

@interface AlderRadioDelegate : NSObject <AVAudioPlayerDelegate> {
@public std::atomic<bool> Done;
}
@end
@implementation AlderRadioDelegate
- (void)audioPlayerDidFinishPlaying:(AVAudioPlayer*)player successfully:(BOOL)flag { Done.store(true); }
- (void)audioPlayerDecodeErrorDidOccur:(AVAudioPlayer*)player error:(NSError*)error { Done.store(true); }
@end

namespace AlderMacRadio {
struct FPlayer { AVAudioPlayer* Audio=nil; AlderRadioDelegate* Delegate=nil; };
void* Create(){auto* P=new FPlayer;P->Delegate=[[AlderRadioDelegate alloc] init];P->Delegate->Done.store(false);return P;}
void Destroy(void*& Handle){if(!Handle)return;auto* P=static_cast<FPlayer*>(Handle);[P->Audio stop];P->Audio.delegate=nil;[P->Audio release];[P->Delegate release];delete P;Handle=nullptr;}
bool Open(void* Handle,const FString& File,float Volume){
    if(!Handle)return false;auto* P=static_cast<FPlayer*>(Handle);
    [P->Audio stop];P->Audio.delegate=nil;[P->Audio release];P->Audio=nil;P->Delegate->Done.store(false);
    @autoreleasepool {
        NSURL* URL=[NSURL fileURLWithPath:[NSString stringWithUTF8String:TCHAR_TO_UTF8(*File)]];
        NSError* Error=nil;P->Audio=[[AVAudioPlayer alloc] initWithContentsOfURL:URL error:&Error];
        if(!P->Audio)return false;P->Audio.delegate=P->Delegate;P->Audio.volume=Volume;
        return [P->Audio prepareToPlay]&&[P->Audio play];
    }
}
void SetMix(void* Handle,float Volume,float Pan){
    if(!Handle)return;
    AVAudioPlayer* Player=static_cast<FPlayer*>(Handle)->Audio;
    if(!Player)return;
    if(FMath::Abs(Player.volume-Volume)>.001f)[Player setVolume:Volume fadeDuration:.045];
    if(FMath::Abs(Player.pan-Pan)>.001f)Player.pan=FMath::Clamp(Pan,-1.f,1.f);
}
void SetPlaying(void* Handle,bool Enabled){if(!Handle)return;auto* P=static_cast<FPlayer*>(Handle);if(!P->Audio)return;if(Enabled){if(!P->Audio.playing&&!P->Delegate->Done.load())[P->Audio play];}else [P->Audio pause];}
bool IsPlaying(void* Handle){return Handle&&static_cast<FPlayer*>(Handle)->Audio.playing;}
bool Finished(void* Handle){return Handle&&static_cast<FPlayer*>(Handle)->Delegate->Done.load();}
double Position(void* Handle){return Handle?static_cast<FPlayer*>(Handle)->Audio.currentTime:0.;}
}
#endif
