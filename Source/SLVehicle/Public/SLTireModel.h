// Reifenmodell: Kraft aus Schlupf, Last und Untergrund. Reine Funktionen in SI-Einheiten, ohne Engine-Zustand.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLTireModel.generated.h"

class USLTireCurve;

/** Kennwerte aus USLTireCurve, umgerechnet für den Physik-Schritt. */
struct SLVEHICLE_API FSLTireSpec
{
	/** Schlupf der größten Kraft: X in Fahrtrichtung (0,1 = 10 %), Y als Tangens des Schräglaufs. */
	FVector2D PeakSlip = FVector2D(0.1, 0.14);

	/** Größter Reibwert bei Bodenwert 1,0 und Nennlast: X in Fahrtrichtung, Y quer dazu. */
	FVector2D Grip = FVector2D(1.0, 1.0);

	/** Rollweg bis zur vollen Kraft: X in Fahrtrichtung, Y quer dazu. */
	FVector2D ResponseM = FVector2D(0.12, 0.35);

	double SlideLoss01 = 0.25;
	double SlideSlip = 4.0;
	double Stiffness = 2.0;
	double NominalLoadN = 3700.0;
	double LoadLoss01 = 0.12;
};

/**
 * Schlupf hat hier zwei Anteile: X in Fahrtrichtung, positiv beim Beschleunigen, und Y quer dazu, positiv bei Kraft nach rechts.
 * Geteilt durch PeakSlip ergibt die Länge 1 die größte Kraft.
 */
UCLASS(Abstract)
class SLVEHICLE_API USLTireModel final : public UObject
{
	GENERATED_BODY()

public:
	static FSLTireSpec MakeSpec(const USLTireCurve& Curve);

	/** Kraftkurve: 0 ohne Schlupf, 1 beim besten Schlupf (1,0), danach fallend bis zum Rutschen. */
	static double GetForce01(double Slip, const FSLTireSpec& Spec);

	/** Wirkung der Last auf den Reibwert, 1,0 bei Nennlast. */
	static double GetLoadFactor(double LoadN, const FSLTireSpec& Spec);

	/** Schlupf eines gleichmäßig rollenden Rades. RimMs ist das Tempo der Lauffläche, also Drehzahl mal Radius. */
	static FVector2D GetSteadySlip(const FVector2D& GroundMs, double RimMs);

	/**
	 * Schlupf nach DeltaSec. Der Reifen verformt sich erst, deshalb folgt er mit Verzögerung.
	 * Unter 0,5 km/h gilt Haftreibung: Der Reifen wird zur Feder, die das Auto festhält, bis sie losreißt.
	 */
	static FVector2D AdvanceSlip(const FVector2D& Slip, const FVector2D& GroundMs, double RimMs, double DeltaSec, const FSLTireSpec& Spec);

	/** Dämpfung des Reifengummis bei Schritttempo, als zusätzlicher Schlupf. Ohne sie würde ein haltendes Auto nachschwingen. */
	static FVector2D GetDampingSlip(const FVector2D& GroundMs, double RimMs, const FSLTireSpec& Spec);

	/** Kraft am Boden: X in Fahrtrichtung, Y nach rechts. */
	static FVector2D GetForceN(const FVector2D& Slip, double LoadN, double Friction, const FSLTireSpec& Spec);

	/** Kraft in Fahrtrichtung, die in DeltaSec dazukommt, wenn die Lauffläche 1 m/s schneller läuft. 0 ab dem besten Schlupf. */
	static double GetGainNPerMs(const FVector2D& Slip, const FVector2D& GroundMs, double RimMs, double LoadN, double Friction, double DeltaSec, const FSLTireSpec& Spec);
};
