using UnrealBuildTool;

public class ALongLifeEditorTarget : TargetRules
{
    public ALongLifeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new[] { "ALongLife", "AlderTools" });
    }
}
