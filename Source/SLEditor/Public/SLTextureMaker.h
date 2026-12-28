// Zeichnet die Oberflächentexturen von Modul 025 nach SLTextureSets.csv. Gleiche Zeile, gleiches Bild.

#pragma once

#include "CoreMinimal.h"
#include "ImageCore.h"

class UTexture2D;
struct FSLTextureSetRow;

struct SLEDITOR_API FSLTextureMaker
{
	struct FImages
	{
		/** Faktor auf die Farbe des Materials, sRGB. */
		FImage BaseColor;
		/** Tangentenraum, Grün zeigt nach unten wie bei DirectX. */
		FImage Normal;
		/** Rot = Verdeckung, Grün = Rauheit, Blau = Metall. */
		FImage Orm;
	};

	enum class EKind : uint8
	{
		BaseColor,
		Normal,
		Data
	};

	/** Alle Bilder passen an allen vier Kanten an sich selbst. */
	static FImages MakeImages(const FSLTextureSetRow& Row);

	/** Graues Bild von 0 bis 1, für bMaskOnly. */
	static FImage MakeMask(const FSLTextureSetRow& Row);

	/** Höhe der Oberfläche an einer Stelle, U und V laufen über die Textur von 0 bis 1 und darüber hinaus. Dieselbe Höhe steckt in der Normalen. */
	static float GetReliefCm(const FSLTextureSetRow& Row, float U, float V);

	/** Schreibt das Bild in ein neues Asset und stellt Kompression und Farbraum ein. */
	static void Write(UTexture2D& Texture, const FImage& Image, EKind Kind);
};
