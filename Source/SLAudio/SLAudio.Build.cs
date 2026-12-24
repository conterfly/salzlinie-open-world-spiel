// SLAudio: Raumklang, Fahrzeugklang, Radio und Musik.

using UnrealBuildTool;

public class SLAudio : ModuleRules
{
	public SLAudio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
