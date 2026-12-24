// SLCore: alle Schnittstellen, Payloads und gemeinsamen Basisklassen.

using UnrealBuildTool;

public class SLCore : ModuleRules
{
	public SLCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLCore kennt kein anderes SL-Modul (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
	}
}
