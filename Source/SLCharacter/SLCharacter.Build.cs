// SLCharacter: Bewegung, Animation, Aussehen und Figurenwechsel.

using UnrealBuildTool;

public class SLCharacter : ModuleRules
{
	public SLCharacter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
