// Ein Block im Spielstand: der Zustand genau eines Moduls (Master 6.6).

#pragma once

#include "CoreMinimal.h"

struct SLCORE_API FSLSaveBlock
{
	/** ISLSaveable::GetSaveId */
	FName SaveId;

	/** Fassung des Blocks, nicht der Datei. Jedes Modul zählt für sich. */
	int32 Version = 1;

	TArray<uint8> Bytes;

	friend FArchive& operator<<(FArchive& Ar, FSLSaveBlock& Block)
	{
		return Ar << Block.SaveId << Block.Version << Block.Bytes;
	}
};
