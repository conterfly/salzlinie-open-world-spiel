// Stapel der Kameramodi. Der oberste gilt.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class SLRENDER_API FSLCameraStack
{
public:
	/** Liegt der Modus schon auf dem Stapel, rückt er nach oben. So schadet doppeltes Aufrufen nicht. */
	void Push(const FGameplayTag& Mode, double BlendSec);

	/** false, wenn der Modus nicht auf dem Stapel liegt. Zurück dauert der Übergang so lange wie hin. */
	bool Pop(const FGameplayTag& Mode);

	void Reset() { Entries.Reset(); }

	/** Ungültiger Tag bei leerem Stapel. */
	FGameplayTag GetTop() const { return Entries.IsEmpty() ? FGameplayTag() : Entries.Last().Mode; }

	/** Dauer des Übergangs, den die letzte Änderung verlangt. */
	double GetBlendSec() const { return LastBlendSec; }

private:
	struct FEntry
	{
		FGameplayTag Mode;
		double BlendSec = 0.0;
	};

	TArray<FEntry> Entries;
	double LastBlendSec = 0.0;
};
