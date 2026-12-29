// Ein Automodell: verbindet ein fertiges Skeletal Mesh von Fab mit Fahrwerten, Sitzen, Tank und Lacken.
// Asset: /Game/SL/Vehicle/042_Autos/DA_Car_<Name>, Zahlen aus SourceData/042_Autos/SLCarModel.csv

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLCarNames.h"
#include "UObject/ObjectPtr.h"
#include "SLCarModel.generated.h"

class USkeletalMesh;
class USLCarPaintSet;
class USLSeatLayout;
class USLVehiclePhys;

UENUM(BlueprintType)
enum class ESLCarClass : uint8
{
	/** Kleinwagen */
	Compact,
	/** Limousine */
	Sedan,
	/** Geländewagen und Pickup */
	OffRoad,
	/** Transporter */
	Van,
	/** Sportwagen */
	Sports
};

/** Türen, Lampen, Anzeigen und Lack gehören zum Modell. Hier steht nur, was der Code davon wissen muss. */
UCLASS(BlueprintType)
class SLVEHICLE_API USLCarModel : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Sitze und Türen aus den Maßen unten. Mit einem Modell rücken die Türen danach an ihre Knochen, siehe FSLCarRig. */
	USLSeatLayout* MakeSeatLayout(UObject& Outer) const;

	/** ID der USLVehicleDef, z. B. Vehicle.Halden_Kiesel. Damit findet ein Spielstand das Auto wieder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Model")
	FName VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Model")
	ESLCarClass CarClass = ESLCarClass::Sedan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Model", meta = (SLRequired))
	TObjectPtr<const USLVehiclePhys> Phys;

	// ---- Modell von Fab ----

	/** Skeletal Mesh aus dem Paket. Solange es fehlt, fährt der Platzhalter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh")
	TObjectPtr<USkeletalMesh> Mesh;

	/** Eigener Innenraum, falls das Paket ihn getrennt liefert. Ab InteriorM ist er ausgeblendet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh")
	TObjectPtr<USkeletalMesh> InteriorMesh;

	/** So weit ist das Modell gedreht. 0, wenn seine Front nach +X zeigt, -90 bei +Y. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "-180", ClampMax = "180"))
	float MeshTurnDeg = 0.0f;

	/** Nur ausfüllen, was sl.Car.Check nicht von selbst erkennt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh")
	FSLCarBones Bones;

	/** Ebenso: Namen der Material-Parameter für Lampen, Anzeigen, Lack und Schmutz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh")
	FSLCarParams Params;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "1", ClampMax = "200"))
	float InteriorM = 25.0f;

	/** Weiter weg stehen die Anzeigen still. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mesh", meta = (ClampMin = "1", ClampMax = "100"))
	float GaugeM = 10.0f;

	// ---- Klappen und Scheiben ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Parts", meta = (ClampMin = "0", ClampMax = "100"))
	float HoodDeg = 58.0f;

	/** Positiv klappt das Heck nach oben, negativ fällt es nach hinten wie bei einem Pickup. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Parts", meta = (ClampMin = "-100", ClampMax = "100"))
	float TrunkDeg = 75.0f;

	/** So tief versinkt eine offene Scheibe in der Tür. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Parts", meta = (ClampMin = "5", ClampMax = "100"))
	float WindowCm = 42.0f;

	// ---- Anzeigen ----

	/** Drehung der Nadel je Einheit. Gilt nur für Nadeln mit eigenem Knochen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "-5", ClampMax = "5"))
	float SpeedDegPerKmh = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "-1", ClampMax = "1"))
	float RpmDegPerRpm = 0.033f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "-360", ClampMax = "360"))
	float FuelFullDeg = 90.0f;

	/** Diesen Wert bekommt der Material-Parameter je km/h. Zeigt der Tacho 0 bis 1 für 260 km/h, ist es 1 / 260. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "0", ClampMax = "100"))
	float SpeedParamPerKmh = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "0", ClampMax = "100"))
	float RpmParamPerRpm = 1.0f;

	/** Diesen Wert bekommt der Parameter einer Lampe, wenn sie leuchtet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gauges", meta = (ClampMin = "0", ClampMax = "1000000"))
	float LampOnFactor = 1.0f;

	// ---- Tank ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fuel", meta = (ClampMin = "1", ClampMax = "500"))
	float TankL = 50.0f;

	/** Bei gleichmäßig 100 km/h auf ebener Straße. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fuel", meta = (ClampMin = "1", ClampMax = "60"))
	float LitersPer100Km = 7.0f;

	/** Im Spiel sind die Wege kürzer, deshalb schluckt jedes Auto so viel mehr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fuel", meta = (ClampMin = "0", ClampMax = "20"))
	float FuelGameFactor = 4.0f;

	// ---- Lack ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (SLRequired))
	TObjectPtr<const USLCarPaintSet> Paints;

	// ---- Sitze und Türen, in cm vom Nullpunkt des Fahrzeugs aus ----

	/** Hüfte des Fahrers. Der Fahrer sitzt links. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "-300", ClampMax = "300"))
	float SeatXCm = -5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "15", ClampMax = "100"))
	float SeatYCm = 38.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "10", ClampMax = "200"))
	float SeatZCm = 50.0f;

	/** Zweite Sitzreihe mit eigenen Türen so weit hinter der ersten. 0 = keine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "0", ClampMax = "200"))
	float RearSeatCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "-300", ClampMax = "300"))
	float DoorHingeXCm = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "30", ClampMax = "200"))
	float DoorLengthCm = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "30", ClampMax = "200"))
	float RearDoorLengthCm = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "20", ClampMax = "250"))
	float DoorHeightCm = 65.0f;

	/** Unterkante der Türen über der Straße. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "5", ClampMax = "150"))
	float SillZCm = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "10", ClampMax = "90"))
	float MaxDoorDeg = 65.0f;

	/** Neigung des Lenkrads. Flach wie im Transporter sind es rund 45 Grad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (ClampMin = "0", ClampMax = "80"))
	float SteeringTiltDeg = 25.0f;
};
