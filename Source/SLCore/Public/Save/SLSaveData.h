// Entpackter Spielstand im Arbeitsspeicher.

#pragma once

#include "CoreMinimal.h"
#include "Save/SLSaveBlock.h"
#include "Save/SLSaveHeader.h"

struct SLCORE_API FSLSaveData
{
	FSLSaveHeader Header;
	TArray<FSLSaveBlock> Blocks;

	/** nullptr, wenn es den Block nicht gibt. */
	FSLSaveBlock* FindBlock(FName SaveId)
	{
		return Blocks.FindByPredicate([SaveId](const FSLSaveBlock& Block) { return Block.SaveId == SaveId; });
	}
	const FSLSaveBlock* FindBlock(FName SaveId) const { return const_cast<FSLSaveData*>(this)->FindBlock(SaveId); }
};
