// Schreibt den Text einer CSV-Zelle in ein Feld.

#pragma once

#include "CoreMinimal.h"

class FProperty;

struct SLEDITOR_API FSLCsvValue
{
	/**
	 * Leer bei Erfolg, sonst der Grund.
	 * TextKey ist der Schlüssel für die Übersetzung von FText-Feldern.
	 */
	static FString Set(const FProperty& Field, void* Value, const FString& Cell, const FString& TextKey, bool bDecimalComma);
};
