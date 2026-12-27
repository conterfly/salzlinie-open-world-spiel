// Sitze, Türen, Zeiten und Regeln fürs Ein- und Aussteigen. Asset: /Game/SL/Vehicle/050_Ein-und-Aussteigen/DA_SeatLayout_Sedan

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UObject/ObjectPtr.h"

#include "SLSeatLayout.generated.h"

class UAnimMontage;

/** Alle Orte in cm vom Nullpunkt des Fahrzeugs aus: X nach vorn, Y nach rechts, Z nach oben ab der Straße. */
USTRUCT(BlueprintType)
struct SLVEHICLE_API FSLDoorSpec
{
	GENERATED_BODY()

	/** -1 links, 1 rechts */
	double GetSide() const { return HingeCm.Y < 0.0 ? -1.0 : 1.0; }

	/** Punkt der Tür, nachdem sie sich um das Scharnier gedreht hat. */
	FVector Turn(const FVector& ClosedCm, double DoorDeg) const;

	/** Socket am Türgriff im Skeletal Mesh. Fehlt er, gilt HandleCm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door")
	FName HandleSocket;

	/** Scharnier an der Vorderkante, in Höhe der Unterkante der Tür. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door")
	FVector HingeCm = FVector::ZeroVector;

	/** Vom Scharnier bis zur Hinterkante. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door", meta = (ClampMin = "30", ClampMax = "250"))
	float LengthCm = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door", meta = (ClampMin = "20", ClampMax = "250"))
	float HeightCm = 65.0f;

	/** Türgriff bei geschlossener Tür. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door")
	FVector HandleCm = FVector::ZeroVector;

	/** Hier stehen die Füße, bevor die Figur die Tür öffnet und nachdem sie ausgestiegen ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door")
	FVector StandCm = FVector::ZeroVector;

	/** Sitz hinter dieser Tür, Stelle in Seats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Door", meta = (ClampMin = "0", ClampMax = "15"))
	int32 SeatIndex = 0;
};

USTRUCT(BlueprintType)
struct SLVEHICLE_API FSLSeatSpec
{
	GENERATED_BODY()

	/** Socket am Sitz im Skeletal Mesh, zwischen den Hüftgelenken. Fehlt er, gilt HipsCm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seat")
	FName SeatSocket;

	/** Mitte zwischen den Hüftgelenken der sitzenden Figur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seat")
	FVector HipsCm = FVector::ZeroVector;

	/** Mitte zwischen beiden Sohlen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seat")
	FVector FeetCm = FVector::ZeroVector;
};

/** Die Standardwerte im Code sind die Referenz-Limousine. Damit klappt das Einsteigen auch ohne Asset. */
UCLASS(BlueprintType)
class SLVEHICLE_API USLSeatLayout : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr int32 DriverSeat = 0;

	USLSeatLayout();

	/** Türen in der Reihenfolge, in der sie für diesen Sitz infrage kommen: zuerst die eigenen. */
	TArray<int32> GetDoorsFor(int32 Seat) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	// ---- Türen und Sitze ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Doors", meta = (SLRequired, TitleProperty = "HandleSocket"))
	TArray<FSLDoorSpec> Doors;

