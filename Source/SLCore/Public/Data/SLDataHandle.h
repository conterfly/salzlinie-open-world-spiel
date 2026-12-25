// Kennung einer Ladeanfrage an USLDataRegistry.

#pragma once

#include "CoreMinimal.h"

/** Solange sie nicht freigegeben ist, bleiben die geladenen Definitionen im Speicher. */
struct FSLDataHandle
{
	bool IsValid() const { return Id != 0; }

private:
	friend class USLDataRegistry;

	uint64 Id = 0;
};
