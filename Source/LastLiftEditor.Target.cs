using UnrealBuildTool;

public class LastLiftEditorTarget : TargetRules
{
    public LastLiftEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("LastLift");
    }
}
