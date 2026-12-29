// SLEditor: Editor-Werkzeuge, nur im Editor.

using UnrealBuildTool;

public class SLEditor : ModuleRules
{
	public SLEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// SLEditor darf alle SL-Module kennen (Master 2.3).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SLCore" });

		// Öffentlich, weil USLDefinitionValidator von UEditorValidatorBase erbt.
		PublicDependencyModuleNames.Add("DataValidation");

		// Asset-Erzeuger und CSV-Import: Pakete speichern, Asset Registry, PNG-Dateien lesen, Tags setzen
		PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry", "GameplayTags", "ImageCore", "UnrealEd" });

		// Gelände: Physical Materials, Layer Infos und Import der Höhenkarte. MaterialEditor: Mastermaterialien
		PrivateDependencyModuleNames.AddRange(new string[] { "Landscape", "MaterialEditor", "PhysicsCore", "SLWorld" });

		// Straßen: LandscapeEdit.h bindet Dateien dieser Module ein
		PrivateDependencyModuleNames.AddRange(new string[] { "Foliage", "RHI" });

		// Beleuchtung: DA_LightSettings, BP_SkyRig und sl.Light.Setup
		PrivateDependencyModuleNames.Add("SLRender");

		// Spielfigur: DA_Movement_Default und BP_Character_Mara
		PrivateDependencyModuleNames.Add("SLCharacter");

		// Fahrphysik: DA_VehiclePhys_Limousine, DA_TireCurve_Road und BP_Vehicle_Limousine
		PrivateDependencyModuleNames.Add("SLVehicle");

		// World Partition: Data Layer in eine Karte eintragen
		PrivateDependencyModuleNames.Add("DataLayerEditor");

		// Gebäude: Static Meshes aus eigenen Formen
		PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription" });

		// Menüpunkte unter Tools > Salzlinie
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "ToolMenus" });

		// Nachtlicht: Lichtprofile aus IES-Dateien
		PrivateDependencyModuleNames.Add("IESFile");

		// Vegetation: PCG-Graphen anlegen und in die Karte setzen
		PrivateDependencyModuleNames.Add("PCG");
	}
}
