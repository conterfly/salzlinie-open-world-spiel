// Editor-Ziel „SalzlinieEditor“.

using UnrealBuildTool;

public class SalzlinieEditorTarget : TargetRules
{
	public SalzlinieEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		SalzlinieTarget.ApplySharedSettings(this);

		// Editor-Werkzeuge nur hier, nie im Spielziel.
		ExtraModuleNames.Add("SLEditor");
	}
}
