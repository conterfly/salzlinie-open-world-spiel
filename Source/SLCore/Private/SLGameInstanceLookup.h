// Findet die Spielinstanz zu einem beliebigen Kontext-Objekt.

#pragma once

#include "CoreMinimal.h"

class UGameInstance;

namespace SLCore
{
	/** nullptr, wenn der Kontext zu keinem laufenden Spiel gehört, z. B. im Editor ohne PIE. */
	UGameInstance* FindGameInstance(const UObject* WorldContext);
}
