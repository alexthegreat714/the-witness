using UnrealBuildTool;
public class WitnessLake : ModuleRules
{
    public WitnessLake(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs; bUseUnity = false;      // each mission keeps its own names
        PrivateDependencyModuleNames.AddRange(new[] {"EngineSettings","AnimationCore","PhysicsCore","Chaos","ImageCore"});
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","Inkpot"});
        PrivateDependencyModuleNames.AddRange(new[] {"RHI","RenderCore","InkPlusPlus","GeometryFramework","GeometryCore","SlateCore","Landscape","Json","AudioMixer","NonRealtimeAudioRenderer"});
    }
}
