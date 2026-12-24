// Spielziel statt Editor-Ziel: So stört eine Live-Coding-Sitzung des laufenden Editors nicht.

using UnrealBuildTool;

public class BuildProbeTarget : TargetRules
{
	public BuildProbeTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("BuildProbe");
	}
}
