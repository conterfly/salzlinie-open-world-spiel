// SLTests: Tests aller Module, nicht im Shipping-Build.

using UnrealBuildTool;

public class SLTests : ModuleRules
{
	public SLTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLTests darf alle SL-Module kennen (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "FunctionalTesting", "SLCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "PhysicsCore", "SLCharacter", "SLRender", "SLVehicle", "SLWorld" });

		// Grafikspeicher bei Messfahrten, Klassen des Geländes im Kartentest
		PrivateDependencyModuleNames.AddRange(new string[] { "Landscape", "RHI" });

		// Vegetation: Graphen prüfen
		PrivateDependencyModuleNames.Add("PCG");

		// IPluginManager für den Plugin-Test
		PrivateDependencyModuleNames.Add("Projects");

		// Kartentest und Datentests brauchen den Editor. Im Spielziel entfallen diese Abhängigkeiten.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "DataValidation", "SLEditor", "UnrealEd" });
		}
	}
}
