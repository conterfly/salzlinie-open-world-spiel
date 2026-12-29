// Schnittstelle ISLGroundTracks. Implementiert von Modul 026.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLGroundTracks.generated.h"

/** Ein Reifen ist seit der letzten Meldung ein Stück gerollt. Orte in der Welt in cm. */
struct FSLTireTrack
{
	FVector From = FVector::ZeroVector;
	FVector To = FVector::ZeroVector;
	float WidthCm = 20.0f;

	/** So tief steckt der Reifen im Boden. */
	float SinkCm = 0.0f;

	/** 0 = rollt, 1 = blockiert oder dreht durch. */
	float Slip01 = 0.0f;

	/** Weg dieses Reifens bis From. */
	double RolledCm = 0.0;

	/** Fahrzeug und Nummer des Rads. Daran merkt sich der Anbieter, welcher Reifen voll Matsch ist. */
	const UObject* Owner = nullptr;
	int32 Wheel = 0;
};

/** Ein Schuh oder ein nackter Fuß setzt auf. */
struct FSLFootprint
{
	FVector Place = FVector::ZeroVector;

	/** Richtung der Zehen. */
	FVector Forward = FVector::ForwardVector;
	float LengthCm = 30.0f;
	float SinkCm = 0.0f;
	bool bLeft = false;

	/** Wem der Fuß gehört. */
	const UObject* Owner = nullptr;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLGroundTracks : public UInterface
{
	GENERATED_BODY()
};

/** Reifen und Schuhe melden hier, wo sie den Boden berühren. Der Anbieter entscheidet, was man davon sieht. */
class SLCORE_API ISLGroundTracks
{
	GENERATED_BODY()

public:
	/** Ground ist der Boden an dieser Stelle, wie ihn ISLSurfaceQuery liefert. Der Aufrufer kennt ihn schon. */
	virtual void AddTire(const FSLTireTrack& Track, const FSLSurfaceState& Ground) = 0;
	virtual void AddFootprint(const FSLFootprint& Print, const FSLSurfaceState& Ground) = 0;
};
