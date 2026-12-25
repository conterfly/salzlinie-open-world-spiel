// Ergebnis eines CSV-Imports.

#pragma once

#include "CoreMinimal.h"

/** Was mit Zeilen geschieht, deren Asset es schon gibt. */
enum class ESLCsvMode : uint8
{
	/** Werte aus der CSV übernehmen. */
	Update,

	/** Vorhandene Assets nicht anfassen. */
	OnlyNew
};

struct FSLCsvError
{
	/** Zeile in der Datei, die Kopfzeile ist 1. 0 heißt: betrifft die ganze Datei. */
	int32 Line = 0;
	FString Message;
};

struct FSLCsvResult
{
	int32 CreatedCount = 0;
	int32 UpdatedCount = 0;

	/** Nur bei ESLCsvMode::OnlyNew. */
	int32 SkippedCount = 0;

	TArray<FSLCsvError> Errors;

	int32 GetImportedCount() const { return CreatedCount + UpdatedCount; }
};
