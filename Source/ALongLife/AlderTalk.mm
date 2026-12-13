#include "AlderTalk.h"
#if PLATFORM_MAC
#include "Mac/MacSystemIncludes.h"
#import <AVFoundation/AVFoundation.h>
#include <atomic>
#include <memory>

namespace AlderTalk {
    // Single audio producer, one game thread consumer. No files or background
    // recording. Overflow drops samples rather than growing the queue.
    struct FCaptureRing {
        std::atomic<uint32> Write{0},Read{0};
        uint8 Data[4096]{};
        double Phase=0.,Sum=0.;
        int32 Count=0;
        void Push(AVAudioPCMBuffer* Buffer){
            const auto* Channels=Buffer.floatChannelData;
            const double Rate=Buffer.format.sampleRate;
            if(!Channels||!Channels[0]||Rate<12000.)return;
            uint32 W=Write.load(std::memory_order_relaxed);
            const uint32 R=Read.load(std::memory_order_acquire);
            for(AVAudioFrameCount I=0;I<Buffer.frameLength;++I){
                const float Value=Channels[0][I*Buffer.stride];
                Sum+=FMath::IsFinite(Value)?Value:0.f;
                ++Count;
                Phase+=12000.;
                if(Phase<Rate)continue;
                Phase-=Rate;
                if(W-R<4096)Data[W++&4095]=uint8(FMath::Clamp(128.+Sum*195./Count,0.,255.));
                Sum=0.;Count=0;
            }
            Write.store(W,std::memory_order_release);
        }
    };
    struct FSession {
        AVAudioEngine* Engine=nil;
        std::shared_ptr<FCaptureRing> Ring=std::make_shared<FCaptureRing>();
    };
    void Stop(void*& Session){
        auto* S=static_cast<FSession*>(Session);
        if(!S)return;
        Session=nullptr;
        [S->Engine.inputNode removeTapOnBus:0];
        [S->Engine stop];[S->Engine release];delete S;
    }
    FString Start(void*& Session){
        if(Session)return FString();
        @autoreleasepool {
            NSString* Usage=[[NSBundle mainBundle] objectForInfoDictionaryKey:@"NSMicrophoneUsageDescription"];
            if(!Usage.length)return TEXT("Микрофон недоступен в этом приложении. Используйте сборку Mac с разрешением на микрофон.");
            const auto Auth=[AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
            if(Auth==AVAuthorizationStatusNotDetermined){
                [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL Granted){(void)Granted;}];
                return TEXT("После разрешения микрофона повторно зажмите U.");
            }
            if(Auth!=AVAuthorizationStatusAuthorized)return TEXT("Для голоса разрешите микрофон в настройках macOS.");
            AVAudioEngine* Engine=[[AVAudioEngine alloc] init];
            AVAudioInputNode* Input=Engine.inputNode;
            AVAudioFormat* Format=[Input outputFormatForBus:0];
            if(!Format.channelCount||Format.sampleRate<12000.||Format.commonFormat!=AVAudioPCMFormatFloat32){
                [Engine release];return TEXT("Микрофон с подходящим форматом недоступен.");
            }
            auto* S=new FSession;
            S->Engine=Engine;
            const auto Ring=S->Ring;
            [Input installTapOnBus:0 bufferSize:1024 format:Format block:^(AVAudioPCMBuffer* Buffer,AVAudioTime* When){
                (void)When; Ring->Push(Buffer);
            }];
            Session=S;
            NSError* Error=nil;
            if(![Engine startAndReturnError:&Error]){
                Stop(Session);return TEXT("Не удалось включить микрофон.");
            }
            return FString();
        }
    }
    bool Read(void* Session,TArray<uint8>& Packet){
        if(!Session)return false;
        auto& B=*static_cast<FSession*>(Session)->Ring;
        uint32 R=B.Read.load(std::memory_order_relaxed),W=B.Write.load(std::memory_order_acquire);
        if(W-R<360)return false;
        if(W-R>2160)R=W-720;
        Packet.SetNumUninitialized(360);
        for(auto& Byte:Packet)Byte=B.Data[R++&4095];
        B.Read.store(R,std::memory_order_release);
        return true;
    }
}
#endif
