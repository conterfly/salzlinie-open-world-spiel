// SLEditor: Editor-Werkzeuge, nur im Editor.

using UnrealBuildTool;

public class SLEditor : ModuleRules
{
	public SLEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLEditor darf alle SL-Module kennen (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// Asset-Erzeuger: Pakete speichern, Asset Registry, PNG-Dateien lesen
		PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry", "ImageCore", "UnrealEd" });
	}
}
