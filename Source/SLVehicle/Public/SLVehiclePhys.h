// Alle Zahlen der Fahrphysik eines Autos. Asset: /Game/SL/Vehicle/041_Fahrphysik/DA_VehiclePhys_Limousine

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UObject/ObjectPtr.h"

#include "SLVehiclePhys.generated.h"

class USLTireCurve;

/** Die Standardwerte im Code sind die Referenz-Limousine (Master 1.4). Damit fährt ein Auto auch ohne Asset richtig. */
UCLASS(BlueprintType)
class SLVEHICLE_API USLVehiclePhys : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Aus TireCurve. Fehlt der Verweis, gelten die Standardwerte aus dem Code. */
	const USLTireCurve& GetTireCurve() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	// ---- Masse und Maße ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "80", ClampMax = "60000"))
	float MassKg = 1500.0f;

	/** Anteil des Gewichts auf der Vorderachse im Stand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "20", ClampMax = "80"))
	float FrontLoadPct = 55.0f;

	/** Höhe des Schwerpunkts über der Straße. Gilt immer, egal was Mesh und Kollision ergeben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "0.2", ClampMax = "3"))
	float MassHeightM = 0.55f;

	/** Trägheit beim Wanken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "10", ClampMax = "200000"))
	float RollInertiaKgM2 = 550.0f;

	/** Trägheit beim Nicken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "10", ClampMax = "1000000"))
	float PitchInertiaKgM2 = 2300.0f;

	/** Trägheit beim Drehen um die Hochachse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "10", ClampMax = "1000000"))
	float YawInertiaKgM2 = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "1", ClampMax = "20"))
	float LengthM = 4.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "0.4", ClampMax = "4"))
	float WidthM = 1.84f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "0.5", ClampMax = "5"))
	float HeightM = 1.45f;

	/** Abstand der Karosserie zur Straße im Stand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "0.05", ClampMax = "1"))
	float ClearanceM = 0.17f;

	/** Reibwert der Karosserie. Niedrig, damit ein Auto an einer Wand entlangrutscht, statt sich um sie zu drehen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Body", meta = (ClampMin = "0", ClampMax = "1"))
	float BodyFrictionFactor = 0.25f;

	/** Luftwiderstandsbeiwert mal Stirnfläche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Air", meta = (ClampMin = "0", ClampMax = "20"))
	float DragAreaM2 = 0.95f;

	/** Dasselbe von der Seite, für Seitenwind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Air", meta = (ClampMin = "0", ClampMax = "80"))
	float SideDragAreaM2 = 2.2f;

	// ---- Räder und Fahrwerk ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "0.8", ClampMax = "12"))
	float WheelbaseM = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "0.3", ClampMax = "3.5"))
	float FrontTrackM = 1.58f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "0.3", ClampMax = "3.5"))
	float RearTrackM = 1.58f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "10", ClampMax = "100"))
	float WheelRadiusCm = 33.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "3", ClampMax = "80"))
	float WheelWidthCm = 22.0f;

	/** Rad mit Reifen und Bremsscheibe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels", meta = (ClampMin = "1", ClampMax = "300"))
	float WheelMassKg = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wheels")
	TObjectPtr<const USLTireCurve> TireCurve;

	/** Eigenfrequenz der Federung vorn. Aus ihr und der Achslast folgt die Federhärte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0.8", ClampMax = "6"))
	float FrontSpringHz = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0.8", ClampMax = "6"))
	float RearSpringHz = 1.5f;

	/** Ganzer Federweg eines Rades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "2", ClampMax = "60"))
	float SpringTravelCm = 18.0f;

	/** Davon beim Einfedern aus der Ruhelage, der Rest bleibt zum Ausfedern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "10", ClampMax = "90"))
	float BumpTravelPct = 50.0f;

	/** Dämpfung beim Einfedern. 100 heißt: Die Karosserie schwingt gerade nicht mehr nach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "5", ClampMax = "150"))
	float BumpDampingPct = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "5", ClampMax = "150"))
	float ReboundDampingPct = 50.0f;

	/** Stabilisator vorn, Moment je Grad Wankwinkel. Mehr vorn als hinten macht das Auto gutmütig. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0", ClampMax = "50000"))
	float FrontAntiRollNm = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0", ClampMax = "50000"))
	float RearAntiRollNm = 200.0f;

	/** Seitenhalt der Hinterräder im Vergleich zu den Vorderrädern. Über 1 schiebt das Auto im Grenzbereich nach außen, statt sich zu drehen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0.8", ClampMax = "1.4"))
	float RearSideGripFactor = 1.12f;

	/** So weit geben die gelenkten Räder in einer Kurve mit 1 g nach außen nach. Hält das Auto bei hohem Tempo stabil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Suspension", meta = (ClampMin = "0", ClampMax = "6"))
	float SteerYieldDeg = 1.0f;

	// ---- Motor und Getriebe ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "0", ClampMax = "10000"))
	float PeakTorqueNm = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "500", ClampMax = "20000"))
	float PeakTorqueRpm = 4200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "300", ClampMax = "3000"))
	float IdleRpm = 800.0f;

	/** Drehzahlgrenze. Darüber gibt der Motor keine Kraft mehr ab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "1000", ClampMax = "25000"))
	float LimitRpm = 6600.0f;

	/** Drehmoment im Leerlauf und an der Drehzahlgrenze, als Anteil des größten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "0", ClampMax = "100"))
	float IdleTorquePct = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "0", ClampMax = "100"))
	float LimitTorquePct = 82.0f;

	/** Trägheit von Kurbelwelle und Schwungrad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "0.005", ClampMax = "50"))
	float EngineInertiaKgM2 = 0.15f;

	/** Bremsmoment des Motors ohne Gas an der Drehzahlgrenze. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "0", ClampMax = "5000"))
	float EngineBrakeNm = 60.0f;

	/** Drehzahl beim Anfahren mit Vollgas, bis die Räder sie erreichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Engine", meta = (ClampMin = "500", ClampMax = "15000"))
	float LaunchRpm = 2900.0f;

	/** Übersetzungen ab dem ersten Gang. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (SLRequired, ClampMin = "0.2", ClampMax = "20"))
	TArray<float> GearFactor = { 3.6f, 2.1f, 1.45f, 1.1f, 0.88f, 0.72f };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0.2", ClampMax = "20"))
	float ReverseGearFactor = 3.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0.5", ClampMax = "20"))
	float FinalDriveFactor = 3.7f;

	/** Zugkraftpause beim Schalten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0", ClampMax = "2"))
	float ShiftSec = 0.2f;

	/** Bei dieser Drehzahl schaltet die Automatik mit Vollgas hoch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "800", ClampMax = "25000"))
	float UpshiftRpm = 6300.0f;

	/** Bei dieser Drehzahl schaltet sie mit wenig Gas hoch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "800", ClampMax = "25000"))
	float EcoUpshiftRpm = 2300.0f;

	/** Verluste zwischen Motor und Rädern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0", ClampMax = "60"))
	float DriveLossPct = 10.0f;

	/** Anteil der Kraft auf der Vorderachse: 0 = Hinterradantrieb, 100 = Vorderradantrieb. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0", ClampMax = "100"))
	float FrontDrivePct = 0.0f;

	/** Größtes Moment, mit dem das Differenzial ein durchdrehendes Rad an das andere koppelt. 0 = offen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Gearbox", meta = (ClampMin = "0", ClampMax = "20000"))
	float DiffLockNm = 120.0f;

	// ---- Bremsen ----

	/** Bremsmoment je Vorderrad bei voll getretener Bremse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "0", ClampMax = "100000"))
	float FrontBrakeNm = 3000.0f;

	/** Kleiner als vorn, damit das Heck beim Bremsen ohne ABS nicht ausbricht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "0", ClampMax = "100000"))
	float RearBrakeNm = 670.0f;

	/** Handbremse je Hinterrad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "0", ClampMax = "100000"))
	float HandbrakeNm = 2500.0f;

	/** Zeit, bis eine Bremse ganz greift oder das Gas ganz offen ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "0.01", ClampMax = "2"))
	float PedalSec = 0.08f;

	/** ABS hält die Räder beim Bremsen kurz vor dem Rutschen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes")
	bool bAbs = true;

	/** Darauf regelt das ABS, als Anteil am besten Schlupf des Reifens. Der Abstand zu 100 ist die Reserve zum Lenken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "20", ClampMax = "100"))
	float AbsSlipPct = 80.0f;

	/** Traktionshilfe: verhindert durchdrehende Räder beim Beschleunigen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes")
	bool bTractionControl = true;

	/** Darauf regelt die Traktionshilfe, als Anteil am besten Schlupf des Reifens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Brakes", meta = (ClampMin = "20", ClampMax = "100"))
	float TractionSlipPct = 85.0f;

	// ---- Lenkung ----

	/** Einschlag des Lenkrads je Seite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "20", ClampMax = "1440"))
	float SteeringWheelDeg = 540.0f;

	/** Einschlag der Räder im Stand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "5", ClampMax = "70"))
	float MaxSteerDeg = 35.0f;

	/** Einschlag der Räder ab SteerLimitKmh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "1", ClampMax = "70"))
	float FastSteerDeg = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "20", ClampMax = "500"))
	float SteerLimitKmh = 150.0f;

	/** Größer heißt: Der Einschlag nimmt schon bei wenig Tempo stark ab. 1 = gleichmäßig. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "1", ClampMax = "6"))
	float SteerFalloffExponent = 2.5f;

	/** Zeit von der Mitte bis zum vollen Einschlag. Glättet vor allem die Tasten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "0.02", ClampMax = "3"))
	float SteerInSec = 0.45f;

	/** Zeit zurück zur Mitte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "0.02", ClampMax = "3"))
	float SteerOutSec = 0.25f;

	/** Kurveninneres Rad schlägt stärker ein. 100 = beide Räder zielen genau auf den Kreismittelpunkt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "0", ClampMax = "100"))
	float AckermannPct = 60.0f;

	// ---- Aufwand ----

	/** Weiter weg von der Kamera rechnet das Auto mit halb so vielen Teilschritten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Detail", meta = (ClampMin = "5", ClampMax = "1000"))
	float FullDetailM = 60.0f;
};
