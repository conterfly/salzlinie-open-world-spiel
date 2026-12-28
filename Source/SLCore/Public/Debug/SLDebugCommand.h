// Ein Konsolenbefehl oder Schalter des Projekts, wie ihn das Debug-Menü zeigt.

#pragma once

#include "CoreMinimal.h"

struct FSLDebugCommand
{
	/** Voller Name, z. B. sl.Weather.Set. */
	FString Name;

	/** Mittlerer Teil des Namens, z. B. Weather. Leer, wenn der Name nicht nach dem Muster sl.<Kategorie>.<Aktion> aufgebaut ist. */
	FString Category;

	FString Help;

	/** Fertige Werte aus FSLDebugPresets, bei Schaltern 0 und 1. */
	TArray<FString> Presets;

	/** Konsolenvariable statt Befehl. */
	bool bVariable = false;
};
