// SLRender: Licht, Himmel, Wetterbild, Materialien, Kamera und Grafikoptionen.

using UnrealBuildTool;

public class SLRender : ModuleRules
{
	public SLRender(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// Fertige Niagara-Systeme, z. B. von Fab, laufen im selben Katalog wie die eigenen Effekte (Modul 028).
		PrivateDependencyModuleNames.Add("Niagara");

		// Zeiten der Grafikkarte für die Einmessung, Vorschaubilder speichern (Modul 030).
		PrivateDependencyModuleNames.AddRange(new string[] { "ImageCore", "RHI" });
	}
}
