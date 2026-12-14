using UnrealBuildTool;

public class LastLiftTarget : TargetRules
{
    public LastLiftTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("LastLift");
    }
}
