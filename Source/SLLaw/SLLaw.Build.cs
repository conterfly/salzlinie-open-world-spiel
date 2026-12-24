// SLLaw: Zeugen, Spuren, Fahndung und Festnahme.

using UnrealBuildTool;

public class SLLaw : ModuleRules
{
	public SLLaw(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
