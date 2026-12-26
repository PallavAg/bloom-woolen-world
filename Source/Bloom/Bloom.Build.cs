using UnrealBuildTool;
public class Bloom : ModuleRules
{
    public Bloom(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AudioMixer", "ProceduralMeshComponent", "ImageWrapper", "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });
    }
}
