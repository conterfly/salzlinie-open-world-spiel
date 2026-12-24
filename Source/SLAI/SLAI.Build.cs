// SLAI: Passanten, Verkehr, Gedächtnis und Notdienste.

using UnrealBuildTool;

public class SLAI : ModuleRules
{
	public SLAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
