using UnrealBuildTool;

public class HarborShift : ModuleRules
{
    public HarborShift(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "Json", "ProceduralMeshComponent" });

        // Both editions use the one Blender export. Package it with the game data.
        RuntimeDependencies.Add("$(ProjectDir)/Web/art/tug.glb", StagedFileType.UFS);
    }
}
