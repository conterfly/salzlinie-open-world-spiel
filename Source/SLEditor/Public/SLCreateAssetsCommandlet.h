// Legt die Data Assets des Projekts an, statt sie einzeln im Editor zu klicken.
// Aufruf über Tools/CreateAssets.ps1

#pragma once

#include "Commandlets/Commandlet.h"
#include "CoreMinimal.h"
#include "Templates/Function.h"

#include "SLCreateAssetsCommandlet.generated.h"

class USLInputConfig;
class UStaticMesh;
class UTexture2D;

/** Vorhandene Assets bleiben unverändert, ein zweiter Lauf ergänzt nur fehlende. */
UCLASS()
class USLCreateAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USLCreateAssetsCommandlet();

	virtual int32 Main(const FString& Params) override;

private:
	/** Modul 002: Einstellungen der Weltuhr. */
	bool CreateClockSettings();

	/** Modul 004: Abstände, Plätze und Grenzen beim Speichern. */
	bool CreateSaveSettings();

	/** Modul 005: Vorrang und Zusammenfassen der Ereignisse. */
	bool CreateEventPolicy();

	/** Modul 007: Orte zum Springen. */
	bool CreateTeleports();

	/** Modul 008: Leistungsgrenzen und Messroute. */
	bool CreatePerfAssets();

	/** Modul 003: Aktionen, Kontexte, Konfiguration und Tastensymbole. */
	bool CreateInput();

	/** Modul 006: je Klasse ein Beispiel aus SourceData/006_Datenmodell und die Tabelle der Weiterleitungen. */
	bool CreateDefinitions();

	/** Modul 009: Physical Materials, Layer Infos und Oberflächentabelle. */
	bool CreateTerrain();

	/** Modul 025: MPC_World, Texturen, Material Functions, Mastermaterialien und MI_Landscape. */
	bool CreateMaterials();

	/** Modul 013: 12 Gebäude, Materialinstanzen, Bauteile und DA_BuildingKit. */
	bool CreateBuildings();

	/** Modul 011: fünf DA_RoadType_*, DA_RoadSettings, Ampel und die Blueprints der Straßen. */
	bool CreateRoads();

	/** SM_Veg_*, DA_Veg_*, DA_VegetationSettings und PCG_* (Modul 015). Braucht die Materialien aus 025. */
	bool CreateVegetation();

	/** Modul 021: DA_LightSettings und BP_SkyRig. */
	bool CreateSky();
	bool CreateWeather();
	bool CreateLight();

	/** Modul 026: DA_WetnessSettings. */
	bool CreateWetness();

	/** Modul 027: Lichtdefinitionen mit IES-Profilen, Leuchten und DA_NightLightSettings. */
	bool CreateNightLight();
	bool CreateFx();

	/** Modul 030: DA_QualityPresets und die Vorschaubilder, die es schon gibt. */
	bool CreateGraphics();

	/** Modul 029: DA_CameraSettings und je Modus ein DA_CameraMode_<Name>. */
	bool CreateCamera();

	/** Modul 031: DA_Movement_Default und BP_Character_Mara. */
	bool CreateCharacter();

	/** Modul 034: Gangarten, DA_MotionClips, PSS_Locomotion, PSD_* und CHT_Locomotion. */
	bool CreateMotion();

	/** Modul 041: DA_VehiclePhys_Limousine mit Reifenkurve und BP_Vehicle_Limousine. */
	bool CreateVehicle();

	/** Modul 050: DA_SeatLayout_Sedan. */
	bool CreateSeats();

	/** Zehn Autos mit Fahrwerten, Lacken und Blueprints (Modul 042). */
	bool CreateCars();

	/** Modul 010: DA_StreamingSettings, drei Stufen Fernmodelle und die Data Layer. */
	bool CreatePartition();

	/** Legt fehlende Definitionen aus <SourceFolder>/<Klasse>.csv an. */
	bool ImportDefinitions(const FString& SourceFolder, UClass& Class, const FString& Folder);

	/** Weist jeder Gamepad- und Maustaste ihr Symbol zu. */
	bool CreateKeyIcons(USLInputConfig& Config, const FString& Folder);

	/** Baut aus einer PNG-Datei eine Textur für die Oberfläche. */
	UTexture2D* FindOrCreateIcon(const FString& Folder, const FString& Name, const FString& FileName);

	/** Lädt das Asset oder legt es neu an. bOutIsNew sagt, ob es noch befüllt werden muss. */
	UObject* FindOrCreate(const FString& Folder, UClass* Class, const FString& Name, bool& bOutIsNew);

	/** Dasselbe für einen Blueprint. */
	UObject* FindOrCreateBlueprint(const FString& Folder, UClass* ParentClass, const FString& Name);

	/** Legt ein fehlendes Mesh an, speichert es sofort und gibt es wieder frei. Ein vorhandenes zählt es nur mit. */
	bool StoreMesh(const FString& Folder, const FString& Name, TFunctionRef<bool(UStaticMesh& Mesh)> Fill);

	/** Lädt ein vorhandenes Asset und zählt es mit. */
	UObject* LoadExisting(const FString& PackageName, UClass* Class);

	bool SaveCreated();

	/** Neu und noch nicht gespeichert. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Created;

	/** Neu und schon gespeichert, vom CSV-Import oder von StoreMesh. */
	int32 StoredCount = 0;

	int32 ExistingCount = 0;
};
