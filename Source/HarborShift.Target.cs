using UnrealBuildTool;

public class HarborShiftTarget : TargetRules
{
    public HarborShiftTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("HarborShift");
    }
}
