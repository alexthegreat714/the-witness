using UnrealBuildTool;
public class Witness : ModuleRules
{
    public Witness(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (target.bBuildEditor) PrivateDependencyModuleNames.Add("RHI");
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","SlateCore"});
    }
}
