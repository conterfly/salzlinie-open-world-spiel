// Maße, Zeiten und Aussehen, die für alle Straßen gelten. Asset: /Game/SL/World/011_Strassennetz/DA_RoadSettings
//
// Nach einer Änderung in jeder Karte sl.Road.Rebuild ausführen, sonst passen gebaute Straßen und Netz nicht mehr dazu.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLRoadTypes.h"
#include "Templates/SubclassOf.h"

#include "SLRoadSettings.generated.h"

class ASLTrafficLight;
class UMaterialInterface;
class UPhysicalMaterial;
class UStaticMesh;
class USLRoadType;

UCLASS(BlueprintType)
class SLWORLD_API USLRoadSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	FSLRoadRules MakeRules() const;

	/** nullptr mit Warnung im Log, wenn es keins gibt. */
	UMaterialInterface* FindMaterial(FName Slot) const;

	/** nullptr mit Warnung im Log, dann gilt der Standard der Engine. */
	UPhysicalMaterial* FindPhysicalMaterial(FName Surface) const;

	/** Vorgabe für neue Straßen und Arme, denen der Typ fehlt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (SLRequired))
	TObjectPtr<USLRoadType> DefaultType;

	/** Radius der Bordsteine an Kreuzungen. Muss zu den Ecken der Baublöcke passen, die sind 3 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Junction", meta = (ClampMin = "1", ClampMax = "20", Units = "m"))
	float CornerRadiusM = 3.0f;

	/** Engste Kurve einer Spur beim Abbiegen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Junction", meta = (ClampMin = "5", ClampMax = "30", Units = "m"))
	float MinTurnRadiusM = 8.0f;

	/** Gerades Stück zwischen Ecke und Straße mit Überweg und Haltelinie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Junction", meta = (ClampMin = "4.2", ClampMax = "20", Units = "m"))
	float ThroatLengthM = 4.5f;

	/** So nah muss ein Straßenende an einem freien Anschluss liegen, damit es einrastet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Junction", meta = (ClampMin = "0", ClampMax = "50", Units = "m"))
	float SnapM = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "5", ClampMax = "120", Units = "s"))
	float GreenSec = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "2", ClampMax = "6", Units = "s"))
	float YellowSec = 3.0f;

	/** Zwischen zwei Phasen ist überall Rot, damit die Kreuzung leer wird. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0.5", ClampMax = "10", Units = "s"))
	float AllRedSec = 1.0f;

	/** Mittlerer Zeitverlust an einer Ampel, nur für die Wegsuche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (ClampMin = "0", ClampMax = "120", Units = "s"))
	float LightDelaySec = 12.0f;

	/** Mittlerer Zeitverlust beim Abbiegen ohne Ampel, nur für die Wegsuche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (ClampMin = "0", ClampMax = "60", Units = "s"))
	float TurnDelaySec = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (ClampMin = "5", ClampMax = "80", Units = "km/h"))
	float TurnSpeedKmh = 25.0f;

	/** Abstand der Querreihen der Fahrbahn auf gerader Strecke. Kurven bekommen mehr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "0.5", ClampMax = "10", Units = "m"))
	float RowLengthM = 3.0f;

	/** So weit darf eine Kurve von der runden Form abweichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "0.1", ClampMax = "4", Units = "cm"))
	float ChordErrorCm = 1.0f;

	/** So weit darf eine Spur im Netz zusätzlich vereinfacht werden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "0", ClampMax = "4", Units = "cm"))
	float LaneErrorCm = 1.0f;

	/** So tief liegt das Gelände unter der Fahrbahn, sonst flimmern beide Flächen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Terrain", meta = (ClampMin = "1", ClampMax = "50", Units = "cm"))
	float GroundGapCm = 3.0f;

	/** Streifen neben der Straße, in dem das Gelände auf Höhe der Straße liegt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Terrain", meta = (ClampMin = "1.5", ClampMax = "20", Units = "m"))
	float VergeWidthM = 2.0f;

	/** Steigung der Böschung vom Randstreifen bis zum gewachsenen Gelände. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Terrain", meta = (ClampMin = "5", ClampMax = "100", Units = "%"))
	float BankSlopePct = 40.0f;

	/** Je Materialplatz der Straßen und Ampeln, z. B. Asphalt, Marking, Lamp_Red. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (SLRequired))
	TMap<FName, TObjectPtr<UMaterialInterface>> Materials;

	/** Je Belag und für den Gehweg (Sidewalk). Bestimmt Reibwert und Geräusch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (SLRequired))
	TMap<FName, TObjectPtr<UPhysicalMaterial>> PhysicalMaterials;

	/** Diese Ampel stellen Kreuzungen an ihre Haltelinien. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (SLRequired))
	TSubclassOf<ASLTrafficLight> LightClass;

	/** Mast mit Gehäuse, Pivot am Boden, die Lampen zeigen nach +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (SLRequired))
	TObjectPtr<UStaticMesh> LightMesh;

	/** Scheibe einer Lampe, Pivot in der Mitte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (SLRequired))
	TObjectPtr<UStaticMesh> LampMesh;
};
