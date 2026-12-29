// Spuren rund um die Kamera: wann zuletzt jemand auf welche Stelle getreten oder gefahren ist. Reine Rechnung ohne Grafikkarte.
//
// Das Material rechnet aus der Uhrzeit des Tritts, wie weit die Spur schon wieder verschwunden ist.
// Benutzt für niedergedrücktes Gras (Modul 015) und für Wasser, das Reifen von der Straße drücken (Modul 026).

#pragma once

#include "CoreMinimal.h"
#include "SLWanderMap.h"

class SLCORE_API FSLTrackMap
{
public:
	/** Auflösung des Quadrats. Das Render Target hat dieselbe. */
	static constexpr int32 PixelCount = 1024;

	/** Hier war noch niemand. */
	static constexpr float Never = -1000000.0f;

	/** RecoverSec: So lange dauert es, bis eine Spur ganz verschwunden ist. */
	FSLTrackMap(double SizeCm, double InRecoverSec);

	/** Verschiebt das Quadrat. Was neu hineinkommt, ist unberührt. */
	void MoveTo(const FVector2D& NewCenter);

	/** Ein Tritt in einem Kreis, in der Mitte ganz und am Rand kaum. Außerhalb des Quadrats ohne Wirkung. */
	void Press(const FVector2D& Place, double RadiusCm, double NowSec);

	/** Spur eines Reifens zwischen zwei Orten. Beide Enden sind rund, so entstehen in Kurven keine Lücken. */
	void PressLine(const FVector2D& From, const FVector2D& To, double RadiusCm, double NowSec);

	/** Dasselbe für die ganze Grundfläche eines Körpers, z. B. eines Autos. Kleine Körper drücken einen einzigen Kreis. */
	void PressBox(const FTransform& Frame, const FBox& Local, double RadiusCm, double NowSec);

	/** 1 = eben erst gedrückt, 0 = keine Spur mehr. Dieselbe Rechnung wie im Material. */
	double GetShare01(const FVector2D& Place, double NowSec) const;

	/** Geänderte Rechtecke seit dem letzten Aufruf, in Bildpunkten. Max gehört nicht mehr dazu. */
	TArray<FIntRect> TakeChanges() { return Map.TakeChanges(); }

	/** Uhr der Bildpunkte: Eine Einheit ist RecoverSec. So kommt das Material ohne diese Zeit aus. */
	double GetClock(double NowSec) const { return NowSec / RecoverSec; }

	const TSLWanderMap<float>& GetMap() const { return Map; }

private:
	/** Letzter Tritt auf der Uhr von GetClock. */
	TSLWanderMap<float> Map;
	double RecoverSec;
};
