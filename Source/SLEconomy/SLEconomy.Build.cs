// SLEconomy: Geld, Läden, Immobilien und Preise.

using UnrealBuildTool;

public class SLEconomy : ModuleRules
{
	public SLEconomy(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
