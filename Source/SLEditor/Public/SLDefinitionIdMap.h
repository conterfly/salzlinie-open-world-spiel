// Alle IDs im Projekt mit ihren Assets, aus der Asset Registry und ohne etwas zu laden.

#pragma once

#include "CoreMinimal.h"

class SLEDITOR_API FSLDefinitionIdMap
{
public:
	/** Berücksichtigt auch neue und geänderte Assets, die noch nicht gespeichert sind. */
	static FSLDefinitionIdMap Build();

	bool Contains(FName Id) const { return PathsById.Contains(Id); }

	/** Mehr als ein Pfad heißt: Die ID ist doppelt. */
	TArray<FString> FindPaths(FName Id) const;

private:
	TMap<FName, TArray<FString>> PathsById;
};
