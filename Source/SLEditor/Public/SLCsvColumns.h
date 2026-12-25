// Ordnet die Spalten einer CSV-Tabelle den Feldern einer Klasse oder eines Structs zu.

#pragma once

#include "CoreMinimal.h"
#include "SLCsvResult.h"

class FProperty;
class FSLCsvTable;
class UStruct;

class SLEDITOR_API FSLCsvColumns
{
public:
	/** Unbekannte und doppelte Spalten werden gemeldet und danach ignoriert. */
	void Map(const UStruct& Type, const FSLCsvTable& Table, TArray<FSLCsvError>& OutErrors);

	int32 Num() const { return Fields.Num(); }

	/** Nummer der Spalte zu diesem Feld oder INDEX_NONE. */
	int32 Find(FName FieldName) const;

	/** Überträgt eine Zeile und liefert alle ihre Fehler. Leere Zellen lassen den bisherigen Wert stehen. */
	TArray<FString> Fill(void* Container, const TArray<FString>& Cells, const FString& TextKey) const;

private:
	/** Je Spalte das Feld, nullptr bei einer ignorierten Spalte. */
	TArray<const FProperty*> Fields;
	bool bDecimalComma = false;
};
