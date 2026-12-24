// SLStory: Missionen, Dialoge und Zwischensequenzen.

using UnrealBuildTool;

public class SLStory : ModuleRules
{
	public SLStory(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
