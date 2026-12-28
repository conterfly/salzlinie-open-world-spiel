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

		// Vegetation: Der Verteiler ist ein PCG-Knoten, die Spuren im Gras gehen direkt in ein Render Target.
		PublicDependencyModuleNames.Add("PCG");
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "RHI" });

		if (Target.bBuildEditor)
		{
			// Straßen entstehen nur im Editor (Modul 011), im Spiel liegen fertige Meshes in der Karte.
			PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription", "ZoneGraph" });
		}
	}
}
