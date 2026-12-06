using UnrealBuildTool;
using System.IO;

public class ALongLife : ModuleRules
{
    public ALongLife(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "ApplicationCore", "RenderCore", "RHI", "ImageCore", "ImageWrapper", "MediaAssets", "AudioMixer" });
        if(Target.bBuildEditor) PrivateDependencyModuleNames.Add("DesktopPlatform");
        if(Target.Platform==UnrealTargetPlatform.Mac) PublicFrameworks.AddRange(new[] { "AVFoundation", "Foundation" });
        string Root = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", ".."));
        string Rules = Path.Combine(Root, "ThirdParty", "AlderRules");
        PrivateIncludePaths.Add(Path.Combine(Rules, "src"));
        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            RuntimeDependencies.Add("$(ProjectDir)/Binaries/ThirdParty/AlderRules/Win64/AlderRules.dll", StagedFileType.NonUFS);
        }
        else if (Target.Platform == UnrealTargetPlatform.Mac || Target.Platform == UnrealTargetPlatform.Linux)
        {
            string Platform = Target.Platform == UnrealTargetPlatform.Mac ? "Mac" : "Linux";
            PublicAdditionalLibraries.Add(Path.Combine(Rules, "lib", Platform, "libAlderRules.a"));
            if (Platform == "Linux") PublicSystemLibraries.AddRange(new[] { "m", "pthread" });
        }
        else
        {
            throw new BuildException("A Long Life supports desktop Windows (x64), macOS and Linux (x64).");
        }
    }
}
