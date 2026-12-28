// Zeichnet die Bilder des Himmels: Wetterkarte, Wolkenrauschen, Milchstraße und Mond. Gleicher Aufruf, gleiches Bild.

#pragma once

#include "CoreMinimal.h"
#include "ImageCore.h"

struct SLEDITOR_API FSLSkyImages
{
	/** Kantenlänge der beiden Rauschwürfel in Bildpunkten. */
	static constexpr int32 ShapeNoiseSize = 128;
	static constexpr int32 DetailNoiseSize = 64;

	/**
	 * Rot, Grün und Blau gehören je zu einer Wolkenschicht. Jeder Wert kommt gleich oft vor,
	 * deshalb ist die Schwelle in FSLCloudField zugleich die Bedeckung. Passt an allen Kanten an sich selbst.
	 */
	static TArray<FColor> MakeWeather(int32 Size);

	/** Würfel aus runden Blasen und feinen Schlieren, Mittelwert 0,5. X läuft am schnellsten, Z am langsamsten. */
	static TArray<uint8> MakeCloudNoise(int32 Size, int32 CellCount, uint32 Salt);

	/** Derselbe Würfel in halber Auflösung, je acht Bildpunkte gemittelt. */
	static TArray<uint8> HalveVoxels(const TArray<uint8>& Voxels, int32 Size);

	/** Ganzer Himmel, Rektaszension nach rechts, Himmelsnordpol oben. sRGB, hellste Stelle fast weiß. */
	static FImage MakeMilkyWay();

	/** Vorderseite des Mondes mit erfundenen Kratern und Meeren, Norden oben. Helligkeit der Oberfläche von 0 bis 1. */
	static FImage MakeMoon();

	/** Einheitsvektor zu einem Ort am Himmel in den Achsen aus USLSunMath::GetStarRotation. */
	static FVector GetSkyDirection(double AscensionDeg, double DeclinationDeg);
};
