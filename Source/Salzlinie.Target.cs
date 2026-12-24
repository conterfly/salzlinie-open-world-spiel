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

		// Tests gehören nicht in den Shipping-Build.
		if (Rules.Configuration != UnrealTargetConfiguration.Shipping)
		{
			Rules.ExtraModuleNames.Add("SLTests");
		}
	}
}
