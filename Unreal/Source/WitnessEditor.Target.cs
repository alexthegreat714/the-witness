using UnrealBuildTool;
public class WitnessEditorTarget : TargetRules
{
    public WitnessEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Witness");
    }
}
