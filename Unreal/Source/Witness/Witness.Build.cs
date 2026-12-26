using UnrealBuildTool;
public class Witness : ModuleRules
{
    public Witness(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {"ProceduralMeshComponent","ControlRig","Chaos","PoseSearch"});
        PrivateDefinitions.Add("WITNESS_POSE_SEARCH=1");
        PrivateDependencyModuleNames.AddRange(new[] {"RHI","RenderCore"});
        PublicDependencyModuleNames.AddRange(new[] {"Core", "AnimationCore","CoreUObject","Engine","InputCore","SlateCore"});
    }
}
