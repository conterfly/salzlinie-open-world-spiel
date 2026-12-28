// Verkleinert ein Bild aus der Grafikkarte auf das Format des Vorschaubilds.

#pragma once

#include "CoreMinimal.h"
#include "PixelFormat.h"

class SLCORE_API FSLSaveImage
{
public:
	/**
	 * Schneidet die Mitte im Format 16:9 aus und verkleinert sie auf 512 x 288.
	 * RowPitch ist der Abstand zweier Zeilen in Bildpunkten. Leer, wenn das Format unbekannt ist.
	 */
	static TArray<FColor> Shrink(const void* Source, EPixelFormat Format, const FIntPoint& Size, int32 RowPitch);
};
