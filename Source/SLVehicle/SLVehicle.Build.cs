// SLVehicle: Fahrphysik, Fahrzeugklassen, Schaden und Tuning.

using UnrealBuildTool;

public class SLVehicle : ModuleRules
{
	public SLVehicle(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
