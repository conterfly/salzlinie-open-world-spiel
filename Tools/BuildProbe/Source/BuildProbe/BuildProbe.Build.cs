using UnrealBuildTool;

public class BuildProbe : ModuleRules
{
	public BuildProbe(ReadOnlyTargetRules Target) : base(Target)
	{
		// Kein PCH: Der Fehler soll nach Sekunden kommen, nicht nach Minuten.
		PCHUsage = PCHUsageMode.NoPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
	}
}
