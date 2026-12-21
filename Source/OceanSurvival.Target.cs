using UnrealBuildTool;

public class OceanSurvivalTarget : TargetRules
{
    public OceanSurvivalTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("OceanSurvival");
    }
}
