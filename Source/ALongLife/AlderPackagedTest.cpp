#if WITH_DEV_AUTOMATION_TESTS
#include "AlderController.h"
#include "AlderFinderSmoke.h"
#include "AlderGeometry.h"
#include "AlderLandscape.h"
#include "Containers/Ticker.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/Children.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

namespace
{
void FinishFinderRun(const FString& Dir, bool bPassed, const FString& Details)
{
    const FString RHI = GDynamicRHI ? FString(GDynamicRHI->GetName()) : TEXT("none");
    const FString Result = FString(bPassed ? TEXT("PASS\n") : TEXT("FAIL\n")) + RHI + TEXT("\n") + Details;
    const bool bRecorded = FFileHelper::SaveStringToFile(Result, *FPaths::Combine(Dir, TEXT("result.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExitWithStatus(false, bPassed && bRecorded ? 0 : 1);
}

TSharedPtr<SWidget> FindTaggedWidget(const TSharedRef<SWidget>& Root, FName Tag)
{
    if (Root->GetTag() == Tag) return Root;
    FChildren* Children = Root->GetChildren();
    for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
        if (auto Found = FindTaggedWidget(Children->GetChildAt(Index), Tag)) return Found;
    return nullptr;
}

// Only the game's own Slate window receives these events. The same handlers process hardware input.
void SendGameKey(FKey Key, bool bPressed)
{
    const FKeyEvent Event(Key, FModifierKeysState(), 0u, false, 0u, 0u);
    if (bPressed) FSlateApplication::Get().ProcessKeyDownEvent(Event);
    else FSlateApplication::Get().ProcessKeyUpEvent(Event);
}

class FPackagedJourney final : public IAutomationLatentCommand
{
public:
    FPackagedJourney(FAutomationTestBase* InTest, FString InDir) : Test(InTest), Directory(MoveTemp(InDir)) {}

    virtual bool Update() override
    {
        if (FPlatformTime::Seconds() > Deadline) return Fail(TEXT("Timed out waiting for stage ") + FString::FromInt(static_cast<int32>(Step)));
        UGameViewportClient* Viewport = GEngine ? GEngine->GameViewport.Get() : nullptr;
        UWorld* World = Viewport ? Viewport->GetWorld() : nullptr;
        auto* Controller = World ? Cast<AAlderController>(World->GetFirstPlayerController()) : nullptr;
        const TSharedPtr<SWindow> Window = Viewport ? Viewport->GetWindow() : nullptr;
        if (!Controller || !Window || !FSlateApplication::IsInitialized()) return false;
        if (!Controller->ErrorText.IsEmpty()) return Fail(Controller->ErrorText);
        if (!Controller->bRulesReady) return false;
        if (!PendingImage.IsEmpty())
        {
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*PendingImage) <= 0) return false;
            PendingImage.Reset();
        }

        switch (Step)
        {
        case EStep::Title:
        {
            const auto Enter = FindTaggedWidget(Window.ToSharedRef(), TEXT("AlderEnterValley"));
            if (!Enter || !Enter->IsEnabled() || Enter->GetCachedGeometry().GetLocalSize().X <= 1.) return false;
            if (Controller->Panel != TEXT("Title") || Controller->bPlayingSession) return Fail(TEXT("Expected title screen"));
            TakePicture(TEXT("title.png"), true);
            Next(EStep::Enter);
            break;
        }
        case EStep::Enter:
        {
            const auto Enter = FindTaggedWidget(Window.ToSharedRef(), TEXT("AlderEnterValley"));
            if (!Enter) return Fail(TEXT("Title action disappeared"));
            FSlateApplication::Get().SetKeyboardFocus(Enter, EFocusCause::SetDirectly);
            SendGameKey(EKeys::Enter, true);
            SendGameKey(EKeys::Enter, false);
            Next(EStep::Walk);
            break;
        }
        case EStep::Walk:
            if (!Controller->bPlayingSession || Controller->Panel != TEXT("Play")) return false;
            if (!Controller->bCanResume) return Fail(TEXT("Fresh game could not save to its own test slot"));
            if (AActor* View = Controller->GetViewTarget()) StartLocation = View->GetActorLocation();
            else return Fail(TEXT("No gameplay camera"));
            SendGameKey(EKeys::W, true);
            Next(EStep::Field);
            break;
        case EStep::Field:
        {
            auto* View = Controller->GetViewTarget();
            if (!View || FVector::Dist2D(StartLocation, View->GetActorLocation()) < 80.) return false;
            SendGameKey(EKeys::W, false);
            TakePicture(TEXT("valley.png"), false);
            Next(EStep::OpenInventory);
            break;
        }
        case EStep::OpenInventory:
            SendGameKey(EKeys::I, true);
            // Release on the following frame so the viewport processes UE's pressed binding.
            Next(EStep::Inventory);
            break;
        case EStep::Inventory:
            if (Controller->Panel != TEXT("Bag") || !FindTaggedWidget(Window.ToSharedRef(), TEXT("AlderInventory"))) return false;
            SendGameKey(EKeys::I, false);
            if (!Controller->State || Controller->State->GetArrayField(TEXT("bag")).IsEmpty()) return Fail(TEXT("Starter inventory missing from packaged rules"));
            TakePicture(TEXT("inventory.png"), true);
            Next(EStep::BridgeView);
            break;
        case EStep::BridgeView:
        {
            auto* Land = Cast<AAlderLandscape>(UGameplayStatics::GetActorOfClass(World, AAlderLandscape::StaticClass()));
            AActor* Camera = Controller->GetViewTarget();
            if (!Land || !Camera || Controller->Panel != TEXT("Bag"))
                return Fail(TEXT("Cannot place the bridge camera with the simulation paused"));
            // Same map conversion and standing eye height as the walking controller.
            FVector Eye = AlderGeo::Unreal(FVector(26., -22., 0.)) * 100.;
            Eye.Z = Land->GroundAt(Eye.X, Eye.Y) + 167.;
            const FVector Target = AlderGeo::Unreal(FVector(39., -40., 3.6)) * 100.;
            CaptureCamera = Camera;
            PreviousView = Camera->GetActorTransform();
            Camera->SetActorLocationAndRotation(Eye, (Target - Eye).Rotation());
            CaptureFrame = GFrameCounter + 8;
            Next(EStep::BridgeFrame);
            break;
        }
        case EStep::BridgeFrame:
            if (GFrameCounter < CaptureFrame) return false;
            TakePicture(TEXT("trestle.png"), false);
            Next(EStep::Done);
            break;
        case EStep::Done:
            RestoreView();
            UE_LOG(LogTemp, Display, TEXT("ALDER_PACKAGED_SMOKE_PASS: title, new session, local save, movement, inventory, bridge, four rendered frames"));
            if (!Test) FinishFinderRun(Directory, true, TEXT("title, new game, local save, movement, inventory, bridge, four rendered frames"));
            return true;
        }
        return false;
    }

private:
    enum class EStep { Title, Enter, Walk, Field, OpenInventory, Inventory, BridgeView, BridgeFrame, Done };
    FAutomationTestBase* Test;
    FString Directory, PendingImage;
    FVector StartLocation = FVector::ZeroVector;
    TWeakObjectPtr<AActor> CaptureCamera;
    FTransform PreviousView;
    uint64 CaptureFrame = 0;
    EStep Step = EStep::Title;
    double Deadline = FPlatformTime::Seconds() + 120.;

    void Next(EStep NextStep) { Step = NextStep; Deadline = FPlatformTime::Seconds() + 120.; }
    void RestoreView()
    {
        if (AActor* Camera = CaptureCamera.Get()) Camera->SetActorTransform(PreviousView);
        CaptureCamera.Reset();
    }
    void TakePicture(const TCHAR* Filename, bool bShowUI)
    {
        PendingImage = FPaths::Combine(Directory, Filename);
        FScreenshotRequest::RequestScreenshot(PendingImage, bShowUI, false, false);
    }
    bool Fail(const FString& Reason)
    {
        RestoreView();
        if (Test) Test->AddError(TEXT("ALDER_PACKAGED_SMOKE_FAIL: ") + Reason);
        else FinishFinderRun(Directory, false, Reason);
        return true;
    }
};
}

#if PLATFORM_MAC
const FString& AlderFinderSmoke::Directory()
{
    // A one-shot marker beside a copy of the signed .app, never in the deliverable.
    // It carries only a protocol identifier; no commands or paths are accepted.
    static const FString Dir = []() -> FString
    {
        if (!FPlatformProperties::RequiresCookedData()) return {};
        FString Item = FPaths::ConvertRelativePathToFull(FPlatformProcess::ExecutablePath());
        while (!Item.IsEmpty())
        {
            const FString Parent = FPaths::GetPath(Item);
            if (Parent == Item) break;
            if (Item.EndsWith(TEXT(".app")) && FPaths::GetCleanFilename(Parent) == TEXT("Player"))
            {
                const FString Run = FPaths::GetPath(Parent);
                if (!FPaths::GetCleanFilename(Run).StartsWith(TEXT("AlderPlaytest-"))) return {};
                const FString Request = FPaths::Combine(Run, TEXT("AlderSmoke.request"));
                FString Protocol;
                if (FFileHelper::LoadFileToString(Protocol, *Request) &&
                    Protocol.TrimStartAndEnd() == TEXT("ALongLife.Packaged.PlayerJourney/1") &&
                    IFileManager::Get().Move(*FPaths::Combine(Run, TEXT("AlderSmoke.running")), *Request, false))
                    return Run;
                return {};
            }
            Item = Parent;
        }
        return {};
    }();
    return Dir;
}

void AlderFinderSmoke::Start()
{
    const FString& Dir = Directory();
    static bool bStarted = false;
    if (Dir.IsEmpty() || bStarted) return;
    bStarted = true;
    if (!GDynamicRHI || FCString::Stristr(GDynamicRHI->GetName(), TEXT("Null")))
    {
        FinishFinderRun(Dir, false, TEXT("No graphics device"));
        return;
    }
    const auto Journey = MakeShared<FPackagedJourney>(nullptr, Dir);
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Journey](float)
    {
        return !Journey->Update();
    }));
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlderPackagedTest, "ALongLife.Packaged.PlayerJourney",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FAlderPackagedTest::RunTest(const FString& Parameters)
{
    FString Dir;
    if (!FPlatformProperties::RequiresCookedData() || !FParse::Param(FCommandLine::Get(), TEXT("AlderPackagedSmoke")) ||
        !FParse::Value(FCommandLine::Get(), TEXT("AlderSmokeDir="), Dir) || FPaths::IsRelative(Dir) ||
        !IFileManager::Get().DirectoryExists(*Dir))
    {
        AddError(TEXT("ALDER_PACKAGED_SMOKE_FAIL: run from a packaged Development player with an isolated report directory"));
        return false;
    }
    if (!GDynamicRHI || FCString::Stristr(GDynamicRHI->GetName(), TEXT("Null")))
    {
        AddError(TEXT("ALDER_PACKAGED_SMOKE_FAIL: a hardware rendering interface is required"));
        return false;
    }
    AddInfo(FString::Printf(TEXT("Hardware RHI: %s"), GDynamicRHI->GetName()));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FPackagedJourney>(this, MoveTemp(Dir)));
    return true;
}
#endif
