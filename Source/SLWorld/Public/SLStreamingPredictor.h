// Sagt voraus, wo die Figur oder ihr Fahrzeug in den nächsten Sekunden ist. Dort lädt USLStreamingSubsystem im Voraus.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLStreamingPredictor.generated.h"

class ISLRoadGraph;
class USLStreamingSettings;

/**
 * Misst Tempo und Kurve am Ort selbst und nicht an der Physik. So gilt die Vorhersage für Figur, Auto, Flugzeug und Kamerafahrt.
 * Höhen zählen nicht, denn die Zellen sind Säulen über die ganze Höhe.
 */
UCLASS()
class SLWORLD_API USLStreamingPredictor final : public UObject
{
	GENERATED_BODY()

public:
	void Configure(const USLStreamingSettings& NewSettings);

	/** Einmal je Bild mit dem neuen Ort. */
	void Track(const FVector& NewLocation, double DeltaSec);

	/** Vergisst Tempo und Ort, z. B. nach einem Ortswechsel. */
	void Reset();

	/** Orte auf der Strecke der nächsten Sekunden, von nah nach fern. Leer bei langsamer Fahrt. */
	TArray<FVector> PredictPath(const ISLRoadGraph& Roads) const;

	double GetSpeedKmh() const;

private:
	/** Legt Ort und Richtung auf die Straße, wenn die Fahrt ihr folgt. Sonst false. */
	bool FollowLane(const ISLRoadGraph& Roads, FVector& InOutPlace, FVector2D& InOutDirection) const;

	UPROPERTY(Transient)
	TObjectPtr<const USLStreamingSettings> Settings;

	FVector Location = FVector::ZeroVector;
	bool bHasLocation = false;

	/** Geglättet, in cm/s. */
	FVector2D Velocity = FVector2D::ZeroVector;

	/** Geglättet, in rad/s, positiv von +X nach +Y. */
	double TurnRate = 0.0;
};