	/** Der erste Sitz gehört dem Fahrer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Seats", meta = (SLRequired, TitleProperty = "SeatSocket"))
	TArray<FSLSeatSpec> Seats;

	/** Größter Türwinkel. Bei wenig Platz öffnet die Tür nur so weit, wie es geht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Doors", meta = (ClampMin = "10", ClampMax = "90"))
	float MaxDoorDeg = 65.0f;

	// ---- Lenkrad ----

	/** Sockets für die Hände in Geradeausstellung. Sie gehören an die Lenksäule, nicht an das drehende Lenkrad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering")
	FName LeftHandSocket = TEXT("Steering_L");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering")
	FName RightHandSocket = TEXT("Steering_R");

	/** Mitte des Lenkrads. Gilt ohne Sockets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering")
	FVector SteeringCm = FVector(31.0, -38.0, 86.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "5", ClampMax = "50"))
	float SteeringRadiusCm = 18.0f;

	/** Neigung der Lenkradebene nach vorn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "0", ClampMax = "80"))
	float SteeringTiltDeg = 25.0f;

	/** So weit drehen die Hände mit, danach greifen sie um. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Steering", meta = (ClampMin = "0", ClampMax = "150"))
	float HandTurnDeg = 60.0f;

	// ---- Zeiten ----

	/** Griff fassen und Tür aufziehen. Zusammen mit SitSec und CloseSec ergibt sich die Einstiegszeit von 1,8 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.2", ClampMax = "4"))
	float OpenSec = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.2", ClampMax = "4"))
	float SitSec = 0.86f;

	/** Danach steuert der Spieler das Auto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.1", ClampMax = "4"))
	float CloseSec = 0.28f;

	/** Vom Beifahrersitz hinüber. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.2", ClampMax = "4"))
	float SlideSec = 0.7f;

	/** Fremdes, verschlossenes Auto öffnen, statt OpenSec. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.2", ClampMax = "4.5"))
	float ForceOpenSec = 2.5f;

	/** Durch die Tür aussteigen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.5", ClampMax = "4"))
	float ExitSec = 1.5f;

	/** Durchs Fenster klettern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.5", ClampMax = "4.5"))
	float ClimbSec = 3.0f;

	/** Aus dem fahrenden Auto springen, bis zum Aufprall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.1", ClampMax = "2"))
	float JumpSec = 0.35f;

	/** Nach dem Sturz liegen und aufstehen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0.2", ClampMax = "4"))
	float GetUpSec = 1.2f;

	/** Dauert ein Abschnitt länger, bricht der Ablauf ab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "1", ClampMax = "30"))
	float PhaseLimitSec = 5.0f;

	// ---- Regeln ----

	/** Weiter weg vom Auto beginnt kein Einstieg. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "0.5", ClampMax = "10"))
	float MaxStartM = 3.0f;

	/** Mit weniger Platz neben der Tür kommt die andere Seite an die Reihe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "30", ClampMax = "200"))
	float MinDoorSpaceCm = 80.0f;

	/** Rollt das Auto schneller, kann niemand einsteigen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "0", ClampMax = "15"))
	float MaxEnterKmh = 3.0f;

	/** Rollt das Auto beim Einsteigen weiter als das, bricht der Ablauf ab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "1", ClampMax = "200"))
	float MaxRollCm = 15.0f;

	/** Schneller springt die Figur ab und stürzt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "0", ClampMax = "50"))
	float MaxExitKmh = 15.0f;

	/** Liegt der Boden neben dem Auto tiefer, steigt dort niemand aus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "0.2", ClampMax = "5"))
	float MaxDropM = 1.0f;

	/** Steht das Wasser neben dem Auto höher, steigt dort niemand aus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "0", ClampMax = "3"))
	float MaxWaterM = 1.0f;

	/** Schwere des Diebstahls, 1 bis 5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rules", meta = (ClampMin = "1", ClampMax = "5"))
	int32 TheftLevel = 2;

	// ---- Animationen ----
	// Abschnitte heißen wie die Phasen: OpenDoor, Sit, CloseDoor. Ohne Montage bewegt der Code die Figur.

	/** Einstieg von links. Notify State „Motion Warping“ mit den Zielen DoorHandle und Seat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Animation")
	TObjectPtr<UAnimMontage> EnterLeft;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Animation")
	TObjectPtr<UAnimMontage> EnterRight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Animation")
	TObjectPtr<UAnimMontage> ExitLeft;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Animation")
	TObjectPtr<UAnimMontage> ExitRight;

	/** Sitzhaltung am Steuer, als Schleife. Hände und Füße setzt der Code. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Animation")
	TObjectPtr<UAnimMontage> DriveIdle;
};
