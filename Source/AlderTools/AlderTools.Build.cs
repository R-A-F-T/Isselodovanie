using UnrealBuildTool;
using System.IO;

public class AlderTools : ModuleRules
{
    public AlderTools(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateIncludePaths.Add(Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "ALongLife")));
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "ALongLife", "UnrealEd", "ProceduralMeshComponent",
            "AssetRegistry", "MeshDescription", "StaticMeshDescription" });
    }
}
