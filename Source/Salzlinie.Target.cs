// Spielziel „Salzlinie“ (Win64, Third-Person-Einzelspieler).

using UnrealBuildTool;

public class SalzlinieTarget : TargetRules
{
	public SalzlinieTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		ApplySharedSettings(this);
	}

	/// <summary>Gemeinsame Einstellungen für Spiel- und Editor-Ziel.</summary>
	internal static void ApplySharedSettings(TargetRules Rules)
	{
		// „Latest“ entspricht den Zielen der Engine. Ältere Werte lehnt UnrealBuildTool bei
		// installierter Engine ab, weil sich Projekt und Engine die Build-Umgebung teilen.
		Rules.DefaultBuildSettings = BuildSettingsVersion.Latest;
		Rules.IncludeOrderVersion = EngineIncludeOrderVersion.Latest;

		Rules.ExtraModuleNames.AddRange(new string[]
		{
			"SLCore",
			"SLWorld",
			"SLRender",
			"SLCharacter",
			"SLVehicle",
			"SLAI",
			"SLLaw",
			"SLCombat",
			"SLEconomy",
			"SLStory",
			"SLAudio",
			"SLUI",
		});

		// Konsolenbefehle, Debug-Menü und Fehlerbericht (Modul 007) gibt es im Shipping-Build nicht.
		bool bIsShipping = Rules.Configuration == UnrealTargetConfiguration.Shipping;
		Rules.ProjectDefinitions.Add("WITH_SL_DEBUG=" + (bIsShipping ? "0" : "1"));

		// Tests gehören nicht in den Shipping-Build.
		if (!bIsShipping)
		{
			Rules.ExtraModuleNames.Add("SLTests");
		}
	}
}
