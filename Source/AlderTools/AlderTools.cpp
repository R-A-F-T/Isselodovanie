#include "Modules/ModuleManager.h"

#if PLATFORM_MAC
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <cstdio>
#include <unistd.h>

namespace
{
// A GUI-launched import commandlet can inherit invalid streams from its launcher.
// Embedded CPython inspects their FILE handles before loading any project scripts.
bool ReopenImportStream(FILE* Stream, int ExpectedFD, const char* Mode)
{
    FILE* Reopened = std::freopen("/dev/null", Mode, Stream);
    if (!Reopened) return false;
    const int ActualFD = fileno(Reopened);
    return ActualFD >= 0 && (ActualFD == ExpectedFD || dup2(ActualFD, ExpectedFD) == ExpectedFD);
}
}
#endif

class FAlderToolsModule : public FDefaultModuleImpl
{
public:
    virtual void StartupModule() override
    {
#if PLATFORM_MAC
        FString Commandlet;
        if (!FParse::Value(FCommandLine::Get(), TEXT("run="), Commandlet) ||
            !Commandlet.Equals(TEXT("pythonscript"), ESearchCase::IgnoreCase)) return;

        // The editor's regular file logger (-abslog, or its default log) remains available.
        const bool bIn = ReopenImportStream(stdin, STDIN_FILENO, "r");
        const bool bOut = ReopenImportStream(stdout, STDOUT_FILENO, "w");
        const bool bErr = ReopenImportStream(stderr, STDERR_FILENO, "w");
        if (bIn && bOut && bErr)
        {
            UE_LOG(LogTemp, Display, TEXT("AlderTools: Python import commandlet standard streams initialized."));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("AlderTools: failed to initialize Python import streams (%d/%d/%d)."), bIn, bOut, bErr);
        }
#endif
    }
};

IMPLEMENT_MODULE(FAlderToolsModule, AlderTools)
