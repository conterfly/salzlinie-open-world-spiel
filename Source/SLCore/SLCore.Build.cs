// SLCore: alle Schnittstellen, Payloads und gemeinsamen Basisklassen.

using UnrealBuildTool;

public class SLCore : ModuleRules
{
	public SLCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLCore kennt kein anderes SL-Modul (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// Öffentlich, weil FGameplayTag in den Schnittstellen und Payloads vorkommt (Master 4).
		PublicDependencyModuleNames.Add("GameplayTags");

		// Öffentlich, weil USLInputComponent und USLKeybindSettings von Enhanced Input erben und FKey in ihren Köpfen steht.
		PublicDependencyModuleNames.AddRange(new string[] { "EnhancedInput", "InputCore" });

		// Für das Vorschaubild im Spielstand (Modul 004), Name und Speicher der Grafikkarte (Modul 030).
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "RHI" });

		// Debug-Menü, Leistungsanzeige und Zwischenablage (Modul 007). Im Shipping-Build gibt es sie nicht.
		if (Target.Configuration != UnrealTargetConfiguration.Shipping)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "Slate", "SlateCore" });
		}

		// Kategorie SL im Gameplay Debugger. Setzt WITH_GAMEPLAY_DEBUGGER je nach Build.
		SetupGameplayDebuggerSupport(Target);
	}
}
