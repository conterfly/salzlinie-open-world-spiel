// Werte der Kameramodi. Gefüllt aus SourceData/029_Kamera, wird nicht gespeichert.

#pragma once

#include "CoreMinimal.h"
#include "SLCameraMode.h"
#include "UObject/Object.h"

#include "SLCameraModeTable.generated.h"

UCLASS(Transient)
class USLCameraModeTable : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn die Datei fehlt oder ein Wert nicht passt. */
	static USLCameraModeTable* Load();

	UPROPERTY()
	TArray<FSLCameraModeValues> Modes;
};
