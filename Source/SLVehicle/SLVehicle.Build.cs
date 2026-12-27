// SLVehicle: Fahrphysik, Fahrzeugklassen, Schaden und Tuning.

using UnrealBuildTool;

public class SLVehicle : ModuleRules
{
	public SLVehicle(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Kennt nur SLCore und die Engine (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// Öffentlich, weil SLVehicleMovement.h davon erbt. Alle anderen Header kommen ohne das Plugin aus.
		PublicDependencyModuleNames.AddRange(new string[] { "ChaosVehicles", "ChaosVehiclesCore", "PhysicsCore" });

		// Richtet die Montagen beim Einsteigen auf Türgriff und Sitz aus (Modul 050).
		PrivateDependencyModuleNames.Add("MotionWarping");

		// Chaos selbst, denn die Fahrphysik rechnet im Physik-Schritt.
		SetupModulePhysicsSupport(Target);
	}
}
