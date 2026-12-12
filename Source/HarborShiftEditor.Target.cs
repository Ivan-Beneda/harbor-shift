using UnrealBuildTool;

public class HarborShiftEditorTarget : TargetRules
{
    public HarborShiftEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("HarborShift");
    }
}
