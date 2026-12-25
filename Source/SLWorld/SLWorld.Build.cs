// SLWorld: Terrain, Stadt, Vegetation, Wasser und Zerstörung.

using UnrealBuildTool;

public class SLWorld : ModuleRules
{
	public SLWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// Öffentlich, weil EPhysicalSurface in SLSurfaceTypes.h vorkommt.
		PublicDependencyModuleNames.Add("PhysicsCore");
	}
}
