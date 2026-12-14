using UnrealBuildTool;

public class LastLiftTarget : TargetRules
{
    public LastLiftTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("LastLift");
    }
}
