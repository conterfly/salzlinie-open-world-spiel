// SLTests: Tests aller Module, nicht im Shipping-Build.

using UnrealBuildTool;

public class SLTests : ModuleRules
{
	public SLTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLTests darf alle SL-Module kennen (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// IPluginManager für den Plugin-Test
		PrivateDependencyModuleNames.Add("Projects");

		// Kartentest braucht den Editor. Im Spielziel entfällt diese Abhängigkeit.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}
	}
}
