// Baut SM_SkyDome: eine Kugel um die Karte und davor je Stern ein kleines Quadrat. Achsen wie in USLSunMath::GetStarRotation.

#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;
struct FSLStarRow;

struct SLEDITOR_API FSLSkyDome
{
	/** ASLSkyRig vergrößert die Kugel auf DomeRadiusKm. */
	static constexpr double RadiusCm = 100.0;

	/** Halbe Kantenlänge eines Sterns. Bei 1440p rund 5 Bildpunkte im Ganzen, davon leuchtet nur die Mitte. */
	static constexpr double StarHalfSizeDeg = 0.1;

	/** Dunkelster Stern, den Alpha speichern kann, und der ganze Bereich. M_NightSky rechnet mit denselben Zahlen zurück. */
	static constexpr double FaintestMagnitude = 8.0;
	static constexpr double MagnitudeRange = 9.5;

	struct FQuad
	{
		FVector3f Corners[4];
		/** Farbe des Sterns, Alpha ist seine Helligkeit. Alpha 0 = Teil der Kugel, kein Stern. */
		FColor Color;
	};

	/** Kugel und Sterne in dieser Reihenfolge, alle Vorderseiten zeigen nach innen. */
	static TArray<FQuad> MakeQuads(TConstArrayView<FSLStarRow> Stars);

	/** Farbe und Größenklasse als Eckpunktfarbe. */
	static FColor PackStar(const FSLStarRow& Star);

	/** Umkehrung von PackStar für Alpha über 0. */
	static double UnpackMagnitude(uint8 Alpha);

	/** Macht aus Vierecken ein Mesh ohne Nanite und Kollision, auch für Regentropfen. false mit Log-Fehler, wenn der Editor keine Mesh-Beschreibung anlegt. */
	static bool Write(UStaticMesh& Mesh, TConstArrayView<FQuad> Quads, UMaterialInterface& Material, FName Slot);
};
