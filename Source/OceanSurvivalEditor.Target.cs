using UnrealBuildTool;

public class OceanSurvivalEditorTarget : TargetRules
{
    public OceanSurvivalEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("OceanSurvival");
        ExtraModuleNames.Add("OceanSurvivalEditor");
    }
}
