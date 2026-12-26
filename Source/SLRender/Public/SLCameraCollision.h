// Hält die Kamera aus Wänden heraus.

#pragma once

#include "CoreMinimal.h"

class AActor;
class USLCameraSettings;
class UWorld;
struct FSLCameraPose;

/**
 * Eine Kugel tastet den Weg ab: von der Mitte der Figur zum Drehpunkt und von dort zur Kamera.
 * Trifft sie eine Wand, sitzt die Kamera im selben Bild davor. Zurück fährt sie weich.
 * Vier Strahlen neben dem Weg sehen Wände kommen und ziehen die Kamera vorher schon etwas heran.
 */
class SLRENDER_API FSLCameraCollision
{
public:
	/** Vergisst alte Hindernisse, nach einem harten Schnitt. */
	void Reset();

	/**
	 * Freier Ort für die Kamera auf dem Weg zu Pose. Die Figur, alles an ihr Befestigte und andere Figuren zählen nicht,
	 * ebenso Dinge, die schmaler sind als ThinObjectCm. Nur stehen bleibt die Kamera auch in ihnen nicht.
	 */
	FVector Resolve(const UWorld& World, const AActor& Target, const FVector& Center, const FSLCameraPose& Pose, const USLCameraSettings& Settings, double DeltaTime);

	/** Anteil des gewünschten Abstands, den die Kamera gerade hat. */
	double GetDistanceShare01() const { return DistanceShare01; }

private:
	double ShoulderShare01 = 1.0;
	double DistanceShare01 = 1.0;
};
