// Beobachtet je Bild, ob ein Ort zwischen Fernmodell und echter Zelle kurz leer ist.

#pragma once

#include "CoreMinimal.h"

class UWorld;

class FSLHlodSwapWatch
{
public:
	/** Prüft alle Zellen rund um Center. Einmal je Bild aufrufen. */
	void Update(UWorld& World, const FVector& Center);

	/** Zellen, die mindestens einmal ein Fernmodell hatten. */
	int32 GetCellCount() const { return GapFrames.Num(); }

	/** Wechsel vom Fernmodell zur echten Zelle oder zurück. */
	int32 GetSwapCount() const { return SwapCount; }

	/** Längste Lücke in Bildern, in denen weder das eine noch das andere zu sehen war. */
	int32 GetLongestGap() const { return LongestGap; }

private:
	/** Laufende Lücke je Zelle, die Zellen gehören der Karte. */
	TMap<FGuid, int32> GapFrames;
	TMap<FGuid, bool> CellVisible;
	int32 SwapCount = 0;
	int32 LongestGap = 0;
};
