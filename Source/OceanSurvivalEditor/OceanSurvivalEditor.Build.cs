using UnrealBuildTool;
public class OceanSurvivalEditor : ModuleRules
{
    public OceanSurvivalEditor(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "MaterialEditor", "AssetRegistry",  "ImageCore", "OceanSurvival", "ToolMenus", "Slate", "SlateCore", "InputCore",
            "ControlRig", "ControlRigDeveloper", "ControlRigEditor", "RigVM", "RigVMDeveloper",
            "MeshDescription", "StaticMeshDescription", "SkeletalMeshDescription", "SkeletalMeshUtilitiesCommon", "AnimationCore",
            "Landscape", "Kismet", "BlueprintGraph", "PCG", "ProceduralMeshComponent"
        });
    }
}
