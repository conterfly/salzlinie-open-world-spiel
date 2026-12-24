// SLRender: Licht, Himmel, Wetterbild, Materialien, Kamera und Grafikoptionen.

using UnrealBuildTool;

public class SLRender : ModuleRules
{
	public SLRender(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });
	}
}
