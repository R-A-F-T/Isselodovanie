#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_MAC
#include "AlderRadioMac.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/PlatformTime.h"

class FAlderWaitRadio final : public IAutomationLatentCommand {
    FAutomationTestBase* Test;void* Handle;double Started;
public:
    FAlderWaitRadio(FAutomationTestBase* InTest,void* InHandle):Test(InTest),Handle(InHandle),Started(FPlatformTime::Seconds()){}
    bool Update() override {
        if(AlderMacRadio::IsPlaying(Handle)&&AlderMacRadio::Position(Handle)>.15){Test->TestTrue(TEXT("Local MP3 playback clock advances"),true);AlderMacRadio::Destroy(Handle);return true;}
        if(FPlatformTime::Seconds()-Started>10){Test->AddError(TEXT("Local MP3 playback stalled"));AlderMacRadio::Destroy(Handle);return true;}
        return false;
    }
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlderRadioTest,"ALongLife.Native.Radio",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAlderRadioTest::RunTest(const FString& Parameters){
    void* Handle=AlderMacRadio::Create();
    if(!TestTrue(TEXT("Native Mac player opens user-supplied MP3"),AlderMacRadio::Open(Handle,FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Resources/Audio/V8Engine.mp3")),.01f))){AlderMacRadio::Destroy(Handle);return false;}
    ADD_LATENT_AUTOMATION_COMMAND(FAlderWaitRadio(this,Handle));return true;
}
#endif
