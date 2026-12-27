// Kennwerte eines Reifens. Asset: /Game/SL/Vehicle/041_Fahrphysik/DA_TireCurve_Road

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLTireCurve.generated.h"

/** Form der Kraftkurve und Haftung. Den Reibwert des Bodens liefert ISLSurfaceQuery, hier steht nur, was der Reifen daraus macht. */
UCLASS(BlueprintType)
class SLVEHICLE_API USLTireCurve : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Bei diesem Schlupf beim Bremsen und Beschleunigen ist die Kraft am größten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Curve", meta = (ClampMin = "2", ClampMax = "40"))
	float PeakSlipPct = 10.0f;

	/** Bei diesem Schräglauf ist die Seitenkraft am größten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Curve", meta = (ClampMin = "2", ClampMax = "30"))
	float PeakSlipDeg = 8.0f;

	/** So viel weniger Kraft überträgt ein Reifen, der ganz rutscht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Curve", meta = (ClampMin = "0", ClampMax = "80"))
	float SlideLossPct = 25.0f;

	/** Ab diesem Vielfachen des besten Schlupfs rutscht der Reifen ganz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Curve", meta = (ClampMin = "1.5", ClampMax = "10"))
	float SlideSlipFactor = 4.0f;

	/** Steigung der Kurve am Anfang. 2 heißt: Bei halbem Schlupf liegen schon 75 % der Kraft an. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Curve", meta = (ClampMin = "2", ClampMax = "5"))
	float StiffnessFactor = 2.0f;

	/** Größter Reibwert in Fahrtrichtung bei Bodenwert 1,0 und Nennlast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grip", meta = (ClampMin = "0.3", ClampMax = "3"))
	float DriveGripFactor = 1.165f;

	/** Größter Reibwert quer zur Fahrtrichtung bei Bodenwert 1,0 und Nennlast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grip", meta = (ClampMin = "0.3", ClampMax = "3"))
	float SideGripFactor = 0.935f;

	/** Last, für die beide Werte gelten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grip", meta = (ClampMin = "5", ClampMax = "10000"))
	float NominalLoadKg = 375.0f;

	/** So viel sinkt der Reibwert bei doppelter Last. Deshalb schiebt ein kopflastiges Auto über die Vorderräder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grip", meta = (ClampMin = "0", ClampMax = "50"))
	float LoadLossPct = 3.0f;

	/** Weg, den der Reifen rollt, bis die Kraft in Fahrtrichtung aufgebaut ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Response", meta = (ClampMin = "2", ClampMax = "100"))
	float DriveResponseCm = 12.0f;

	/** Weg, den der Reifen rollt, bis die Seitenkraft aufgebaut ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Response", meta = (ClampMin = "2", ClampMax = "200"))
	float SideResponseCm = 35.0f;
};
