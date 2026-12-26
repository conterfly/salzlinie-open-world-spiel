// Weicher Übergang zwischen zwei Kameralagen.

#pragma once

#include "Containers/StaticArray.h"
#include "CoreMinimal.h"
#include "SLCameraPose.h"

/**
 * Merkt sich beim Wechsel nur den Unterschied zwischen alter und neuer Lage und baut ihn in der Übergangszeit ab.
 * Die Kamera folgt der Figur und der Maus dadurch auch während des Wechsels ohne Verzögerung.
 */
class SLRENDER_API FSLCameraBlend
{
public:
	/**
	 * From: Lage, die jetzt zu sehen ist. To: Lage des neuen Modus im selben Bild.
	 * Läuft noch ein Übergang, übernimmt der neue dessen Tempo. Deshalb ruckt es auch beim schnellen Hin und Her nicht.
	 */
	void Start(const FSLCameraPose& From, const FSLCameraPose& To, double Seconds);

	/** Beendet den Übergang sofort. */
	void Stop() { DurationSec = 0.0; }

	void Advance(double DeltaTime) { ElapsedSec += DeltaTime; }

	/** Lage auf dem Weg zu To. */
	FSLCameraPose Apply(const FSLCameraPose& To) const;

	/** 0 direkt nach dem Wechsel, 1 am Ziel. */
	double GetWeight01() const;

private:
	/** Drehpunkt, Schulter, Abstand, drei Winkel und Sichtfeld. */
	using FValues = TStaticArray<double, 9>;

	static FValues GetDifference(const FSLCameraPose& From, const FSLCameraPose& To);

	bool IsRunning() const { return ElapsedSec < DurationSec; }

	/** Unterschied zu Beginn. */
	FValues Offset{ InPlace, 0.0 };

	/** Änderung des Unterschieds je Sekunde zu Beginn. */
	FValues Speed{ InPlace, 0.0 };

	double DurationSec = 0.0;
	double ElapsedSec = 0.0;
};
