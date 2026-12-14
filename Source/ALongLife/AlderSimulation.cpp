#include "AlderSimulation.h"
#include "alder_vm.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

struct FAlderSimulation::FImpl
{
    decltype(&alder_open) Open = nullptr;
    decltype(&alder_close) Close = nullptr;
    decltype(&alder_load) Load = nullptr;
    decltype(&alder_call) Invoke = nullptr;
    decltype(&alder_error) Error = nullptr;
    void *Library = nullptr;
    AlderVM *VM = nullptr;

    ~FImpl()
    {
        if (VM && Close)
            Close(VM);
        if (Library)
            FPlatformProcess::FreeDllHandle(Library);
    }
};

FAlderSimulation::FAlderSimulation() : Impl(MakeUnique<FImpl>()) {}
FAlderSimulation::~FAlderSimulation() = default;

bool FAlderSimulation::Init(FString &Error)
{
    Impl = MakeUnique<FImpl>();
#if PLATFORM_WINDOWS
    const FString LibraryPath = FPaths::ConvertRelativePathToFull(
        FPaths::ProjectDir() / TEXT("Binaries/ThirdParty/AlderRules/Win64/AlderRules.dll"));
    Impl->Library = FPlatformProcess::GetDllHandle(*LibraryPath);
    if (!Impl->Library)
    {
        Error = TEXT("Не удалось загрузить ") + LibraryPath;
        return false;
    }
    auto Symbol = [this](const TCHAR *Name) { return FPlatformProcess::GetDllExport(Impl->Library, Name); };
    Impl->Open = reinterpret_cast<decltype(Impl->Open)>(Symbol(TEXT("alder_open")));
    Impl->Close = reinterpret_cast<decltype(Impl->Close)>(Symbol(TEXT("alder_close")));
    Impl->Load = reinterpret_cast<decltype(Impl->Load)>(Symbol(TEXT("alder_load")));
    Impl->Invoke = reinterpret_cast<decltype(Impl->Invoke)>(Symbol(TEXT("alder_call")));
    Impl->Error = reinterpret_cast<decltype(Impl->Error)>(Symbol(TEXT("alder_error")));
#else
    Impl->Open = &alder_open;
    Impl->Close = &alder_close;
    Impl->Load = &alder_load;
    Impl->Invoke = &alder_call;
    Impl->Error = &alder_error;
#endif
    if (!Impl->Open || !Impl->Close || !Impl->Load || !Impl->Invoke || !Impl->Error)
    {
        Error = TEXT("Библиотека игровых правил несовместима с проектом.");
        return false;
    }
    Impl->VM = Impl->Open();
    if (!Impl->VM)
    {
        Error = TEXT("Не удалось запустить игровые правила.");
        return false;
    }
    if (!Impl->Load(Impl->VM, "global.js", "var window = globalThis;"))
    {
        Error = UTF8_TO_TCHAR(Impl->Error(Impl->VM));
        return false;
    }
    for (const TCHAR *Name : {TEXT("autos.js"), TEXT("fleet.js"), TEXT("things.js"), TEXT("pastimes.js"), TEXT("tract.js"), TEXT("yard.js"), TEXT("nature.js"), TEXT("estate.js"), TEXT("club.js"), TEXT("outing.js"), TEXT("town.js"), TEXT("workshop.js"), TEXT("leisure.js"), TEXT("boat.js"), TEXT("glass.js"), TEXT("winterlife.js"), TEXT("party.js"), TEXT("rescue.js"), TEXT("evening.js"), TEXT("sim.js"), TEXT("entry.js")})
    {
        // Scripts are authored as UTF-8. Preserve Cyrillic exactly, independent of OS locale.
        TArray<uint8> Code;
        if (!FFileHelper::LoadFileToArray(Code, *(FPaths::ProjectContentDir() / TEXT("Rules") / Name)))
        {
            Error = FString::Printf(TEXT("Отсутствует файл правил %s."), Name);
            return false;
        }
        Code.Add(0);
        if (!Impl->Load(Impl->VM, TCHAR_TO_UTF8(Name), reinterpret_cast<const char *>(Code.GetData())))
        {
            Error = UTF8_TO_TCHAR(Impl->Error(Impl->VM));
            return false;
        }
    }
    return true;
}

TSharedPtr<FJsonObject> FAlderSimulation::Call(const FString &Name, const TArray<TSharedPtr<FJsonValue>> &Args)
{
    if (!Impl->VM)
        return nullptr;
    FString Arguments;
    auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Arguments);
    if (!FJsonSerializer::Serialize(Args, Writer))
        return nullptr;
    const char *Reply = Impl->Invoke(Impl->VM, TCHAR_TO_UTF8(*Name), TCHAR_TO_UTF8(*Arguments));
    if (!Reply)
    {
        UE_LOG(LogTemp, Error, TEXT("A Long Life / %s: %s"), *Name, UTF8_TO_TCHAR(Impl->Error(Impl->VM)));
        return nullptr;
    }
    const FString Payload = UTF8_TO_TCHAR(Reply);
    TSharedPtr<FJsonObject> Envelope;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload), Envelope))
        return nullptr;
    return Envelope;
}
