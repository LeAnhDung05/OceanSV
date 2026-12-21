using UnrealBuildTool;

public class OceanSurvival : ModuleRules
{
    public OceanSurvival(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        PrivateDependencyModuleNames.AddRange(new[] {"SlateCore","RenderCore","RHI","Renderer"});
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "ControlRig", "RigVM", "PCG"
        });
    }
}
