using UnrealBuildTool;

public class LastLiftEditorTarget : TargetRules
{
    public LastLiftEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("LastLift");
    }
}
