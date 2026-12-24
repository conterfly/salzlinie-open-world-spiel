// SLUI: Handy, Karte, HUD und Barrierefreiheit.

using UnrealBuildTool;

public class SLUI : ModuleRules
{
	public SLUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
