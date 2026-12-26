using UnrealBuildTool;
public class WitnessLakeEditor : ModuleRules
{
    public WitnessLakeEditor(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","UnrealEd","Landscape","MeshDescription","StaticMeshDescription","SkeletalMeshDescription","RenderCore","RHI"});
    }
}
