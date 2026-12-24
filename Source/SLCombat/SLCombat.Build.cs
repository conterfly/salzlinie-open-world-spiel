// SLCombat: Nahkampf, Waffenwerte, Deckung und Treffer.

using UnrealBuildTool;

public class SLCombat : ModuleRules
{
	public SLCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
